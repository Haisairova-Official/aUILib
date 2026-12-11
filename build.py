"""Build a single native or cross-compiled aUILib target. Standard library only."""
import argparse
import os
from pathlib import Path
import shlex
import shutil
import subprocess as sp
import sys
from tempfile import TemporaryDirectory

from tools.footprint import report, RELEASE_LIMIT, enforce_release_budget
from tools import targets
from tools.manifest import generate, library_sources
from tools.platforms import PUBLIC, libraries, symbols
from tools.modules import DEMO, EXTENSIONS, exports

CALLER = Path.cwd()
ROOT = Path(__file__).resolve().parent
os.chdir(ROOT)
parser = argparse.ArgumentParser(description=__doc__)
parser.add_argument("target", choices=["lib", "static", "test", "demo", "all"], nargs="?", default="all")
parser.add_argument("--smoke", action="store_true", help="Render a frame (requires DISPLAY on Linux)")
parser.add_argument("--probe", action="store_true", help="Check the native backdrop API in this session")
parser.add_argument("--manifest", type=Path, help="application auimanifest.json")
parser.add_argument("--full", action="store_true", help="enable all core modules, keep explicit adapter selection")
parser.add_argument("--output", type=Path, help="separate output directory for an application")
parser.add_argument("--compact", action="store_true", help="Linux: use LLD to reduce ELF padding")
parser.add_argument("--platform", action="append", choices=[*PUBLIC, "none"],
                    help="override manifest adapters, repeat to combine Linux backends")
parser.add_argument("--budget",type=int,help="hard limit in bytes for the selected file")
parser.add_argument("--target-triple", help="target CPU, OS and ABI (default: native)")
parser.add_argument("--sysroot", type=Path, help="target system headers and libraries")
parser.add_argument("--app-asm", type=Path, help="link a separate handwritten .S application into an Android shared object")
args = parser.parse_args()
try:
    triple = targets.normalize(args.target_triple)
    driver, use_llvm = targets.toolchain(triple, (CALLER / args.sysroot).resolve() if args.sysroot else None)
except ValueError as exc:
    parser.error(str(exc))
cross = triple != targets.host()
win = triple.endswith("-mingw32")
if triple in targets.APPLE and args.target != "static":
    parser.error("iOS supports static archives only. Link with the matching Apple SDK.")
if args.app_asm and (triple != targets.ANDROID or args.target != "lib" or
                     args.app_asm.suffix != ".S" or not (CALLER / args.app_asm).is_file()):
    parser.error("--app-asm requires an existing .S source and the Android lib target")
if cross and (args.target not in ("lib", "static") or args.probe or args.smoke):
    parser.error("cross builds support lib or static only. Run tests under the target loader.")
folder = {"x86_64-linux-gnu": "linux-x64", "x86_64-w64-mingw32": "windows-x64"}.get(triple, triple)
output = (CALLER / args.output).resolve() if args.output else Path("build") / folder
exe = ".exe" if win else ""
lib = output / ("aui.dll" if win else "libaui.so")
demo = output / ("MaterialStudio" + exe)
flags = ["-std=c11", "-Os", "-Wall", "-Wextra", "-Werror", "-Iinclude", "-s"]
link = [f"-L{output}", "-laui"] + ([] if win else ["-Wl,-rpath,$ORIGIN"])
if args.budget is not None and args.budget < 1:
    parser.error("--budget must be positive")
if args.target != "static" and args.budget is not None and args.budget > RELEASE_LIMIT:
    parser.error(f"--budget cannot exceed the {RELEASE_LIMIT} byte release limit")
if args.compact:
    if win or args.target == "static" or not shutil.which("ld.lld"):
        parser.error("--compact requires Linux, ld.lld and a dynamic target")
    flags += ["-fuse-ld=lld", "-Wl,--icf=safe"]
try:
    output_lock = targets.lock_output(output, triple)
except ValueError as exc:
    parser.error(str(exc))
source = CALLER / args.manifest if args.manifest else CALLER / "auimanifest.json"
if not args.manifest and not source.exists():
    source = ROOT / "auimanifest.json"
settings = output / "auimanifest.inc"
staging = TemporaryDirectory(dir=output)
candidate = Path(staging.name) / settings.name
demo_requested = args.target in ("demo", "all") or args.smoke or args.probe
native = []
enabled = generate(source, candidate, args.full, platforms=args.platform,
                   demo=demo_requested, selected=native, target=triple)
print("Target:", triple, flush=True)
print("Platforms:", ", ".join(native) or "none", flush=True)
if demo_requested and DEMO - enabled:
    parser.error("Material Studio requires modules: " + ", ".join(sorted(DEMO - enabled)))
print("Modules:", ", ".join(sorted(enabled)) or "none", flush=True)

