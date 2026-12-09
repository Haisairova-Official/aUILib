"""Exercise the opt-in Pango geometry adapter with real native/guest font stacks."""
import argparse
import json
import os
from pathlib import Path
import platform
import shlex
import subprocess as sp
import sys
import tempfile
from xml.sax.saxutils import escape

ROOT = Path(__file__).resolve().parents[2]


def run(*args, **kw):
    return sp.check_output(args, cwd=ROOT, text=True, timeout=120, **kw)


def font_env(work):
    # Share just four fonts with the guest. Scanning a desktop font collection
    # under QEMU is slow, and its per-user configuration is not reproducible.
    fonts = work / "fonts"
    fonts.mkdir(parents=True)
    for index, face in enumerate(("Noto Sans", "Noto Sans Hebrew", "Noto Sans CJK SC", "Noto Color Emoji")):
        source = Path(run("fc-match", "-f", "%{file}", face)).resolve(strict=True)
        (fonts / f"{index}{source.suffix}").symlink_to(source)
    # Guest Fontconfig also reads /usr/share/fontconfig/conf.avail unless
    # it has a private root. Cairo reopens the unprefixed filename itself.
    root = work / "font-root"
    mirror = root / fonts.relative_to("/")
    mirror.parent.mkdir(parents=True)
    mirror.symlink_to(fonts, target_is_directory=True)
    (root / "fonts.conf").write_text(f"<fontconfig><dir>{escape(str(fonts))}</dir>"
                                     "<cachedir>/cache</cachedir></fontconfig>")
    return {**os.environ, "FONTCONFIG_SYSROOT": str(root), "FONTCONFIG_FILE": "/fonts.conf",
            "FONTCONFIG_PATH": "/", "XDG_CACHE_HOME": str(work)}


def test(arch, sysroots, work):
    triple = arch + "-linux-gnu"
    build = [sys.executable, "build.py"]
    target = ["--target-triple", triple]
    runner = []
    if arch == platform.machine():
        cc = ["cc"]
        libs = shlex.split(run("pkg-config", "--cflags", "--libs", "pangocairo"))
    else:
        root = (sysroots / triple).resolve(strict=True)
        target += ["--sysroot", root]
        cc = ["clang", "--target=" + triple, "--sysroot=" + str(root)]
        inc = root / "usr/include"
        hb = inc / "harfbuzz"
        if not hb.is_dir():
            # Only HarfBuzz public types are needed. Link target libraries exclusively.
            hb = Path(run("pkg-config", "--variable=includedir", "harfbuzz").strip()) / "harfbuzz"
        cc += ["-I" + str(path) for path in (inc / "pango-1.0", inc / "cairo", inc / "glib-2.0",
                                            root / "usr/lib" / triple / "glib-2.0/include", hb)]
        libs = ["-lpangocairo-1.0", "-lpango-1.0", "-lgobject-2.0", "-lglib-2.0", "-lcairo"]
        runner = ["qemu-" + arch, "-L", root]
    cc += ["-std=c11", "-Wall", "-Wextra", "-Werror", "-O2", "-fuse-ld=lld", "-Iinclude", "-Iexamples/form"]
    env = font_env(work)
    reports = {}
    for name, adapters in (("off", []), ("on", ["pangogeometry"]), ("draw", ["pangotext"]),
                           ("both", ["pangotext", "pangogeometry"])):
        folder = work / name
        folder.mkdir(parents=True)
        manifest = folder / "auimanifest.json"
        manifest.write_text(json.dumps({"version": 2, "modules": {}, "extensions": {"field": True},
                                         "platforms": adapters}))
        opts = [*target, "--manifest", manifest, "--output", folder]
        run(*build, "lib", "--compact", *opts)
        so = folder / "libaui.so"
        meta = reports[name] = json.loads((folder / "libaui.so.json").read_text())
        symbols = run("llvm-nm", "-D", "--defined-only", "-j", so).split()
        enabled = "pangogeometry" in adapters
        assert ("aui_pango_geometry" in symbols) == enabled
        assert ("pangogeometry" in meta["objects"]) == enabled
        assert meta["window_state_bytes"] == 0
        if enabled:
            obj = meta["objects"]["pangogeometry"]
            assert obj["bss"] == obj["data"] == 0
        if name == "off":
            assert not meta["needed"] and "pango" not in run("llvm-nm", "-D", so)
        if name != "on":
            continue
        assert set(meta["needed"]) == {"libpango-1.0.so.0", "libc.so.6"}
        run(*build, "static", *opts)
        for library in (so, folder / "libaui.a"):
            exe = folder / "geometry"
            run(*cc, "tests/pango/geometry.c", library, "-Wl,-rpath,$ORIGIN", *libs, "-o", exe)
            print(arch, library.name, run(*runner, exe, env=env).strip(), flush=True)
    delta = reports["both"]["bytes"] - reports["draw"]["bytes"]
    bare = reports["on"]["bytes"] - reports["off"]["bytes"]
    print(arch, "shared delta with pangotext", delta, "B, field-only delta", bare, "B", flush=True)
    assert 0 < delta < 2048


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--sysroots", type=Path, help="also run ARM64 and RV64 Linux under QEMU")
    args = parser.parse_args()
    with tempfile.TemporaryDirectory() as tmp:
        targets = ("x86_64", "aarch64", "riscv64") if args.sysroots else (platform.machine(),)
        for cpu in targets:
            test(cpu, args.sysroots, Path(tmp) / cpu)
