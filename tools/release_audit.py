"""Build and audit the P11 release matrix on a Linux x86-64 host.

python3 tools/release_audit.py --output OUT --sysroots ROOTS --ndk NDK
Run the same command in an unpacked tree with a new OUT and --compare OLD/report.json.
Each build is traced independently. C fixtures are separate consumer builds.
No SDK is downloaded. Apple links use unresolved system imports, Windows uses
the import declarations from tests/arch_win64.py, neither executes a native UI.
"""
import argparse
from collections import Counter
from concurrent.futures import ThreadPoolExecutor
from dataclasses import dataclass
import hashlib
import json
import os
from pathlib import Path
import re
import subprocess as sp
import sys

ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT))
sys.path.insert(0, str(ROOT / "tests"))
from tools import manifest, modules, platforms, targets
from tools.budget import RELEASE_LIMIT
from arch_win64 import IMPORTS

BASE = json.loads((ROOT / "tests/arch-baseline.json").read_text())
LINUX = tuple(t for t in targets.TRIPLES if t.endswith("-linux-gnu"))
WINDOWS = "x86_64-w64-mingw32"
ALL = "profiles/all-extensions.json"
ALL_LINUX = "profiles/all-linux.json"
ENV = {k: v for k, v in os.environ.items() if k not in
       ("CC", "AR", "NM", "SIZE", "LD_LIBRARY_PATH", "PYTHONHOME", "PYTHONPATH",
        "CFLAGS", "LDFLAGS", "LIBRARY_PATH", "CPATH", "C_INCLUDE_PATH")}
ENV.update(LC_ALL="C", SOURCE_DATE_EPOCH="0", ZERO_AR_DATE="1")
# This system library list is deliberately independent from build.py's metadata.
SONAMES = {
    "wlwindow": ["libc.so.6", "libwayland-client.so.0"],
    "wayland": ["libwayland-client.so.0"],
    "wlkeyboard": ["libxkbcommon.so.0"],
    "pangotext": ["libpangocairo-1.0.so.0", "libpango-1.0.so.0", "libgobject-2.0.so.0", "libcairo.so.2"],
    "x11": ["libXrender.so.1", "libX11.so.6"],
    "atspi": ["libgio-2.0.so.0", "libgobject-2.0.so.0", "libglib-2.0.so.0", "libc.so.6"],
    "portalbus": ["libc.so.6"],
    "wlwake": ["libc.so.6"],
    "android": ["libandroid.so", "libc.so"],
    "win32": [name + ".dll" for name in IMPORTS],
}
PAGE = {"x86_64-linux-gnu": 4096, "aarch64-linux-gnu": 65536,
        "riscv64-linux-gnu": 4096, targets.ANDROID: 16384}


def check(value, *details):
    if not value:
        raise RuntimeError("audit failed: " + " ".join(map(str, details)))


def read(*cmd, env=ENV):
    p = sp.run(cmd, env=env, cwd=ROOT, capture_output=True, text=True, timeout=180)
    if p.returncode:
        raise RuntimeError(f"{cmd}\n{p.stdout[-1500:]}\n{p.stderr[-2500:]}")
    return p.stdout.strip()


def digest(path):
    return hashlib.sha256(path.read_bytes()).hexdigest()


@dataclass(frozen=True)
class Profile:
    name: str
    source: str
    options: tuple = ()
    budget: int = RELEASE_LIMIT


def platform_options(names):
    return tuple(a for name in names for a in ("--platform", name))


