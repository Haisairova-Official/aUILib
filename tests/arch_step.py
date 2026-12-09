"""P5.1: compile and execute a static and a dlopen C client on all Linux targets."""
import argparse
import os
from pathlib import Path
import platform
import subprocess as sp
import sys
from tempfile import TemporaryDirectory

ROOT = Path(__file__).resolve().parents[1]
MACHINES = {"x86_64": 62, "aarch64": 183, "riscv64": 243}


def run(*args):
    return sp.check_output(args, cwd=ROOT, timeout=90)


def check_elf(header, machine, kind):
    # Class=64-bit, data=little endian, version=1; e_type and e_machine.
    assert header[:7] == b"\x7fELF\x02\x01\x01"
    assert int.from_bytes(header[16:18], "little") == kind
    assert int.from_bytes(header[18:20], "little") == machine


def test_arch(arch, out, sysroots):
    triple = arch + "-linux-gnu"
    cc = ["clang", "--target=" + triple, "-fuse-ld=lld", "-std=c11", "-O2", "-Wall",
          "-Wextra", "-Werror", "-Iinclude"]
    opts = ["--target-triple", triple, "--manifest", "profiles/step.json", "--output", out]
    runner = []
    if arch != platform.machine().lower():
        sysroot = sysroots / triple
        if not sysroot.is_dir():
            raise SystemExit(f"missing {sysroot} (see tests/arch/README.md)")
        cc.append("--sysroot=" + str(sysroot))
        opts.extend(["--sysroot", sysroot])
        runner = ["qemu-" + arch, "-L", sysroot]
    run(sys.executable, "build.py", "lib", "--compact", *opts)
    run(sys.executable, "build.py", "static", *opts)
    so = out / "libaui.so"
    archive = out / "libaui.a"
    check_elf(so.read_bytes(), MACHINES[arch], 3)
    assert run("llvm-ar", "t", archive).split() == [b"step.o"]
    obj = run("llvm-ar", "p", archive, "step.o")
    check_elf(obj, MACHINES[arch], 1)
    assert run("llvm-nm", "-D", "--defined-only", "-j", so).split() == [b"aui_step"]
    member = out / "step-from-archive.o"
    member.write_bytes(obj)
    assert run("llvm-nm", "-g", "--defined-only", "-j", member).split() == [b"aui_step"]
    assert b"NEEDED" not in run("llvm-readelf", "-d", so)
    assert not run("llvm-nm", "-D", "--undefined-only", "-j", so).strip()
    static, dynamic = out / "check-static", out / "check-dynamic"
    run(*cc, "-static", "tests/arch/step.c", archive, "-o", static)
    run(*cc, "-DLOAD_DYNAMIC", "tests/arch/step.c", "-ldl", "-o", dynamic)
    assert b"NEEDED" not in run("llvm-readelf", "-d", static)
    assert b"libaui" not in run("llvm-readelf", "-d", dynamic)
    run(*runner, static)
    run(*runner, dynamic, so)
    print(f"{triple} ({runner[0] if runner else 'native'}): one step.o, one export, "
          f"no dependencies, static + dlopen/dlsym 12401 cases each PASS", flush=True)


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--sysroots", type=Path, default=os.getenv("AUI_SYSROOTS"),
                        help="directory containing one sysroot per foreign Linux triple")
    args = parser.parse_args()
    if not args.sysroots:
        parser.error("set --sysroots or AUI_SYSROOTS (see tests/arch/README.md)")
    with TemporaryDirectory() as tmp:
        for arch in MACHINES:
            test_arch(arch, Path(tmp) / arch, args.sysroots.resolve())


if __name__ == "__main__":
    main()
