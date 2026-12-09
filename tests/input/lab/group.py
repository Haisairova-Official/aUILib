"""Exercise the real compositor's xdg_toplevel.set_parent and xdg_popup roles.

Build libaui.so with --platform wlpopup in <build-dir>/group. For the mixed
case also select wlrepeat, wlime, wlclipboard, wldnd and wayland. Run via
tests/input/lab/start --group --build-dir <build-dir> [--sysroot ...].
"""
import os


def test(root, work, run, start, niri, way, clients):
    assert way.is_socket() and way.parent == work / "run"
    libdir = clients.output / "group"
    run(*clients.cc, "-std=c11", "-Wall", "-Wextra", "-Werror", "-O2",
        "-I" + str(root.parents[2] / "include"), root.parent / "live_group.c",
        "-L" + str(libdir), "-laui", "-Wl,-rpath," + str(libdir), "-o", work / "group-test")
    app = start("group", *clients.prefix, work / "group-test", str(way),
                env={**os.environ, "WAYLAND_DISPLAY": str(way), "WAYLAND_DEBUG": "client"})
    assert app.wait(timeout=180 if clients.prefix else 90) == 0
    assert niri.poll() is None
    trace = (work / "group.log").read_text()
    assert trace.count(".set_parent(") == 100
    assert trace.count(".get_popup(") == 100
    assert "GROUP cycles=100" in trace and ".error(" not in trace
    print("\n".join(line for line in trace.splitlines() if line.startswith("GROUP ")))
