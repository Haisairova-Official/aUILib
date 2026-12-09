"""Build an ARM64 debug APK with only the selected handwritten Dalvik callbacks.

Use --report libaui.a.json (or libaui.so.json) to select from a build report.
Without a report select --picker and/or --access explicitly. No selection
keeps the stock NativeActivity and hasCode=false. No APK is installed here.
"""
import argparse
import hashlib
import json
import os
from pathlib import Path
import re
import subprocess as sp
import sys
from tempfile import TemporaryDirectory
from urllib.request import urlopen
import xml.etree.ElementTree as ET
from zipfile import ZIP_STORED, ZipFile

ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT / "examples/android"))
from package import LIB, verify_library

# Runtime class path for the assembler only. No jar enters an APK.
JARS = {
    "org/smali/smali/2.5.2": "136c5c4653d6531bd7b6f10f35f8691cb96432e727d30b4d5579826ee01e9419",
    "org/smali/dexlib2/2.5.2": "5a5c8982d8bd7d6e3bb1a0713049e3c78b719ec32b20f6b619885cec30a0dd61",
    "org/smali/util/2.5.2": "4f580a9cff3ebb83cb3fd20bec88e37e4f183796ca652732992611620282daea",
    "org/antlr/antlr-runtime/3.5.2": "ce3fc8ecb10f39e9a3cddcbb2ce350d272d9cd3d0b1e18e6fe73c3b9389c8734",
    "com/google/guava/guava/27.1-android": "686404f2d1d4d221911f96bd627ff60dac2226a5dfa6fb8ba517073eb97ec0ef",
    "com/beust/jcommander/1.64": "156be736199c990321d9ff77090b199629cfc9865e2d6c13f7cd291bb1641817",
}


def run(*argv):
    sp.run(argv, check=True, cwd=ROOT)


def assembler(folder, fetch):
    if not folder:
        if fetch:
            raise SystemExit("--fetch requires --smali-dir")
        return ["smali"]
    classpath = []
    for path, digest in JARS.items():
        name, ver = path.split("/")[-2:]
        jar = folder.resolve() / f"{name}-{ver}.jar"
        if not jar.exists() and fetch:
            with urlopen(f"https://repo.maven.apache.org/maven2/{path}/{jar.name}", timeout=45) as r:
                data = r.read()
            if hashlib.sha256(data).hexdigest() != digest:
                raise SystemExit("Unexpected Maven artifact hash: " + jar.name)
            jar.parent.mkdir(exist_ok=True, parents=True)
            jar.write_bytes(data)
        if not jar.exists() or hashlib.sha256(jar.read_bytes()).hexdigest() != digest:
            raise SystemExit(f"Missing or modified {jar}. Use --fetch to download missing jars.")
        classpath.append(str(jar))
    return ["java", "-cp", os.pathsep.join(classpath), "org.jf.smali.Main"]


def assemble(args, out):
    chosen = []
    if args.picker:
        chosen.append("picker")
    if args.access:
        chosen.append("access")
    if not chosen:
        return b""
    sources = [p for name in chosen for p in sorted((ROOT / "src/android" / name).glob("*.smali"))]
    dex = out / "classes.dex"
    run(*assembler(args.smali_dir, args.fetch), "assemble", "--api", "24", "-o", dex, *sources)
    if not dex.is_file():
        raise SystemExit("Smali assembly failed")
    data = dex.read_bytes()
    if not data.startswith(b"dex\n"):
        raise SystemExit("Invalid DEX output")
    for enabled, marker in [(args.picker, b"Lorg/auilib/TreeActivity;"),
                            (args.access, b"Lorg/auilib/Access;")]:
        if (marker in data) != enabled:
            raise SystemExit("DEX does not match the selected features")
    return data