def matrix(triple):
    """The six original profiles stay immutable, even if a port is missing."""
    supported = platforms.supported(triple).intersection(platforms.PUBLIC)
    skipped = {}
    rows = []
    if triple in LINUX:
        linux = json.loads((ROOT / ALL_LINUX).read_text())["platforms"]
        check(set(linux) == supported, "all-linux.json does not enumerate Linux adapters")
        # There is no X11 implementation on the two non-x86 ports yet.
        if triple != BASE["target"] and not (ROOT / "src/arch" / triple.split("-")[0] / "platform/x11.S").exists():
            supported.remove("x11")
            skipped["complete"] = "frozen profile requires unported x11.S"
        for name, spec in BASE["profiles"].items():
            check(json.loads((ROOT / spec["manifest"]).read_text()) == spec["input"],
                  name, "frozen manifest changed")
            if name not in skipped:
                rows.append(Profile(name, spec["manifest"], tuple(spec["options"]),
                                    min(spec["budget_bytes"], RELEASE_LIMIT)))
        rows.append(Profile("desktop", "profiles/wayland-desktop.json", (), 65536))
        subset = () if len(linux) == len(supported) else platform_options(sorted(supported))
        rows.append(Profile("all-linux", ALL_LINUX, ("--full", *subset)))
    elif triple == targets.ANDROID:
        rows.append(Profile("android-base", "profiles/android-base.json", (), 65536))
    elif triple in targets.APPLE:
        rows.append(Profile("ios", "profiles/ios.json"))
    else:
        rows.append(Profile("core", "profiles/raster.json", ("--full",), 16384))
    rows.append(Profile("all-extensions", ALL))
    rows.append(Profile("maximal", ALL, platform_options(sorted(supported))))
    return rows, skipped


def windows_imports(out):
    libs = out / "imports/lib"
    libs.mkdir(parents=True, exist_ok=True)
    for name, symbols in IMPORTS.items():
        definition = libs / (name + ".def")
        definition.write_text(f"LIBRARY {name}.dll\nEXPORTS\n" + "\n".join(symbols) + "\n")
        read("llvm-dlltool", "-m", "i386:x86-64", "-d", definition, "-l", libs / (name + ".lib"))
    return libs.parent


def verify_inputs(log, expected):
    lines = [s for s in log.read_text().splitlines() if "execve(" in s and s.endswith("= 0")]
    check(not re.search(r'"[^"]+\.(?:c|C|cc|cpp|cxx|m|mm|rs|go)"', "\n".join(lines)),
          log, "non-assembly compiler input")
    paths = []
    for line in lines:
        if '"-c"' not in line or '"-cc1"' in line or '"-cc1as"' in line:
            continue
        sources = re.findall(r'"([^"]+\.S)"', line)
        check(len(sources) == 1 and '"-include"' in line, log, line)
        paths.append((ROOT / sources[0]).resolve().relative_to(ROOT / "src").as_posix())
    check(paths == expected, log, paths, expected)


def section_data(file):
    """Keep .text separate from literal data and ELF notes included by size -B."""
    sections = Counter()
    objects = {}
    member = None
    for row in read("llvm-size", "--format=sysv", "--radix=10", file).splitlines():
        if " (ex " in row:
            member = row.split()[0]
            objects[member] = Counter()
        m = re.match(r"^([._]\S+)\s+(\d+)\s+\d+\s*$", row)
        if m:
            name, size = m[1], int(m[2])
            sections[name] += size
            if member:
                objects[member][name] += size

    def totals(group):
        result = {"text": 0, "rodata": 0, "data": 0, "bss": 0, "relro": 0}
        for key, size in group.items():
            if key.startswith((".text", "__text")):
                result["text"] += size
            elif key.startswith((".rodata", ".rdata", "__const", "__cstring")):
                result["rodata"] += size
            elif key.startswith(".data.rel.ro"):
                result["relro"] += size
            elif key.startswith((".data", "__data")):
                result["data"] += size
            elif key.startswith((".bss", "__bss")):
                result["bss"] += size
        return result
    data = {"bytes": file.stat().st_size, "sha256": digest(file), "sections": dict(sections),
            **totals(sections)}
    if objects:
        data["objects"] = {name: totals(group) for name, group in objects.items()}
    check(data["text"] > 0, "no executable section", file)
    return data


