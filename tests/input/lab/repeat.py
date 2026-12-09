"""Compare aUILib client repeats with wl_keyboard.repeat_info on the same seat."""

import json
import os
import time
from statistics import median


def test(root, work, run, start, await_result, niri, xvfb, display, ready, way, clients):
    repo = root.parents[2]
    libdir = clients.output / "repeat"
    assert way.parent == work / "run" and way.is_socket()
    assert os.environ["NIRI_SOCKET"].startswith(str(work / "run") + "/niri.")
    run(
        "gcc",
        "-std=c11",
        "-Wall",
        "-Wextra",
        "-Werror",
        root / "repeat_info.c",
        "-lwayland-client",
        "-o",
        work / "reference",
    )
    rate, delay = map(int, run(work / "reference").split())
    assert (rate, delay) == (35, 250)
    run(
        *clients.cc,
        "-std=c11",
        "-Wall",
        "-Wextra",
        "-Werror",
        "-O2",
        "-I" + str(repo / "include"),
        root.parent / "live_repeat.c",
        "-L" + str(libdir),
        "-laui",
        "-Wl,-rpath," + str(libdir),
        "-o",
        work / "keys-test",
    )
    summary = []

    def report(msg):
        print(msg, flush=True)
        summary.append(msg)
        (work / "repeat.txt").write_text("\n".join(summary) + "\n")

    report(
        f"Independent libwayland-client: {rate} Hz delay={delay} ms period={1000 / rate:.3f} ms"
    )
    peers = {}
    ids = {}

    def windows():
        assert niri.poll() is None
        return json.loads(run("niri", "msg", "-j", "windows"))

    def lines(role="A"):
        return (work / (role + ".log")).read_text().splitlines()

    def focus(role):
        run("niri", "msg", "action", "focus-window", "--id", str(ids[role]))
        await_result(
            lambda: any(
                w["pid"] == peers[role].pid and w["is_focused"] for w in windows()
            ),
            peers[role],
        )
        time.sleep(0.12)

    def action(*commands):
        assert ready() and xvfb.poll() is None and niri.poll() is None
        run(work / "keys", display, str(xvfb.pid), str(niri.pid), *commands)

    for role in ("A", "B"):
        app = start(
            role,
            *clients.prefix, work / "keys-test",
            str(way),
            role,
            env={**os.environ, "WAYLAND_DISPLAY": str(way)},
        )
        peers[role] = app
        await_result(lambda role=role: "READY scale=210" in lines(role), app)
        ids[role] = await_result(
            lambda app=app: next(
                (
                    w["id"]
                    for w in windows()
                    if w["pid"] == app.pid and w["app_id"] == "org.auilib.Repeat"
                ),
                None,
            ),
            app,
        )
    focus("A")

    def held(key, sym, duration=0.65, *, repeat=True, blur=False):
        first = len(lines())
        action("press:" + key)
        time.sleep(duration)
        if blur:
            focus("B")
            await_result(
                lambda: any(l.startswith("BLUR ") for l in lines()[first:]), peers["A"]
            )
            time.sleep(0.28)
        action("release:" + key)
        time.sleep(0.16)
        rows = lines()[first:]
        events = [
            tuple(map(int, line.split()[1:]))
            for line in rows
            if line.startswith("KEY ")
        ]
        assert events and all(k == sym for _, k, *_ in events), (key, rows)
        assert events[0][2] == 1 and sum(e[2] == 1 for e in events) == 1, rows
        if blur:
            pos = next(i for i, line in enumerate(rows) if line.startswith("BLUR "))
            assert not any(
                l.startswith("KEY ") and l.split()[3] == "2" for l in rows[pos + 1 :]
            )
        else:
            assert events[-1][2] == 0 and sum(e[2] == 0 for e in events) == 1, rows
        repeats = [e[0] for e in events if e[2] == 2]
        assert all(e[3] == 0 for e in events if e[2] == 2)
        if not repeat:
            assert not repeats, rows
            report(f"{key}: press and release only, 0 repeats")
            return
        assert len(repeats) >= 6, (key, rows)
        initial = (repeats[0] - events[0][0]) / 1000
        gap = median(
            (repeats[i] - repeats[i - 1]) / 1000 for i in range(1, len(repeats))
        )
        assert delay - 12 <= initial <= delay + 75 and abs(gap - 1000 / rate) < 5, rows
        report(
            f"{key}: {len(repeats)} repeats, first={initial:.2f} ms, median={gap:.2f} ms, "
            f"stopped on {'blur' if blur else 'release'}"
        )

    held("a", ord("a"), 0.025, repeat=False)
    held("BackSpace", 0xFF08)
    held("Left", 0xFF51)
    held("Shift_L", 0xFFE1, 0.45, repeat=False)
    held("a", ord("a"))
    held("Right", 0xFF53, blur=True)
    for role, app in peers.items():
        run("niri", "msg", "action", "close-window", "--id", str(ids[role]))
        assert app.wait(timeout=3) == 0
    report(
        "PASS 175% scale, serial=0 for all repeat events and no repeats after release or blur"
    )