# A demo is one release: keep its library, settings and executable together
# until linking, the combined budget and any requested checks have succeeded.
if demo_requested:
    release_output = output
    output = Path(staging.name) / "release"
    output.mkdir()
    lib = output / lib.name
    demo = output / demo.name
    settings = output / settings.name
    link[0] = f"-L{output}"

def run(*cmd):
    sp.run(cmd, check=True)

def inputs(selected, adapters):
    paths = [Path("src") / name for name in library_sources(selected, adapters, triple)]
    missing = [str(p) for p in paths if not p.is_file()]
    if missing:
        parser.error("missing assembly sources: " + ", ".join(missing))
    return paths

def assemble(objects, header, tmp):
    members = []
    for asm in objects:
        member = Path(tmp) / (asm.stem + ".o")
        run(*driver, "-c", "-fPIC", "-include", header, asm, "-o", member)
        try:
            targets.check_object(member, triple)
        except ValueError as exc:
            parser.error(str(exc))
        members.append(member)
    return members

def win64_imports(adapters):
    """Locate only the selected import libraries in an explicit cross sysroot."""
    flags = libraries(adapters)
    if not flags:
        return []
    if not args.sysroot:
        parser.error("Win64 Clang adapters require --sysroot with import libraries: " +
                     ", ".join(flag[2:] for flag in flags))
    root = (CALLER / args.sysroot).resolve()
    dirs = [root / prefix / "lib" for prefix in
            ("", triple, "usr", "usr/" + triple, "mingw64")]
    imports = []
    for flag in flags:
        name = flag[2:]
        files = (d / f for d in dirs for f in (f"lib{name}.a", f"{name}.lib"))
        path = next((p for p in files if p.is_file()), None)
        if path is None:
            parser.error(f"missing Win64 import library lib{name}.a or {name}.lib in --sysroot {root}")
        imports.append(path)
    return imports

def build_library(directory, selected, header, adapters=()):
    objects = inputs(selected, adapters)
    if args.app_asm:
        if "android" not in adapters or args.app_asm.stem in {obj.stem for obj in objects}:
            parser.error("--app-asm needs the android adapter and a unique object name")
        objects.append((CALLER / args.app_asm).resolve())
    with TemporaryDirectory(dir=directory) as tmp:
        members = assemble(objects, header, tmp)
        dest = Path(tmp) / lib.name
        if win:
            definition = Path(tmp) / "aui.def"
            implib = Path(tmp) / "libaui.dll.a"
            definition.write_text("LIBRARY aui.dll\nEXPORTS\n    " +
                                  "\n    ".join(exports(selected) + symbols(adapters)) + "\n", encoding="ascii")
        if win and use_llvm:
            # The MinGW driver treats --entry,0 as a symbol named "0". Link
            # the COFF objects directly so the DLL has no CRT startup stub.
            if not shutil.which("lld-link"):
                parser.error("Win64 Clang cross-linking requires lld-link")
            run("lld-link", "/dll", "/noentry", "/nodefaultlib", "/machine:x64",
                "/timestamp:0", f"/def:{definition}", f"/out:{dest}", f"/implib:{implib}",
                f"/map:{dest}.map", *members, *win64_imports(adapters))
        else:
            if win:
                opts = ["-Wl,--entry,0,--no-insert-timestamp",
                        f"-Wl,--out-implib,{implib}", definition]
            else:
                opts = ["-Wl,-Bsymbolic-functions,-z,defs,-z,noexecstack,-z,noseparate-code,-soname,libaui.so"]
            if triple == targets.ANDROID:
                opts += ["-Wl,-z,max-page-size=16384,-z,common-page-size=16384,-z,now,-z,relro"]
            if args.compact or use_llvm:
                opts += ["-fuse-ld=lld"]
            if args.compact:
                opts += ["-Wl,--icf=safe"]
            opts.extend(["-Xlinker", "-Map", "-Xlinker", str(dest) + ".map"])
            run(*driver, "-shared", "-nostdlib", "-s", *members, *opts, *libraries(adapters), "-o", dest)
        if directory == output:
            # v1 core keeps its 16 KiB ceiling. Explicit extension builds
            # have their own profile and never change the legacy core set.
            extensions = EXTENSIONS.keys() & selected
            if not adapters and not extensions:
                limit = 16384
            elif args.full or (extensions and extensions == EXTENSIONS.keys()):
                limit = RELEASE_LIMIT
            else:
                limit = 65536
            limit = args.budget or limit
            report(dest, members, selected, adapters, limit, args.compact or args.budget is not None,
                   win, triple, use_llvm)
            Path(str(dest) + ".json").replace(directory / (lib.name + ".json"))
        if win:
            definition.replace(directory / definition.name)
            implib.replace(directory / implib.name)
        Path(str(dest) + ".map").replace(directory / (lib.name + ".map"))
        dest.replace(directory / lib.name)
        if directory == output:
            print(f"Report: {lib}.json")

