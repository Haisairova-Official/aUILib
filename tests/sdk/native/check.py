"""Build both native consumers from a relocated form SDK, then discard the SDK."""
import argparse
import os
from pathlib import Path
import re
import shlex
import shutil
import subprocess as sp
import tempfile

HERE = Path(__file__).resolve().parent
EXPECTED = "2 10 20 212 32 230 20 80 32 10 60 212 32 230 60 80 32 10 1 11 3 9 -45\n"


def check(prefix):
    cmake = shutil.which("cmake")
    if not cmake:
        raise SystemExit("CMake 3.13 or newer required on PATH")
    with tempfile.TemporaryDirectory(prefix="aui sdk ") as tmp:
        root = Path(tmp).resolve()
        dev = root / "developer"
        sdk = dev / "relocated package"
        src = dev / "source"
        build = dev / "cmake build"
        shipped = root / "standalone"
        shipped.mkdir()
        # Exercise discovery with no checkout-relative headers or user caches.
        shutil.copytree(prefix, sdk)
        src.mkdir()
        for name in ("CMakeLists.txt", "form.c", "form.cpp"):
            shutil.copyfile(HERE / name, src / name)
        with (src / "CMakeLists.txt").open("a", encoding="ascii") as sample:
            sample.write('file(GENERATE OUTPUT "linked-archive" CONTENT "$<TARGET_FILE:aUILib::aui>")\n')
        env = {"HOME": str(dev), "PATH": os.defpath, "LC_ALL": "C"}
        opts = "-Os -Wall -Wextra -Werror"
        sp.run([cmake, "-S", src, "-B", build, f"-DCMAKE_PREFIX_PATH={sdk}",
                "-DCMAKE_FIND_USE_PACKAGE_REGISTRY=OFF", "-DCMAKE_FIND_USE_SYSTEM_PACKAGE_REGISTRY=OFF",
                f"-DCMAKE_C_FLAGS={opts}", f"-DCMAKE_CXX_FLAGS={opts}"],
               check=True, cwd=dev, env=env, stdout=sp.DEVNULL)
        archive = sdk / "lib/libaui.a"
        if Path((build / "linked-archive").read_text()).resolve() != archive:
            raise SystemExit("CMake did not select the relocated archive")
        sp.run([cmake, "--build", build], check=True, cwd=dev, env=env, stdout=sp.DEVNULL)
        pc = sp.check_output(["pkg-config", "--static", "--cflags", "--libs", "auilib"],
                             text=True, cwd=dev, env={**env, "PKG_CONFIG_LIBDIR": str(sdk / "lib/pkgconfig")})
        flags = shlex.split(pc)
        if not any(Path(arg).resolve() == archive for arg in flags):
            raise SystemExit(f"pkg-config did not select the relocated archive: {flags}")
        for ext, compiler, std in (("c", "cc", "c11"), ("cpp", "c++", "c++17")):
            shutil.copy2(build / f"form-{ext}", shipped / f"cmake-{ext}")
            sp.run([compiler, f"-std={std}", *opts.split(), src / f"form.{ext}",
                    *flags, "-o", shipped / f"pkg-{ext}"], check=True, cwd=dev, env=env)
        shutil.rmtree(dev)
        for binary in sorted(shipped.iterdir()):
            listing = sp.check_output(["nm", "-g", "--defined-only", binary], text=True, env=env)
            symbols = set(re.findall(r"\b(aui_\w+)$", listing, re.M))
            if symbols != {"aui_flex", "aui_virtual_list"}:
                raise SystemExit(f"{binary.name}: unexpected linked modules {symbols}")
            dynamic = sp.check_output(["readelf", "-dW", binary], text=True, env=env)
            needed = re.findall(r"\(NEEDED\).*?\[(.*?)\]", dynamic)
            if "libaui" in dynamic or "RPATH" in dynamic or "RUNPATH" in dynamic:
                raise SystemExit(f"{binary.name}: unexpected shared SDK dependency or search path")
            sp.run(["strip", "--strip-all", binary], check=True, env=env)
            result = sp.check_output([binary], cwd=shipped, env={}, text=True)
            if result != EXPECTED:
                raise SystemExit(f"{binary.name}: unexpected form output {result!r}")
            print(f"{binary.name}: {binary.stat().st_size} B, NEEDED {needed}, static form OK")


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("prefix", type=Path, help="unpacked Linux SDK built with profiles/form.json")
    check(parser.parse_args().prefix.resolve())
