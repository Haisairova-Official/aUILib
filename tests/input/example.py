"""Run python3 tests/input/example.py from the repository root.

Add --live for a one-frame Wayland smoke test. Without it, no connection to
the desktop is made. The synthetic case covers the example's consumer logic,
not the wire protocol or a real input method.
"""
import argparse
import os
from pathlib import Path
import subprocess as sp
import sys
import tempfile

root = Path(__file__).resolve().parents[2]
parser = argparse.ArgumentParser(description=__doc__)
parser.add_argument("--live", action="store_true")
args = parser.parse_args()


def run(*cmd):
    sp.run(cmd, cwd=root, timeout=20, check=True)


with tempfile.TemporaryDirectory() as folder:
    for profile in ("input","input-clipboard","input-drag","input-full"):
        out = Path(folder) / profile
        run(sys.executable, "build.py", "lib", "--compact", "--manifest", f"profiles/{profile}.json",
            "--output", out)
        for source, name in (("tests/input/example.c","check"), ("examples/input.c","app")):
            run(os.getenv("CC", "gcc"), "-Wall", "-Wextra", "-Werror", "-std=c11", "-O2",
                "-Iinclude", "-include", out/"auimanifest.inc", source, "-L"+str(out), "-laui",
                "-Wl,-rpath,$ORIGIN", "-o", out/name)
        run(out/"check")
        if args.live:
            run(out/"app", "--trace", "--smoke")
