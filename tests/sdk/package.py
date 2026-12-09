"""Regenerate, unpack and verify a kit, optionally running all five language hosts."""

import argparse
import hashlib
import json
import shutil
import subprocess as sp
import sys
import tempfile
from pathlib import Path

ROOT = Path(__file__).resolve().parents[2]
HERE = ROOT / "tests/sdk"


def run(script, *args, ok=True):
    result = sp.run(
        [sys.executable, "-B", ROOT / script, *args],
        cwd=ROOT,
        stderr=None if ok else sp.PIPE,
        check=ok,
    )
    if not ok:
        assert result.returncode != 0, args


def inspect(kit):
    data = json.loads((kit / "selection.json").read_bytes())
    steps = data["increments"]
    assert [s["option"] for s in steps] == data["requested"]
    for part in ("archive", "shared", "window"):
        assert sum(s["delta"][part] for s in steps) == data["bytes"][part]
    assert set(data["reasons"]) == {k for s in steps for k in s["adds"]}
    for name, key in [("libaui.so", "shared"), ("libaui.a", "archive")]:
        assert (kit / "lib" / name).stat().st_size == data["bytes"][key]
    for line in (kit / "SHA256SUMS").read_text().splitlines():
        digest, rel = line.split("  ", 1)
        assert hashlib.sha256((kit / rel).read_bytes()).hexdigest() == digest
    return data


def main():
    p = argparse.ArgumentParser(description=__doc__)
    p.add_argument("--mono-prefix", type=Path)
    p.add_argument("--all-hosts", action="store_true")
    opts = p.parse_args()
    with tempfile.TemporaryDirectory() as tmp:
        out = Path(tmp)
        kits = [out / "one", out / "two"]
        for kit in kits:
            run(
                "tools/sdk.py",
                "--manifest",
                "profiles/form.json",
                "--output",
                kit,
                "--jobs",
                "4",
            )
            inspect(kit)
        reference = (kits[0] / "SHA256SUMS").read_bytes()
        assert reference == (kits[1] / "SHA256SUMS").read_bytes()
        run(
            "tools/sdk.py",
            "--output",
            kits[0],
            "--manifest",
            "profiles/form-lean.json",
            ok=False,
        )
        assert reference == (kits[0] / "SHA256SUMS").read_bytes()
        dest = out / "移动 SDK"
        archive = shutil.make_archive(str(out / "bundle"), "zip", kits[0])
        for kit in kits:
            shutil.rmtree(kit)
        shutil.unpack_archive(archive, dest)
        inspect(dest)
        if opts.all_hosts:
            run(HERE / "native/check.py", dest)
            mono = (
                ["--mono-prefix", opts.mono_prefix.resolve()]
                if opts.mono_prefix
                else []
            )
            run(HERE / "languages/check.py", dest, *mono)
        calc = out / "Aulc"
        run(
            "tools/sdk.py",
            "--manifest",
            "samples/Aulc/auimanifest.json",
            "--output",
            calc,
            "--no-cmake",
            "--no-pkg-config",
            "--jobs",
            "4",
        )
        assert (
            not (calc / "lib/cmake").exists() and not (calc / "lib/pkgconfig").exists()
        )
        report = inspect(calc)
        assert report["reasons"]["wlwindow"] == ["wlrepeat", "wlkeyboard", "wlwindow"]
        assert report["bytes"]["window"] > 0
        exe = out / "Aulc-bin"
        sp.run(
            [
                "cc",
                "-Os",
                "-DAULC_SCI",
                "-DAULC_PROG",
                "-fno-asynchronous-unwind-tables",
                "-fno-unwind-tables",
                "-ffunction-sections",
                "-fdata-sections",
                "-fuse-ld=lld",
                "-s",
                "-Wl,--as-needed,--icf=safe,-z,noseparate-code",
                "-Iinclude",
                ROOT / "samples/Aulc/main.c",
                ROOT / "samples/Aulc/calc.c",
                ROOT / "samples/Aulc/programmer.c",
                *report["static_link"],
                "-lm",
                "-o",
                exe,
            ],
            cwd=calc,
            check=True,
        )
        assert b"libaui" not in sp.check_output(["readelf", "-d", exe])
        print(
            "Reproducible SDK and isolated Aulc link passed",
            exe.stat().st_size,
            "bytes",
        )


if __name__ == "__main__":
    main()
