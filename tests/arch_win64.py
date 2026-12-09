"""Cross-check the actual Win64 CLI outputs with LLVM, without running PE code."""
import json
import os
from pathlib import Path
import re
import subprocess as sp
import sys
import tempfile

ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT))
from tools.modules import MODULES, EXTENSIONS, exports, sources
from tools.platforms import libraries, symbols

TRIPLE = "x86_64-w64-mingw32"
ENV = dict(os.environ, LC_ALL="C", CC="clang", AR="llvm-ar", SIZE="llvm-size")
IMPORTS = {
    "dwmapi": ["DwmIsCompositionEnabled", "DwmExtendFrameIntoClientArea", "DwmSetWindowAttribute"],
    "user32": ["SystemParametersInfoW"],
    "advapi32": ["RegGetValueW"],
}


def read(*args):
    return sp.check_output(args, cwd=ROOT, env=ENV, text=True)


def build(out, kind, *args, error=None):
    cmd = [sys.executable, "build.py", kind, "--target-triple", TRIPLE, "--output", out, *args]
    p = sp.run(cmd, cwd=ROOT, env=ENV, text=True, capture_output=True)
    if error is not None:
        assert p.returncode != 0 and error in p.stderr and "Traceback" not in p.stderr, p.stderr
    else:
        assert p.returncode == 0, p.stderr


def verify(out, modules, *args, adapter=False):
    adapters = ["win32"] if adapter else []
    wanted = set(exports(modules) + symbols(adapters))
    for kind in ("static", "lib"):
        build(out, kind, *args)
    dll = out / "aui.dll"
    archive = out / "libaui.a"
    imports = out / "libaui.dll.a"
    deps = {name + ".dll" for name in IMPORTS} if adapter else set()
    members = {Path(s).stem + ".o" for s in sources(modules) + adapters}
    assert sorted(read("llvm-ar", "t", archive).splitlines()) == sorted(members)
    for path in (dll, archive):
        metadata = json.loads(Path(str(path) + ".json").read_text())
        assert metadata["target"] == TRIPLE and metadata["bytes"] == path.stat().st_size
        assert metadata["file"] == path.name and set(metadata["modules"]) == modules
        assert metadata["platforms"] == adapters
        assert set(metadata["extensions"]) == modules & EXTENSIONS.keys()
        assert {s + ".o" for s in metadata["objects"]} == members
        assert set(metadata["needed"]) == (deps if path == dll else set())
        assert metadata["link_flags"] == (libraries(adapters) if path == archive else [])
        info = read("llvm-readobj", "--file-headers", path)
        assert info.count("Machine: IMAGE_FILE_MACHINE_AMD64") == (len(members) if path == archive else 1)
    assert "AddressOfEntryPoint: 0x0\n" in read("llvm-readobj", "--file-headers", dll)
    for option, expected in (("--coff-exports", wanted), ("--coff-imports", deps)):
        names = re.findall(r"^  Name: (\S+)$", read("llvm-readobj", option, dll), re.M)
        assert sorted(names) == sorted(expected), (option, names, expected)
    for path in (archive, imports):
        names = re.findall(r"^\S+ T (aui_\w+)$", read("llvm-nm", "-g", "--defined-only", path), re.M)
        assert sorted(names) == sorted(wanted), (path, set(names) ^ wanted)
    linkmap = (out / "aui.dll.map").read_text()
    assert all(name in linkmap for name in wanted)
    assert set((out / "aui.def").read_text().split()[3:]) == wanted
    print(f"{out.name}: {dll.stat().st_size} B, {len(wanted)} exports, {len(members)} COFF objects, "
          f"{len(deps)} imports, entry point 0", flush=True)


def main():
    with tempfile.TemporaryDirectory() as folder:
        tmp = Path(folder) / "PE with spaces"
        core = set(MODULES)
        p7 = set(json.loads((ROOT / "profiles/interaction.json").read_text())["extensions"])
        verify(tmp / "v1", core, "--manifest", "profiles/raster.json", "--full")
        interaction = tmp / "interaction"
        verify(interaction, p7 | {"route", "edit", "imeEdit", "scroll"},
               "--manifest", "profiles/interaction.json")
        verify(tmp / "all", core | EXTENSIONS.keys(), "--manifest", "profiles/all-extensions.json")

        # Missing import libs and a failed budget must not overwrite an old
        # .def, import archive or target header from a previous profile.
        frozen = {f.name: f.read_bytes() for f in interaction.iterdir()}
        build(interaction, "lib", "--manifest", "profiles/win32.json", error="--sysroot")
        build(interaction, "lib", "--manifest", "profiles/step.json", "--budget", "1",
              error="exceeds")
        sysroot = tmp / "sdk"
        libs = sysroot / "usr" / TRIPLE / "lib"
        libs.mkdir(parents=True)
        opts = ("--manifest", "profiles/win32.json", "--sysroot", sysroot)
        build(interaction, "lib", *opts, error="libdwmapi.a")
        assert frozen == {f.name: f.read_bytes() for f in interaction.iterdir()}

        # Only import declarations are required to cross-link the adapter.
        # Exercise both .lib and GNU lib*.a naming in a private synthetic SDK.
        for name, functions in IMPORTS.items():
            definition = libs / (name + ".def")
            definition.write_text(f"LIBRARY {name}.dll\nEXPORTS\n" + "\n".join(functions) + "\n")
            lib = libs / (name + ".lib" if name == "dwmapi" else f"lib{name}.a")
            read("llvm-dlltool", "-m", "i386:x86-64", "-d", definition, "-l", lib)
        verify(tmp / "win32", set(), *opts, adapter=True)
    print("Win64 CLI cross-link checks OK. No execution on Windows.")


if __name__ == "__main__":
    main()
