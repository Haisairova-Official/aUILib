"""Wayland input build matrix. Use --require-all for the release gate."""
import argparse
from itertools import product
import json
from pathlib import Path
import subprocess as sp
import sys
from tempfile import TemporaryDirectory

root = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(root))
from tools.manifest import generate, library_sources
from tools.platforms import libraries, select, symbols

FEATURES = ("wlime", "wlclipboard", "wldnd", "wlrepeat")
INTERNAL = {"wldata", "wlpayload"}


def run(*args):
    return sp.check_output(args, text=True, cwd=root)


def expected_names(features):
    names = {"wlwindow", *features}
    if "wlrepeat" in names:
        names.add("wlkeyboard")
    if names.intersection({"wlclipboard", "wldnd"}):
        names.add("wldata")
    if names.intersection({"wlime", "wldata"}):
        names.add("wlpayload")
    return sorted(names)


def check_config(tmp, features, target_args=(), cc=("gcc",)):
    # Select only leaf modules, so missing transitive dependencies are observable.
    requested = features or ["wlwindow"]
    expected = expected_names(features)
    manifest = tmp / "auimanifest.json"
    header = tmp / "auimanifest.inc"
    makefile = tmp / "modules.mk"
    manifest.write_text(json.dumps({"modules":{"raster":True}, "platforms":requested}))
    chosen = []
    enabled = generate(manifest, header, selected=chosen)
    assert chosen == expected and enabled == {"raster"}, (features, chosen)
    assert select({}, list(reversed(requested))) == expected
    assert select({"platforms":requested}, ["none"]) == []
    assert select({"platforms":sorted(set(requested + ["wlwindow"]))}) == expected
    files = ["raster.S"] + [f"platform/{name}.S" for name in expected]
    assert library_sources(enabled, chosen) == files
    flags = (["-lxkbcommon"] if "wlrepeat" in features else []) + ["-lwayland-client", "-lc"]
    assert libraries(chosen) == flags
    exports = ["aui_round", *symbols(chosen)]
    assert len(exports) == len(set(exports))
    assert ("aui_window_payload" in exports) == ("wlpayload" in expected)
    assert not any(s.startswith(("aui_label", "aui_text_measure", "aui_wl_")) for s in exports)

    run(sys.executable, "tools/manifest.py", manifest, header, "--make", makefile)
    macros = [s for s in header.read_text().splitlines() if s.startswith("#define AUI_PLATFORM_")]
    assert macros == [f"#define AUI_PLATFORM_{p.upper()} 1" for p in expected]
    assert makefile.read_text().splitlines() == [
        "AUI_SOURCES := " + " ".join(files), "AUI_LIBS := " + " ".join(flags)]
    chosen = []
    generate(manifest, header, full=True, selected=chosen)
    assert chosen == expected

    missing = [name for name in files if not (root / "src" / name).is_file()]
    if missing:
        return missing

    # Reuse one output directory to expose stale archive members across selections.
    for target, filename in (("static", "libaui.a"), ("lib", "libaui.so")):
        opts = ["--compact"] if target=="lib" else []
        run(sys.executable, "build.py", target, "--output", tmp, "--manifest", manifest,*opts,*target_args)
        path = tmp / filename
        report = json.loads((tmp / (filename + ".json")).read_text())
        assert report["platforms"] == expected
        assert report["private_platforms"] == sorted(INTERNAL.intersection(expected))
        assert sorted(report["objects"]) == ["raster", *expected]
        if target == "static":
            assert report["link_flags"] == flags
            actual = run("ar", "t", path).split()
            assert actual == [Path(name).stem + ".o" for name in files], actual
            static_size = path.stat().st_size
            window_bytes = report["window_state_bytes"]
            public = run("llvm-nm" if target_args else "nm","-g","--defined-only",path)
            assert all(any(line.endswith(" "+x) for line in public.splitlines()) for x in exports)
            # Force resolution of all object references, including hidden assembly hooks.
            run(*cc,"-shared","-nostdlib","-Wl,-z,defs,--whole-archive",path,
                "-Wl,--no-whole-archive",*flags,"-o",tmp/"whole.so")
        else:
            actual = sorted(line.split()[-1] for line in run("llvm-nm" if target_args else "nm","-D","--defined-only",path).splitlines())
            assert actual == sorted(exports), (features, actual)
            assert report["window_state_bytes"]==window_bytes
            raw=path.read_bytes()
            assert (b"zwp_text_input_manager_v3" in raw)==("wlime" in expected)
            assert (b"text/uri-list" in raw)==("wldnd" in expected)
            assert (b"wl_data_device_manager_interface" in raw)==("wldata" in expected)
            assert (b"xkb_state_key_get_utf32" in raw)==("wlkeyboard" in expected)
            deps = report["needed"]
            print(f"{'+'.join(features) or 'wlwindow'}: so={len(raw)} a={static_size} state={window_bytes} needed={','.join(deps)}")
            assert any(s.startswith("libxkbcommon.so") for s in deps) == ("wlrepeat" in features)
            assert all(s.startswith(("libwayland-client.so", "libc.so", "libxkbcommon.so")) for s in deps)
    return []


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--require-all", action="store_true", help="fail on unimplemented variants")
    args = parser.parse_args()
    for names in (["wldata"], ["wlpayload"], ["wlime","wldata"], ["unknown"], ["wlime","wlime"]):
        try:
            select({"platforms":names})
        except ValueError:
            pass
        else:
            raise AssertionError(names)
    with TemporaryDirectory() as folder:
        tmp = Path(folder)
        for name in sorted(INTERNAL):
            result = sp.run([sys.executable,"build.py","lib","--platform",name,"--output",tmp],
                            cwd=root, text=True, capture_output=True)
            assert result.returncode == 2 and "invalid choice" in result.stderr
        missing = set()
        built = 0
        for mask in product((True, False), repeat=len(FEATURES)):
            features = [name for name, present in zip(FEATURES,mask) if present]
            absent = check_config(tmp, features)
            missing.update(absent)
            built += not absent
        print(f"16/16 manifest, macro, source, export and link plans OK. Built and checked {built}/16 pairs.")
        if missing:
            message = "Assembly sources not present: " + ", ".join(sorted(missing))
            if args.require_all:
                raise SystemExit(message)
            print("SKIP pending builds.", message)


if __name__ == "__main__":
    main()