def exports_and_deps(path, triple, expected, platforms_selected):
    if triple == WINDOWS:
        headers = read("llvm-readobj", "--file-headers", path)
        check("Machine: IMAGE_FILE_MACHINE_AMD64" in headers and "AddressOfEntryPoint: 0x0" in headers, path)
        def names(option):
            return sorted(re.findall(r"^  Name: (\S+)$", read("llvm-readobj", option, path), re.M))
        actual = names("--coff-exports")
        needed = names("--coff-imports")
        alignment = None
    else:
        actual = sorted(read("llvm-nm", "-D", "--defined-only", "-j", path).split())
        needed = sorted(re.findall(r"Shared library: \[(.*?)\]", read("llvm-readelf", "-d", path)))
        objects = set(re.findall(r"([^/\s]+\.o)\)?:\(", Path(str(path) + ".map").read_text()))
        metadata = json.loads(Path(str(path)+".json").read_text())
        check(objects == {name + ".o" for name in metadata["objects"]}, path, "linked objects", objects)
        alignments = {int(line.split()[-1], 16) for line in read("llvm-readelf", "-lW", path).splitlines()
                      if line.strip().startswith("LOAD ")}
        check(alignments == {PAGE[triple]}, path, "PT_LOAD page alignment", alignments)
        alignment = PAGE[triple]
        raw = path.read_bytes()
        cpu = targets.MACHINES[triple.split("-")[0]]
        check(raw[:6] == b"\x7fELF\x02\x01" and int.from_bytes(raw[18:20], "little") == cpu, path)
        if cpu == 243:
            check(int.from_bytes(raw[48:52], "little") & 6 == 4, path, "not LP64D")
    check(actual == expected, path, "exports", set(actual)^set(expected))
    allowed = sorted({soname for name in platforms_selected for soname in SONAMES.get(name, [])})
    check(needed == allowed, path, "unexpected dependencies", needed, allowed)
    return {"exports": actual, "needed": needed, "load_alignment": alignment}


def apple_fixture(archive, triple, expected):
    """A symbol-resolution probe only. Do not publish this as an SDK-linked app."""
    simulator = triple.endswith("simulator")
    image = archive.with_name("mock-imports.dylib")
    read("ld64.lld", "-dylib", "-arch", "arm64", "-platform_version",
         "ios-simulator" if simulator else "ios", "15.0", "15.0", "-undefined", "dynamic_lookup",
         "-force_load", archive, "-o", image)
    symbols = read("llvm-nm", "-m", image)
    actual = sorted(re.findall(r"\(__TEXT,__text\) external _(\w+)", symbols))
    check(actual == expected and "(undefined) external _aui_" not in symbols,
          archive, "Mach-O symbols", set(actual) ^ set(expected))
    return {"exports": actual, "unresolved_system_or_host": sorted(
        re.findall(r"\(undefined\).*?external (\S+)", symbols))}


