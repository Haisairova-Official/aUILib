"""Assemble separate ARM64 iOS device and simulator slices into an XCFramework.

This is a *static* packaging step. An SDK build and a signed runtime test
are still needed. On a Mac, pass --xcode to use Apple's packager instead.
"""
import argparse
from pathlib import Path
import plistlib
import shutil
import subprocess as sp
import sys
from tempfile import TemporaryDirectory

ROOT = Path(__file__).resolve().parents[1]
HEADERS = ("aui.h", "aui_edit.h", "aui_touch.h", "aui_ios.h", "aui_ios_host.h")


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--manifest", type=Path, default=ROOT / "profiles/ios-ime.json")
    parser.add_argument("--output", type=Path, required=True, help="new .xcframework directory")
    parser.add_argument("--xcode", action="store_true")
    args = parser.parse_args()
    output = args.output.resolve()
    if output.suffix != ".xcframework" or output.exists():
        parser.error("choose a new .xcframework path")
    output.parent.mkdir(parents=True, exist_ok=True)
    with TemporaryDirectory(dir=output.parent) as directory:
        tmp = Path(directory)
        framework = tmp / output.name
        items = []
        command = ["xcodebuild", "-create-xcframework"]
        for suffix in ("", "-simulator"):
            triple = "arm64-apple-ios15.0" + suffix
            name = "ios-arm64" + suffix
            out = tmp / name
            sp.run([sys.executable, ROOT / "build.py", "static", "--target-triple", triple,
                    "--manifest", args.manifest.resolve(), "--output", out], check=True)
            lib = out / "libaui.a"
            headers = out / "Headers"
            headers.mkdir()
            for filename in HEADERS:
                shutil.copyfile(ROOT / "include" / filename, headers / filename)
            shutil.copyfile(out / "auimanifest.inc", headers / "auimanifest.inc")
            if args.xcode:
                command += ["-library", str(lib), "-headers", str(headers)]
                continue
            part = framework / name
            part.mkdir(parents=True)
            lib.rename(part / lib.name)
            headers.rename(part / headers.name)
            item = dict(LibraryIdentifier=name, LibraryPath=lib.name, HeadersPath=headers.name,
                        SupportedArchitectures=["arm64"], SupportedPlatform="ios")
            if suffix:
                item["SupportedPlatformVariant"] = "simulator"
            items.append(item)
        if args.xcode:
            sp.run([*command, "-output", framework], check=True)
        else:
            info = dict(CFBundlePackageType="XFWK", XCFrameworkFormatVersion="1.0",
                        AvailableLibraries=items)
            (framework / "Info.plist").write_bytes(plistlib.dumps(info))
        built = plistlib.loads((framework / "Info.plist").read_bytes())["AvailableLibraries"]
        assert len(built) == 2 and {i.get("SupportedPlatformVariant") for i in built} == {None, "simulator"}
        for item in built:
            part = framework / item["LibraryIdentifier"]
            assert (part / item["LibraryPath"]).read_bytes()[:8] == b"!<arch>\n"
            assert (part / item["HeadersPath"] / "aui_ios.h").is_file()
        framework.rename(output)
        print("Static slices packaged:", output)


if __name__ == "__main__":
    main()
