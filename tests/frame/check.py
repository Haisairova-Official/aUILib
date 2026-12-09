"""Run native and translated Wayland clients on isolated socket pairs."""
import argparse
import json
from pathlib import Path
import shlex
import subprocess as sp
import sys
import tempfile

HERE = Path(__file__).resolve().parent
ROOT = HERE.parents[1]
sys.path.insert(0, str(ROOT / "tests/input"))
from check import XML, exercise


def server(folder):
    protocols = Path(sp.check_output(["pkg-config", "--variable=pkgdatadir", "wayland-protocols"],
                                     text=True).strip())
    sources = []
    for name in XML[:3]:
        src = protocols / name
        dest = folder / (src.stem + ".c")
        sp.run(["wayland-scanner", "server-header", src, folder / (src.stem + ".h")], check=True)
        sp.run(["wayland-scanner", "private-code", src, dest], check=True)
        sources.append(dest)
    flags = shlex.split(sp.check_output(["pkg-config", "--cflags", "--libs", "wayland-server"], text=True))
    sp.run(["cc", "-std=gnu11", "-Wall", "-Wextra", "-Werror", "-I", folder, HERE/"server.c",
            *sources, *flags, "-o", folder/"server"], check=True)


def test(folder, arch, sysroots):
    cc = ["cc"]
    runner, target = [], []
    if arch != "native":
        triple = arch + "-linux-gnu"
        root = (sysroots / triple).resolve(strict=True)
        target = ["--target-triple", triple, "--sysroot", root]
        cc = ["clang", "--target=" + triple, "--sysroot=" + str(root), "-fuse-ld=lld"]
        runner = ["qemu-" + arch, "-L", root]
    cc += ["-std=gnu11", "-Os", "-Wall", "-Wextra", "-Werror", "-Iinclude"]
    reports = []
    for platform in ("wlwindow", "wlframe"):
        out = folder / arch / platform
        opts = [*target, "--manifest", "profiles/window.json", "--platform", platform, "--output", out]
        sp.run([sys.executable, "build.py", "lib", "--compact", *opts], cwd=ROOT, check=True, stdout=sp.DEVNULL)
        reports.append(json.loads((out/"libaui.so.json").read_text()))
        symbols = sp.check_output(["llvm-nm", "-D", out/"libaui.so"], text=True)
        for symbol in ("aui_window_slot", "aui_window_frame", "wl_callback_interface"):
            assert (symbol in symbols) == (platform == "wlframe")
    off, on = reports
    assert on["window_state_bytes"] - off["window_state_bytes"] == 8
    assert on["needed"] == off["needed"]
    delta = on["bytes"] - off["bytes"]
    assert 0 < delta <= 1024, (arch, delta)
    print(arch, "wlframe +", delta, "bytes, +8 B/window", flush=True)
    sp.run([sys.executable, "build.py", "static", *opts], cwd=ROOT, check=True, stdout=sp.DEVNULL)
    for suffix, extra in (("so", ["-Wl,-rpath,$ORIGIN"]), ("a", ["-DCOUNT_PROXIES",
                           "-Wl,--wrap=wl_proxy_destroy", "-lwayland-client"])):
        exe = out / "client"
        sp.run([*cc, HERE/"client.c", out/("libaui."+suffix), *extra, "-o", exe], cwd=ROOT, check=True)
        for variant in ("v3", "v4"):
            exercise(folder, f"{variant}-{arch}-{suffix}", [*runner, exe])

    # Exercise the alternate wait path and payload cleanup on ring overflow.
    full = folder / arch / "input"
    sp.run([sys.executable, "build.py", "lib", "--compact", *target, "--manifest", "profiles/window.json",
            "--platform", "wlframe", "--platform", "wlrepeat", "--platform", "wlime", "--output", full],
           cwd=ROOT, check=True, stdout=sp.DEVNULL)
    sp.run([*cc, HERE/"client.c", full/"libaui.so", "-Wl,-rpath,$ORIGIN", "-o", full/"client"],
           cwd=ROOT, check=True)
    exercise(folder, f"v4-{arch}-input", [*runner, full/"client"])


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--sysroots", type=Path, help="include ARM64 and RV64 under QEMU")
    args = parser.parse_args()
    with tempfile.TemporaryDirectory() as tmp:
        output = Path(tmp)
        server(output)
        for cpu in (["native", "aarch64", "riscv64"] if args.sysroots else ["native"]):
            test(output, cpu, args.sysroots)