def consumer(directory, triple, root):
    """Compare an empty consumer and a step-only consumer of the maximal archive."""
    apple = triple in targets.APPLE
    cc = ["clang", "--target=" + triple]
    if triple == targets.ANDROID:
        cc[0] = root.parent / "bin/clang"
    if root and triple != WINDOWS:
        cc.append("--sysroot=" + str(root))
    app = directory / "client"
    app.mkdir(exist_ok=True)
    archive = directory / "libaui.a"
    if triple == targets.ANDROID:
        read(*cc, "-Iinclude", "-fsyntax-only", "tests/android/abi.c")
    if apple:
        read(*cc, "-ffreestanding", "-Iinclude", "-fsyntax-only", "tests/ios/abi.c")
    result = {}
    runner = []
    if triple in LINUX and triple != targets.host():
        runner = ["qemu-" + triple.split("-")[0], "-L", root]
        if triple.startswith("riscv64"):
            runner += ["-cpu", "rv64,v=false"]
    for tag in ("empty", "step"):
        obj, exe = app / (tag + ".o"), app / tag
        defines = ["-DAUDIT_EMPTY"] if tag == "empty" else []
        read(*cc, "-Iinclude", "-ffreestanding", "-fno-stack-protector", "-Os",
             "-fPIC", "-c", "tests/release/audit_client.c", *defines, "-o", obj)
        if triple == WINDOWS:
            mapfile = app / (tag + ".map")
            read("lld-link", "/nodefaultlib", "/machine:x64", "/subsystem:console", "/opt:ref",
                 "/entry:audit_entry", "/timestamp:0", "/out:" + str(exe), "/map:" + str(mapfile),
                 obj, archive)
            names = re.findall(r"^\s*\w+:\w+\s+(aui_\w+)\s+", mapfile.read_text(), re.M)
        elif apple:
            read("ld64.lld", "-arch", "arm64", "-platform_version",
                 "ios-simulator" if triple.endswith("simulator") else "ios", "15.0", "15.0",
                 "-dead_strip", "-e", "_main", "-o", exe, obj, archive)
            names = re.findall(r"^_(aui_\w+)$", read("llvm-nm", "--defined-only", "-j", exe), re.M)
        else:
            read(*cc, "-fuse-ld=lld", "-Wl,--gc-sections", obj, archive, "-o", exe)
            names = re.findall(r"^(aui_\w+)$", read("llvm-nm", "--defined-only", "-j", exe), re.M)
            if triple in LINUX:
                read(*runner, exe)
        check(names == ([] if tag == "empty" else ["aui_step"]), triple, tag, names)
        data = section_data(exe)
        result[tag] = {"file_bytes": data["bytes"], "text": data["text"], "aui_symbols": names}
    result["file_increment"] = result["step"]["file_bytes"] - result["empty"]["file_bytes"]
    result["text_increment"] = result["step"]["text"] - result["empty"]["text"]
    if triple in LINUX:
        # Existing register and stack sentinels, called through a fresh core .so.
        arch = triple.split("-")[0]
        libdir = directory.parent / "core"
        exe = app / "abi"
        read(*cc, "-Iinclude", "-O2", "-fuse-ld=lld", "tests/arch/abi.c",
             f"tests/arch/abi-{arch}.S", "-L", libdir, "-laui", "-Wl,-rpath," + str(libdir), "-o", exe)
        read(*runner, exe)
        result["abi"] = "Linux register, stack and callback probes " + ("QEMU" if runner else "native")
    elif apple:
        result["abi"] = "Mach-O, header layouts and link probe only; no Apple SDK or runtime"
    elif triple == WINDOWS:
        result["abi"] = "PE/COFF and header layouts with synthetic import libraries; no runtime"
    else:
        result["abi"] = "NDK headers, ELF and link probe only; no device in this audit"
    return result


