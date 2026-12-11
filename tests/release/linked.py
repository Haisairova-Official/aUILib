"""Measure shipping Linux ELF files including the host. Run from the repository root."""
import argparse
import hashlib
import json
from pathlib import Path
import re
import shlex
import subprocess as sp
import sys


def run(*args):
    return sp.check_output(args, text=True)


def describe(path):
    sizes = dict(re.findall(r"^([.]\S+)\s+(\d+)\s+", run("llvm-size", "-A", path), re.M))
    return {
        "bytes": path.stat().st_size,
        "sha256": hashlib.sha256(path.read_bytes()).hexdigest(),
        "sections": {name: int(sizes.get(name, 0)) for name in (".text", ".rodata", ".data", ".bss")},
        "needed": sorted(re.findall(r"Shared library: \[(.*?)\]", run("llvm-readelf", "-d", path))),
    }


def build(root, triple, sysroots):
    root.mkdir(parents=True, exist_ok=True)
    cross = not triple.startswith("x86_64")
    cc = ["cc"]
    args = []
    if cross:
        sysroot = (sysroots / triple).resolve(strict=True)
        args = ["--sysroot", sysroot]
        cc = ["clang", "--target=" + triple, "--sysroot=" + str(sysroot)]
        # These clients call Pango, which includes the architecture-neutral
        # HarfBuzz public types. They never link a host shared library.
        inc = sysroot / "usr/include"
        hb = inc / "harfbuzz"
        if not hb.is_dir():
            hb = Path(run("pkg-config", "--variable=includedir", "harfbuzz").strip()) / "harfbuzz"
        cc += ["-I" + str(d) for d in (
            inc / "pango-1.0", inc / "cairo", inc / "glib-2.0",
            sysroot / "usr/lib" / triple / "glib-2.0/include", hb)]
        libs = ["-lpangocairo-1.0", "-lpango-1.0", "-lgobject-2.0", "-lglib-2.0",
                "-lcairo", "-lwayland-client", "-lxkbcommon"]
    else:
        libs = shlex.split(run("pkg-config", "--cflags", "--libs", "pangocairo", "wayland-client", "xkbcommon"))
    cc += ["-Os", "-fno-asynchronous-unwind-tables", "-fuse-ld=lld", "-std=c11", "-Wall", "-Wextra", "-Werror",
           "-ffunction-sections", "-fdata-sections", "-Iinclude"]
    flags = ["-Wl,--as-needed,--gc-sections,--icf=safe,-z,noseparate-code", "-s", *libs, "-ldl"]
    result = {}
    for name in ("empty", "form-linux", "form-portal", "form"):
        directory = root / name
        directory.mkdir(exist_ok=True)
        exe = directory / "example"
        if name == "empty":
            source = root / "empty.c"
            source.write_text("int main(void){return 0;}\n")
            run(*cc, source, *flags, "-o", exe)
        else:
            profile = "tea-preview" if name == "form" else name
            run(sys.executable, "build.py", "static", "--target-triple", triple, *args,
                "--manifest", f"profiles/{profile}.json", "--output", directory)
            run(*cc, "-include", directory / "auimanifest.inc", "examples/form/form.c",
                "examples/form/linux.c", directory / "libaui.a", *flags, "-o", exe)
        data = describe(exe)
        if name != "empty":
            data["window_state"] = json.loads((directory / "libaui.a.json").read_text())["window_state_bytes"]
            data["delta_vs_empty"] = data["bytes"] - result["empty"]["bytes"]
            assert data["needed"] and not any(
                s.startswith(("libaui", "libgtk", "libQt", "libSDL", "libsystemd", "libdbus"))
                for s in data["needed"])
            assert data["bytes"] <= 100_000
            assert (b"org.freedesktop.portal.FileChooser" in exe.read_bytes()) == (name != "form-linux")
            assert (b"g_thread_try_new" in exe.read_bytes()) == (name == "form")
        result[name] = data
        print(triple, name, data["bytes"], data.get("delta_vs_empty", 0), data["sections"], flush=True)
    return result


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--output", type=Path, required=True)
    parser.add_argument("--sysroots", type=Path)
    parser.add_argument("--compare", type=Path)
    args = parser.parse_args()
    triples = ["x86_64-linux-gnu"]
    if args.sysroots:
        triples.extend(("aarch64-linux-gnu", "riscv64-linux-gnu"))
    reports = {t: build(args.output / t, t, args.sysroots) for t in triples}
    (args.output / "linked.json").write_text(json.dumps(reports, indent=2) + "\n")
    if args.compare:
        assert json.loads(args.compare.read_text()) == reports, "Linux executable mismatch"
        print("Linux linked applications match byte for byte")
