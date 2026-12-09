"""Build and verify four optional Android service combinations, plus a test APK.

Pure build check. Does not access, install on or configure any device.
"""
import argparse
import json
import os
from pathlib import Path
import subprocess as sp
import sys
from zipfile import ZipFile

ROOT = Path(__file__).resolve().parents[2]
TRIPLE = "aarch64-linux-android24"


def run(*args):
    sp.run(args, cwd=ROOT, check=True)


def main():
    p = argparse.ArgumentParser(description=__doc__)
    p.add_argument("--sdk", type=Path, default=os.getenv("ANDROID_HOME"), required=not os.getenv("ANDROID_HOME"))
    p.add_argument("--ndk", default="28.2.13676358")
    p.add_argument("--output", type=Path, required=True)
    p.add_argument("--smali-dir", type=Path, default=os.getenv("AUI_SMALI_DIR"))
    p.add_argument("--fetch", action="store_true")
    args = p.parse_args()
    sdk = args.sdk.resolve(strict=True)
    root, = (sdk / "ndk" / args.ndk / "toolchains/llvm/prebuilt").glob("*/sysroot")
    cc = root.parent / "bin" / (TRIPLE + "-clang")
    out = args.output.resolve()
    out.mkdir(exist_ok=True, parents=True)
    package = [sys.executable, "tools/android_dex.py", "--sdk", sdk, "--key", out / "key.jks"]
    if args.smali_dir:
        package.extend(["--smali-dir", args.smali_dir.resolve()])
    if args.fetch:
        package.append("--fetch")
    sizes = {}
    for tag, services in [
        ("base", []), ("picker", ["androidpicker"]), ("access", ["androidaccess"]),
        ("both", ["androidpicker", "androidaccess"]), ("probe", ["androidpicker", "androidaccess", "androidime"]),
    ]:
        directory = out / tag
        directory.mkdir(exist_ok=True)
        profile = directory / "manifest.json"
        profile.write_text(json.dumps({"version": 2, "platforms": ["android", *services]}))
        mode = "static" if tag == "probe" else "lib"
        run(sys.executable, "build.py", mode, "--target-triple", TRIPLE,
            "--sysroot", root, "--manifest", profile, "--output", directory,
            *([] if mode == "static" else ["--compact"]))
        so = directory / "libaui.so"
        report = directory / ("libaui.a.json" if mode == "static" else "libaui.so.json")
        if tag == "probe":
            run(cc, "-Os", "-Wall", "-Wextra", "-Werror", "-ffunction-sections", "-fdata-sections",
                "-fPIC", "-shared", "-Iinclude", "tests/android/services_probe.c",
                directory / "libaui.a", "-landroid", "-llog", "-Wl,-u,ANativeActivity_onCreate",
                "-Wl,--gc-sections,-z,defs,-z,max-page-size=16384,-z,common-page-size=16384",
                "-s", "-o", so)
        app = "org.auilib.p10probe" if tag == "probe" else "org.auilib.p10size"
        run(*package, "--output", directory, "--so", so, "--package", app, "--report", report)
        apk = directory / (app + ".apk")
        entry = "org.auilib.TreeActivity" if "androidpicker" in services else "android.app.NativeActivity"
        badging = sp.check_output([sdk / "build-tools/35.0.0/aapt2", "dump", "badging", apk], text=True)
        assert f"launchable-activity: name='{entry}'" in badging
        assert "uses-permission:" not in badging
        with ZipFile(apk) as z:
            native = z.read("lib/arm64-v8a/libaui.so")
            dx = z.read("classes.dex") if services else b""
            assert [n for n in z.namelist() if n.endswith(".dex")] == (["classes.dex"] if services else [])
            for name, asm, smali in [
                ("androidpicker", b"android.intent.action.OPEN_DOCUMENT_TREE", b"Lorg/auilib/TreeActivity;"),
                ("androidaccess", b"org.auilib.Access", b"Lorg/auilib/Access;"),
            ]:
                assert (asm in native) == (name in services) == (smali in dx)
            sizes[tag] = {"ELF": len(native), "DEX": len(dx), "APK": apk.stat().st_size}
    print(json.dumps(sizes, indent=2))
    (out / "services.json").write_text(json.dumps(sizes, indent=2) + "\n")


if __name__ == "__main__":
    main()
