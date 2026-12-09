"""P13. Rebuild opt-in features in place, then compare with a clean build."""

import argparse
import hashlib
import json
import os
import re
import subprocess as sp
import sys
from copy import deepcopy
from dataclasses import dataclass
from pathlib import Path
from tempfile import mkdtemp

ROOT = Path(__file__).resolve().parents[2]
FILES = ("libaui.a", "libaui.so")
W = "window"
F = "form-linux"
LEAN = "form-lean"
BASE_STATE = {W: 4464, LEAN: 0, F: 5992}
PANGO = "pangocairo-1.0 pango-1.0 gobject-2.0 cairo"
BASE_LIBS = {W: "wayland-client c", LEAN: "", F: PANGO + " xkbcommon wayland-client c"}


@dataclass(frozen=True)
class Case:
    base: str
    option: str
    objects: str
    exports: str
    state: int = 0
    libraries: str = ""
    marker: str = ""
    hidden: str = ""


# Expectations are independent of the build tool's dependency graph. In particular,
# adding DnD to a clipboard-enabled form must retain the shared payload and IO slots.
CASES = (
    Case(
        LEAN,
        "form",
        "history menu popup select softwrap virtual window",
        "focus_next history menu popup select soft_wrap virtual_list",
    ),
    Case(LEAN, "glass", "glass blur", "glass blur"),
    Case(W, "pangotext", "pangotext", "label text_measure", libraries=PANGO),
    Case(
        W,
        "wlime",
        "wlime wlpayload",
        "ime_focus window_payload",
        1152,
        marker="zwp_text_input_manager_v3",
    ),
    Case(
        W,
        "wlrepeat",
        "wlkeyboard wlrepeat",
        "",
        64,
        "xkbcommon",
        "xkb_keymap_key_repeats",
        "key_listener repeat_info repeat_key",
    ),
    Case(
        W,
        "wlclipboard",
        "wlclipboard wldata wlpayload",
        "clipboard_request clipboard_set window_payload",
        1344,
        marker="wl_data_device_manager_interface",
    ),
    Case(
        W,
        "wldnd",
        "wldnd wldata wlpayload",
        "drag_start drag_target window_payload",
        1384,
        marker="text/uri-list",
    ),
    Case(F, "wldnd", "wldnd", "drag_start drag_target", 64, marker="text/uri-list"),
    Case(
        LEAN,
        "atspi",
        "atspi semantics",
        "semantic_snapshot atspi_open atspi_name atspi_update atspi_dispatch atspi_close",
        libraries="gio-2.0 gobject-2.0 glib-2.0 c",
        marker="org.a11y.atspi.Accessible",
    ),
    Case(
        F,
        "form-portal",
        "portalbus portalfile wlparent wlwaitset",
        "portal_choose portal_free portal_poll portal_uri wait wait_now window_export window_unexport",
        32,
        marker="org.freedesktop.portal.FileChooser",
    ),
)


def profile(name):
    return json.loads((ROOT / "profiles" / (name + ".json")).read_text())


def manifests(case):
    base = profile(case.base)
    enabled = deepcopy(base)
    if case.option.startswith("form"):
        enabled = profile(case.option)
    elif case.option == "glass":
        enabled["modules"]["glass"] = True
    else:
        enabled.setdefault("platforms", []).append(case.option)
    disabled = deepcopy(enabled)
    # Core/extension flags can be explicitly false. Platform roots are removed.
    for group in ("modules", "extensions"):
        for key in enabled.get(group, {}):
            if key not in base.get(group, {}):
                disabled[group][key] = False
    if "platforms" in enabled:
        disabled["platforms"] = base.get("platforms", [])
    return enabled, disabled


def run(*args):
    return sp.check_output(args, cwd=ROOT, text=True, env={**os.environ, "LC_ALL": "C"})


