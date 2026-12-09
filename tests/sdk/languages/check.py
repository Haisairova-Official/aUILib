"""Rebuild Rust, Python and Mono form consumers from an unpacked Linux SDK."""
import argparse
import json
import os
from pathlib import Path
import re
import select
import shutil
import statistics
import subprocess as sp
import sys
import tempfile
import time

HERE = Path(__file__).resolve().parent
EXPECTED = b"2 10 20 212 32 230 20 80 32 10 60 212 32 230 60 80 32 10 1 11 3 9 -45\n"


def tool(name):
    path = shutil.which(name)
    if not path:
        raise SystemExit(f"Missing tool: {name}")
    return path


def mono_tools(prefix):
    if not prefix:
        return [tool("mono")], [tool("mcs")]
    root = Path(prefix).resolve()
    # A locally extracted Mono needs its own runtime config for System.Native.
    # This is the stock host config, with no aUILib mappings or search paths.
    host = [root / "bin/mono-sgen", "--config", root.parent / "etc/mono/config"]
    return host, [*host, root / "lib/mono/4.5/mcs.exe"]


def build(dev, apps, compiler):
    sdk = dev / "relocated sdk"
    bindings = sdk / "bindings"
    env = {"PATH": os.defpath, "HOME": str(dev), "LC_ALL": "C"}

    def run(*args):
        return sp.check_output(args, env=env, cwd=dev, text=True, timeout=120)

    rust = apps / "rust/form"
    rustc = [tool("rustc"), "--edition=2021", "-C", "opt-level=z", "-C", "panic=abort"]
    run(*rustc, "--crate-name=auilib", "--crate-type=rlib", "-L", f"native={sdk / 'lib'}",
        "-l", "static=aui", bindings / "rust/src/lib.rs", "-o", "libauilib.rlib")
    run(*rustc, "--extern", "auilib=libauilib.rlib", "-C", "lto=yes", "form.rs", "-o", rust)
    names = set(re.findall(r"\b(aui_\w+)$", run("nm", "-g", "--defined-only", rust), re.M))
    dynamic = run("readelf", "-dW", rust)
    if names != {"aui_flex", "aui_virtual_list"} or re.search("libaui|RPATH|RUNPATH", dynamic):
        raise RuntimeError(f"unexpected Rust linkage: {names}, {dynamic}")
    run("strip", "--strip-all", rust)

    run(*compiler, "-unsafe", "-optimize+", "-out:" + str(apps / "mono/Form.exe"),
        bindings / "csharp/Aui.cs", "Form.cs")
    package = apps / "python/auilib"
    package.mkdir()
    for name in ("__init__.py", "raw.py"):
        shutil.copyfile(bindings / "python/auilib" / name, package / name)
    shutil.copyfile(dev / "form.py", apps / "python/form.py")
    for name in ("mono", "python"):
        shutil.copyfile(sdk / "lib/libaui.so", apps / name / "libaui.so")
    return {"rust": run(*rustc[:1], "--version").strip(),
            "python": sys.version.split()[0], "mono": run(*compiler, "--version").strip()}


def probe(command, cwd, private):
    start = time.monotonic_ns()
    with sp.Popen([*command, "--hold"], env={}, cwd=cwd, stdin=sp.PIPE,
                  stdout=sp.PIPE, stderr=sp.PIPE) as proc:
        try:
            if not select.select([proc.stdout], [], [], 15)[0]:
                raise RuntimeError(f"form timed out: {command}")
            line = proc.stdout.readline()
            elapsed = (time.monotonic_ns() - start) / 1e6
            if line != EXPECTED:
                raise RuntimeError(f"wrong vector: {line!r} {proc.communicate(timeout=5)!r}")
            pid = Path("/proc") / str(proc.pid)
            paths = {Path(row.split(None, 5)[5]) for row in
                     (pid / "maps").read_text().splitlines() if "/" in row}
            loaded = {p for p in paths if p.name.startswith("libaui.so")}
            if loaded != ({private} if private else set()):
                raise RuntimeError(f"unexpected libaui mapping: {loaded}")
            pss = next(int(line.split()[1]) for line in (pid / "smaps_rollup").read_text().splitlines()
                       if line.startswith("Pss:"))
            tail, err = proc.communicate(input=b"\n", timeout=5)
            if proc.returncode or tail:
                raise RuntimeError(f"form failed: {proc.returncode} {tail!r} {err!r}")
            return elapsed, pss
        finally:
            if proc.poll() is None:
                proc.kill()


def check(prefix, mono_prefix=None, work=None):
    host, compiler = mono_tools(mono_prefix or os.environ.get("MONO_PREFIX"))
    with tempfile.TemporaryDirectory(prefix="aui forms ", dir=work) as tmp:
        root = Path(tmp).resolve()
        dev = root / "developer"
        apps = dev / "apps"
        for name in ("rust", "python", "mono"):
            (apps / name).mkdir(parents=True)
        shutil.copytree(prefix, dev / "relocated sdk")
        for name in ("form.rs", "form.py", "Form.cs"):
            shutil.copyfile(HERE / name, dev / name)
        versions = build(dev, apps, compiler)
        shipped = apps.rename(root / "shipped apps")
        shutil.rmtree(dev)
        cwd = root / "empty"
        cwd.mkdir()
        commands = {"rust": [shipped / "rust/form"],
                    "python": [sys.executable, "-I", "-S", "-B", shipped / "python/form.py"],
                    "mono": [*host, shipped / "mono/Form.exe"]}
        result = {}
        for name, cmd in commands.items():
            app = shipped / name
            private = app / "libaui.so" if name != "rust" else None
            times, pss = zip(*(probe(cmd, cwd, private) for _ in range(3)))
            files = {str(p.relative_to(app)): p.stat().st_size for p in app.rglob("*") if p.is_file()}
            if private:
                private.unlink()
                negative = sp.run(cmd, cwd=cwd, env={}, capture_output=True, timeout=15)
                if negative.returncode == 0 or negative.stdout:
                    raise RuntimeError(f"{name} accepted a missing private library")
            result[name] = {"host": versions[name], "files": files, "bytes": sum(files.values()),
                            "median_ms": round(statistics.median(times), 3),
                            "median_pss_kib": statistics.median(pss)}
        return result


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("prefix", type=Path, help="unpacked Linux SDK built with profiles/form.json")
    parser.add_argument("--mono-prefix", type=Path, help="optional extracted Mono usr/ directory")
    parser.add_argument("--work", type=Path, help="parent for the disposable test directory")
    parser.add_argument("--json", type=Path, help="also save measurements here")
    args = parser.parse_args()
    data = check(args.prefix.resolve(), args.mono_prefix, args.work)
    text = json.dumps(data, indent=2)
    if args.json:
        args.json.write_text(text + "\n")
    print(text)
