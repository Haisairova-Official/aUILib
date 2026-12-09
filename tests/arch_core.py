"""P6 cross-CPU behavior. Execute native or QEMU clients, never a host fallback."""
import argparse
import hashlib
import json
import os
from pathlib import Path
import platform
import subprocess as sp
import sys
from tempfile import TemporaryDirectory

ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT))
from tools.modules import MODULES, exports, sources

ARCHES = ("x86_64", "aarch64", "riscv64")
HOST = platform.machine().lower()
ENV = {k:v for k,v in os.environ.items() if k not in
       ("CC", "AR", "NM", "SIZE", "LD_LIBRARY_PATH", "PYTHONHOME", "PYTHONPATH")}


def run(*args, env=ENV, **kw):
    return sp.check_output(args, cwd=ROOT, env=env, timeout=120, **kw)


def test_arch(arch, dest, sysroots, reference):
    triple = arch + "-linux-gnu"
    cc = ["--target=" + triple, "-Iinclude", "-O2", "-fuse-ld=lld", "-Wall", "-Wextra"]
    opts = ["--target-triple", triple, "--manifest", "profiles/raster.json", "--full",
            "--output", dest]
    runner = []
    so, ar = dest/"libaui.so", dest/"libaui.a"
    python = [sys.executable, "-BS"]
    pyenv = dict(ENV, PYTHONPATH=str(ROOT/"bindings/python"), AUILIB_PATH=str(so))
    if arch != HOST:
        sysroot = sysroots / triple
        if not (sysroot/"usr/bin/python3.13").is_file():
            raise SystemExit(f"missing {triple} clients. See tests/arch/README.md (--clients)")
        opts.extend(["--sysroot", sysroot])
        cc.append("--sysroot=" + str(sysroot))
        runner = ["qemu-" + arch, "-L", sysroot]
        # Restrict RV64 to the scalar ISA even on hosts where QEMU enables V.
        if arch == "riscv64":
            runner += ["-cpu", "rv64,v=false"]
        python = [*runner, "-E", "PYTHONHOME=" + str(sysroot/"usr"),
                  sysroot/"usr/bin/python3.13", "-BS"]
    print(f"{triple}: {runner[0] if runner else 'native'}", flush=True)
    run(sys.executable, "build.py", "lib", "--compact", *opts)
    run(sys.executable, "build.py", "static", *opts)
    meta = json.loads((dest / "libaui.so.json").read_text())
    assert meta["bytes"] == so.stat().st_size <= 16384
    assert not meta["needed"] and len(meta["modules"]) == 38
    assert sorted(run("llvm-nm","-D","--defined-only","-j",so).decode().split()) == exports(MODULES)
    assert not run("llvm-nm","-D","-u","-j",so).strip()
    assert b"NEEDED" not in run("llvm-readelf","-d",so)
    assert run("llvm-ar","t",ar).decode().split() == [s+".o" for s in sources(MODULES)]
    print(f"  {so.stat().st_size} bytes, 38 modules, 43 exports, no shared dependencies", flush=True)
    link = ["-L" + str(dest), "-laui", "-Wl,-rpath,$ORIGIN", "-lm"]

    def client(name, files, *, cpp=False, extra=()):
        exe = dest/name
        driver = "clang++" if cpp else "clang"
        run(driver, *cc, "-std=c++17" if cpp else "-std=c11", *files, *extra, *link, "-o", exe)
        return run(*runner, exe)

    # Static garbage collection must also discard unrelated functions inside edit.o.
    exe = dest/"only"
    src = dest/"only.c"
    src.write_text('#include "aui_edit.h"\nint main(void) { char b[8]; AuiEdit e; '
                   'return !aui_edit_init(&e,b,8); }\n')
    run("clang", *cc, src, ar, "-Wl,--gc-sections", "-o", exe)
    names = [s for s in run("llvm-nm", "--defined-only", "-j", exe).decode().split()
             if s.startswith("aui_")]
    assert names == ["aui_edit_init"], names
    run(*runner, exe)
    print("  static GC retained only aui_edit_init", flush=True)
    for file in sorted((ROOT/"tests").glob("*.c")):
        extra = ["examples/demo.c"] if file.stem == "caption" else []
        client(file.stem, [file, *extra])
        print(f"  {file.stem} PASS", flush=True)
    for short in ("control", "pixel", "edit", "layout"):
        test = short + "_vectors"
        buf = client(test, [f"tests/arch/{test}.c"])
        assert buf
        if short in reference:
            assert reference[short] == buf, (arch, short, "first byte", next(
                (i for i,(x,y) in enumerate(zip(reference[short],buf)) if x!=y),
                min(len(buf),len(reference[short]))))
        else:
            reference[short] = buf
        print(f"  {short} {len(buf)} bytes {hashlib.sha256(buf).hexdigest()}", flush=True)
    result = client("abi", ["tests/arch/abi.c", f"tests/arch/abi-{arch}.S"])
    print("  ", result.decode().strip(), flush=True)
    for label, result in [
        ("C",client("c-client", ["bindings/c/example.c"])),
        ("C++",client("cpp-client", ["bindings/cpp/example.cpp"], cpp=True)),
        ("Python",run(*python, "bindings/python/example.py", env=pyenv)),
    ]:
        assert result.strip() == b"e46c560f", (arch, label, result)
        print(f"  {label} {result.decode().strip()} PASS", flush=True)


def main():
    ap = argparse.ArgumentParser(description=__doc__)
    ap.add_argument("--sysroots", type=Path, default=os.getenv("AUI_SYSROOTS"))
    ap.add_argument("--native", action="store_true", help="only execute the current CPU (no emulator)")
    args = ap.parse_args()
    if not args.native and not args.sysroots:
        ap.error("set --sysroots or AUI_SYSROOTS")
    if HOST not in ARCHES:
        ap.error("unsupported native CPU")
    reference = {}
    with TemporaryDirectory() as folder:
        for arch in (HOST,) if args.native else ARCHES:
            test_arch(arch, Path(folder)/arch, args.sysroots and args.sysroots.resolve(), reference)
    if args.native:
        print("Native-only pass. Cross-CPU comparison requires the full matrix.")
    else:
        print("3/3 full libraries, ABI, static GC, C/C++/Python and identical differential vectors PASS")


if __name__ == "__main__":
    main()
