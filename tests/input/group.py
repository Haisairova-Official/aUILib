"""Exercise shared-display roles against a private Wayland server.

By default the client runs natively. Add --sysroots DIR to include ARM64 and RV64.
"""
import argparse
import os
from pathlib import Path
import shlex
import subprocess as sp
import sys
import tempfile

import check


def compile_server(out):
    protocols = Path(sp.check_output(["pkg-config", "--variable=pkgdatadir",
                                      "wayland-protocols"], text=True).strip())
    xml = protocols / check.XML[0]
    for mode, name in (("server-header", "xdg-shell.h"), ("private-code", "protocol.c")):
        sp.run(["wayland-scanner", mode, xml, out / name], check=True)
    flags = shlex.split(sp.check_output(["pkg-config", "--cflags", "--libs",
                                         "wayland-server"], text=True))
    sp.run([os.environ.get("CC", "cc"), "-std=gnu11", "-Wall", "-Wextra", "-Werror",
            "-I", out, check.BASE / "group_server.c", out / "protocol.c", *flags,
            "-o", out / "server"], check=True)


def run(out, sysroots, arch, platform):
    case = f"{platform}-{arch}"
    build = out / case
    target = []
    cc = [os.environ.get("CC", "cc")]
    emulator = []
    if arch != "native":
        triple = arch + "-linux-gnu"
        root = (sysroots / triple).resolve(strict=True)
        target = ["--target-triple", triple, "--sysroot", root]
        cc = ["clang", "--target=" + triple, "--sysroot=" + str(root), "-fuse-ld=lld"]
        emulator = ["qemu-" + arch, "-L", root]
    sp.run([sys.executable, "build.py", "lib", "--compact", *target, "--manifest",
            "profiles/window.json", "--platform", platform, "--output", build],
           cwd=check.ROOT, check=True)
    lib = build / "libaui.so"
    popup = platform == "wlpopup"
    assert (b"xdg_positioner\0" in lib.read_bytes()) == popup
    cc += ["-std=gnu11", "-Wall", "-Wextra", "-Werror", "-Os", f"-DTEST_POPUP={int(popup)}"]
    check.compile_client(out, lib, cc, "group_client.c")
    check.exercise(out, case, [*emulator, out / "client"])


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--sysroots", type=Path)
    args = parser.parse_args()
    with tempfile.TemporaryDirectory() as folder:
        out = Path(folder)
        compile_server(out)
        for arch in (["native", "aarch64", "riscv64"] if args.sysroots else ["native"]):
            for platform in ("wlgroup", "wlpopup"):
                run(out, args.sysroots, arch, platform)


if __name__ == "__main__":
    main()
