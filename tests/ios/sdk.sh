#!/bin/sh
# Xcode command-line SDK build. Only the simulator app is ad-hoc signed.
set -eu
cd "$(dirname "$0")/../.."
sdk=${1:-iphonesimulator}
case "$sdk" in
    iphonesimulator) target=arm64-apple-ios15.0-simulator ;;
    iphoneos) target=arm64-apple-ios15.0 ;;
    *) echo 'Usage: sh tests/ios/sdk.sh [iphonesimulator|iphoneos]' >&2; exit 2 ;;
esac
out="$PWD/build/ios-probe/$sdk"
app="$out/AuiProbe.app"
mkdir -p "$app"
root=$(xcrun --sdk "$sdk" --show-sdk-path)
python3 build.py static --target-triple "$target" --manifest profiles/ios-ime.json --output "$out"
cp tests/ios/Info.plist "$app/"
xcrun --sdk "$sdk" clang -target "$target" -isysroot "$root" -fobjc-arc -Os -Wall \
  -Iinclude tests/ios/main.m "$out/libaui.a" -framework UIKit -framework Foundation \
  -framework CoreGraphics -lobjc -Wl,-dead_strip -Wl,-map,"$out/link.map" -o "$app/AuiProbe"
if [ "$sdk" = iphonesimulator ]; then
    codesign --force --sign - "$app"
else
    echo "Device app is unsigned. Use an Xcode target with your signing team and bundle ID."
fi
printf '%s\n' "$app"