def build_one(args, triple, root, profile):
    directory = args.output / triple / profile.name
    directory.mkdir(parents=True, exist_ok=True)
    env = dict(ENV, CC="gcc" if triple == BASE["target"] else "clang")
    target = ["--target-triple", triple, "--output", directory]
    if root:
        target += ["--sysroot", root]
    options = list(profile.options)
    extra = [options[i+1] for i, flag in enumerate(options) if flag == "--platform"]
    selected = []
    expected_header = directory / "expected.inc"
    enabled = manifest.generate(ROOT / profile.source, expected_header, "--full" in options,
                                platforms=extra or None, selected=selected, target=triple)
    sources = manifest.library_sources(enabled, selected, triple)
    members = [Path(s).stem + ".o" for s in sources]
    expected = sorted(modules.exports(enabled) + platforms.symbols(selected) +
                      (["ANativeActivity_onCreate"] if "android" in selected else []))
    result = {"manifest": profile.source, "options": options, "sources": sources,
              "platforms": selected, "modules": sorted(enabled), "extensions": sorted(enabled & modules.EXTENSIONS.keys())}
    check(len(set(members)) == len(members), "duplicate object name", sources)
    if profile.name in ("all-extensions", "maximal"):
        check(enabled == set(modules.definitions()), "all-extensions manifest incomplete")
    apple = triple in targets.APPLE
    for kind in (["static"] if apple else ["static", "lib"]):
        static = kind == "static"
        name = "libaui.a" if static else ("aui.dll" if triple == WINDOWS else "libaui.so")
        artifact, trace = directory / name, directory / (name + ".trace")
        compact = ["--compact"] if triple in LINUX and not static else []
        cmd = ["strace", "-qq", "-f", "-s", "65535", "-e", "trace=execve", "-o", trace,
               sys.executable, "build.py", kind, "--manifest", profile.source, *target, *options, *compact]
        try:
            read(*cmd, env=env)
        except RuntimeError as e:
            # Preserve the upstream limit and obtain section data for failures.
            # Diagnostic builds stay failures even if the diagnostic link succeeds.
            over = re.search(r"(\d+) bytes exceeds (\d+) byte budget", str(e))
            if static or not over or int(over[1]) > RELEASE_LIMIT:
                raise
            result["build_budget_failure"] = {"bytes": int(over[1]), "limit": int(over[2])}
            read(*cmd, "--budget", over[1], env=env)
        verify_inputs(trace, sources)
        check((directory/"auimanifest.inc").read_bytes() == expected_header.read_bytes(), name, "header")
        meta = json.loads((directory/(name+".json")).read_text())
        check(meta["target"] == triple and meta["modules"] == sorted(enabled)
              and meta["platforms"] == selected and set(meta["objects"]) == {Path(m).stem for m in members}
              and meta["bytes"] == artifact.stat().st_size, name, "build metadata")
        data = section_data(artifact)
        result["window_state_bytes"] = meta["window_state_bytes"]
        if static:
            check(read("llvm-ar", "t", artifact).splitlines() == members, artifact, "archive members")
            check(meta["link_flags"] == platforms.libraries(selected), artifact, "link flags")
            data["link_flags"] = meta["link_flags"]
            check(set(data["objects"]) == set(members), name, "section inventory")
            objects = directory / "members"
            objects.mkdir(exist_ok=True)
            read("llvm-ar", "x", "--output", objects, artifact)
            for member in members:
                targets.check_object(objects/member, triple)
            if "wlwindow" in selected:
                match = re.search(r"^(\w+) [aA] WINDOW_BYTES$", read("llvm-nm", "-a", objects/"wlwindow.o"), re.M)
                check(match and int(match[1], 16) == result["window_state_bytes"], artifact, "window state")
            if apple:
                data["import_probe"] = apple_fixture(artifact, triple, expected)
            result["archive"] = data
        else:
            data.update(exports_and_deps(artifact, triple, expected, selected))
            check(sorted(meta["needed"]) == data["needed"], artifact, "DT_NEEDED report")
            data["budget"] = profile.budget
            data["pass"] = data["bytes"] <= profile.budget and "build_budget_failure" not in result
            if not data["pass"]:
                costs = result["archive"]["objects"]
                data["largest_prelink_objects"] = sorted(
                    ((sum(v.values()), k) for k, v in costs.items()), reverse=True)[:10]
            if triple == BASE["target"] and profile.name in BASE["profiles"]:
                spec = BASE["profiles"][profile.name]
                check(sorted(sources) == sorted(spec["sources"]) and sorted(selected) == spec["platforms"]
                      and sorted(enabled) == spec["modules"] and data["exports"] == spec["exports"]
                      and data["needed"] == spec["needed"]
                      and meta["budget_bytes"] == min(spec["budget_bytes"], RELEASE_LIMIT)
                      and meta["window_state_bytes"] == spec["window_state_bytes"], name, "frozen ABI or graph")
                data["delta_from_baseline"] = data["bytes"] - spec["bytes"]
            result["dynamic"] = data
    size = result.get("dynamic", {}).get("bytes", "-")
    print(f"{triple:29} {profile.name:15} shared={size!s:>6} B archive={result['archive']['bytes']:>6} B "
          f"state={result['window_state_bytes']:>4} B sources={len(sources)}", flush=True)
    return result