def build(folder, manifest):
    folder.mkdir(exist_ok=True)
    config = folder / "auimanifest.json"
    config.write_text(json.dumps(manifest, indent=2) + "\n")
    for cmd in (["static"], ["lib", "--compact"]):
        run(
            sys.executable,
            "-B",
            "build.py",
            *cmd,
            "--manifest",
            config,
            "--output",
            folder,
        )
    archive, elf = (folder / f for f in FILES)
    static, compact = (json.loads((folder / (f + ".json")).read_text()) for f in FILES)
    members = [Path(x).stem for x in run("ar", "t", archive).splitlines()]
    assert sorted(members) == sorted(static["objects"]) == sorted(compact["objects"])
    nm = run("nm", "-a", archive)
    states = {
        int(n, 16)
        for n in re.findall(r"^([0-9a-f]+) [aA] WINDOW_BYTES$", nm, re.MULTILINE)
    }
    assert states == (
        {static["window_state_bytes"]} if "wlwindow" in members else set()
    )
    state = next(iter(states), 0)
    assert state == static["window_state_bytes"] == compact["window_state_bytes"]
    needed = sorted(re.findall(r"\(NEEDED\).*?\[(.*?)\]", run("readelf", "-dW", elf)))
    assert needed == sorted(compact["needed"])
    public = sorted(
        line.split()[-1] for line in run("nm", "-D", "--defined-only", elf).splitlines()
    )
    symbols = sorted(
        re.findall(
            r"\b[A-Z] (aui_\w+)$",
            run("nm", "-g", "--defined-only", archive),
            re.MULTILINE,
        )
    )
    assert set(public) <= set(symbols)
    raw = {f: (folder / f).read_bytes() for f in FILES}
    for name, report in zip(FILES, (static, compact)):
        assert len(raw[name]) == report["bytes"]
    return {
        "state": state,
        "objects": sorted(members),
        "exports": public,
        "symbols": symbols,
        "needed": needed,
        "flags": static["link_flags"],
        "bytes": {f: len(data) for f, data in raw.items()},
        "sha256": {f: hashlib.sha256(data).hexdigest() for f, data in raw.items()},
    }


def check_selection(case, clean, on, clean_dir, folder):
    label = (case.base, case.option)
    assert clean["state"] == BASE_STATE[case.base]
    assert on["state"] == clean["state"] + case.state, (label, on["state"])
    for key, expected in (
        ("objects", case.objects.split()),
        ("exports", ["aui_" + s for s in case.exports.split()]),
    ):
        assert sorted(clean[key] + expected) == on[key], (
            label,
            key,
            clean[key],
            on[key],
        )
    for name in (case.exports + " " + case.hidden).split():
        assert (
            "aui_" + name in on["symbols"] and "aui_" + name not in clean["symbols"]
        ), (label, name)
    for active in (False, True):
        data = on if active else clean
        libs = BASE_LIBS[case.base].split() + (case.libraries.split() if active else [])
        flags = ["-l" + name for name in libs]
        # Portal resolves libsystemd at runtime. glibc >= 2.34 supplies dlopen.
        if active and case.option == "form-portal":
            flags.append("-ldl")
        assert sorted(data["flags"]) == sorted(flags), (label, data["flags"])
        assert sorted(s.split(".so")[0] for s in data["needed"]) == sorted(
            "lib" + s for s in libs
        ), (label, data["needed"])
        for f in FILES:
            if case.marker:
                blob = ((folder if active else clean_dir) / f).read_bytes()
                assert (case.marker.encode() in blob) == active, (label, f, case.marker)
            assert on["bytes"][f] > clean["bytes"][f], (label, f)


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--output", type=Path, required=True)
    out = parser.parse_args().output.resolve()
    out.mkdir(parents=True, exist_ok=True)
    # Use a fresh reference even when the caller repeats a previous test command.
    work = Path(mkdtemp(prefix="optout-", dir=out))
    bases = {name: build(work / name, profile(name)) for name in BASE_STATE}
    summary = {}
    for case in CASES:
        name = case.base + "+" + case.option
        folder = work / name
        clean = bases[case.base]
        enabled, disabled = manifests(case)
        on = build(folder, enabled)
        check_selection(case, clean, on, work / case.base, folder)
        (folder / "enabled.json").write_text(json.dumps(enabled, indent=2) + "\n")
        off = build(folder, disabled)
        for f in (*FILES, "auimanifest.inc", "libaui.a.json", "libaui.so.json"):
            assert (folder / f).read_bytes() == (work / case.base / f).read_bytes(), (
                name,
                f,
            )
        assert off == clean, name
        summary[name] = {"enabled": on, "disabled_equals_clean": off}
        delta = [on["bytes"][f] - off["bytes"][f] for f in FILES]
        print(
            f"{name}: removed a={delta[0]} so={delta[1]} state={case.state}, byte match",
            flush=True,
        )
    (out / "optout.json").write_text(json.dumps(summary, indent=2) + "\n")
    print(
        f"PASS {len(summary)} on/off cases and {len(bases)} clean baselines in {work}"
    )


if __name__ == "__main__":
    main()
