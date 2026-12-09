"""Run private Wayland client tests in target userspace against a host server.

python3 tests/input/arch.py --sysroots <tests/arch/sysroots.py --wayland output> --matrix
"""
import argparse
from itertools import product
from pathlib import Path
import subprocess as sp
import sys
import tempfile

import check

sys.path.insert(0, str(check.BASE.parent))
from input_build import FEATURES, check_config


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--sysroots", type=Path, required=True)
    parser.add_argument("--arch", choices=["aarch64", "riscv64"])
    parser.add_argument("--case", choices=[c for _, _, cases in check.SUITES for c in cases])
    parser.add_argument("--matrix", action="store_true", help="also verify all 16 feature subsets")
    parser.add_argument("--combined", action="store_true", help="exercise all features in one build")
    args = parser.parse_args()
    with tempfile.TemporaryDirectory() as folder:
        out = Path(folder)
        check.compile_server(out)
        for arch in ([args.arch] if args.arch else ["aarch64", "riscv64"]):
            triple = arch + "-linux-gnu"
            root = (args.sysroots / triple).resolve(strict=True)
            target = ["--target-triple", triple, "--sysroot", str(root)]
            cc = ["clang", "--target=" + triple, "--sysroot=" + str(root), "-fuse-ld=lld"]
            print("Testing", triple, flush=True)
            if args.matrix:
                staging = out / arch / "matrix"
                staging.mkdir(parents=True)
                for flags in product((False, True), repeat=len(FEATURES)):
                    features = [name for name, flag in zip(FEATURES, flags) if flag]
                    assert not check_config(staging, features, target, cc)
            for adapter, client, cases in check.SUITES:
                if args.case and args.case not in cases:
                    continue
                directory = out / arch / ("all" if args.combined else adapter)
                lib = directory / "libaui.so"
                if not lib.exists():
                    platforms = [arg for name in (FEATURES if args.combined else [adapter]) for arg in ("--platform", name)]
                    sp.run([sys.executable, "build.py", "lib", "--compact", *target, "--manifest",
                            "profiles/window.json", *platforms, "--output", directory],
                           cwd=check.ROOT, check=True)
                check.compile_client(out, lib, [*cc, "-std=gnu11", "-Wall", "-Wextra", "-Werror", "-Os"], client)
                for case in ([args.case] if args.case else cases):
                    check.exercise(out, case, ["qemu-" + arch, "-L", str(root), out / "client", case])


if __name__ == "__main__":
    main()
