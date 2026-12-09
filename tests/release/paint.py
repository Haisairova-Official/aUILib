"""Compare every submitted buffer to an independent full paint in private niri."""

import argparse
import itertools
import json
import re
import shlex
import shutil
import subprocess as sp
import sys
import time
from pathlib import Path

from desktop import compositor, driver, until

HERE = Path(__file__).resolve().parent
ROOT = HERE.parents[1]


def build(out):
    sp.run(
        [
            sys.executable,
            "-B",
            "build.py",
            "static",
            "--manifest",
            "profiles/tea-frame.json",
            "--output",
            out,
        ],
        cwd=ROOT,
        check=True,
    )
    libs = shlex.split(
        sp.check_output(
            [
                "pkg-config",
                "--cflags",
                "--libs",
                "pangocairo",
                "wayland-client",
                "xkbcommon",
            ],
            text=True,
        )
    )
    sp.run(
        [
            "cc",
            "-std=c11",
            "-Os",
            "-Wall",
            "-Wextra",
            "-Werror",
            "-Iinclude",
            "-include",
            out / "auimanifest.inc",
            "examples/form/form.c",
            HERE / "paint.c",
            out / "libaui.a",
            *libs,
            "-ldl",
            "-o",
            out / "probe",
        ],
        cwd=ROOT,
        check=True,
    )


