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
cc -Os -fuse-ld=lld -std=c11 -Wall -Wextra -Werror -ffunction-sections -fdata-sections -Iinclude \
  -include "$out/auimanifest.inc" examples/form/form.c examples/form/linux.c \
  "$out/libaui.a" -Wl,--as-needed,--gc-sections,--icf=safe,-z,noseparate-code -s \
  $(pkg-config --cflags --libs pangocairo wayland-client xkbcommon $extra) -ldl -o "$out/example"
