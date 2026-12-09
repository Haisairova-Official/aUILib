"""Exercise the assembly Canvas adapter under Linux QEMU with NDK JNI types."""
import argparse
from pathlib import Path
import subprocess as sp
import tempfile

root = Path(__file__).resolve().parents[2]
parser = argparse.ArgumentParser(description=__doc__)
parser.add_argument("--ndk", type=Path, required=True, help="NDK root")
parser.add_argument("--sysroots", type=Path, required=True, help="tests/arch/sysroots.py output")
args = parser.parse_args()
sysroot = (args.sysroots / "aarch64-linux-gnu").resolve(strict=True)
headers = list(args.ndk.glob("toolchains/llvm/prebuilt/*/sysroot/usr/include/jni.h"))
if len(headers) != 1:
    parser.error(f"expected one NDK jni.h in {args.ndk}")
with tempfile.TemporaryDirectory() as tmp:
    out = Path(tmp)
    # Keep the VM-neutral JNI ABI and use the Linux C runtime for the test.
    (out / "jni.h").symlink_to(headers[0].resolve())
    sp.run(["clang", "--target=aarch64-linux-gnu", "--sysroot=" + str(sysroot), "-fuse-ld=lld",
            "-std=c11", "-O2", "-Wall", "-Wextra", "-Werror", "-Iinclude", "-I", out,
            "tests/android/label_mock.c", "src/arch/aarch64/platform/androidlabel.S", "-o", out / "label"],
           cwd=root, check=True)
    sp.run(["qemu-aarch64", "-L", sysroot, out / "label"], check=True, cwd=out, timeout=15)
