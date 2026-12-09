"""Two native clients inside the private nested niri process from lab.py."""

import json
import os
import re
import time


def test(root, work, run, start, await_result, niri, xvfb, display, ready, way, clients):
    libroot = root.parents[2]
    libdir = clients.output / "drag"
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
        libroot / "tests/input/live_drag.c",
        "-L" + str(libdir),
        "-laui",
        "-Wl,-rpath," + str(libdir),
        "-o",
        work / "drag",
    )
    trace = []

    def report(message):
        print(message, flush=True)
        trace.append(message)
        (work / "drag.txt").write_text("\n".join(trace) + "\n")

    def windows():
        assert niri.poll() is None
        return json.loads(run("niri", "msg", "-j", "windows"))

    def log(role):
        return "\n".join(
            l
            for l in (work / (role + ".log")).read_text().splitlines()
            if not l.startswith("[")
        )

    peers = {}
    ids = {}

    def focus(role):
        def match():
            return next(
                (
                    w
                    for w in windows()
                    if w["pid"] == peers[role].pid
                    and w["id"] == ids[role]
                    and w["is_focused"]
                ),
                None,
            )

        if not match():
            run("niri", "msg", "action", "focus-window", "--id", str(ids[role]))
            await_result(match, peers[role])
            time.sleep(0.1)
        assert match()

    def action(*keys):
        assert ready() and xvfb.poll() is None and niri.poll() is None
        run(work / "keys", display, str(xvfb.pid), str(niri.pid), *keys)

    def expect(role, mark, query, delay=3):
        try:
            return await_result(lambda: query in log(role)[mark:], peers[role], delay)
        except Exception:
            print("Failed looking for", query, "in", role, log(role)[mark:])
            raise

    def close(role):
        run("niri", "msg", "action", "close-window", "--id", str(ids[role]))
        assert peers[role].wait(timeout=3) == 0
        lines = (work / (role + ".log")).read_text().splitlines()
        drops = [i for i, l in enumerate(lines) if ".drop()" in l]
        ends = [i for i, l in enumerate(lines) if ".finish()" in l]
        assert len(drops) == len(ends) == 2
        for di, ei in zip(drops, ends):
            offer = lines[ei].split()[-1].split(".")[0]
            assert offer.startswith("wl_data_offer#") and di < ei
            assert any(offer + ".receive(" in l for l in lines[di:ei])
            assert offer + ".destroy()" in lines[ei + 1]

    for role in ("A", "B"):
        app = start(
            role,
            *clients.prefix, work / "drag",
            str(way),
            role,
            env={**os.environ, "WAYLAND_DISPLAY": str(way), "WAYLAND_DEBUG": "1"},
        )
        peers[role] = app
        await_result(lambda role=role: "READY width=" in log(role), app)
        ids[role] = await_result(
            lambda app=app: next(
                (
                    w["id"]
                    for w in windows()
                    if w["pid"] == app.pid and w["app_id"] == "org.auilib.Drag"
                ),
                None,
            ),
            app,
        )
    time.sleep(0.3)
    rects = windows()
    (work / "windows.json").write_text(json.dumps(rects, indent=2))
    run("grim", "windows.png")
    x = {
        w["title"]: 320 if w["layout"]["pos_in_scrolling_layout"][0] == 1 else 960
        for w in rects
    }
    assert set(x.values()) == {320, 960}
    print("x centers", x)

    def scenario(src, kind, mode="copy", focus_target=False):
        dest = "B" if src == "A" else "A"
        report(f"{src} -> {dest} format={kind} mode={mode}")
        marks = {r: len(log(r)) for r in peers}
        focus(dest)
        action("r" if mode == "reject" else "a")
        expect(dest, marks[dest], "ACCEPT mask=")
        focus(src)
        action("t" if kind == 1 else "u")
        expect(src, marks[src], f"SOURCE format={kind}")
        action(f"at:{x[src]},350", "down")
        expect(src, marks[src], "START serial=")
        if focus_target:
            focus(dest)
        path = [f"at:{x[dest]},350", f"at:{x[dest] + 40},410"]
        if focus_target:
            action(path[0], "rapid", path[1], "up")
        else:
            action(*path)
        expect(dest, marks[dest], "ENTER formats=")
        expect(dest, marks[dest], "MOTION formats=")
        if mode == "leave":
            action("at:4,350")
            expect(dest, marks[dest], "LEAVE")
        if mode == "disappear":
            close(dest)
        if not focus_target:
            action("up")
        if mode == "copy":
            expect(dest, marks[dest], f"DROPPED format={kind}")
            expect(src, marks[src], "FINISHED")
        else:
            expect(src, marks[src], "CANCELLED")
            assert "DROPPED" not in log(dest)[marks[dest] :]
        from_src = log(src)[marks[src] :]
        to_dest = log(dest)[marks[dest] :]
        assert (
            from_src.count("START serial=") == 1
            and from_src.count("FINISHED") + from_src.count("CANCELLED") == 1
        )
        assert "PASTED bytes=" in from_src
        if focus_target:
            assert "PASTED bytes=" in to_dest
        enter = re.search(r"ENTER .*?x=(\d+) y=(\d+)", to_dest)
        motion = re.search(r"MOTION .*?x=(\d+) y=(\d+)", to_dest)
        assert abs(int(motion[1]) - int(enter[1]) - 40) <= 2
        assert abs(int(motion[2]) - int(enter[2]) - 60) <= 2
        for role, rows in [(src, from_src), (dest, to_dest)]:
            for l in rows.splitlines():
                if l.startswith(
                    (
                        "OVERSIZE ",
                        "START ",
                        "DURING_DRAG",
                        "AT_TARGET",
                        "ENTER ",
                        "MOTION ",
                        "PASTED ",
                        "LEAVE",
                        "DROPPED ",
                        "FINISHED",
                        "CANCELLED",
                    )
                ):
                    report(role + " " + l)

    scenario("A", 1)
    scenario("B", 1, focus_target=True)
    scenario("A", 2)
    scenario("B", 2)
    scenario("A", 1, "leave")
    scenario("B", 1, "reject")
    scenario("A", 1, "disappear")
    close("A")
    # The rapid release should queue both requests before either completion.
    lines = (work / "A.log").read_text().splitlines()
    j = next(
        i for i, l in enumerate(lines) if l.startswith("MOTION formats=1 selected=1 ")
    )
    around = lines[j - 7 : j + 25]
    recv = [i for i, l in enumerate(around) if ".receive(" in l]
    completed = [i for i, l in enumerate(around) if l.startswith("RECEIVE kind=")]
    assert len(recv) >= 2 and len(completed) >= 2 and recv[1] < completed[0]
    assert len({around[i].split()[-1] for i in recv[:2]}) == 2
    report(
        "Target overlap: two active receive fds, separately verified drop and paste payloads"
    )
    for role in ("A", "B"):
        report(
            role
            + " "
            + next(l for l in log(role).splitlines() if l.startswith("CLOSED "))
            + " checked_drop_receive_finish_destroy=2"
        )
    report(
        "PASS bidirectional UTF-8 and multi-URI copy, cancellation, rejected MIME, target shutdown, concurrent clipboard, fd baseline"
    )
