"""P10 iOS. Inspect two ARM64 Mach-O variants. Optionally execute their
unmodified instructions against stand-ins for UIKit and the Objective-C runtime.
"""
import argparse
import json
from pathlib import Path
import re
import sys
import tempfile

import check

PICKER = {"ios_picker_" + suffix for suffix in ("open", "url", "cancel", "close")}
ACCESS = {"ios_access_" + suffix for suffix in ("create", "update", "destroy")} | {"semantic_snapshot"}


def verify(out, simulator, picker, access):
    triple = "arm64-apple-ios15.0" + ("-simulator" if simulator else "")
    manifest = out / "services.json"
    platforms = (["iospicker"] if picker else []) + (["iosaccess"] if access else [])
    manifest.write_text(json.dumps({"version": 2, "platforms": platforms, "modules": {}}))
    check.invoke(sys.executable, "build.py", "static", "--target-triple", triple,
                 "--manifest", manifest, "--output", out)
    archive = out / "libaui.a"
    metadata = json.loads((out / "libaui.a.json").read_text())
    assert set(metadata["platforms"]) == set(platforms)
    assert metadata["modules"] == (["semantics"] if access else [])
    assert ("UniformTypeIdentifiers" in metadata["link_flags"]) == picker
    flags = iter(metadata["link_flags"])
    options = [(arg, next(flags)) if arg == "-framework" else (arg,) for arg in flags]
    expected = {("-framework", "UIKit"), ("-framework", "Foundation"), ("-lobjc",), ("-lSystem",)}
    if picker:
        expected.add(("-framework", "UniformTypeIdentifiers"))
    assert len(options) == len(expected) and set(options) == expected, options
    members = set(check.read("llvm-ar", "t", archive).split())
    assert members == {p + ".o" for p in platforms} | ({"semantics.o"} if access else set())
    headers = check.read("llvm-otool", "-l", archive)
    assert re.findall(r"^\s+platform (\d+)$", headers, re.M) == [str(7 if simulator else 2)] * len(members)
    assert not re.search(r"\b[wx]18\b|<unknown>", check.read("llvm-objdump", "-d", archive))
    data = archive.read_bytes()
    for s in (b"UIDocumentPickerViewController", b"startAccessingSecurityScopedResource",
              b"stopAccessingSecurityScopedResource", b"documentPickerWasCancelled:"):
        assert (s in data) == picker
    for s in (b"UIAccessibilityElement", b"accessibilityActivate", b"setAccessibilityLabel:",
              b"UIAccessibilityLayoutChangedNotification"):
        assert (s in data) == access
    assert all(s not in data for s in (b"fileSystemRepresentation", b"absoluteString",
                                      b"\0path\0", b"\0relativePath\0", b"ANativeActivity", b"dbus_"))
    image = check.link(out, "ios-simulator" if simulator else "ios", archive)
    symbols = check.read("llvm-nm", "-m", image)
    public = set(re.findall(r"\(__TEXT,__text\) external _aui_(\w+)", symbols))
    assert public == (PICKER if picker else set()) | (ACCESS if access else set())
    assert "(undefined) external _aui_" not in symbols
    print(triple, platforms, metadata["bytes"], "bytes, isolated imports and ABI OK", flush=True)
    return image


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--sysroots", type=Path)
    args = parser.parse_args()
    with tempfile.TemporaryDirectory() as tmp:
        for simulator in (False, True):
            for mode in (1, 2, 3):
                out = Path(tmp) / f"{int(simulator)}-{mode}"
                out.mkdir()
                image = verify(out, simulator, mode & 1 != 0, mode & 2 != 0)
                if mode == 3 and args.sysroots:
                    check.mock(image, (args.sysroots / "aarch64-linux-gnu").resolve(strict=True),
                               "services.c")
    print("iOS services checks passed. UIKit, document providers and VoiceOver remain untested.")


if __name__ == "__main__":
    main()
