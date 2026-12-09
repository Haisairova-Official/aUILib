"""Verify calculator input and capture both themes in a private nested niri."""

import argparse
import ctypes as ct
import json
import os
import re
import secrets
import shutil
import subprocess as sp
import tempfile
import time
from contextlib import ExitStack, contextmanager
from pathlib import Path

from decoration.run import service
from PIL import Image, ImageStat

CONFIG = """
output "winit" { scale 2; }
animations { off; }
cursor { hide-when-typing; hide-after-inactive-ms 250; }
layout { focus-ring { off; }; border { off; }; shadow { off; }; gaps 0; }
window-rule {
    match app-id="^org[.]auilib[.]Calculator$"
    open-floating true
    default-column-width { fixed 388; }
    default-window-height { fixed 580; }
    default-floating-position x=64 y=10 relative-to="top-left"
}
"""
ID = "org.auilib.Calculator"


def wait_for(condition, *processes):
    deadline = time.monotonic() + 8
    while time.monotonic() < deadline:
        for process in processes:
            if process.poll() is not None:
                raise RuntimeError(f"Process exited early: {process.args[0]}")
        result = condition()
        if result:
            return result
        time.sleep(0.05)
    raise TimeoutError(condition)


def resize_nested(env):
    """Give the lone nested compositor room to show 580 logical pixels at 2x."""
    x = ct.CDLL("libX11.so.6")
    x.XOpenDisplay.restype = ct.c_void_p
    x.XDefaultRootWindow.restype = ct.c_ulong
    old = os.environ.get("XAUTHORITY")
    os.environ["XAUTHORITY"] = env["XAUTHORITY"]
    try:
        display = ct.c_void_p(x.XOpenDisplay(env["DISPLAY"].encode()))
    finally:
        if old is None:
            del os.environ["XAUTHORITY"]
        else:
            os.environ["XAUTHORITY"] = old
    if not display:
        raise RuntimeError("Private Xvfb unavailable")
    children = ct.POINTER(ct.c_ulong)()
    count = ct.c_uint()
    parent, root = ct.c_ulong(), ct.c_ulong()
    try:
        if not x.XQueryTree(
            display,
            x.XDefaultRootWindow(display),
            ct.byref(root),
            ct.byref(parent),
            ct.byref(children),
            ct.byref(count),
        ):
            raise RuntimeError("Cannot enumerate nested display")
        targets = []
        for i in range(count.value):
            geom = [ct.c_int() for _ in range(6)]
            ok = x.XGetGeometry(
                display, children[i], ct.byref(root), *(ct.byref(n) for n in geom)
            )
            if ok and geom[2].value > 100 and geom[3].value > 100:
                targets.append(children[i])
        if len(targets) != 1:
            raise RuntimeError(
                f"Expected one private compositor surface, found {targets!r}"
            )
        x.XResizeWindow(display, targets[0], 1600, 1200)
        x.XSync(display, 0)
    finally:
        if children:
            x.XFree(children)
        x.XCloseDisplay(display)


@contextmanager
def session(xvfb, prefer_no_csd=False):
    with tempfile.TemporaryDirectory(prefix="aui-calc-") as tmp, ExitStack() as stack:
        work = Path(tmp)
        run = work / "run"
        run.mkdir(mode=0o700)
        auth = work / "auth"
        auth.touch(mode=0o600)
        number = 500 + secrets.randbelow(10000)
        display = f":{number}"
        lock = Path(f"/tmp/.X{number}-lock")
        sock = Path(f"/tmp/.X11-unix/X{number}")
        if lock.exists() or sock.exists():
            raise RuntimeError("Display in use")
        env = {
            "PATH": os.defpath,
            "HOME": tmp,
            "LAB": tmp,
            "LANG": "C.UTF-8",
            "XDG_RUNTIME_DIR": str(run),
            "XDG_SESSION_TYPE": "wayland",
            "DBUS_SESSION_BUS_ADDRESS": f"unix:path={run}/absent",
            "DBUS_SYSTEM_BUS_ADDRESS": f"unix:path={run}/absent",
            "XAUTHORITY": str(auth),
            "DISPLAY": display,
            "LIBGL_ALWAYS_SOFTWARE": "1",
        }
        sp.run(
            ["xauth", "add", display, ".", secrets.token_hex(16)], env=env, check=True
        )
        sp.run(
            [
                "cc",
                "-Wall",
                "-Werror",
                Path(__file__).resolve().parent / "input/lab/keys.c",
                "-o",
                work / "keys",
                "-lX11",
                "-lXtst",
            ],
            env=env,
            check=True,
        )

        def private(proc):
            return (
                sock.is_socket()
                and lock.exists()
                and lock.read_text().strip() == str(proc.pid)
            )

        xserver = stack.enter_context(
            service(
                work,
                env,
                [
                    xvfb,
                    display,
                    "-screen",
                    "0",
                    "1600x1200x24",
                    "-noreset",
                    "-auth",
                    auth,
                    "-nolisten",
                    "tcp",
                ],
                lambda p: private(p) and p,
            )
        )
        config = work / "niri.kdl"
        config.write_text(("prefer-no-csd\n" if prefer_no_csd else "") + CONFIG)
        niri = stack.enter_context(
            service(
                work,
                env,
                ["niri", "--config", config],
                lambda p: next(run.glob(f"niri.*.{p.pid}.sock"), None) and p,
            )
        )
        ipc = next(run.glob(f"niri.*.{niri.pid}.sock"))
        way = next(p for p in run.glob("wayland-*") if p.is_socket())
        if not private(xserver) or not ipc.is_socket():
            raise RuntimeError("Private compositor unavailable")
        resize_nested(env)
        del env["DISPLAY"]
        env.update(
            NIRI_SOCKET=str(ipc),
            WAYLAND_DISPLAY=way.name,
            AUI_LAB_XVFB_PID=str(xserver.pid),
            AUI_LAB_NIRI_PID=str(niri.pid),
        )

        def msg(*args):
            return sp.check_output(
                ["niri", "msg", *args], env=env, timeout=5, text=True
            )

        def keys(*args):
            if (
                not private(xserver)
                or xserver.poll() is not None
                or niri.poll() is not None
            ):
                raise RuntimeError("Test seat gone")
            sp.run(
                [work / "keys", display, str(xserver.pid), str(niri.pid), *args],
                env=env,
                timeout=12,
                check=True,
            )

        def ready():
            geom = json.loads(msg("-j", "outputs"))["winit"]["logical"]
            return (geom["width"], geom["height"], geom["scale"]) == (800, 600, 2)

        wait_for(ready, niri, xserver)
        yield env, msg, keys


