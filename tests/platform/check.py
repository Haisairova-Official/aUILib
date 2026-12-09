"""Build isolated adapters and run ABI fixtures on Linux. No desktop needed."""
from pathlib import Path
import os
import shutil
import subprocess as sp
import sys
from tempfile import TemporaryDirectory

base = Path(__file__).resolve().parent
root = base.parents[1]
sys.path.insert(0, str(root))
from tools.platforms import ADAPTERS, symbols


def run(*args):
    sp.run(args, check=True, cwd=root)


def read(*args):
    return sp.check_output(args, text=True, cwd=root)


def pe_test(tmp):
    # Check actual Win64 COFF assembly, imports and exports without a Windows SDK.
    dlls = {"dwmapi": ["DwmIsCompositionEnabled", "DwmExtendFrameIntoClientArea",
                       "DwmSetWindowAttribute"],
            "user32": ["SystemParametersInfoW"], "advapi32": ["RegGetValueW"]}
    imports = []
    for name, funcs in dlls.items():
        definition = tmp / (name + ".def")
        definition.write_text(f"LIBRARY {name}.dll\nEXPORTS\n" + "\n".join(funcs) + "\n")
        lib = tmp / (name + ".lib")
        run("llvm-dlltool", "-m", "i386:x86-64", "-d", definition, "-l", lib)
        imports.append(lib)
    obj, dll = tmp / "win32.obj", tmp / "aui.dll"
    run("clang", "--target=x86_64-w64-windows-gnu", "-c", "src/platform/win32.S", "-o", obj)
    run("lld-link", "/dll", "/noentry", "/nodefaultlib", "/out:" + str(dll),
        *["/export:" + name for name in symbols(["win32"])], obj, *imports)
    report = read("llvm-readobj", "--coff-imports", "--coff-exports", dll)
    for name in symbols(["win32"]) + sum(dlls.values(), []):
        assert name in report, name
    print("Win64 PE import and export inspection OK (cross-link only)")


with TemporaryDirectory() as folder:
    tmp = Path(folder)
    for name in ("wayland","x11","win32"):
        app = tmp / name
        run(os.environ.get("CC", "gcc"), "-Wall", "-Wextra", "-Werror", "-O2",
            "-Iinclude", base / (name + ".c"), "src/platform/" + name + ".S", "-o", app)
        run(app)
    for name in ("wayland", "x11"):
        out = tmp / (name + "-lib")
        flags = ["--manifest", "profiles/" + name + ".json", "--output", out]
        for target in ("lib", "static"):
            run(sys.executable, "build.py", target, *flags)
        lib = out / "libaui.so"
        actual = {line.split()[-1] for line in read("nm", "-D", "--defined-only", lib).splitlines()}
        assert actual == set(symbols([name])), actual
        deps = read("readelf", "-d", lib)
        assert ("libwayland-client.so" in deps) == (name == "wayland")
        assert ("libX11.so" in deps) == ("libXrender.so" in deps) == (name == "x11")
        assert "TEXTREL" not in deps
        assert read("ar", "t", out / "libaui.a").split() == [name + ".o"]
    if all(shutil.which(t) for t in ("clang", "llvm-dlltool", "lld-link", "llvm-readobj")):
        pe_test(tmp)
    else:
        print("Skipped optional PE cross-link check (LLVM tools missing)")
