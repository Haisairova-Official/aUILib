"""Run the two isolated native clipboard peers. Imported from lab.py."""

import json
import os
import time


def test(root, work, run, start, await_result, niri, xvfb, display, ready, way, clients):
    libroot = root.parents[2]
    libdir = clients.output / "clip"
    assert (libdir / "libaui.so").is_file()
    assert way.parent == work / "run" and way.is_socket()
    assert os.environ["NIRI_SOCKET"].startswith(str(work / "run") + "/niri.")
    assert os.environ["XDG_RUNTIME_DIR"] == str(work / "run")
    run(
        *clients.cc,
        "-std=c11",
        "-Wall",
        "-Wextra",
        "-Werror",
        "-O2",
        "-I" + str(libroot / "include"),
        libroot / "tests/input/live_clipboard.c",
        "-L" + str(libdir),
        "-laui",
        "-Wl,-rpath," + str(libdir),
        "-o",
        work / "peer",
    )
    trace = []

    def report(message):
        print(message, flush=True)
        trace.append(message)
        (work / "clipboard.txt").write_text("\n".join(trace) + "\n")

    def windows():
        assert niri.poll() is None
        return json.loads(run("niri", "msg", "-j", "windows"))

    def log(role):
        return (work / (role + ".log")).read_text()

    peers = {}
    ids = {}

    def focus(role):
        app = peers[role]

        def match():
            return next(
                (
                    w
                    for w in windows()
                    if w["pid"] == app.pid and w["id"] == ids[role] and w["is_focused"]
                ),
                None,
            )

        if not match():
            run("niri", "msg", "action", "focus-window", "--id", str(ids[role]))
            await_result(match, app)
            time.sleep(0.12)
        assert match()

    def command(role, key, expected, timeout=6):
        focus(role)
        app = peers[role]
        mark = len(log(role))
        assert ready() and xvfb.poll() is None and niri.poll() is None
        run(work / "keys", display, str(xvfb.pid), str(niri.pid), key)

        def result():
            text = log(role)[mark:]
            return text if expected in text else ""

        try:
            lines = await_result(result, app, timeout)
        except Exception:
            print("FAILED", role, key, expected, log(role)[-1500:])
            raise
        for line in lines.splitlines():
            if line.startswith(
                ("FD ", "VERIFIED ", "NO_TEXT ", "SET ", "REQUEST ", "PASTE ")
            ):
                report(role + " " + line)

    for role in ("A", "B"):
        app = start(
            role,
            *clients.prefix, work / "peer",
            str(way),
            role,
            env={**os.environ, "WAYLAND_DISPLAY": str(way), "WAYLAND_DEBUG": "1"},
        )
        peers[role] = app
        await_result(lambda role=role: "READY fd=" in log(role), app)
        ids[role] = await_result(
            lambda app=app: next(
                (
                    w["id"]
                    for w in windows()
                    if w["pid"] == app.pid and w["app_id"] == "org.auilib.Clipboard"
                ),
                None,
            ),
            app,
        )
        for line in log(role).splitlines():
            if line.startswith(("OPEN ", "READY ")):
                report(role + " " + line)
    command("A", "x", "SET key=x")
    command("A", "s", "VERIFIED owner=A")
    command("B", "p", "VERIFIED owner=A")
    command("B", "x", "SET key=x")
    command("B", "s", "VERIFIED owner=B")
    command("A", "p", "VERIFIED owner=B")
    command("A", "e", "SET key=e")
    command("B", "k", "VERIFIED owner=- bytes=0")
    command("A", "x", "SET key=x")
    command("A", "e", "SET key=e")
    command("A", "x", "SET key=x")
    command("B", "p", "VERIFIED owner=A")
    command("A", "c", "SET key=c")
    command("B", "n", "NO_TEXT status=0")
    for role in ("A", "B"):
        command(role, "f", "FD current=")
    for role, app in peers.items():
        run("niri", "msg", "action", "close-window", "--id", str(ids[role]))
        assert app.wait(timeout=3) == 0
        report(
            role
            + " "
            + next(l for l in log(role).splitlines() if l.startswith("CLOSED "))
        )
    report(
        "PASS native bidirectional clipboard, self-paste, snapshot, empty, replacement, clear, redraws and fd cleanup"
    )
