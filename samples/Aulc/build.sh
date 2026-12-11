#!/bin/sh
# One static aUILib selection. The optional calculation engines belong to the app.
set -eu
out=$(realpath -m "${1:-build/Aulc}")
mode=${2:-full}
cd "$(dirname "$0")/../.."
src=samples/Aulc
set -- "$src/main.c" "$src/calc.c"
case "$mode" in
    basic) ;;
    science) set -- "$@" -DAULC_SCI ;;
    programmer) set -- "$@" -DAULC_PROG "$src/programmer.c" ;;
    full) set -- "$@" -DAULC_SCI -DAULC_PROG "$src/programmer.c" ;;
    *) echo 'Usage: sh build.sh [output] [basic|science|programmer|full]' >&2; exit 2 ;;
esac
python3 build.py static --manifest "$src/auimanifest.json" --output "$out"
tmp=$(mktemp -d "$out/.link.XXXXXX")
trap 'rm -f "$tmp/Aulc"; rmdir "$tmp"' EXIT HUP INT TERM
"${CC:-cc}" -std=c11 -Os -Wall -Wextra -Werror -ffunction-sections -fdata-sections \
    -fno-asynchronous-unwind-tables -fno-unwind-tables -Iinclude "$@" "$out/libaui.a" -fuse-ld=lld \
    -Wl,--as-needed,--gc-sections,--icf=safe,-z,noseparate-code -s \
    $(pkg-config --libs pangocairo wayland-client xkbcommon) -lm -o "$tmp/Aulc"
python3 tools/budget.py "$tmp/Aulc"
mv -f "$tmp/Aulc" "$out/Aulc"
printf 'Aulc (%s) · %s B · %s/Aulc\n' "$mode" "$(wc -c < "$out/Aulc")" "$out"
