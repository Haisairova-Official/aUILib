"""Test androidime.S under QEMU with the NDK JNI table and fault injection."""
import argparse
from pathlib import Path
import subprocess as sp
import tempfile

root = Path(__file__).resolve().parents[2]
parser = argparse.ArgumentParser(description=__doc__)
parser.add_argument("--ndk", type=Path, required=True, help="NDK root, e.g. $ANDROID_HOME/ndk/28.2.13676358")
parser.add_argument("--sysroots", type=Path, required=True, help="tests/arch/sysroots.py output")
args = parser.parse_args()
sysroot = (args.sysroots / "aarch64-linux-gnu").resolve(strict=True)
headers = list(args.ndk.glob("toolchains/llvm/prebuilt/*/sysroot/usr/include/jni.h"))
if len(headers) != 1:
    parser.error(f"expected one NDK jni.h in {args.ndk}")
ndk = headers[0].resolve().parents[3]
sp.run([ndk / "bin/aarch64-linux-android28-clang", "-std=c11", "-Wall", "-Wextra", "-Werror",
        "-DAUI_ANDROID_IME_PROBE", "-fsyntax-only", "-Iinclude", "tests/android/ime_probe.c"],
       cwd=root, check=True)
with tempfile.TemporaryDirectory() as tmp:
    out = Path(tmp)
    # jni.h is VM-neutral. Keep Linux libc headers for the test process.
    (out / "jni.h").symlink_to(headers[0].resolve())
    exe = out / "ime"
    sp.run(["clang", "--target=aarch64-linux-gnu", "--sysroot=" + str(sysroot), "-fuse-ld=lld",
            "-std=c11", "-O2", "-Wall", "-Wextra", "-Werror", "-Iinclude", "-I", out,
            "tests/android/ime_mock.c", "tests/android/ime_bool.S",
            "src/arch/aarch64/platform/androidime.S", "-o", exe],
           cwd=root, check=True)
    sp.run(["qemu-aarch64", "-L", sysroot, exe], check=True, cwd=out, timeout=15)
