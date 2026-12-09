"""Exercise standalone wlwake. --sysroots adds both Linux QEMU targets."""
import argparse
import json
import os
from pathlib import Path
import subprocess as sp
import sys
import tempfile

ROOT = Path(__file__).resolve().parents[2]


def run(*cmd):
    sp.run(cmd, cwd=ROOT, check=True, timeout=30)


def exercise(out, arch, sysroots):
    triple = arch + "-linux-gnu"
    target = ["--target-triple", triple]
    cc = [os.getenv("CC", "gcc")]
    source = ROOT / "src/platform/wlwake.S"
    runner = []
    if arch != "x86_64":
        sysroot = (sysroots / triple).resolve(strict=True)
        target += ["--sysroot", sysroot]
        cc = ["clang", "--target=" + triple, "--sysroot=" + str(sysroot), "-fuse-ld=lld"]
        source = ROOT / "src/arch" / arch / "platform/wlwake.S"
        runner = ["qemu-" + arch, "-L", sysroot]
    run(sys.executable, "build.py", "lib", "--compact", "--manifest", "profiles/step.json",
        "--platform", "wlwake", *target, "--output", out)
    meta = json.loads((out / "libaui.so.json").read_text())
    assert meta["window_state_bytes"] == 0 and meta["platforms"] == ["wlwake"]
    assert meta["needed"] == ["libc.so.6"] and set(meta["objects"]) == {"step", "wlwake"}
    common = [*cc, "-std=c11", "-O2", "-Wall", "-Wextra", "-Werror", "-Iinclude",
              "tests/input/wake.c", "-pthread", "-o", out / "wake"]
    run(*common, out / "libaui.so", "-Wl,-rpath," + str(out))
    run(*runner, out / "wake")
    run(*common, "-DINJECT_EINTR", source,
        "-Wl,--wrap=eventfd_read,--wrap=eventfd_write,--wrap=close")
    run(*runner, out / "wake")


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--sysroots", type=Path, help="output of tests/arch/sysroots.py")
    args = parser.parse_args()
    with tempfile.TemporaryDirectory() as tmp:
        for cpu in (["x86_64", "aarch64", "riscv64"] if args.sysroots else ["x86_64"]):
            exercise(Path(tmp) / cpu, cpu, args.sysroots)
