"""Test three independent transports, worker readiness and protocol deadlines."""
import argparse
import os
from pathlib import Path
import subprocess as sp
import tempfile

root = Path(__file__).resolve().parents[2]


def run(cpu, sysroots, out, mode):
    src = root / "src"
    cc, prefix, link = [os.environ.get("CC", "gcc")], [], []
    if cpu:
        triple = cpu + "-linux-gnu"
        sysroot = (sysroots / triple).resolve(strict=True)
        src = src / "arch" / cpu
        cc = ["clang", "--target=" + triple, "--sysroot=" + str(sysroot)]
        prefix, link = ["qemu-" + cpu, "-L", sysroot], ["-fuse-ld=lld"]
    flags = ["-D" + f for f in mode.split()]
    print(cpu or "host", mode or "no slots", flush=True)
    obj = out / "waitset.o"
    sp.run([*cc, *flags, "-c", src / "platform/wlwaitset.S", "-o", obj], check=True)
    rows = sp.check_output(["llvm-nm" if cpu else "nm", "-a", obj], text=True).splitlines()
    offsets = {a[2]: int(a[0],16) for line in rows if len(a:=line.split())==3 and a[1]=="a"}
    layout = [f"-DTEST_{k}={offsets.get(k,0)}" for k in ("WINDOW_BYTES","WAIT_BASE","WAIT_N","TAIL")]
    exe = out / "waitset"
    sp.run([*cc, *link, *flags, *layout, "-Wall", "-Wextra", "-Werror", "-O2", "-Iinclude",
            "tests/input/waitset.c", obj, src / "platform/wlwindow.S", "-Wl,--gc-sections,--wrap=poll",
            "-lwayland-client", "-o", exe], check=True, cwd=root)
    sp.run([*prefix, exe], check=True, timeout=5)


if __name__ == "__main__":
    ap = argparse.ArgumentParser(description=__doc__)
    ap.add_argument("--sysroots", type=Path)
    args = ap.parse_args()
    with tempfile.TemporaryDirectory() as tmp:
        for arch in ([None, "aarch64", "riscv64"] if args.sysroots else [None]):
            for variant in ("", "AUI_TEST_WAIT"):
                run(arch, args.sysroots, Path(tmp), variant)
