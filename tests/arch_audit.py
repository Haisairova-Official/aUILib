"""Linux P5 source, link and output isolation checks. Requires strace and LLVM tools."""
import fcntl
import json
import os
from pathlib import Path
import re
import subprocess as sp
import sys
from tempfile import TemporaryDirectory

from arch_baseline import BASELINE, ROOT, options

# Use the build's default compiler per triple, independent of any cross-build shell.
ENV = dict(os.environ, LC_ALL="C")
for key in ("CC", "AR", "NM", "SIZE", "READELF"):
    ENV.pop(key, None)
TRIPLES = ("x86_64-linux-gnu", "aarch64-linux-gnu", "riscv64-linux-gnu")
MARKERS = {
    "wlwindow": b"xdg_toplevel",
    "wayland": b"ext_background_effect_manager_v1",
    "wlime": b"zwp_text_input_manager_v3",
    "wldnd": b"text/uri-list",
    "wldata": b"wl_data_device_manager_interface",
    "wlkeyboard": b"xkb_state_key_get_utf32",
    "wlrepeat": b"xkb_keymap_key_repeats",
    "pangotext": b"pango_layout_set_text",
    "x11": b"XRenderFindVisualFormat",
}


def run(*cmd):
    return sp.check_output(cmd, cwd=ROOT, text=True, env=ENV)


def verify_trace(trace, sources):
    # Record actual compiler invocations. Ignore unsuccessful PATH searches and
    # driver subprocesses such as the integrated assembler and C preprocessor.
    records = [s for s in trace.read_text().splitlines() if "execve(" in s and s.endswith("= 0")]
    assert not re.search(r'"[^"]+\.(?:c|C|cc|cpp|cxx|m|mm)"', "\n".join(records)), trace
    inputs = []
    for line in records:
        if '"-c"' in line and '"-cc1"' not in line and '"-cc1as"' not in line:
            names = re.findall(r'"([^"]+\.S)"', line)
            assert len(names) == 1, line
            inputs.append((ROOT / names[0]).resolve().relative_to(ROOT / "src").as_posix())
    assert sorted(inputs) == sorted(sources), (inputs, sources)


def verify_plan(directory, triple, opts, sources, adapters, config, state):
    directory.mkdir(parents=True)
    manifest = directory / "check.json"
    manifest.write_text(json.dumps(config))
    header = directory / "check.inc"
    makefile = directory / "check.mk"
    run(sys.executable, "tools/manifest.py", "--target-triple", triple, manifest, header,
        "--make", makefile)
    variables = dict(line.split(" := ", 1) for line in makefile.read_text().splitlines()
                     if " := " in line)
    assert variables["AUI_SOURCES"].split() == sources, variables
    expected = [Path(s).stem + ".o" for s in sources]
    assert len(set(expected)) == len(expected)
    for target, file in (("static", "libaui.a"), ("lib", "libaui.so")):
        trace = directory / (file + ".trace")
        run("strace", "-qq", "-f", "-s", "65535", "-e", "trace=execve", "-o", trace,
            sys.executable, "build.py", target, "--output", directory, *opts,
            *(["--compact"] if target == "lib" else []))
        verify_trace(trace, sources)
        assert (directory / "auimanifest.inc").read_bytes() == header.read_bytes()
        path = directory / file
        raw = path.read_bytes()
        for adapter, marker in MARKERS.items():
            assert (marker in raw) == (adapter in adapters), (directory, file, marker)
        meta = json.loads((directory / (file + ".json")).read_text())
        assert meta["window_state_bytes"] == state
        if target == "static":
            assert run("llvm-ar", "t", path).splitlines() == expected
            assert variables["AUI_LIBS"].split() == meta["link_flags"]
            if "wlwindow" in adapters:
                symbols = run("llvm-nm", "-a", path)
                size = re.search(r"^([0-9a-fA-F]+) [aA] WINDOW_BYTES$", symbols, re.M)
                assert size and int(size[1], 16) == state, directory
        else:
            # LLD assigns each input section to its source .o. This also detects
            # unrequested startup objects or objects from external archives.
            linkmap = (directory / (file + ".map")).read_text()
            linked = set(re.findall(r"([^/\s]+\.o)\)?:\(", linkmap))
            assert linked == set(expected), (directory, linked ^ set(expected))
    # Explicitly empty v2 extensions must leave every v1 binary unchanged.
    empty = {**config, "version": 2, "extensions": {}}
    if "modules" not in config:
        empty["modules"] = {"raster": True}
    manifest.write_text(json.dumps(empty))
    v2 = directory / "v2"
    full = ["--full"] if "--full" in opts else []
    run(sys.executable, "build.py", "lib", "--compact", "--output", v2, "--manifest",
        manifest, "--target-triple", triple, *full)
    assert (v2 / "libaui.so").read_bytes() == (directory / "libaui.so").read_bytes()
    print(f"{directory.name}: {len(sources)} assembly inputs, archive, link map, Makefile, "
          "protocol strings and empty v2 extensions OK")


