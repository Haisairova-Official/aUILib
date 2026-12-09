"""Real pipe/FD stress tests. Specify --sysroots to add ARM64 and RV64 under QEMU."""
import argparse
import os
from pathlib import Path
import subprocess as sp
import tempfile

root = Path(__file__).resolve().parents[2]
parser = argparse.ArgumentParser(description=__doc__)
parser.add_argument("--asan", action="store_true", help="instrument the native test harness")
parser.add_argument("--sysroots", type=Path, help="directory produced by tests/arch/sysroots.py")
flags = ["-DAUI_PLATFORM_WLPAYLOAD", "-DAUI_PLATFORM_WLDATA"]


def run(*cmd, **kwargs):
    return sp.run(cmd, cwd=root, text=True, timeout=30, check=True, **kwargs)


def test(cpu, args):
    print("Transfer stress:", cpu, flush=True)
    if cpu == "x86_64":
        cc = [os.getenv("CC", "gcc")]
        extra = ["-fsanitize=address", "-no-pie"] if args.asan else []
        src = root / "src/platform"
        nm = "nm"
        runner = []
        includes = '.intel_syntax noprefix\n#include "../abi.inc"\n#include "wlstate.inc"\n#include "wlrequest.inc"\n'
    else:
        triple = cpu + "-linux-gnu"
        sysroot = (args.sysroots / triple).resolve(strict=True)
        cc = ["clang", "--target=" + triple, "--sysroot=" + str(sysroot)]
        extra = ["-fuse-ld=lld"]
        src = root / "src/arch" / cpu / "platform"
        nm = "llvm-nm"
        runner = ["qemu-" + cpu, "-L", sysroot]
        includes = '#include "dataabi.inc"\n'
    with tempfile.TemporaryDirectory() as tmp:
        obj = Path(tmp) / "transfer.o"
        run(*cc, *flags, "-I", src, "-x", "assembler-with-cpp", "-c", "-", "-o", obj,
            input=includes + '#include "wlwait.inc"\n#include "wltransfer.inc"\n')
        lines = sp.check_output([nm, "-a", obj], text=True).splitlines()
        values = {n: int(v, 16) for line in lines if len(line.split()) == 3
                  for v, t, n in [line.split()] if t == "a"}
        layout = [f"-DTEST_{k}={values[k]}" for k in ("WINDOW_BYTES", "WAIT_BASE", "WAIT_N")]
        exe = Path(tmp) / "transfer"
        run(*cc, *flags, *extra, *layout, "-std=c11", "-Wall", "-Wextra", "-Werror", "-O2",
            "tests/input/transfer.c", obj, src / "wlpayload.S", "-o", exe)
        run(*runner, exe)


if __name__ == "__main__":
    args = parser.parse_args()
    test("x86_64", args)
    if args.sysroots:
        for target in ("aarch64", "riscv64"):
            test(target, args)
