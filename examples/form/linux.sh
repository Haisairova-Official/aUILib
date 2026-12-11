#!/bin/sh
# Ship the executable alone. Link only selected assembly sections into it.
set -eu
out=${1:-build/form}
profile=${2:-profiles/form-linux.json}
python3 build.py static --manifest "$profile" --output "$out"
extra=
if grep -q '^#define AUI_PLATFORM_ATSPI ' "$out/auimanifest.inc"; then
    extra=gio-2.0
fi
tmp=$(mktemp -d "$out/.link.XXXXXX")
trap 'rm -f "$tmp/example"; rmdir "$tmp"' EXIT HUP INT TERM
cc -Os -fno-asynchronous-unwind-tables -fuse-ld=lld -std=c11 -Wall -Wextra -Werror -ffunction-sections -fdata-sections -Iinclude \
  -include "$out/auimanifest.inc" examples/form/form.c examples/form/linux.c \
  "$out/libaui.a" -Wl,--as-needed,--gc-sections,--icf=safe,-z,noseparate-code -s \
  $(pkg-config --cflags --libs pangocairo wayland-client xkbcommon $extra) -ldl -o "$tmp/example"
python3 tools/budget.py "$tmp/example"
mv -f "$tmp/example" "$out/example"
