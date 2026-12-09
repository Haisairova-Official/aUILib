"""Compile the real NDK layout checks, then run ARM64 host and application
code under QEMU against a test implementation of the Android system calls.

python3 tests/android/check.py --ndk <ndk-root> --sysroots <Linux sysroots>
No emulator, JNI or physical-device result is inferred from the mock.
"""
import argparse
from pathlib import Path
import subprocess as sp
import tempfile

ROOT = Path(__file__).resolve().parents[2]


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--sysroots", type=Path, required=True)
    parser.add_argument("--ndk", type=Path, required=True)
    args = parser.parse_args()
    linux = (args.sysroots / "aarch64-linux-gnu").resolve(strict=True)
    ndk = args.ndk.resolve(strict=True) / "toolchains/llvm/prebuilt/linux-x86_64/bin"
    flags = ["-O2", "-std=c11", "-Iinclude", "-Wall", "-Wextra", "-Werror"]
    sp.run([ndk / "aarch64-linux-android24-clang", *flags, "-fsyntax-only",
            "tests/android/abi.c"], cwd=ROOT, check=True)
    print("ARM64 NDK layout and constant checks PASS", flush=True)
    with tempfile.TemporaryDirectory() as tmp:
        exe = Path(tmp) / "activity"
        for mode in ("backend", "canvas", "editor"):
            extra = []
            if mode != "backend":
                extra += ["-DTEST_DEMO", "-DAUI_SELECT", "-DAUI_USE_TOUCH",
                          "examples/android/app.S", "src/arch/aarch64/ext/touch.S",
                          "src/arch/aarch64/raster.S"]
            if mode == "editor":
                extra += ["-DAUI_PLATFORM_ANDROIDIME"]
            print("Testing", mode, flush=True)
            sp.run(["clang", "--target=aarch64-linux-gnu", "--sysroot=" + str(linux),
                    "-fuse-ld=lld", *flags, "tests/android/mock.c",
                    "src/arch/aarch64/platform/android.S", *extra, "-o", exe],
                   cwd=ROOT, check=True)
            sp.run(["qemu-aarch64", "-L", linux, exe], cwd=tmp, check=True, timeout=30)


if __name__ == "__main__":
    main()
