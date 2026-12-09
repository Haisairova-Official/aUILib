"""Cross-check native font rendering and the blur protocol ABI."""
import argparse
import os
from pathlib import Path
import subprocess as sp
import sys
from tempfile import TemporaryDirectory

base = Path(__file__).resolve().parent
root = base.parents[1]


def verify(arch, sysroots, out):
    src = root / "src"
    cc, prefix, target = [os.getenv("CC", "gcc")], [], []
    if arch != "host":
        src = src / "arch" / arch
        triple = arch + "-linux-gnu"
        sysroot = (sysroots / triple).resolve(strict=True)
        target = ["--target-triple", triple, "--sysroot", sysroot]
        cc = ["clang", "--target=" + triple, "--sysroot=" + str(sysroot), "-fuse-ld=lld"]
        prefix = ["qemu-" + arch, "-L", sysroot]
    print("Testing", arch, flush=True)
    flags = [*cc, "-std=gnu11", "-Wall", "-Wextra", "-Werror", "-O2", "-Iinclude"]
    sp.run([sys.executable, "build.py", "lib", "--compact", "--manifest", "profiles/native.json",
            *target, "--output", out], check=True, cwd=root)
    sp.run([*flags, base / "wayland.c", src / "platform/wayland.S", "-o", out / "blur"],
           check=True, cwd=root)
    sp.run([*prefix, out / "blur"], check=True)
    sp.run([*flags, base / "label.c", out / "libaui.so", "-Wl,-rpath," + str(out),
            "-o", out / "label"], check=True, cwd=root)
    # Subpixel antialiasing can make individual RGB coverage differ. For the
    # per-channel assertion force grayscale coverage using an isolated cache.
    env = {**os.environ, "FONTCONFIG_FILE": str(base / "fonts.conf"), "XDG_CACHE_HOME": str(out)}
    sp.run([*prefix, out / "label"], env=env, check=True, timeout=90)


if __name__ == "__main__":
    ap = argparse.ArgumentParser(description=__doc__)
    ap.add_argument("--sysroots", type=Path)
    args = ap.parse_args()
    with TemporaryDirectory() as tmp:
        for cpu in (["host", "aarch64", "riscv64"] if args.sysroots else ["host"]):
            verify(cpu, args.sysroots, Path(tmp) / cpu)
