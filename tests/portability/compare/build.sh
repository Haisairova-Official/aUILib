#!/bin/sh
# Compile only comparison hosts. Neither is a source for aUILib.
set -eu
src=$(realpath "$(dirname "$0")")
out=${1:?Pass an output directory}
mkdir -p "$out"
flags="-Os -ffunction-sections -fdata-sections -fuse-ld=lld -Wl,--as-needed,--gc-sections,--icf=safe,-z,noseparate-code -s -Wall -Wextra -Werror"
gcc $flags "$src/gtk.c" $(pkg-config --cflags --libs gtk4) -o "$out/gtk"
g++ -fPIC $flags "$src/qt.cpp" $(pkg-config --cflags --libs Qt6Widgets) -o "$out/qt"
pkg-config --modversion gtk4 Qt6Widgets
stat -c '%n %s' "$out/gtk" "$out/qt"
