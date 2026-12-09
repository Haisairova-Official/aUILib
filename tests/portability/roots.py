"""Create P12 client roots without installing packages or executing maintainer scripts.

An explicit --arch-source must point to the frozen Arch installation or its
read-only copy. When omitted, only the two Debian clients and build sysroot
are created. --cache is optional. Add --offline to refuse network access.
"""
import argparse
from concurrent.futures import ThreadPoolExecutor
import hashlib
import json
from pathlib import Path
import shutil
import subprocess
from tempfile import TemporaryDirectory

HERE = Path(__file__).resolve().parent
LOCK = json.loads((HERE / "roots-lock.json").read_text())


def digest(path):
    with path.open("rb") as stream:
        h = hashlib.sha256()
        for chunk in iter(lambda: stream.read(1024 * 1024), b""):
            h.update(chunk)
        return h.hexdigest()


def check(path, size, sha):
    if path.stat().st_size != size or digest(path) != sha:
        raise SystemExit(f"Different size or SHA-256 for {path}")


def fetch(item, cache, offline):
    name, size, checksum = item
    target = cache / Path(name).name
    if target.exists():
        check(target, size, checksum)
        return target
    if offline:
        raise SystemExit(f"Not in offline cache: {target}")
    with TemporaryDirectory(dir=cache) as folder:
        path = Path(folder) / "download"
        subprocess.run(["curl", "-qfsSL", "--proto", "=https", "--retry", "2",
                        "--max-time", "150", "https://deb.debian.org/debian/" + name,
                        "-o", path], check=True)
        check(path, size, checksum)
        path.replace(target)
    return target


def unpack(packages, destination, cache):
    for name, _, _ in packages.values():
        subprocess.run(["dpkg-deb", "-x", cache / Path(name).name, destination], check=True)


def arch_client(source, destination):
    # Every source path is pinned. Only copy these regular files, then recreate
    # symlinks inside the new tree. Never traverse a symlink from a staging root.
    profile = LOCK["niri"]
    for name in profile["files"]:
        target = destination / name
        target.parent.mkdir(parents=True, exist_ok=True)
        shutil.copy2(source / name, target)
    for name, value in profile["links"].items():
        target = destination / name
        target.parent.mkdir(parents=True, exist_ok=True)
        target.symlink_to(value)
    h = hashlib.sha256()
    for path in sorted(destination.rglob("*"), key=lambda p: p.as_posix()):
        if not path.is_symlink() and not path.is_file():
            continue
        rel = path.relative_to(destination).as_posix()
        content = "->" + str(path.readlink()) if path.is_symlink() else digest(path)
        h.update(rel.encode() + b"\0" + content.encode() + b"\n")
    if h.hexdigest() != profile["tree_sha256"]:
        raise SystemExit("Arch runtime mismatch. Supply the frozen image, not a rolling update.")


def validate_selection():
    for name in ("gnome", "plasma", "niri"):
        profile = LOCK[name]
        inventory = dict(line.split() for line in (HERE / f"roots-{name}.txt").read_text().splitlines())
        if "fonts-noto-cjk" in inventory or "noto-fonts-cjk" in inventory:
            raise SystemExit(f"{name}: CJK must remain an explicit additional test")
        if not set(profile["seeds"]) <= inventory.keys():
            raise SystemExit(f"{name}: desktop package missing")
        for owner in profile.get("owners", profile.get("runtime", {})):
            if owner not in inventory or owner.endswith("-dev"):
                raise SystemExit(f"{name}: not a desktop runtime package: {owner}")
            if name != "niri":
                filename = Path(profile["runtime"][owner][0]).name
                if filename.split("_")[1] != inventory[owner].split(":")[-1]:
                    raise SystemExit(f"{name}: {owner} version mismatch")


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("dest", type=Path)
    parser.add_argument("--cache", type=Path)
    parser.add_argument("--offline", action="store_true")
    parser.add_argument("--arch-source", type=Path)
    args = parser.parse_args()
    validate_selection()
    dest = args.dest.resolve()
    dest.mkdir(parents=True, exist_ok=True)
    if any(dest.iterdir()):
        parser.error("output directory must be empty")
    with TemporaryDirectory(dir=dest) as temporary:
        stage = Path(temporary)
        cache = args.cache.resolve() if args.cache else stage / "debs"
        cache.mkdir(parents=True, exist_ok=True)
        groups = {"sysroot": LOCK["sysroot"], "gnome": LOCK["gnome"]["runtime"],
                  "plasma": LOCK["plasma"]["runtime"], "cjk": {"font": LOCK["gnome"]["optional_cjk"]}}
        downloads = {tuple(p) for selection in groups.values() for p in selection.values()}
        with ThreadPoolExecutor(max_workers=8) as pool:
            list(pool.map(lambda package: fetch(package, cache, args.offline), sorted(downloads)))
        for group, selection in groups.items():
            unpack(selection, stage / group, cache)
        # LLD reads Debian's absolute loader reference on the build host.
        loader = stage / "sysroot/lib64/ld-linux-x86-64.so.2"
        loader.unlink()
        loader.symlink_to("../lib/x86_64-linux-gnu/ld-linux-x86-64.so.2")
        for name in ("lib", "lib64"):
            (stage / "plasma" / name).symlink_to("usr/" + name)
        font = LOCK["fonts"]
        face = stage / "cjk/usr/share/fonts/opentype/noto" / font["name"]
        check(face, font["bytes"], font["sha256"])
        (stage / "fonts").mkdir()
        face.rename(stage / "fonts" / face.name)
        clients = ["gnome", "plasma"]
        if args.arch_source:
            arch_client(args.arch_source.resolve(strict=True), stage / "niri")
            clients.append("niri")
        for name in clients:
            (stage / name / "usr/share/fonts/aui-cjk").mkdir(parents=True, exist_ok=True)
        for name in ("sysroot", "fonts", *clients):
            (stage / name).rename(dest / name)
            print(dest / name)


if __name__ == "__main__":
    main()
