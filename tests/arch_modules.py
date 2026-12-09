"""Build all singleton Linux core configurations and check actual linked symbols."""
import argparse
from concurrent.futures import ThreadPoolExecutor
import json
import os
from pathlib import Path
import subprocess as sp
import sys
from tempfile import TemporaryDirectory

ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT))
from tools.modules import MODULES, resolve, exports, sources

ARCHES = ("x86_64", "aarch64", "riscv64")
ENV = {k:v for k,v in os.environ.items() if k not in ("CC","AR","NM","SIZE")}


def run(*cmd):
    return sp.check_output(cmd, cwd=ROOT, env=ENV, timeout=90, text=True)


def defined(path):
    return sorted(run("llvm-nm", "-D", "--defined-only", "-j", path).split())


def case(task):
    arch, name = task
    triple = arch + "-linux-gnu"
    with TemporaryDirectory() as tmp:
        out = Path(tmp)
        manifest = out / "app.json"
        flags = {name: True}
        manifest.write_text(json.dumps({"version": 2, "modules": flags}))
        needed = resolve(flags)
        opts = ["--manifest", manifest, "--output", out, "--target-triple", triple]
        run(sys.executable, "build.py", "lib", "--compact", *opts)
        run(sys.executable, "build.py", "static", *opts)
        so, ar = out/"libaui.so", out/"libaui.a"
        expected = exports(needed)
        assert defined(so) == expected, (task, defined(so), expected)
        assert "NEEDED" not in run("llvm-readelf", "-d", so), task
        assert run("llvm-ar", "t", ar).split() == [s + ".o" for s in sources(needed)], task
        whole = out/"whole.so"
        run("clang", "--target=" + triple, "-fuse-ld=lld", "-shared", "-nostdlib",
            "-Wl,-z,defs,--whole-archive", ar, "-Wl,--no-whole-archive", "-o", whole)
        assert defined(whole) == expected, task
        for artifact in (so, ar):
            meta = json.loads(Path(str(artifact) + ".json").read_text())
            assert meta["target"] == triple and meta["modules"] == sorted(needed)
            assert not meta["platforms"] and meta["window_state_bytes"] == 0
        if arch == "riscv64":
            attrs = run("llvm-readelf", "-A", so)
            assert "_v1p" not in attrs and "_zve" not in attrs, (task, attrs)
        return task, so.stat().st_size


def main():
    ap = argparse.ArgumentParser(description=__doc__)
    ap.add_argument("--jobs", type=int, default=4)
    args = ap.parse_args()
    assert len(MODULES)==38 and len(exports(MODULES))==43
    with ThreadPoolExecutor(args.jobs) as pool:
        for (arch, name), size in pool.map(case, ((a, n) for a in ARCHES for n in MODULES)):
            print(arch, name, size, flush=True)
    print("114/114 singleton module configurations, archive members, full archive linkage, exports and dependencies PASS")


if __name__ == "__main__":
    main()
