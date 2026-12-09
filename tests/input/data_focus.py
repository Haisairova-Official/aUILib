"""Exercise WLGROUP data callbacks with and without XKB. --sysroots adds ARM64 and RV64."""
import argparse
import os
from pathlib import Path
import subprocess as sp
import tempfile

ROOT = Path(__file__).resolve().parents[2]


def run(*cmd):
    sp.run(cmd, cwd=ROOT, check=True, timeout=30)


def exercise(out, cpu, args):
    cc = [os.getenv("CC", "gcc")]
    src = ROOT / "src/platform"
    nm, runner, linker = "nm", [], []
    if cpu != "x86_64":
        triple = cpu + "-linux-gnu"
        sysroot = (args.sysroots / triple).resolve(strict=True)
        cc = ["clang", "--target=" + triple, "--sysroot=" + str(sysroot)]
        src = ROOT / "src/arch" / cpu / "platform"
        nm, runner, linker = "llvm-nm", ["qemu-" + cpu, "-L", sysroot], ["-fuse-ld=lld"]
    elif args.asan:
        linker = ["-fsanitize=address", "-no-pie"]
    for xkb in (False, True):
        print("Group data:", cpu, "XKB" if xkb else "focus only", flush=True)
        modules = ["wlwindow", "wlpayload", "wldata", "wlclipboard", "wldnd", "wlgroup"]
        if xkb:
            modules.append("wlkeyboard")
        flags = ["-DAUI_PLATFORM_" + name.upper() for name in modules]
        obj = out / "window.o"
        run(*cc, *flags, "-c", src / "wlwindow.S", "-o", obj)
        lines = sp.check_output([nm, "-a", obj], text=True).splitlines()
        values = {n: int(v, 16) for line in lines if len(line.split()) == 3
                  for v, t, n in [line.split()] if t == "a"}
        fields = ["WINDOW_BYTES", "QUEUE", "HEAD", "TAIL", "WG_KEY", "WG_CHILD", "WG_PARENT",
                  "DATA_PENDING", "DRAG_OFFER", "SURF", "KEYDEV", "SCALE"]
        layout = [f"-DTEST_{k}={values[k]}" for k in fields]
        sources = [src / (name + ".S") for name in modules[1:]]
        run(*cc, *flags, *linker, *layout, "-std=c11", "-Wall", "-Wextra", "-Werror", "-O2",
            "-Iinclude", "tests/input/data_focus.c", obj, *sources, "-lwayland-client",
            *(["-lxkbcommon"] if xkb else []), "-o", out / "focus")
        run(*runner, out / "focus")


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--sysroots", type=Path, help="tests/arch/sysroots.py --wayland output")
    parser.add_argument("--asan", action="store_true", help="instrument the native test harness")
    args = parser.parse_args()
    with tempfile.TemporaryDirectory() as tmp:
        for arch in (["x86_64", "aarch64", "riscv64"] if args.sysroots else ["x86_64"]):
            exercise(Path(tmp), arch, args)
