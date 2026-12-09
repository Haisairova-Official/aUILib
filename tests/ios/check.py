"""Inspect genuine device and simulator Mach-O archives on a Linux LLVM host.

These checks do not execute UIKit or replace a signed device test. With
--sysroots DIR, the optional QEMU harness runs the unmodified ARM64 text
sections with explicitly simulated Objective-C and CoreGraphics imports.
"""
import argparse
from pathlib import Path
import plistlib
import re
import struct
import subprocess as sp
import sys
import tempfile

HERE = Path(__file__).resolve().parent
ROOT = HERE.parents[1]
sys.path.insert(0, str(ROOT))
from tools.targets import check_object
BASE = {"ios_create", "ios_destroy", "ios_redraw", "round", "touch"}
TEXT = {"ios_text_" + n for n in ("create", "frame", "set", "read", "focus", "destroy")}


def read(*cmd):
    return sp.check_output(cmd, cwd=ROOT, text=True)


def invoke(*cmd):
    sp.run(cmd, cwd=ROOT, check=True)


def link(directory, platform, archive):
    # This intermediate image is only an ABI fixture. The framework
    # references deliberately remain unresolved until the SDK build.
    image = directory / "probe.dylib"
    invoke("ld64.lld", "-dylib", "-arch", "arm64", "-platform_version", platform,
           "15.0", "15.0", "-undefined", "dynamic_lookup", "-force_load", archive,
           "-map", directory / "link.map", "-o", image)
    return image


def verify(directory, simulator, text):
    triple = "arm64-apple-ios15.0" + ("-simulator" if simulator else "")
    profile = "ios-ime" if text else "ios"
    invoke("clang", "-target", triple, "-std=c11", "-ffreestanding",
           "-fsyntax-only", "-Iinclude", HERE / "abi.c")
    invoke(sys.executable, "build.py", "static", "--target-triple", triple,
           "--manifest", "profiles/" + profile + ".json", "--output", directory)
    lib = directory / "libaui.a"
    expected = {"raster.o", "touch.o", "ios.o"}
    if text:
        expected.update(("transaction.o", "iosime.o"))
    members = read("llvm-ar", "t", lib).split()
    assert sorted(members) == sorted(expected), members
    headers = read("llvm-otool", "-l", lib)
    assert re.findall(r"^\s+platform (\w+)$", headers, re.M) == [str(7 if simulator else 2)] * len(members)
    assert re.findall(r"^\s+minos (\S+)$", headers, re.M) == ["15.0"] * len(members)
    code = read("llvm-objdump", "-d", "--no-show-raw-insn", lib)
    assert not re.search(r"\b[wx]18\b|<unknown>", code)
    raw = lib.read_bytes()
    for s in ("UIView", "layoutSubviews", "drawRect:", "touchesCancelled:withEvent:",
              "safeAreaInsets", "UIApplicationDidEnterBackgroundNotification"):
        assert s.encode() in raw
    for s in ("UITextView", "markedTextRange", "setMarkedText:selectedRange:", "unmarkText",
              "caretRectForPosition:", "setSelectedRange:", "textViewDidChangeSelection:"):
        assert (s.encode() in raw) == text, s
    image = link(directory, "ios-simulator" if simulator else "ios", lib)
    symbols = read("llvm-nm", "-m", image)
    assert "weak external _aui_ios_event" in symbols
    assert "non-external (was a private external) _aui_ios_emit" in symbols
    public = set(re.findall(r"\(__TEXT,__text\) external _aui_(\w+)", symbols))
    assert public == BASE | (TEXT | {"text_index"} if text else set()), public
    print(triple, profile, lib.stat().st_size, "bytes, Mach-O and ABI OK", flush=True)
    return image


def mock(image, root, source="mock.c"):
    # Describe only this test-generated image. QEMU receives the real code
    # bytes and a list of import slots, with no instruction translation here.
    data = image.read_bytes()
    records = []
    pos = 32
    for _ in range(struct.unpack_from("<I", data, 16)[0]):
        cmd, size = struct.unpack_from("<II", data, pos)
        if cmd == 0x19:
            name, va, length, fileoff, count = struct.unpack_from("<16sQQQQ", data, pos+8)
            name = name.rstrip(b"\0").decode()
            if name != "__LINKEDIT":
                records.append(f"S {name} {va} {length} {fileoff} {count}")
        pos += size
    table = read("llvm-objdump", "--macho", "--indirect-symbols", image)
    for address, name in re.findall(r"^(0x\w+)\s+\d+\s+_(\w+)", table.split("__got)")[-1], re.M):
        records.append(f"I {name} {int(address, 16)}")
    for address, name in re.findall(r"^(\w+) T _aui_(\w+)", read("llvm-nm", "-g", image), re.M):
        records.append(f"E {name} {int(address, 16)}")
    meta = image.with_suffix(".txt")
    meta.write_text("\n".join(records) + "\n")
    runner = image.with_name("mock")
    invoke("clang", "--target=aarch64-linux-gnu", "--sysroot=" + str(root), "-fuse-ld=lld",
           "-std=gnu11", "-O2", "-Wall", "-Wextra", "-Werror", "-Iinclude",
           HERE / source, HERE / "dispatch.S", "-o", runner)
    invoke("qemu-aarch64", "-L", root, runner, image, meta)


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--sysroots", type=Path)
    args = parser.parse_args()
    info = plistlib.loads((HERE / "Info.plist").read_bytes())
    assert info["MinimumOSVersion"] == "15.0"
    invoke("sh", "-n", HERE / "sdk.sh")
    with tempfile.TemporaryDirectory() as tmp:
        for simulator in (False, True):
            for text in (False, True):
                path = Path(tmp) / f"{int(simulator)}-{int(text)}"
                image = verify(path, simulator, text)
                if text and args.sysroots:
                    mock(image, (args.sysroots / "aarch64-linux-gnu").resolve(strict=True))
        # Some ld64.lld releases silently accept mixed inputs. Require
        # the build's own check to reject both directions before archiving.
        for kind, wrong in (("1-0", "arm64-apple-ios15.0"), ("0-0", "arm64-apple-ios15.0-simulator")):
            obj = Path(tmp) / "other.o"
            obj.write_bytes(sp.check_output(["llvm-ar", "p", Path(tmp) / kind / "libaui.a", "ios.o"]))
            try:
                check_object(obj, wrong)
            except ValueError:
                continue
            raise AssertionError("incorrect Mach-O platform was accepted")
    print("Mach-O checks passed. UIKit, simulator and signed device runtime remain untested.")


if __name__ == "__main__":
    main()
