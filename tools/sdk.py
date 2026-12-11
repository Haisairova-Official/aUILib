"""Build a relocatable Linux developer kit. Only the linked app is shipped."""

import argparse
import hashlib
import json
import shutil
import subprocess
import sys
from concurrent.futures import ThreadPoolExecutor
from pathlib import Path
from tempfile import TemporaryDirectory

ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT))
from tools import manifest, modules, platforms, sdk_config, targets
from tools.graph import resolve_plan
from tools.budget import RELEASE_LIMIT


def plan(config, triple):
    legacy = config.get("version", 1) == 1
    core = config.get("modules", dict.fromkeys(modules.MODULES, True) if legacy else {})
    extra = config.get("extensions", {})
    native = config.get("platforms", [])
    _enabled, adapters, paths = resolve_plan(
        core, extra, native, target=triple, legacy=legacy
    )
    requested = [k for k, v in {**core, **extra}.items() if v] + native
    return list(dict.fromkeys(requested)), paths, platforms.libraries(adapters)


def increments(config, requested):
    # Build each prefix independently. Dependencies shared by two options are
    # charged to their first user. Disabled dependency errors were checked first.
    partial = {**config, "modules": {}, "platforms": []}
    partial.pop("theme", None)
    if config.get("version") == 2:
        partial["extensions"] = {}
    for key in requested:
        if key in modules.MODULES:
            partial["modules"][key] = True
            if key == "theme" and "theme" in config:
                partial["theme"] = config["theme"]
        elif key in modules.EXTENSIONS:
            partial["extensions"][key] = True
        else:
            partial["platforms"].append(key)
        yield json.dumps(partial, ensure_ascii=False)


def build(args, folder, source, final=False):
    folder.mkdir()
    data = {}
    for kind, name in (("static", "libaui.a"), ("lib", "libaui.so")):
        # A prefix may legitimately exceed the smaller default profile budget.
        # The final build always uses the normal enforcement rules.
        opts = ["--compact"] if kind == "lib" else []
        if not final and kind == "lib":
            opts += ["--budget", str(RELEASE_LIMIT)]
        if args.sysroot:
            opts += ["--sysroot", args.sysroot]
        subprocess.run(
            [
                sys.executable,
                ROOT / "build.py",
                kind,
                "--manifest",
                source,
                "--output",
                folder,
                "--target-triple",
                args.target_triple,
                *opts,
            ],
            cwd=ROOT,
            stdout=subprocess.DEVNULL,
            check=True,
        )
        data[kind] = json.loads((folder / (name + ".json")).read_text())
    lib = data["lib"]
    return {
        "archive": data["static"]["bytes"],
        "shared": lib["bytes"],
        "window": lib["window_state_bytes"],
        "needed": lib["needed"],
        "selected": sorted(
            set(lib["modules"] + lib["platforms"] + lib["private_platforms"])
        ),
    }


def create(args, work):
    src = work / "auimanifest.json"
    shutil.copyfile(args.manifest, src)
    manifest.generate(src, work / "validated.inc", target=args.target_triple)
    config = json.loads(src.read_text(encoding="utf-8"))
    requested, paths, flags = plan(config, args.target_triple)
    package = work / "kit"
    package.mkdir()
    lib = work / "built"
    totals = build(args, lib, src, final=True)
    if set(totals["selected"]) != paths.keys():
        raise ValueError("build and graph disagree")
    steps = []
    if args.deltas:

        def measure(pair):
            i, part = pair
            if i + 1 == len(requested):
                return totals
            path = work / f"{i}.json"
            path.write_text(part, encoding="utf-8")
            return build(args, work / str(i), path)

        previous = {
            "archive": 0,
            "shared": 0,
            "window": 0,
            "needed": [],
            "selected": [],
        }
        with ThreadPoolExecutor(max_workers=args.jobs) as pool:
            sizes = pool.map(measure, enumerate(increments(config, requested)))
            for key, data in zip(requested, sizes, strict=True):
                delta = {
                    k: data[k] - previous[k] for k in ("archive", "shared", "window")
                }
                steps.append(
                    {
                        "option": key,
                        "delta": delta,
                        "adds": sorted(
                            set(data["selected"]) - set(previous["selected"])
                        ),
                        "needs": sorted(set(data["needed"]) - set(previous["needed"])),
                    }
                )
                previous = data
    (package / "lib").mkdir()
    for name in ("libaui.a", "libaui.so", "libaui.a.json", "libaui.so.json"):
        shutil.copyfile(lib / name, package / "lib" / name)
    shutil.copytree(ROOT / "include", package / "include")
    shutil.copyfile(lib / "auimanifest.inc", package / "include/auimanifest.inc")
    for name in ("rust", "python", "csharp", "cpp"):
        shutil.copytree(
            ROOT / "bindings" / name,
            package / "bindings" / name,
            ignore=shutil.ignore_patterns(
                "target", "__pycache__", "*.pyc", "obj", "bin", "Cargo.lock"
            ),
        )
    shutil.copyfile(ROOT / "LICENSE", package / "LICENSE")
    shutil.copyfile(src, package / src.name)
    sdk_config.write(package, flags, cmake=args.cmake, pkg_config=args.pkg_config)
    report = {
        "target": args.target_triple,
        "requested": requested,
        "reasons": paths,
        "static_link": ["lib/libaui.a", "-Wl,--gc-sections", *flags],
        "bytes": totals,
        "increments": steps,
    }
    (package / "selection.json").write_text(json.dumps(report, indent=2) + "\n")
    with (package / "SHA256SUMS").open("w") as hashes:
        for f in sorted(package.rglob("*")):
            if f.is_file() and f.name != "SHA256SUMS":
                print(
                    hashlib.sha256(f.read_bytes()).hexdigest(),
                    " " + f.relative_to(package).as_posix(),
                    file=hashes,
                )
    package.rename(args.output)
    print(args.output / "selection.json")
    for step in steps:
        print(
            f"{step['option']:20} "
            + " ".join(f"{k}={v:+d}" for k, v in step["delta"].items())
        )


def main():
    p = argparse.ArgumentParser(description=__doc__)
    p.add_argument("--manifest", type=Path, default=Path("auimanifest.json"))
    p.add_argument("--output", type=Path, required=True)
    p.add_argument(
        "--target-triple",
        default=targets.host(),
        choices=[t for t in targets.TRIPLES if t.endswith("-linux-gnu")],
    )
    p.add_argument("--sysroot", type=Path)
    p.add_argument("--jobs", type=int, default=2)
    for name in ("cmake", "pkg-config", "deltas"):
        p.add_argument("--" + name, action=argparse.BooleanOptionalAction, default=True)
    a = p.parse_args()
    if not 1 <= a.jobs <= 32:
        p.error("choose 1 to 32 jobs")
    if a.output.is_symlink() or (
        a.output.exists() and (not a.output.is_dir() or any(a.output.iterdir()))
    ):
        p.error("choose a new or empty SDK directory")
    if a.sysroot:
        a.sysroot = a.sysroot.resolve(strict=True)
    a.output = a.output.resolve()
    a.output.parent.mkdir(parents=True, exist_ok=True)
    with TemporaryDirectory(dir=a.output.parent) as tmp:
        create(a, Path(tmp))


if __name__ == "__main__":
    main()
