"""Inject blocked directory reads into the Linux form host, without a display."""
import os
from pathlib import Path
import shlex
import subprocess as sp
import sys
from tempfile import TemporaryDirectory

ROOT = Path(__file__).resolve().parents[2]


def check(root):
    build = root / "native"
    sp.run([sys.executable, "build.py", "static", "--manifest", "profiles/form.json",
            "--platform", "wlwake", "--output", build], cwd=ROOT, check=True, timeout=90)
    assert b"wlwake.o" in sp.check_output(["llvm-ar", "t", build / "libaui.a"]).split()
    flags = shlex.split(sp.check_output(["pkg-config", "--cflags", "--libs", "glib-2.0"],
                                        text=True))
    for directory in ("hold-read", "bad-read", "中文 source", "output"):
        (root / directory).mkdir()
    for name in ("hold-read/newest", "中文 source/one", "中文 source/第二项"):
        (root / name).touch()
    for mode, extra in (("normal", []),
                        ("sanitized", ["-fsanitize=address,undefined", "-fno-omit-frame-pointer"])):
        exe = root / mode
        sp.run(["clang", "-std=c11", "-Wall", "-Wextra", "-Werror", "-O1", "-g",
                *extra, "-Iinclude", "-Iexamples/form", "-include", build / "auimanifest.inc",
                "tests/preview/blocked.c", "examples/form/form.c", build / "libaui.a",
                *flags, "-o", exe], cwd=ROOT, check=True, timeout=60)
        env = {**os.environ, "ASAN_OPTIONS": "detect_leaks=1:halt_on_error=1",
               "UBSAN_OPTIONS": "halt_on_error=1:print_stacktrace=1", "LC_ALL": "C.UTF-8"}
        for args in ([], ["--exit-blocked"]):
            print(mode, *args, flush=True)
            sp.run([exe, *args], cwd=root, env=env, check=True, timeout=20 if not args else 7)
            assert not list((root / "output").iterdir())


if __name__ == "__main__":
    with TemporaryDirectory() as temp:
        check(Path(temp).resolve())
