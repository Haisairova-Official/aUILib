"""Run repeat_clock.py [--asan] [--sysroots path] for deterministic key timing.

Only the OS clock, poll and the display transport are simulated. The assembly
keyboard listener, XKB keymap, repeat scheduler and the wait loop are real.
--sysroots adds ARM64 and RV64 Linux tests under QEMU. ASan is host-only.
"""
import argparse
import os
from pathlib import Path
import subprocess as sp
import tempfile

root = Path(__file__).resolve().parents[2]
parser = argparse.ArgumentParser(description=__doc__)
parser.add_argument("--asan", action="store_true")
parser.add_argument("--sysroots", type=Path, help="tests/arch/sysroots.py --wayland output")
args = parser.parse_args()
flags = ["-DAUI_PLATFORM_WLKEYBOARD", "-DAUI_PLATFORM_WLREPEAT"]


def run(*argv):
    sp.run(argv, cwd=root, timeout=30, check=True)


def exercise(out, arch=None):
    cc = [os.getenv("CC", "gcc")]
    src = Path("src/platform")
    nm, runner, linker = "nm", [], []
    if arch:
        triple = arch + "-linux-gnu"
        sysroot = (args.sysroots / triple).resolve(strict=True)
        cc = ["clang", "--target=" + triple, "--sysroot=" + str(sysroot)]
        src = Path("src/arch") / arch / "platform"
        nm = "llvm-nm"
        runner = ["qemu-" + arch, "-L", sysroot]
        linker = ["-fuse-ld=lld"]
    elif args.asan:
        linker = ["-fsanitize=address", "-no-pie"]
    print("repeat clock", arch or "native", flush=True)
    wait = out / "wait.o"
    run(*cc, *flags, "-c", src / "wlwindow.S", "-o", wait)
    syms = sp.check_output([nm, "-a", wait], text=True).splitlines()
    offsets = {k:int(v,16) for line in syms if len(line.split())==3
               for v,t,k in [line.split()] if t=="a"}
    layout = [f"-DTEST_{k}={offsets[k]}" for k in
              ("WINDOW_BYTES","WAIT_BASE","WAIT_N","XKB","QUEUE","HEAD","TAIL")]
    exe = out / "clock"
    run(*cc, *flags, *layout, *linker, "-std=c11", "-Wall", "-Wextra", "-Werror", "-O2",
        "-Iinclude", "tests/input/repeat_clock.c", src / "wlkeyboard.S", src / "wlrepeat.S",
        wait, "-Wl,--wrap=clock_gettime,--wrap=poll", "-lxkbcommon", "-lwayland-client", "-o", exe)
    run(*runner, exe)


with tempfile.TemporaryDirectory() as temp:
    exercise(Path(temp))
    if args.sysroots:
        for arch in ("aarch64", "riscv64"):
            exercise(Path(temp), arch)
