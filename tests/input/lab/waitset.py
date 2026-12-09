"""Run three independent connections and a concurrent eventfd producer."""
import os


def test(root, work, run, start, niri, way, clients):
    assert way.is_socket() and way.parent == work / "run"
    libdir = clients.output / "waitset"
    run(*clients.cc, "-std=c11", "-Wall", "-Wextra", "-Werror", "-O2", "-pthread",
        "-I" + str(root.parents[2] / "include"), root.parent / "live_waitset.c",
        "-L" + str(libdir), "-laui", "-Wl,-rpath," + str(libdir), "-o", work / "waitset-test")
    app = start("waitset", *clients.prefix, work / "waitset-test", str(way),
                env={**os.environ, "WAYLAND_DISPLAY": str(way)})
    rc = app.wait(timeout=180 if clients.prefix else 90)
    trace = (work / "waitset.log").read_text()
    print(trace[-500:])
    assert not rc and niri.poll() is None and "WAITSET windows=300 cycles=100 worker=100" in trace
