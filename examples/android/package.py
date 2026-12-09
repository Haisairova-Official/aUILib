"""Build a debug APK containing hand-written assembly and one ARM64 ABI.

Use --form for the separate C form application + assembly static library.
Use --so only for a separately built test probe. This script never installs
an APK or accesses a device. The debug key is local and must not be shipped.
"""
import argparse
import os
from pathlib import Path
import re
import struct
import subprocess as sp
import sys
from tempfile import TemporaryDirectory
from zipfile import ZipFile, ZIP_STORED

BASE = Path(__file__).resolve().parent
ROOT = BASE.parents[1]
LIB = "lib/arm64-v8a/libaui.so"


def run(*cmd):
    sp.run(cmd, cwd=ROOT, check=True)


def verify_library(so, probe=False):
    data = so.read_bytes()
    assert data[:6] == b"\x7fELF\x02\x01" and struct.unpack_from("<HH",data,16) == (3,183)
    phoff = struct.unpack_from("<Q", data, 32)[0]
    size, count = struct.unpack_from("<HH", data, 54)
    loads = 0
    for i in range(count):
        kind, flags, offset, addr, _, _, _, alignment = struct.unpack_from("<II6Q", data, phoff+i*size)
        if kind == 1:
            assert alignment >= 16384 and (offset-addr) % 16384 == 0
            assert flags & 3 != 3, "writable and executable segment"
            loads += 1
    assert loads and b"ANativeActivity_onCreate\0" in data
    if not probe:
        assert not re.search(rb"lib(?:gtk|Qt|SDL|c\+\+_shared)", data)
    return loads


def main():
    ap = argparse.ArgumentParser(description=__doc__)
    ap.add_argument("--sdk", type=Path, default=os.getenv("ANDROID_HOME"), required=not os.getenv("ANDROID_HOME"))
    ap.add_argument("--output", type=Path, required=True)
    ap.add_argument("--key", type=Path, required=True, help="local throwaway debug keystore path")
    ap.add_argument("--ndk", default="28.2.13676358")
    ap.add_argument("--tools", default="35.0.0")
    ap.add_argument("--ime", action="store_true")
    ap.add_argument("--form", action="store_true", help="link the separate C form host to libaui.a")
    ap.add_argument("--so", type=Path, help="package a separate test probe instead of the example")
    args = ap.parse_args()
    sdk, out, key = args.sdk.resolve(), args.output.resolve(), args.key.resolve()
    out.mkdir(parents=True, exist_ok=True)
    tools = sdk / "build-tools" / args.tools
    if args.form and (args.so or args.ime):
        ap.error("--form cannot be combined with --so or --ime")
    if args.so and args.ime:
        ap.error("--so is reserved for separate test probes")
    if args.so:
        so, package = args.so.resolve(strict=True), "org.auilib.p8probe"
    else:
        ndk = sdk / "ndk" / args.ndk / "toolchains/llvm/prebuilt"
        roots = list(ndk.glob("*/sysroot"))
        if len(roots)!=1:
            ap.error(f"expected one NDK sysroot under {ndk}")
        if args.form:
            run(sys.executable, "build.py", "static", "--target-triple", "aarch64-linux-android24",
                "--sysroot", roots[0], "--manifest", "profiles/form-android.json", "--output", out)
            so, package = out / "libform.so", "org.auilib.form"
            cc = roots[0].parent / "bin/aarch64-linux-android24-clang"
            run(cc, "-Os", "-Wall", "-Wextra", "-Werror", "-ffunction-sections", "-fdata-sections",
                "-fPIC", "-shared", "-fvisibility=hidden", "-Iinclude", "-include", out / "auimanifest.inc",
                "examples/form/form.c", "examples/form/android.c", out / "libaui.a", "-landroid", "-lc",
                "-Wl,--gc-sections,-z,defs,-z,max-page-size=16384,-z,common-page-size=16384",
                "-Wl,-u,ANativeActivity_onCreate", "-Wl,-Map=" + str(out / "form.map"), "-s", "-o", so)
        else:
            profile = "android-ime" if args.ime else "android"
            run(sys.executable, "build.py", "lib", "--compact", "--target-triple", "aarch64-linux-android24",
                "--sysroot", roots[0], "--manifest", "profiles/" + profile + ".json",
                "--app-asm", BASE / "app.S", "--output", out)
            so, package = out / "libaui.so", "org.auilib.p8demo" if args.ime else "org.auilib.p8canvas"
            if not args.ime:
                assert b"android/widget/EditText" not in so.read_bytes()
    loads = verify_library(so, args.so is not None)
    if not key.exists():
        key.parent.mkdir(parents=True, exist_ok=True)
        old = os.umask(0o077)
        try:
            run("keytool", "-genkeypair", "-keystore", key, "-alias", "auidebug", "-storepass", "android",
                "-keypass", "android", "-keyalg", "RSA", "-keysize", "2048", "-validity", "365",
                "-dname", "CN=aUILib local test")
        finally:
            os.umask(old)
    apk = out / (package + ".apk")
    with TemporaryDirectory(dir=out) as tmp:
        tmp = Path(tmp)
        raw, aligned = tmp / "raw.apk", tmp / "aligned.apk"
        run(tools / "aapt2", "link", "-I", sdk / "platforms/android-35/android.jar", "--manifest",
            BASE / "AndroidManifest.xml", "--rename-manifest-package", package, "-o", raw)
        with ZipFile(raw, "a") as z:
            z.write(so, LIB, compress_type=ZIP_STORED)
        run(tools / "zipalign", "-f", "-P", "16", "4", raw, aligned)
        run(tools / "apksigner", "sign", "--ks", key, "--ks-key-alias", "auidebug",
            "--ks-pass", "pass:android", "--key-pass", "pass:android", "--out", tmp / "signed.apk", aligned)
        run(tools / "apksigner", "verify", tmp / "signed.apk")
        run(tools / "zipalign", "-c", "-P", "16", "4", tmp / "signed.apk")
        with ZipFile(tmp / "signed.apk") as z:
            assert [n for n in z.namelist() if n.startswith("lib/")] == [LIB]
            assert z.read(LIB) == so.read_bytes() and z.getinfo(LIB).compress_type == ZIP_STORED
            assert not any(n.endswith(".dex") for n in z.namelist())
        (tmp / "signed.apk").replace(apk)
    print(f"{apk}: {apk.stat().st_size} bytes, ARM64 only, {loads} aligned LOAD segments, no DEX")


if __name__ == "__main__":
    main()
