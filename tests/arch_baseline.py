"""Check the six pre-port x86-64 release profiles with their frozen toolchain."""
import json
import os
from pathlib import Path
import re
import subprocess as sp
import sys
from tempfile import TemporaryDirectory

ROOT = Path(__file__).resolve().parents[1]
BASELINE = json.loads((ROOT / "tests/arch-baseline.json").read_text())
# Avoid accidentally testing a user's cross compiler when validating the reference.
ENV = dict(os.environ, LC_ALL="C", CC="gcc")


def read(*args):
    return sp.check_output(args, text=True, cwd=ROOT, env=ENV).strip()


def elf_info(path):
    exports = sorted(read("nm", "-D", "-j", "--defined-only", path).split())
    needed = sorted(re.findall(r"\(NEEDED\).*?\[(.*?)\]", read("readelf", "-d", path)))
    return exports, needed


def options(spec):
    return ["--target-triple", BASELINE["target"], "--manifest", spec["manifest"],
            *spec["options"]]


def check_baseline():
    tools = {"gcc": read("gcc", "-dumpfullversion"),
             "as": read("as", "--version").splitlines()[0],
             "lld": read("ld.lld", "--version")}
    if tools != BASELINE["toolchain"]:
        raise SystemExit(f"Cannot certify release size with {tools}. Expected {BASELINE['toolchain']}")
    print("x86-64 baseline:", tools)
    with TemporaryDirectory() as folder:
        for name, spec in BASELINE["profiles"].items():
            out = Path(folder) / name
            config = json.loads((ROOT / spec["manifest"]).read_text())
            assert config == spec["input"], (name, "changed baseline manifest")
            read(sys.executable, "build.py", "lib", "--compact", "--output", out, *options(spec))
            lib = out / "libaui.so"
            meta = json.loads((out / "libaui.so.json").read_text())
            exports, deps = elf_info(lib)
            assert lib.stat().st_size == meta["bytes"] <= spec["bytes"], (name, meta["bytes"])
            assert exports == spec["exports"], (name, exports)
            assert deps == spec["needed"] == sorted(meta["needed"]), (name, deps)
            for key in ("window_state_bytes", "modules", "platforms"):
                assert meta[key] == spec[key], (name, key, meta[key], spec[key])
            # Keep the historical measurements intact while applying today's
            # decimal release ceiling to the old complete profile.
            assert meta["budget_bytes"] == min(spec["budget_bytes"], 100_000), name
            assert sorted(meta["objects"]) == sorted(Path(s).stem for s in spec["sources"]), name
            print(f"{name}: {meta['bytes']} B ({meta['bytes'] - spec['bytes']:+d}), "
                  f"{len(exports)} exports, {len(deps)} deps, state={meta['window_state_bytes']} B")


if __name__ == "__main__":
    check_baseline()
