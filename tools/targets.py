"""Resolve one supported target. A library never falls back to host assembly."""
import os
from pathlib import Path
import platform
import shutil
import struct
import sys

SRC = Path(__file__).resolve().parents[1] / "src"
ANDROID = "aarch64-linux-android24"
APPLE = ("arm64-apple-ios15.0", "arm64-apple-ios15.0-simulator")
TRIPLES = ("x86_64-linux-gnu", "aarch64-linux-gnu", "riscv64-linux-gnu",
           "x86_64-w64-mingw32", ANDROID, *APPLE)
MACHINES = {"x86_64": 62, "aarch64": 183, "riscv64": 243}


def host():
    name = platform.machine().lower()
    cpu = {"amd64": "x86_64", "arm64": "aarch64"}.get(name, name)
    if sys.platform == "win32":
        return cpu + "-w64-mingw32"
    return cpu + ("-linux-gnu" if sys.platform.startswith("linux") else "-" + sys.platform)


def normalize(triple=None):
    name = host() if triple is None else triple
    if name not in TRIPLES:
        raise ValueError(f"unsupported target {name!r}. Supported targets: {', '.join(TRIPLES)}")
    return name


def source_paths(filenames, target=None):
    target = normalize(target)
    cpu = "aarch64" if target in APPLE else target.split("-")[0]
    paths = list(filenames)
    if cpu != "x86_64":
        paths = [f"arch/{cpu}/{name}" for name in paths]
    for name in paths:
        if not (SRC / name).is_file():
            raise ValueError(f"{target}: missing assembly src/{name}")
    return paths


def toolchain(target, sysroot=None):
    """Use native GCC by default. For a cross build prefer matching GCC, then Clang."""
    cross = target != host()
    cc = os.environ.get("CC")
    # Use the NDK compiler next to the requested unified sysroot, even
    # when the shell exports an unrelated native CC.
    if target == ANDROID and sysroot is not None:
        ndk_clang = sysroot.parent / "bin/clang"
        if ndk_clang.is_file():
            cc = str(ndk_clang)
    if target in APPLE:
        cc = "clang"
    if not cc:
        cc = (shutil.which(target + "-gcc") or "clang") if cross else "gcc"
    if not shutil.which(cc):
        raise ValueError(f"compiler not found for {target}: {cc}")
    clang = "clang" in Path(cc).name
    driver = [cc]
    if clang:
        driver += ["--target=" + target]
    if sysroot is not None:
        if not sysroot.is_dir():
            raise ValueError(f"invalid --sysroot directory: {sysroot}")
        driver += ["--sysroot=" + str(sysroot)]
    cpu = target.split("-")[0]
    if cpu == "aarch64":
        driver += ["-march=armv8-a"]
    elif cpu == "riscv64":
        driver += ["-march=rv64gc", "-mabi=lp64d"]
    return driver, cross and clang


def check_object(path, target):
    """Reject an accidentally selected host compiler before creating an archive."""
    with path.open("rb") as f:
        hdr = f.read(64)
    if target in APPLE:
        # Mach-O MH_OBJECT arm64. LC_BUILD_VERSION distinguishes device
        # (PLATFORM_IOS=2) from simulator (PLATFORM_IOSSIMULATOR=7).
        valid = (len(hdr) >= 32 and struct.unpack_from("<II", hdr) == (0xfeedfacf, 0x0100000c)
                 and struct.unpack_from("<I", hdr, 12)[0] == 1)
        if valid:
            data = path.read_bytes()
            off = 32
            valid = False
            for _ in range(struct.unpack_from("<I", hdr, 16)[0]):
                if off + 8 > len(data):
                    break
                cmd, size = struct.unpack_from("<II", data, off)
                if size < 8 or off + size > len(data):
                    break
                if cmd == 0x32 and size >= 24:
                    platform_id, minimum = struct.unpack_from("<II", data, off + 8)
                    valid = platform_id == (7 if target.endswith("-simulator") else 2) and minimum == 15 << 16
                    break
                off += size
    elif target.endswith("mingw32"):
        valid = hdr[:2] == b"\x64\x86"
    else:
        valid = (len(hdr) == 64 and hdr[:6] == b"\x7fELF\x02\x01"
                 and struct.unpack_from("<HH", hdr, 16) == (1, MACHINES[target.split("-")[0]]))
        if valid and target.startswith("riscv64-"):
            valid = struct.unpack_from("<I", hdr, 48)[0] & 6 == 4  # EF_RISCV_FLOAT_ABI_DOUBLE
    if not valid:
        raise ValueError(f"{path.name}: expected a relocatable object for {target}. Check CC and ABI.")


def lock_output(directory, target):
    """Keep a shared --output from mixing incompatible libraries or headers."""
    directory.mkdir(parents=True, exist_ok=True)
    # This handle is retained until process exit. Concurrent builders must not
    # change auimanifest.inc while another compiler is assembling its sources.
    handle = (directory / ".aui-target").open("a+", encoding="ascii")
    if sys.platform != "win32":
        import fcntl
        try:
            fcntl.flock(handle, fcntl.LOCK_EX | fcntl.LOCK_NB)
        except BlockingIOError:
            handle.close()
            raise ValueError(f"another build is using {directory}") from None
    handle.seek(0)
    existing = handle.read().strip()
    if not existing and any((directory / f).exists() for f in
                            ("libaui.a", "libaui.so", "aui.dll", "libaui.dll.a")):
        # Prior releases supported only native x86-64 targets.
        existing = "x86_64-w64-mingw32" if (directory / "aui.dll").exists() else "x86_64-linux-gnu"
    if existing and existing != target:
        handle.close()
        raise ValueError(f"output directory contains {existing}, requested {target}. Use a separate --output.")
    return handle


def publish_settings(handle, target, source, dest):
    """Only commit the target and public header after all artifact checks pass."""
    handle.seek(0, os.SEEK_END)
    if handle.tell() == 0:
        handle.write(target + "\n")
        handle.flush()
    source.replace(dest)