def must_fail(directory, triple, manifest, *diagnostics):
    args = [sys.executable, "build.py", "lib", "--manifest", manifest,
            "--target-triple", triple, "--output", directory]
    result = sp.run(args, cwd=ROOT, text=True, capture_output=True, env=ENV)
    assert result.returncode and "Traceback" not in result.stderr, result
    for diagnostic in diagnostics:
        assert diagnostic in result.stderr, result.stderr


def test_isolation(tmp):
    out = tmp / "isolation"
    run(sys.executable, "build.py", "static", "--manifest", "profiles/step.json",
        "--target-triple", TRIPLES[0], "--output", out)
    before = {p.name: p.read_bytes() for p in out.iterdir() if p.is_file()}
    with (out / ".aui-target").open("r") as lock:
        fcntl.flock(lock, fcntl.LOCK_EX | fcntl.LOCK_NB)
        must_fail(out, TRIPLES[0], "profiles/button.json", "another build")
    must_fail(out, TRIPLES[1], "profiles/step.json", TRIPLES[0], TRIPLES[1])
    assert before == {p.name: p.read_bytes() for p in out.iterdir() if p.is_file()}
    unknown = "bogus-linux-gnu"
    must_fail(tmp / "bad", unknown, "profiles/step.json", unknown)
    manifest = tmp / "unsupported.json"
    manifest.write_text('{"modules":{},"platforms":["wlwindow"]}')
    for triple in TRIPLES[1:]:
        # Keep this negative test until that backend has an implementation.
        arch = triple.split("-")[0]
        if not (ROOT / f"src/arch/{arch}/platform/wlwindow.S").is_file():
            dest = tmp / ("unported-" + arch)
            must_fail(dest, triple, manifest, triple, "wlwindow")
            assert not (dest / "libaui.so").exists()
    print("Rejected unknown target, unavailable backends, concurrent and mixed target output")


def main():
    with TemporaryDirectory() as folder:
        tmp = Path(folder)
        for name, spec in BASELINE["profiles"].items():
            config = spec["input"]
            if "--full" in spec["options"]:
                # Reproduce --full via the v1 omitted-modules compatibility rule.
                platforms = [p for p in spec["platforms"] if p not in ("wldata", "wlpayload")]
                config = {"version": 1, "platforms": platforms}
            verify_plan(tmp / name, BASELINE["target"], options(spec),
                        spec["sources"], spec["platforms"], config, spec["window_state_bytes"])
        for triple in TRIPLES:
            arch = triple.split("-")[0]
            source = "step.S" if arch == "x86_64" else f"arch/{arch}/step.S"
            opts = ["--target-triple", triple, "--manifest", "profiles/step.json"]
            verify_plan(tmp / triple, triple, opts, [source], [],
                        {"version": 1, "modules": {"step": True}}, 0)
        test_isolation(tmp)


if __name__ == "__main__":
    main()