def audit_target(args, triple):
    root = None
    if triple in LINUX and triple != targets.host():
        root = (args.sysroots / triple).resolve(strict=True)
    elif triple == targets.ANDROID:
        root, = (args.ndk / "toolchains/llvm/prebuilt").glob("*/sysroot")
    elif triple == WINDOWS:
        root = windows_imports(args.output / triple)
    rows, skipped = matrix(triple)
    results = {p.name: build_one(args, triple, root, p) for p in rows}
    probe = consumer(args.output / triple / "maximal", triple, root)
    return {"profiles": results, "unavailable": skipped, "consumer": probe}


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--output", required=True, type=Path)
    parser.add_argument("--sysroots", type=Path)
    parser.add_argument("--ndk", type=Path)
    parser.add_argument("--compare", type=Path)
    parser.add_argument("--target", action="append", choices=targets.TRIPLES,
                        help="repeat to restrict the audit, default all targets")
    parser.add_argument("--jobs", type=int, default=4)
    args = parser.parse_args()
    triples = args.target or list(targets.TRIPLES)
    if targets.host() != BASE["target"]:
        parser.error("the frozen reference requires a Linux x86-64 host")
    if args.jobs < 1 or len(set(triples)) != len(triples):
        parser.error("supply positive --jobs and unique --target entries")
    if any(t in LINUX and t != targets.host() for t in triples):
        if not args.sysroots:
            parser.error("pass --sysroots for Linux cross targets")
        args.sysroots = args.sysroots.resolve(strict=True)
    if targets.ANDROID in triples:
        if not args.ndk:
            parser.error("pass the NDK installation directory via --ndk")
        args.ndk = args.ndk.resolve(strict=True)
    args.output = args.output.resolve()
    args.output.mkdir(parents=True, exist_ok=True)
    report_file = args.output / "report.json"
    if args.compare:
        check(args.compare.resolve() != report_file, "comparison must use a different output directory")
    toolchain = {"gcc": read("gcc", "-dumpfullversion"),
                 "as": read("as", "--version").splitlines()[0],
                 "lld": read("ld.lld", "--version")}
    if BASE["target"] in triples:
        check(toolchain == BASE["toolchain"], "frozen x86 toolchain changed", toolchain)
    toolchain["clang"] = read("clang", "--version").splitlines()[0]
    toolchain["llvm-ar"] = read("llvm-ar", "--version").splitlines()[1].strip()
    if targets.ANDROID in triples:
        toolchain["ndk"] = (args.ndk / "source.properties").read_text().strip()
    with ThreadPoolExecutor(args.jobs) as pool:
        reports = dict(zip(triples, pool.map(lambda triple: audit_target(args, triple), triples)))
    data = {"schema": 1, "toolchain": toolchain, "targets": reports}
    report_file.write_text(json.dumps(data, indent=2, sort_keys=True) + "\n")
    print("Report", report_file, flush=True)
    if args.compare:
        previous = json.loads(args.compare.read_text())
        mismatches = [f"{t}/{name}" for t, group in reports.items()
                      for name, profile in group["profiles"].items()
                      if previous.get("targets", {}).get(t, {}).get("profiles", {}).get(name) != profile]
        check(previous == data, "release rebuild differs", mismatches or "toolchain, consumer or target set")
        print("All audited archives, linked artifacts, inputs, dependencies, ABI and section reports match.")
    failures = [f"{t}/{name}" for t, group in reports.items() for name, p in group["profiles"].items()
                if "dynamic" in p and not p["dynamic"]["pass"]]
    check(not failures, "over budget", failures)


if __name__ == "__main__":
    main()