def main():
    p = argparse.ArgumentParser(description=__doc__)
    p.add_argument("--sdk", type=Path, default=os.getenv("ANDROID_HOME"), required=not os.getenv("ANDROID_HOME"))
    p.add_argument("--tools", default="35.0.0")
    p.add_argument("--so", type=Path, required=True)
    p.add_argument("--key", type=Path, required=True, help="local disposable debug keystore")
    p.add_argument("--output", type=Path, required=True)
    p.add_argument("--package", default="org.auilib.p10demo")
    p.add_argument("--report", type=Path)
    p.add_argument("--picker", action="store_true")
    p.add_argument("--access", action="store_true")
    p.add_argument("--smali-dir", type=Path, default=os.getenv("AUI_SMALI_DIR"),
                   help="verified assembler jars, otherwise use smali on PATH")
    p.add_argument("--fetch", action="store_true", help="fetch missing pinned jars from Maven Central")
    args = p.parse_args()
    if not re.fullmatch(r"[A-Za-z][A-Za-z0-9_]*(?:\.[A-Za-z][A-Za-z0-9_]*)+", args.package):
        p.error("Invalid Android package")
    if args.report:
        if args.picker or args.access:
            p.error("Use --report or explicit feature flags")
        meta = json.loads(args.report.read_text())
        if not meta.get("target", "").startswith("aarch64-linux-android"):
            p.error("Expected a build report for ARM64 Android")
        args.picker = "androidpicker" in meta["platforms"]
        args.access = "androidaccess" in meta["platforms"]
    sdk, so = args.sdk.resolve(strict=True), args.so.resolve(strict=True)
    out, key = args.output.resolve(), args.key.resolve()
    tools = sdk / "build-tools" / args.tools
    out.mkdir(parents=True, exist_ok=True)
    verify_library(so)
    if not key.exists():
        key.parent.mkdir(parents=True, exist_ok=True)
        old = os.umask(0o077)
        try:
            run("keytool", "-genkeypair", "-keystore", key, "-alias", "auidebug",
                "-storepass", "android", "-keypass", "android", "-keyalg", "RSA",
                "-keysize", "2048", "-validity", "365", "-dname", "CN=aUILib local test")
        finally:
            os.umask(old)
    uri = "http://schemas.android.com/apk/res/android"
    ET.register_namespace("android", uri)
    manifest = ET.parse(ROOT / "examples/android/AndroidManifest.xml")
    app = manifest.find("application")
    entry = "org.auilib.TreeActivity" if args.picker else "android.app.NativeActivity"
    app.find("activity").set(f"{{{uri}}}name", entry)
    apk = out / (args.package + ".apk")
    with TemporaryDirectory(dir=out) as folder:
        tmp = Path(folder)
        dex = assemble(args, tmp)
        app.set(f"{{{uri}}}hasCode", "true" if dex else "false")
        xml = tmp / "AndroidManifest.xml"
        manifest.write(xml, encoding="utf-8", xml_declaration=True)
        raw, aligned, final = tmp / "raw.apk", tmp / "aligned.apk", tmp / "signed.apk"
        run(tools / "aapt2", "link", "-I", sdk / "platforms/android-35/android.jar",
            "--manifest", xml, "--rename-manifest-package", args.package, "-o", raw)
        with ZipFile(raw, "a") as z:
            z.write(so, LIB, compress_type=ZIP_STORED)
            if dex:
                z.writestr("classes.dex", dex, compress_type=ZIP_STORED)
        run(tools / "zipalign", "-f", "-P", "16", "4", raw, aligned)
        run(tools / "apksigner", "sign", "--ks", key, "--ks-key-alias", "auidebug",
            "--ks-pass", "pass:android", "--key-pass", "pass:android", "--out", final, aligned)
        run(tools / "apksigner", "verify", final)
        run(tools / "zipalign", "-c", "-P", "16", "4", final)
        with ZipFile(final) as z:
            assert [n for n in z.namelist() if n.startswith("lib/")] == [LIB]
            assert [n for n in z.namelist() if n.endswith(".dex")] == (["classes.dex"] if dex else [])
            assert z.read(LIB) == so.read_bytes()
            if dex:
                assert z.read("classes.dex") == dex
        final.replace(apk)
    print(f"{apk}: {apk.stat().st_size} B, ELF {so.stat().st_size} B, DEX {len(dex)} B, {entry}")


if __name__ == "__main__":
    main()
