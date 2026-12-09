"""Test the actual wlwindow wait loop using isolated Linux descriptors."""
import argparse
from pathlib import Path
import os
import subprocess as sp
import tempfile

root = Path(__file__).resolve().parents[1]


def test(out, arch=None, sysroots=None, asan=False):
    cc = [os.environ.get("CC", "gcc")]
    prefix = []
    src = root / "src"
    if arch:
        triple = arch + "-linux-gnu"
        sysroot = (sysroots / triple).resolve(strict=True)
        src = src / "arch" / arch
        cc = ["clang", "--target=" + triple, "--sysroot=" + str(sysroot)]
        prefix = ["qemu-" + arch, "-L", str(sysroot)]
    print("Testing wait loop:", arch or "host", flush=True)

    def run(*args):
        sp.run(args, cwd=root, check=True, timeout=20)

    flags = ["-DAUI_TEST_WAIT", "-DAUI_PLATFORM_WLPAYLOAD"]
    window = out / "wlwindow.o"
    run(*cc, *flags, "-c", src / "platform/wlwindow.S", "-o", window)
    symbols = sp.check_output(["llvm-nm" if arch else "nm", "-a", window], text=True).splitlines()
    values = {n:int(v, 16) for line in symbols if len(line.split()) == 3
              for v,t,n in [line.split()] if t == "a"}
    layout = [f"-DTEST_{k}={values[k]}" for k in ("WINDOW_BYTES","WAIT_BASE","WAIT_N")]
    exe = out / "wait"
    extra = ["-fuse-ld=lld"] if arch else (["-fsanitize=address", "-no-pie"] if asan else [])
    run(*cc, *flags, *layout, *extra, "-Iinclude", "-O2", "-Wall", "-Wextra", "-Werror",
        "tests/input/wait.c", window, src / "platform/wlpayload.S", "-lwayland-client",
        "-Wl,--wrap=poll,--wrap=free", "-o", exe)
    run(*prefix, exe)


if __name__ == "__main__":
    ap = argparse.ArgumentParser(description=__doc__)
    ap.add_argument("--sysroots", type=Path)
    ap.add_argument("--asan", action="store_true", help="enable host ASan")
    args = ap.parse_args()
    with tempfile.TemporaryDirectory() as folder:
        test(Path(folder), asan=args.asan)
        if args.sysroots:
            for cpu in ("aarch64", "riscv64"):
                test(Path(folder), cpu, args.sysroots)