def drive(env, out, press, app):
    def msg(*args):
        return sp.check_output(["niri", "msg", *args], env=env, text=True, timeout=5)

    trace = out / "paint.trace"
    rows = re.compile(
        r"^EXACT slot=(\d+) scale=(\d+) pixels=(\d+) repair=(\d+) pos=(\d+)$",
        re.MULTILINE,
    )

    def frames():
        return [tuple(map(int, m)) for m in rows.findall(trace.read_text())]

    def check(test, label):
        end = time.monotonic() + 6
        while app.poll() is None and time.monotonic() < end:
            if test():
                return
            time.sleep(0.005)
        raise RuntimeError(f"{label}: status {app.poll()}, see {trace} and paint.wire")

    def focused():
        return any(
            w["pid"] == app.pid and w["is_focused"]
            for w in json.loads(msg("-j", "windows"))
        )

    until(app, trace, r"EXACT slot=")
    check(focused, "focus")
    for code in (ord("."), 0xFF09, ord("."), 0xFF0D):
        press(key=code)
        time.sleep(0.08)
    until(app, trace, "PREVIEW progress=1000 done=1 retry=0")
    time.sleep(0.25)

    def scroll(count):
        history = []
        for i in range(count):
            before = frames()
            press(4 + (i // 10) % 2)
            check(
                lambda before=before: (
                    len(frames()) > len(before) and frames()[-1][-1] != before[-1][-1]
                ),
                "scroll",
            )
            history.append(frames()[-1])
        assert sum(frame[3] < frame[2] for frame in history) >= count - 2
        assert {frame[0] for frame in history} == {0, 1}
        result = {
            "frames": count,
            "buffer_switches": sum(
                a[0] != b[0] for a, b in itertools.pairwise(history)
            ),
            "full_pixels": sum(row[2] for row in history),
            "repair_pixels": sum(row[3] for row in history),
        }
        print("Exact scroll frames", result, flush=True)
        return result

    runs = [scroll(60)]
    # Return to the same focus and invalidate both slots between sequences.
    for _ in range(2):
        before = len(frames())
        press(key=0xFF09)
        check(lambda before=before: len(frames()) > before, "tab")
    runs.append(scroll(240))
    # Drag a real scrollbar thumb all the way up and back down. The
    # only tiled window occupies the first default column with equal gaps.
    width, height, unit = map(
        int, re.findall(r"FRAME w=(\d+) h=(\d+) unit=(\d+)", trace.read_text())[-1]
    )
    output = json.loads(msg("-j", "outputs"))["winit"]
    mode = output["modes"][output["current_mode"]]
    top = (mode["height"] - height) // 2
    left = (mode["width"] - 2 * width) // 3
    display = env["DISPLAY"]
    private = dict(
        env,
        LAB="1",
        AUI_LAB_NIRI_PID=Path(env["NIRI_SOCKET"]).stem.split(".")[-1],
        AUI_LAB_XVFB_PID=Path(f"/tmp/.X{display[1:]}-lock").read_text().strip(),
    )
    del private["DISPLAY"]
    x = left + width - 7 * unit
    bottom = f"at:{x},{top + height - 7 * unit}"
    start = len(frames())
    sp.run(
        [
            out / "keys",
            display,
            private["AUI_LAB_XVFB_PID"],
            private["AUI_LAB_NIRI_PID"],
            bottom,
            "down",
            f"at:{x},{top + 87 * unit}",
            f"at:{x},{top + 78 * unit}",
            bottom,
            "up",
            "at:320,400",
        ],
        env=private,
        check=True,
        timeout=6,
    )
    drag = frames()[start:]
    assert any(f[-1] == 0 and f[3] < f[2] for f in drag), drag
    assert drag[-1][-1] == frames()[start - 1][-1], drag
    print("Exact scrollbar drag to start and end", flush=True)
    # Force a real workspace change and restoration, including a focus loss.
    msg("action", "focus-workspace", "2")
    check(lambda: not focused(), "hidden workspace")
    time.sleep(0.35)
    msg("action", "focus-workspace", "1")
    check(focused, "restored workspace")
    time.sleep(0.25)
    scroll(10)
    for scale in (1, 2, 1.75):
        before = len(frames())
        msg("output", "winit", "scale", str(scale))
        check(
            lambda before=before, scale=scale: (
                len(frames()) > before and frames()[-1][1] == int(120 * scale)
            ),
            "output scale",
        )
        time.sleep(0.25)
        scroll(20)
    data = frames()
    for previous, current in itertools.pairwise(data):
        if previous[1:3] != current[1:3]:
            assert current[2] == current[3], current
    msg("action", "close-window")
    assert app.wait(timeout=6) == 0
    assert "FINAL 1=[.] 2=[.]" in trace.read_text()
    summary = {
        "scroll": runs,
        "checked": len(data),
        "partial": sum(row[3] < row[2] for row in data),
        "pixels": sum(row[2] for row in data),
        "scales": sorted({row[1] for row in data}),
    }
    (out / "pixels.json").write_text(json.dumps(summary, indent=2) + "\n")
    print("PASS exact submitted pixels, workspace hide/restore, scale changes", summary)


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--output", type=Path, required=True)
    parser.add_argument("--xvfb", type=Path, default=shutil.which("Xvfb"))
    args = parser.parse_args()
    if not args.xvfb:
        parser.error("supply --xvfb")
    out = args.output.resolve()
    out.mkdir(parents=True)
    build(out)
    fixture = out / "fixtures"
    fixture.mkdir()
    for i in range(144):
        (fixture / f"茶绘样例-{i:03d}.dat").touch()
    with compositor("niri", str(args.xvfb.resolve(strict=True))) as env:
        socket = next(Path(env["XDG_RUNTIME_DIR"]).glob("niri.*.sock"))
        env.update(
            NIRI_SOCKET=str(socket), XDG_CACHE_HOME=str(Path(env["HOME"]) / ".cache")
        )
        time.sleep(0.4)
        press, close = driver(env, out, socket)
        try:
            with (
                (out / "paint.trace").open("wb") as trace,
                (out / "paint.wire").open("wb") as log,
            ):
                app = sp.Popen(
                    [out / "probe", "--trace"],
                    cwd=fixture,
                    stdout=trace,
                    stderr=log,
                    env={**env, "WAYLAND_DEBUG": "client"},
                )
                try:
                    drive(env, out, press, app)
                finally:
                    if app.poll() is None:
                        app.kill()
                        app.wait()
        finally:
            close()


if __name__ == "__main__":
    main()