def exercise(xvfb, program, out, prefer_no_csd):
    out.mkdir(mode=0o700, parents=True, exist_ok=True)
    with (
        session(xvfb, prefer_no_csd) as (env, msg, keys),
        service(out, env, [program, "--trace"], lambda p: p) as app,
    ):

        def window():
            return next(
                (
                    w
                    for w in json.loads(msg("-j", "windows"))
                    if w["pid"] == app.pid and w["app_id"] == ID and w["is_focused"]
                ),
                None,
            )

        def trace():
            return (out / (program.name + ".log")).read_text()

        def expect(value, *actions):
            pos = len(trace())
            keys(*actions)

            def matches():
                displays = re.findall(r"DISPLAY \[([^\]]*)\]", trace()[pos:])
                return displays and displays[-1] == value

            wait_for(matches, app)

        w = wait_for(window, app)
        assert w["title"] == "计算器" and w["is_floating"], w
        assert w["layout"]["window_size"] == [388, 580], w
        wait_for(lambda: "FRAME w=776 h=1160" in trace(), app)
        wait_for(lambda: "controls=3" in trace().splitlines()[-1], app)
        print("prefer-no-csd", prefer_no_csd, flush=True)
        print("Private niri, floating 388x580, scale 2", flush=True)
        expect("42", "8", "4", "slash", "2", "Return")
        expect("0", "Escape")

        def click(symbol):
            grid = "AB%/789*456-123+~0.="
            row, col = divmod(grid.index(symbol), 4)
            # 348x388 grid at (20,172), with 10 px gutters inside the window.
            x = 64 + 20 + (col + 0.5) * (348 + 10) / 4 - 5
            y = 10 + 172 + (row + 0.5) * (388 + 10) / 5 - 5
            return f"at:{round(2 * x)},{round(2 * y)}", "down", "up"

        for symbol, value in (
            ("7", "7"),
            ("+", "7"),
            ("9", "9"),
            ("=", "16"),
            ("A", "0"),
        ):
            expect(value, *click(symbol))
        print(
            "Keyboard 84 / 2 = 42, Escape, mouse 7 + 9 = 16 and AC passed", flush=True
        )
        keys("at:350,180")
        expect(
            "4096",
            "1",
            "2",
            "8",
            "press:Shift_L",
            "8",
            "release:Shift_L",
            "3",
            "2",
            "Return",
        )

        def capture(name, delay=0.35):
            time.sleep(delay)
            path = out / name
            path.unlink(missing_ok=True)
            msg(
                "action",
                "screenshot-window",
                "--id",
                str(w["id"]),
                "--show-pointer",
                "false",
                "--path",
                str(path),
            )
            wait_for(
                lambda: (
                    path.exists() and path.read_bytes().endswith(b"IEND\xaeB\x60\x82")
                ),
                app,
            )
            with Image.open(path) as image:
                assert image.size == (776, 1160), image.size
                return ImageStat.Stat(image.convert("L")).mean[0]

        first = capture("light.png")
        offset = len(trace())
        keys("t")
        capture("transition.png", 0.035)
        second = capture("dark.png")
        progress = [int(v) for v in re.findall(r"theme=(\d+)", trace()[offset:])]
        assert (
            len(set(progress)) >= 4
            and progress == sorted(progress)
            and progress[-1] == 1000
        ), progress
        assert "animation=0" in trace().splitlines()[-1]
        # No recurring frame when fully transitioned.
        frames = trace().count("FRAME w=")
        time.sleep(0.45)
        assert trace().count("FRAME w=") == frames
        print(len(set(progress)), "theme steps, idle redraw stopped", flush=True)
        assert abs(first - second) > 35, (first, second)
        if first < second:
            (out / "light.png").rename(out / "swap.png")
            (out / "dark.png").rename(out / "light.png")
            (out / "swap.png").rename(out / "dark.png")
        # Click the theme switch and the client-provided close button.
        offset = len(trace())
        keys("at:614,68", "down", "up")
        wait_for(lambda: "theme=0 animation=0" in trace()[offset:], app)
        assert "controls=3" in trace().splitlines()[-1]
        keys("at:854,68", "down", "up")
        assert app.wait(timeout=5) == 0
        print(f"128 * 32 = 4096, two unmodified 776x1160 PNGs in {out}")


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--xvfb", type=Path, default=shutil.which("Xvfb"))
    parser.add_argument("--program", type=Path, required=True)
    parser.add_argument("--out", type=Path, required=True)
    parser.add_argument("--prefer-no-csd", action="store_true")
    args = parser.parse_args()
    if not args.xvfb:
        parser.error("provide --xvfb PATH")
    exercise(
        args.xvfb.resolve(strict=True),
        args.program.resolve(strict=True),
        args.out.resolve(),
        args.prefer_no_csd,
    )


if __name__ == "__main__":
    main()