if args.target == "static":
    if args.smoke or args.probe:
        parser.error("--smoke and --probe need the demo target")
    # Recreate the archive rather than updating an old member list.
    archive = output / "libaui.a"
    with TemporaryDirectory(dir=output) as tmp:
        members = assemble(inputs(enabled, native), candidate, tmp)
        fresh = Path(tmp) / archive.name
        archiver = "llvm-ar" if use_llvm else "ar"
        if triple in targets.APPLE and sys.platform == "darwin" and not shutil.which(archiver):
            archiver = "ar"
        run(os.environ.get("AR", archiver), "rcs", fresh, *members)
        report(fresh, members, enabled, native, args.budget, True, win, triple, use_llvm)
        Path(str(fresh) + ".json").replace(output / (archive.name + ".json"))
        fresh.replace(archive)
        targets.publish_settings(output_lock, triple, candidate, settings)
        print(f"Report: {archive}.json")
    staging.cleanup()
    gc = "-dead_strip" if triple in targets.APPLE else "--gc-sections"
    print(f"{archive}: {len(members)} objects. Link with -Wl,{gc}.")
    if native:
        print("Link after archive:", *libraries(native))
    sys.exit(0)

build_library(output, enabled, candidate, native)
if demo_requested:
    shutil.copyfile(candidate, settings)
else:
    targets.publish_settings(output_lock, triple, candidate, settings)
    staging.cleanup()
size = lib.stat().st_size
print(f"{lib}: {size:,} bytes", flush=True)

if args.target in ("test", "all"):
    # Full regression fixtures never change the selected release library.
    fixtures = output / "tests"
    fixtures.mkdir(exist_ok=True)
    header = fixtures / "auimanifest.inc"
    build_library(fixtures, generate(source, header, True, platforms=args.platform, target=triple), header)
    test_link = [f"-L{fixtures}", *link[1:]]
    for file in sorted(Path("tests").glob("*.c")):
        program = fixtures / ("test-" + file.stem + exe)
        sources = [file] + (["examples/demo.c"] if file.stem == "caption" else [])
        run(*driver, *flags, *sources, *test_link, "-lm", "-o", program)
        run(program)

if demo_requested:
    hosts = ["examples/windows.c"]
    extra = ["-mwindows", "-lgdi32", "-luser32", "-lshell32", "-ldwmapi", "-ladvapi32"]
    if not win:
        hosts = ["examples/linux_main.c"]
        packages = ["cairo"]
        if "x11" in native:
            hosts.append("examples/linux.c")
            packages += ["x11", "xrender"]
        if "wayland" in native:
            hosts += ["examples/wayland.c", "examples/tiling.c"]
            packages += ["wayland-client", "wayland-cursor"]
            protocols = Path(sp.check_output(["pkg-config", "--variable=pkgdatadir",
                                              "wayland-protocols"], text=True).strip())
            for xml in ("stable/xdg-shell/xdg-shell.xml", "stable/viewporter/viewporter.xml",
                        "staging/fractional-scale/fractional-scale-v1.xml"):
                name = Path(xml).stem
                for option, ext in (("client-header", ".h"), ("private-code", ".c")):
                    run("wayland-scanner", option, protocols / xml, output / (name + ext))
                hosts.append(output / (name + ".c"))
        extra = [f"-I{output}", "-include", settings, "-fno-math-errno",
                 "-ffunction-sections", "-fdata-sections", "-Wl,--gc-sections"]
        extra += shlex.split(sp.check_output(["pkg-config", "--cflags", "--libs", *packages], text=True))
    with TemporaryDirectory(dir=output) as tmp:
        candidate_demo = Path(tmp) / demo.name
        run(*driver, *flags, "examples/demo.c", *hosts, *link, *extra, "-lm", "-o", candidate_demo)
        enforce_release_budget(size + candidate_demo.stat().st_size)
        candidate_demo.replace(demo)
    print(f"{demo}: {demo.stat().st_size:,} bytes", flush=True)
    total = size + demo.stat().st_size
    print(f"Library + demo: {total:,} / 100,000 bytes", flush=True)
    if args.smoke:
        run(demo, "--smoke")
        print("Demo frame OK.")
    if args.probe:
        result = sp.run([demo, "--probe"]).returncode
        if result not in (0, 3):
            sys.exit(f"Could not probe the native window system (exit {result}).")
        api = "DWM Desktop Acrylic" if win else "Linux compositor blur"
        print(f"{api}: {'API accepted / advertised' if not result else 'not detected'}.")
    for artifact in output.iterdir():
        if artifact == settings:
            continue
        dest = release_output / artifact.name
        if artifact.is_dir():
            shutil.copytree(artifact, dest, dirs_exist_ok=True)
        else:
            artifact.replace(dest)
    targets.publish_settings(output_lock, triple, settings, release_output / settings.name)
    staging.cleanup()
    print(f"Published: {release_output / demo.name}", flush=True)
