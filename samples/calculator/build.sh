#!/bin/sh
# Build a single Wayland executable, independently of the caller's working directory.
set -eu
out=$(realpath -m "${1:-build/calculator}")
cd "$(dirname "$0")/../.."
src=samples/calculator
python3 build.py static --manifest "$src/auimanifest.json" --output "$out"
"${CC:-cc}" -std=c11 -Os -Wall -Wextra -Werror -ffunction-sections -fdata-sections \
    -Iinclude "$src/main.c" "$src/calc.c" "$out/libaui.a" -fuse-ld=lld \
    -Wl,--as-needed,--gc-sections,--icf=safe,-z,noseparate-code -s \
    $(pkg-config --libs pangocairo wayland-client xkbcommon) -lm -o "$out/calculator"
printf 'Built %s/calculator\n' "$out"
