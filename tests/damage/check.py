"""Run the damage-only renderer on Linux and inspect emitted code and dependencies."""
import argparse
import os
from pathlib import Path
import platform
import subprocess as sp
import sys
from tempfile import TemporaryDirectory

ROOT = Path(__file__).resolve().parents[2]
ARCHES = ("x86_64", "aarch64", "riscv64")
ENV = {k: v for k, v in os.environ.items() if k not in ("LD_LIBRARY_PATH", "LD_PRELOAD")}


def run(*cmd):
    return sp.check_output(cmd, env=ENV, cwd=ROOT, timeout=90)


def check(arch, folder, roots):
    triple = arch + "-linux-gnu"
    build = [sys.executable, "build.py"]
    opts = ["--target-triple", triple, "--output", folder,
            "--manifest", "tests/damage/auimanifest.json"]
    cc = ["clang", "--target=" + triple, "-fuse-ld=lld", "-Iinclude", "-std=c11",
          "-Os", "-Wall", "-Wextra", "-Werror", "tests/damage/frames.c"]
    runner = []
    if arch != platform.machine():
        sysroot = roots / triple
        if not sysroot.is_dir():
            raise SystemExit(f"Missing {sysroot}, see tests/arch/README.md")
        cc.append("--sysroot=" + str(sysroot))
        opts += ["--sysroot", sysroot]
        runner = ["qemu-" + arch, "-L", sysroot]
    run(*build, "static", *opts)
    run(*build, "lib", "--compact", *opts)
    archive, so = folder/"libaui.a", folder/"libaui.so"
    assert run("llvm-ar", "t", archive).split() == [b"damage.o"]
    assert run("llvm-nm", "-D", "-j", "--defined-only", so).split() == [b"aui_damage"]
    assert b"NEEDED" not in run("llvm-readelf", "-d", so)
    text, data, bss = map(int, run("llvm-size", archive).splitlines()[1].split()[:3])
    assert 0 < text < 550 and data == bss == 0
    results = []
    for lib in (archive, so):
        client = folder/("frames-" + lib.suffix[1:])
        run(*cc, lib, "-Wl,-rpath,$ORIGIN", "-o", client)
        assert (b"libaui.so" in run("llvm-readelf", "-d", client)) == (lib == so)
        results.append(run(*runner, client))
    assert results[0] == results[1] and b"PASS" in results[0]
    print(f"{arch}: .text {text} B, .data/.bss 0 B, .a/.so PASS")
    return results[0]


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--sysroots", type=Path, default=os.getenv("AUI_SYSROOTS"))
    args = parser.parse_args()
    roots = args.sysroots.resolve() if args.sysroots else None
    with TemporaryDirectory() as tmp:
        results = [check(a, Path(tmp)/a, roots) for a in (ARCHES if roots else (platform.machine(),))]
        assert len(set(results)) == 1
        print(results[0].decode(), end="")
