"""Extract pinned Debian 13 arm64/riscv64 development packages locally, without installation."""
import argparse
import hashlib
import json
from pathlib import Path
import subprocess as sp
from tempfile import TemporaryDirectory

TRIPLES = {"arm64": "aarch64-linux-gnu", "riscv64": "riscv64-linux-gnu"}


def main():
    ap = argparse.ArgumentParser(description=__doc__)
    ap.add_argument("dest", type=Path, help="new or empty parent for sysroots")
    ap.add_argument("--packages", type=Path, help="read .deb files from this directory instead of HTTPS")
    ap.add_argument("--clients", action="store_true", help="include target Python and C++ for core tests")
    ap.add_argument("--wayland", action="store_true", help="include Wayland, XKB and Pango/Cairo for native tests")
    ap.add_argument("--portal", action="store_true", help="add sd-bus and its target runtime dependencies")
    args = ap.parse_args()
    dest = args.dest.resolve()
    dest.mkdir(parents=True, exist_ok=True)
    if any(dest.iterdir()):
        ap.error("refusing to overwrite a nonempty sysroots directory")
    packages = json.loads(Path(__file__).with_name("packages.json").read_text())
    if args.clients:
        packages.update(json.loads(Path(__file__).with_name("client-packages.json").read_text()))
    if args.portal:
        packages.update(json.loads(Path(__file__).with_name("portal-packages.json").read_text()))
    if args.wayland:
        packages.update(json.loads(Path(__file__).with_name("wayland-packages.json").read_text()))
    with TemporaryDirectory(dir=dest) as tmp:
        for name, digest in packages.items():
            filename = Path(name).name
            arch = Path(name).stem.rsplit("_", 1)[-1]
            package = (args.packages or Path(tmp)) / filename
            if not args.packages:
                sp.run(["curl", "-qfsSL", "--proto", "=https", "--retry", "2",
                        "https://deb.debian.org/debian/" + name, "-o", package], check=True)
            if hashlib.sha256(package.read_bytes()).hexdigest() != digest:
                raise SystemExit(f"{package}: SHA-256 mismatch")
            for target in TRIPLES.values() if arch == "all" else [TRIPLES[arch]]:
                sp.run(["dpkg-deb", "-x", package, Path(tmp) / target], check=True)
        for target in TRIPLES.values():
            root = Path(tmp) / target
            (root / "lib").symlink_to("usr/lib", target_is_directory=True)
            root.rename(dest / target)
            print(dest / target)


if __name__ == "__main__":
    main()
