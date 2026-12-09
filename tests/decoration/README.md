# Wayland decoration checks

Build the optional example on Linux.

```sh
python3 build.py lib --compact --manifest profiles/decoration.json --output build/decoration
cc -Iinclude examples/decoration.c -Lbuild/decoration -laui -Wl,-rpath,'$ORIGIN' -o build/decoration/demo
build/decoration/demo
```

The library negotiates xdg-decoration version 1 before attaching the first
buffer. The example reads `handoffWindowControls` first. With the default
`false`, it draws and hit-tests three buttons only if `AUI_DECOR_DRAW` is
set. A compositor can decline a requested mode. Query the flags again on
every resize and track the acknowledged maximized bit to select the restore
action. Setting the legacy policy to `true` suppresses all client controls,
including on compositors without server title bars. The manifest does not
select the optional adapter by itself.

```sh
python3 tests/decoration/run.py --private-only
python3 tests/decoration/run.py --xvfb /path/to/Xvfb --sysroots /path/to/sysroots
```

The first command reuses the single-frame private Wayland server fixture
without advertising a decoration manager. Its historical case name is
`ime-missing`. The second also starts isolated niri at 175% on an authenticated
Xvfb display and a KWin virtual output with a private session bus, home and
runtime directory. It requires niri, xauth, Xvfb, kwin_wayland and dbus-daemon.
The example probes actual state transitions and asserts the button count on
every frame. Both environments must acknowledge maximize and restore.
KWin additionally switches from server to client decoration and back.
A second host build forces handoff on each compositor. Omit `--sysroots`
for a host-only check or use the roots produced by
`tests/arch/sysroots.py --wayland` with QEMU for the two foreign clients.
