"""Build the native x86-64 library with GCC. No Python dependencies."""
import argparse
import os
from pathlib import Path
import platform
import shlex
import subprocess as sp
import sys

ROOT = Path(__file__).resolve().parent
os.chdir(ROOT)
win = sys.platform == "win32"
if (not win and not sys.platform.startswith("linux")) or platform.machine().lower() not in ("x86_64", "amd64"):
    sys.exit("Supported targets: Windows and Linux on x86-64.")
output = Path("build") / ("windows-x64" if win else "linux-x64")
output.mkdir(exist_ok=True, parents=True)
cc = os.environ.get("CC", "gcc")
exe = ".exe" if win else ""
lib = output / ("aui.dll" if win else "libaui.so")
demo = output / ("MaterialStudio" + exe)
objects = sorted(Path("src").glob("*.S"))
flags = ["-std=c11", "-Os", "-Wall", "-Wextra", "-Werror", "-Iinclude", "-s"]
link = [f"-L{output}", "-laui"] + ([] if win else ["-Wl,-rpath,$ORIGIN"])
parser = argparse.ArgumentParser(description=__doc__)
parser.add_argument("target", choices=["lib", "test", "demo", "all"], nargs="?", default="all")
parser.add_argument("--smoke", action="store_true", help="Render a frame (requires DISPLAY on Linux)")
parser.add_argument("--probe", action="store_true", help="Check the native backdrop API in this session")
args = parser.parse_args()

def run(*cmd):
    sp.run(cmd, check=True)

opts = (["-Wl,--entry,0,--no-insert-timestamp", f"-Wl,--out-implib,{output}/libaui.dll.a", "src/aui.def"]
        if win else ["-Wl,-Bsymbolic-functions,-z,defs,-z,noexecstack,-soname,libaui.so"])
run(cc, "-shared", "-nostdlib", "-s", "-fPIC", *objects, *opts, "-o", lib)
size = lib.stat().st_size
print(f"{lib}: {size:,} / 100,000 bytes", flush=True)
if size > 100_000:
    sys.exit("Release library exceeds 100 KB.")

if args.target in ("test", "all"):
    for file in sorted(Path("tests").glob("*.c")):
        program = output / ("test-" + file.stem + exe)
        sources = [file] + (["examples/demo.c"] if file.stem == "caption" else [])
        run(cc, *flags, *sources, *link, "-lm", "-o", program)
        run(program)

if args.target in ("demo", "all") or args.smoke or args.probe:
    hosts = ["examples/windows.c"]
    extra = ["-mwindows", "-lgdi32", "-luser32", "-lshell32", "-ldwmapi", "-ladvapi32"]
    if not win:
        protocols = Path(sp.check_output(["pkg-config", "--variable=pkgdatadir",
                                            "wayland-protocols"], text=True).strip())
        hosts = ["examples/linux_main.c", "examples/linux.c", "examples/wayland.c", "examples/tiling.c"]
        for xml in ("stable/xdg-shell/xdg-shell.xml", "stable/viewporter/viewporter.xml",
                    "staging/fractional-scale/fractional-scale-v1.xml"):
            name = Path(xml).stem
            for option, ext in (("client-header", ".h"), ("private-code", ".c")):
                run("wayland-scanner", option, protocols / xml, output / (name + ext))
            hosts.append(output / (name + ".c"))
        extra = [f"-I{output}", "-fno-math-errno", "-ffunction-sections", "-fdata-sections", "-Wl,--gc-sections"]
        extra += shlex.split(sp.check_output(
            ["pkg-config", "--cflags", "--libs", "x11", "cairo", "xrender",
             "wayland-client", "wayland-cursor"], text=True))
    run(cc, *flags, "examples/demo.c", *hosts, *link, *extra, "-lm", "-o", demo)
    print(f"{demo}: {demo.stat().st_size:,} bytes", flush=True)
    total = size + demo.stat().st_size
    print(f"Library + demo: {total:,} / 100,000 bytes", flush=True)
    if total > 100_000:
        sys.exit("Release library and demo together exceed 100 KB.")
    if args.smoke:
        run(demo, "--smoke")
        print("Demo frame OK.")
    if args.probe:
        result = sp.run([demo, "--probe"]).returncode
        if result not in (0, 3):
            sys.exit(f"Could not probe the native window system (exit {result}).")
        api = "DWM Desktop Acrylic" if win else "Linux compositor blur"
        print(f"{api}: {'API accepted / advertised' if not result else 'not detected'}.")
