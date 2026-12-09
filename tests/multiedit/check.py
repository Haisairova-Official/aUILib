"""Run the standalone multiEdit client against each Linux archive and shared object."""
import argparse
import json
import os
from pathlib import Path
import platform
import shlex
import subprocess as sp
import sys
from tempfile import TemporaryDirectory

ROOT = Path(__file__).resolve().parents[2]
ARCHES = ("x86_64", "aarch64", "riscv64")


def run(*args):
    env = {k: v for k, v in os.environ.items() if k not in ("LD_LIBRARY_PATH", "LD_PRELOAD")}
    return sp.check_output(args, cwd=ROOT, timeout=90, env=env)


def verify(arch, out, roots):
    target = arch + "-linux-gnu"
    opts = ["--target-triple", target]
    cc = ["clang", "--target=" + target, "-fuse-ld=lld", "-Iinclude",
          "-std=c11", "-Wall", "-Wextra", "-Werror", "-Os", "tests/multiedit/form.c"]
    runner = []
    if arch != platform.machine():
        sysroot = roots / target
        if not sysroot.is_dir():
            raise SystemExit(f"Missing {sysroot}, see tests/arch/README.md")
        opts += ["--sysroot", sysroot]
        cc.append("--sysroot=" + str(sysroot))
        runner = ["qemu-" + arch, "-L", sysroot]
    off = {"version": 2, "modules": {"multiline": True}, "extensions": {
        "transaction": True, "textGeometry": True, "softWrap": True, "history": True}}
    on = {"version": 2, "modules": {}, "extensions": {"multiEdit": True}}
    symbols, sizes = [], []
    for label, settings in (("deps", off), ("enabled", on)):
        folder = out / label
        folder.mkdir(parents=True)
        manifest = folder / "auimanifest.json"
        manifest.write_text(json.dumps(settings))
        build = [sys.executable, "build.py"]
        cfg = [*opts, "--output", folder, "--manifest", manifest]
        run(*build, "lib", "--compact", *cfg)
        so = folder / "libaui.so"
        sizes.append(so.stat().st_size)
        symbols.append(set(run("llvm-nm", "-D", "--defined-only", "-j", so).split()))
        assert b"NEEDED" not in run("llvm-readelf", "-d", so)
        run(*build, "static", *cfg)
        objects = run("llvm-ar", "t", folder / "libaui.a").split()
        assert (b"multiedit.o" in objects) == (label == "enabled")
    assert b"aui_multi_edit" not in symbols[0]
    assert symbols[1] == symbols[0] | {b"aui_multi_edit"}
    delta = sizes[1] - sizes[0]
    assert 0 < delta < 1536, (target, sizes)
    archive = folder / "libaui.a"
    outputs = []
    for lib in (archive, so):
        app = folder / ("form-" + lib.suffix[1:])
        run(*cc, lib, "-Wl,--gc-sections,-rpath,$ORIGIN", "-o", app)
        assert (b"libaui.so" in run("llvm-readelf", "-d", app)) == (lib == so)
        outputs.append(run(*runner, app))
    assert outputs[0] == outputs[1] and b"PASS" in outputs[0]
    print(f"{target}: {sizes[0]} -> {sizes[1]} B (+{delta}), .a/.so {outputs[0].decode().strip()}")
    return outputs[0]


def shaped(out):
    manifest = out / "shaped.json"
    manifest.write_text(json.dumps({"version": 2, "modules": {},
                                    "extensions": {"multiEdit": True},
                                    "platforms": ["pangogeometry"]}))
    run(sys.executable, "build.py", "static", "--manifest", manifest, "--output", out)
    flags = shlex.split(run("pkg-config", "--cflags", "--libs", "pangocairo").decode())
    run("clang", "-std=c11", "-Wall", "-Wextra", "-Werror", "-Os", "-Iinclude",
        "tests/multiedit/shaped.c", out / "libaui.a", *flags, "-o", out / "shaped")
    print(run(out / "shaped").decode().strip())


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--sysroots", type=Path, default=os.getenv("AUI_SYSROOTS"))
    parser.add_argument("--pango", action="store_true", help="also test the local Pango layout adapter")
    args = parser.parse_args()
    arches = ARCHES if args.sysroots else (platform.machine(),)
    with TemporaryDirectory() as tmp:
        results = [verify(a, Path(tmp)/a, args.sysroots.resolve() if args.sysroots else None)
                   for a in arches]
        assert len(set(results)) == 1
        if args.pango:
            shaped(Path(tmp))
