"""Measure final ELF files and verify build-time removal of each optional engine."""

import argparse
import hashlib
import json
import re
import subprocess as sp
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
SRC = ROOT / "samples/Aulc"


def main():
    p = argparse.ArgumentParser(description=__doc__)
    p.add_argument("--out", type=Path, required=True)
    out = p.parse_args().out.resolve()
    out.mkdir(parents=True, exist_ok=True)
    for name, flags in (("calc", []), ("calc", ["-DAULC_SCI"]), ("programmer", [])):
        test = out / ("test_" + name)
        sp.run(
            [
                "cc",
                "-std=c11",
                "-Wall",
                "-Wextra",
                "-Werror",
                "-Os",
                *flags,
                SRC / (name + ".c"),
                SRC / ("test_" + name + ".c"),
                "-lm",
                "-o",
                test,
            ],
            check=True,
        )
        sp.run([test], check=True)
    report = {}
    for mode in ("basic", "science", "programmer", "full"):
        folder = out / mode
        sp.run(
            ["sh", SRC / "build.sh", folder, mode],
            cwd=ROOT,
            check=True,
            stdout=sp.DEVNULL,
        )
        app = folder / "Aulc"
        data = app.read_bytes()
        deps = re.findall(
            r"\(NEEDED\).*?\[(.*?)\]",
            sp.check_output(["readelf", "-dW", app], text=True),
        )
        assert not any(
            name.startswith(("libgtk", "libQt", "libaui", "libSDL")) for name in deps
        )
        assert (b"asinl\0" in data) == (mode in ("science", "full"))
        assert (b"HEX\0" in data) == (mode in ("programmer", "full"))
        assert (folder / "libaui.a").read_bytes() == (
            out / "basic/libaui.a"
        ).read_bytes()
        baseline = report["basic"]["bytes"] if report else len(data)
        report[mode] = {
            "bytes": len(data),
            "delta": len(data) - baseline,
            "sha256": hashlib.sha256(data).hexdigest(),
            "needed": deps,
        }
        print(
            f"{mode:12} {len(data):6d} B  {len(data) / 1024:5.1f} KiB  {len(data) - baseline:+6d} B"
        )
    (out / "sizes.json").write_text(json.dumps(report, indent=2) + "\n")


if __name__ == "__main__":
    main()
