"""Failure paths must leave any published header, map and binary untouched."""
from pathlib import Path
import os
import subprocess as sp
import sys
import tempfile

root = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(root))
from tools import targets


def attempt(out, *args, expected=None):
    cmd = [sys.executable, "build.py", *args, "--output", out]
    r = sp.run(cmd, cwd=root, capture_output=True, text=True)
    if expected is None:
        assert r.returncode == 0, r.stderr
    else:
        assert r.returncode and expected in r.stderr and "Traceback" not in r.stderr, r.stderr


def snapshot(out):
    return {f.name: f.read_bytes() for f in out.iterdir()}


with tempfile.TemporaryDirectory() as tmp:
    out = Path(tmp) / "output with spaces"
    attempt(out, "lib", "--target-triple", "aarch64-linux-gnu",
            "--manifest", "profiles/step.json", "--budget", "1", expected="exceeds")
    assert not (out / "auimanifest.inc").exists()
    assert not (out / "libaui.so").exists()
    assert not (out / ".aui-target").read_text()
    for kind in ("lib", "static"):
        attempt(out, kind, "--manifest", "profiles/step.json")
    frozen = snapshot(out)
    for kind in ("lib", "static"):
        attempt(out, kind, "--manifest", "profiles/button.json", "--budget", "1",
                expected="exceeds")
        assert snapshot(out) == frozen
    attempt(out, "lib", "--sysroot", out / "does-not-exist", expected="invalid --sysroot")
    assert snapshot(out) == frozen
    if os.name == "posix":
        with targets.lock_output(out, targets.normalize()):
            attempt(out, "static", "--manifest", "profiles/step.json", expected="another build")
            assert snapshot(out) == frozen
    wrong = Path(tmp) / "host.o"
    wrong.write_bytes(b"\x7fELF" + bytes(60))
    try:
        targets.check_object(wrong, "aarch64-linux-gnu")
    except ValueError as exc:
        assert "aarch64-linux-gnu" in str(exc)
    else:
        raise AssertionError("foreign object was accepted")
    print("Target, budget, header, lock, wrong-object and sysroot isolation OK")
