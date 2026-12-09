# Native Wayland integration lab

These tests launch a nested niri at 175% on a new Xvfb. They do not use an
existing X server, Wayland display, input method, session bus or clipboard.
The helper checks the private X server lock PID and nested window PID before
sending XTest events. Only test clients and the reference probe are C. The
library under test is the normal assembly build.

## Requirements

Linux x86-64, Python 3, GCC, binutils, LLD, Xvfb with XTest, xauth, xdpyinfo,
libX11 and libXtst development headers, dbus-run-session, a niri build with
nested X11 support, software OpenGL, wayland-info, libwayland-client and
libxkbcommon. Drag and IME screenshots use grim. IME tests additionally use
Pango, Cairo, Fcitx5 with the waylandim and classicui addons, fcitx5-remote,
Rime, the pinyin_simp schema and a Chinese font.

Run these commands from the repository root. Use `sh tests/input/lab/start`
even when ZIP extraction did not preserve execute permissions. If Xvfb is
outside PATH, pass `--xvfb /path/to/Xvfb` before other flags or set
`AUI_XVFB`. The first output line identifies the private run directory
containing traces, screenshots and logs. It is kept for inspection. Use
`AUI_LAB_TMP` to choose a short, writable parent for Unix socket paths.

## Keyboard, clipboard and drag

```sh
python3 build.py lib --compact --manifest profiles/repeat.json --output build/repeat
sh tests/input/lab/start --repeat

python3 build.py lib --compact --manifest profiles/clipboard.json --platform wlkeyboard --platform wlclipboard --output build/clip
sh tests/input/lab/start --clipboard

python3 build.py lib --compact --manifest profiles/drag.json --platform wlkeyboard --platform wlclipboard --platform wldnd --output build/drag
sh tests/input/lab/start --drag
```

The repeat test queries a separate libwayland-client connection for the
compositor rate and delay, then compares monotonic client timestamps, serials,
release and focus transitions. The two clipboard peers compare UTF-8 byte
sequences in both directions and verify FD cleanup. The drag scenario uses
two visible columns on a 1280 × 800 nested output, performs COPY operations
and checks concurrent clipboard reads, refusal, cancellation and target exit.
URI lists are samples only. No file is opened or deleted.

## Rime

```sh
python3 build.py lib --compact --manifest profiles/input-full.json --output build/all-input
gcc -std=c11 -Os -Iinclude -include build/all-input/auimanifest.inc examples/input.c -Lbuild/all-input -laui -Wl,-rpath,'$ORIGIN' -o build/all-input/example
sh tests/input/lab/start --all-input --second
```

For the IME-only comparison, build the same example using profiles/input.json
and build/input in place of profiles/input-full.json and build/all-input,
then omit --all-input. Check before.png, after.png, second.png and cancel.png
alongside trace.txt. The first field should commit 你好 once. Escape should
remove the second field's preedit without updating its document.

## P8 minimal canvas and cross-architecture clients

```sh
python3 build.py lib --compact --manifest profiles/mini.json --output build/mini
gcc -std=c11 -Os -Iinclude examples/mini.c -Lbuild/mini -laui -Wl,-rpath,'$ORIGIN' -o build/mini/example
sh tests/input/lab/start --mini
```

The trace must show scale 210, one Rime commit and no pending preedit.
For ARM64 or RV64, prepare the sysroot with tests/arch/sysroots.py --wayland.
Use e.g. aarch64-linux-gnu as T, with R pointing to the corresponding
absolute sysroot. Build the library with --target-triple "$T" --sysroot "$R",
compile the example using clang --target="$T" --sysroot="$R" -fuse-ld=lld,
and run the lab with --build-dir "$PWD/build" --sysroot "$R" before --mini.
The host compositor, IME and XTest stay native. Only the target clients use QEMU.
See docs/native-targets.md for wait sets, window families and decorations.

## Shared form with a private portal

```sh
sh examples/form/linux.sh build/form profiles/form-portal.json
sh tests/input/lab/start --form --second --portal
```

The test uses a private bus with no service directories. It starts the
fixture in tests/portal/server.py after the Rime replay, opens the output
menu with F4, accepts the chooser with Return and requires a real exported
Wayland parent handle. It decodes the test URI into /tmp/茶 绘/资料
without reading or creating that path.
