#!/bin/sh
# P12 pinned build. Run from the root of aUILib with a Debian 12 amd64 sysroot.
set -eu
sysroot=$(realpath "${1:?Debian sysroot}")
out=$(realpath -m "${2:?Output directory}")
profile=${3:-profiles/tea-preview.json}
python3 build.py static --manifest "$profile" --output "$out"
inc="$sysroot/usr/include"
clang -target x86_64-linux-gnu --sysroot="$sysroot" --gcc-toolchain="$sysroot/usr" \
  -Os -fuse-ld=lld -std=c11 -Wall -Wextra -Werror -ffunction-sections -fdata-sections \
  -Iinclude -I"$inc/pango-1.0" -I"$inc/cairo" -I"$inc/harfbuzz" \
  -I"$inc/glib-2.0" -I"$sysroot/usr/lib/x86_64-linux-gnu/glib-2.0/include" \
  -include "$out/auimanifest.inc" examples/form/form.c examples/form/linux.c "$out/libaui.a" \
  -Wl,--as-needed,--gc-sections,--icf=safe,-z,noseparate-code,-Map,"$out/example.map" -s \
  -lpangocairo-1.0 -lpango-1.0 -lgobject-2.0 -lglib-2.0 -lcairo -lwayland-client -lxkbcommon -ldl \
  -o "$out/example"
sha256sum "$out/example"
