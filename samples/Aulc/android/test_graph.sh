#!/bin/sh
# After building the APK: sh samples/Aulc/android/test_graph.sh build/aulc-android
set -eu
out=$(realpath "${1:?Pass the Android build output directory}")
src=$(realpath "$(dirname "$0")")
sdk=${ANDROID_HOME:-${ANDROID_SDK_ROOT:-$HOME/Android/Sdk}}
cc="$sdk/ndk/28.2.13676358/toolchains/llvm/prebuilt/linux-x86_64/bin/aarch64-linux-android24-clang"
tmp=$(mktemp -d "$out/graph-tests.XXXXXXXX")
trap 'rm -rf "$tmp"' EXIT
python3 -B "$src/binary64.py" "$tmp"
"$cc" -static -DAULC_TOUCH_ASCII -std=c11 -Oz -flto -ffunction-sections -fdata-sections -Wl,--gc-sections \
    -I"$src/../../../include" -I"$tmp" -include "$out/auimanifest.inc" \
    "$tmp/android/test_graph.c" "$tmp/expr.c" "$tmp/programmer.c" "$out/libaui.a" -lm -o "$tmp/test"
"${QEMU_AARCH64:-qemu-aarch64}" "$tmp/test"
"$cc" -static -DAULC_TOUCH_ASCII -std=c11 -Oz -flto -ffunction-sections -fdata-sections -Wl,--gc-sections \
    -I"$tmp" "$tmp/android/test_systems.c" "$tmp/expr.c" -lm -o "$tmp/test_systems"
"${QEMU_AARCH64:-qemu-aarch64}" "$tmp/test_systems"
