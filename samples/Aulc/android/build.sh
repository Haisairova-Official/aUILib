#!/bin/sh
# Build and verify a local ARM64 debug APK. The keystore stays outside the APK.
set -eu
if [ "$#" -ne 2 ]; then
    echo 'Usage: ANDROID_HOME=/path/to/sdk sh samples/Aulc/android/build.sh OUT DEBUG.jks' >&2
    exit 2
fi
out=$(realpath -m "$1")
key=$(realpath -e "$2")
root=$(realpath "$(dirname "$0")/../../..")
sdk=$(realpath -e "${ANDROID_HOME:-${ANDROID_SDK_ROOT:-$HOME/Android/Sdk}}")
tools="$sdk/build-tools/35.0.0"
ndk="$sdk/ndk/28.2.13676358/toolchains/llvm/prebuilt"
set -- "$ndk"/*/sysroot
[ "$#" = 1 ] && [ -d "$1" ] || { echo "Expected one NDK sysroot under $ndk" >&2; exit 2; }
sysroot=$1
cc="${sysroot%/*}/bin/aarch64-linux-android24-clang"
export PATH="${sysroot%/*}/bin:$PATH"
cd "$root"
src=samples/Aulc/android
python3 -B build.py static --target-triple aarch64-linux-android24 --sysroot "$sysroot" \
    --manifest "$src/auimanifest.json" --output "$out"

tmp=$(mktemp -d "$out/.apk.XXXXXXXX")
trap 'rm -rf "$tmp"' EXIT
printf '%s\n' '{ global: ANativeActivity_onCreate; local: *; };' > "$tmp/exports.map"
# This C/assembly-only shared library uses the NativeActivity entry point
# directly and needs no CRT constructors, destructors, TLS or C++ cleanup.
# The application emits fixed BMP strings and uses only the system family.
# Override the archive label member for this binary only.
"$cc" -c -fPIC -DAULC_BMP_LABELS -include "$out/auimanifest.inc" \
    src/arch/aarch64/platform/androidlabel.S -o "$tmp/label.o"
csrc=samples/Aulc
if [ "${AULC_REAL_BITS:-64}" = 64 ]; then
    csrc="$tmp/fp64"
    python3 -B "$src/binary64.py" "$csrc"
fi
"$cc" -std=c11 -DAULC_TOUCH_ASCII -Oz -flto -fomit-frame-pointer -fno-unwind-tables -fno-asynchronous-unwind-tables -fPIC -fvisibility=hidden -ffunction-sections -fdata-sections \
    -Wall -Wextra -Werror -Iinclude -I"$csrc" -include "$out/auimanifest.inc" \
    "$csrc/android/app.c" "$csrc/expr.c" "$csrc/programmer.c" "$tmp/label.o" "$out/libaui.a" -landroid -lm \
    -shared -Wl,-O2,-mllvm,-enable-misched=false,-mllvm,-enable-post-misched=false,-mllvm,-regalloc=basic -nostartfiles -Wl,--no-eh-frame-hdr,-mllvm,-enable-machine-outliner=never -s -Wl,--pack-dyn-relocs=android,--gc-sections,--icf=safe,--as-needed,-z,defs,-z,noseparate-code \
    -Wl,-z,max-page-size=16384,-z,common-page-size=16384,-u,ANativeActivity_onCreate \
    -Wl,--version-script="$tmp/exports.map" -Wl,-Map="$tmp/Aulc.map" -o "$tmp/libaulc.so"
llvm-objcopy --remove-section .comment "$tmp/libaulc.so"
python3 tools/budget.py "$tmp/libaulc.so"

"$tools/aapt2" compile --dir "$src/res" -o "$tmp/res.zip"
# The manifest is the single source of the default Android application ID.
set --
if [ -n "${AULC_PACKAGE:-}" ]; then
    set -- --rename-manifest-package "$AULC_PACKAGE"
fi
"$tools/aapt2" link -I "$sdk/platforms/android-35/android.jar" \
    --manifest "$src/AndroidManifest.xml" "$@" -o "$tmp/raw.apk" "$tmp/res.zip"
"$tools/aapt2" optimize --collapse-resource-names --shorten-resource-paths --deduplicate-entry-values -o "$tmp/opt.apk" "$tmp/raw.apk"
mv "$tmp/opt.apk" "$tmp/raw.apk"
# The package manager extracts the compressed .so on install. Its ELF LOAD
# segments remain compatible with both 4 KiB and 16 KiB Android page sizes.
python3 -B - "$tmp/raw.apk" "$tmp/libaulc.so" <<'PY'
from pathlib import Path
import sys
from zipfile import ZipFile, ZIP_DEFLATED
from examples.android.package import verify_library
so = Path(sys.argv[2])
verify_library(so)
# The APK still contains a standard raw DEFLATE stream. Zopfli runs only
# at build time, with no decompressor code or extra work on the device.
from zopfli.zlib import compress
from zipfile import ZipInfo
from binascii import crc32
# Use standard raw DEFLATE for the manifest, XML and native library.
# Android requires resources.arsc to be stored and aligned.
with ZipFile(sys.argv[1]) as apk:
    files = [(e.filename, apk.read(e), e.compress_type) for e in apk.infolist()]
files.append(("lib/arm64-v8a/libaulc.so", so.read_bytes(), ZIP_DEFLATED))
with ZipFile(sys.argv[1], "w") as apk:
    for name, data, mode in files:
        entry = ZipInfo(name)
        if mode != ZIP_DEFLATED:
            apk.writestr(entry, data)
            continue
        stream = compress(data, numiterations=30)[2:-4]
        entry.compress_type = ZIP_DEFLATED
        entry.file_size, entry.compress_size = len(data), len(stream)
        entry.CRC = crc32(data)
        entry.header_offset = apk.start_dir
        apk.fp.seek(apk.start_dir)
        apk.fp.write(entry.FileHeader())
        apk.fp.write(stream)
        apk.start_dir = apk.fp.tell()
        apk.filelist.append(entry)
        apk.NameToInfo[name] = entry
    apk.comment = b""
PY
"$tools/zipalign" -f 4 "$tmp/raw.apk" "$tmp/aligned.apk"
java -cp "$tools/lib/apksigner.jar" "$src/CompactSign.java" "$key" "$tmp/aligned.apk" "$tmp/signed.apk"
"$tools/apksigner" verify "$tmp/signed.apk"
"$tools/zipalign" -c 4 "$tmp/signed.apk"
python3 -B - "$tmp/signed.apk" "$tmp/libaulc.so" <<'PY'
from pathlib import Path
import sys
from zipfile import ZipFile
lib = "lib/arm64-v8a/libaulc.so"
with ZipFile(sys.argv[1]) as apk:
    assert [p for p in apk.namelist() if p.startswith("lib/")] == [lib]
    assert not any(p.endswith(".dex") for p in apk.namelist())
    assert apk.read(lib) == Path(sys.argv[2]).read_bytes()
PY
python3 tools/budget.py "$tmp/signed.apk"
# Certificate size varies. Retain the original 1.1 size comparison by default.
limit=${AULC_MAX_BYTES:-29403}
if [ "$(wc -c < "$tmp/signed.apk")" -gt "$limit" ]; then
    echo "Aulc exceeds the ${limit}-byte reference." >&2
    [ "${AULC_STRICT_SIZE:-0}" = 0 ] || exit 1
fi
mv -f "$tmp/libaulc.so" "$out/libaulc.so"
mv -f "$tmp/Aulc.map" "$out/Aulc.map"
mv -f "$tmp/signed.apk" "$out/Aulc.apk"
printf '%s · %s B · ARM64 · no DEX\n' "$out/Aulc.apk" "$(wc -c < "$out/Aulc.apk")"
