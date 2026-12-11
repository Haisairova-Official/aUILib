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
cd "$root"
src=samples/Aulc/android
python3 -B build.py static --target-triple aarch64-linux-android24 --sysroot "$sysroot" \
    --manifest "$src/auimanifest.json" --output "$out"

tmp=$(mktemp -d "$out/.apk.XXXXXXXX")
trap 'rm -rf "$tmp"' EXIT
printf '%s\n' '{ global: ANativeActivity_onCreate; local: *; };' > "$tmp/exports.map"
"$cc" -std=c11 -Oz -flto -fPIC -fvisibility=hidden -ffunction-sections -fdata-sections \
    -Wall -Wextra -Werror -Iinclude -Isamples/Aulc -include "$out/auimanifest.inc" \
    "$src/app.c" samples/Aulc/expr.c samples/Aulc/programmer.c "$out/libaui.a" -landroid -lm \
    -shared -s -Wl,--gc-sections,--icf=safe,--as-needed,-z,defs,-z,noseparate-code \
    -Wl,-z,max-page-size=16384,-z,common-page-size=16384,-u,ANativeActivity_onCreate \
    -Wl,--version-script="$tmp/exports.map" -Wl,-Map="$tmp/Aulc.map" -o "$tmp/libaulc.so"
python3 tools/budget.py "$tmp/libaulc.so"

"$tools/aapt2" compile --dir "$src/res" -o "$tmp/res.zip"
"$tools/aapt2" link -I "$sdk/platforms/android-35/android.jar" \
    --manifest "$src/AndroidManifest.xml" -o "$tmp/raw.apk" "$tmp/res.zip"
# The package manager extracts the compressed .so on install. Its ELF LOAD
# segments remain compatible with both 4 KiB and 16 KiB Android page sizes.
python3 -B - "$tmp/raw.apk" "$tmp/libaulc.so" <<'PY'
from pathlib import Path
import sys
from zipfile import ZipFile, ZIP_DEFLATED
from examples.android.package import verify_library
so = Path(sys.argv[2])
verify_library(so)
with ZipFile(sys.argv[1], "a") as apk:
    apk.write(so, "lib/arm64-v8a/libaulc.so", ZIP_DEFLATED, compresslevel=9)
PY
"$tools/zipalign" -f 4 "$tmp/raw.apk" "$tmp/aligned.apk"
"$tools/apksigner" sign --ks "$key" --ks-key-alias auidebug \
    --ks-pass pass:android --key-pass pass:android --v1-signing-enabled false \
    --v2-signing-enabled true --v3-signing-enabled false --v4-signing-enabled false \
    --out "$tmp/signed.apk" "$tmp/aligned.apk"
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
mv -f "$tmp/libaulc.so" "$out/libaulc.so"
mv -f "$tmp/Aulc.map" "$out/Aulc.map"
mv -f "$tmp/signed.apk" "$out/Aulc.apk"
printf '%s · %s B · ARM64 · no DEX\n' "$out/Aulc.apk" "$(wc -c < "$out/Aulc.apk")"
