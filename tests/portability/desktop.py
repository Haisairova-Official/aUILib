"""P12 isolated real GNOME Shell or KWin display, with a sandboxed client.

Only inject XTest into the Xvfb created here. No host X, Wayland or bus
connections. A missing capability must not fall back to the user session.
"""

import argparse
import ctypes as ct
import hashlib
import json
import os
import secrets
import signal
import struct
import subprocess as sp
import sys
import time
from io import BytesIO
from pathlib import Path

from PIL import Image

HERE = Path(__file__).resolve().parent
ROOT = HERE.parents[1]


def wait_for(condition, timeout, *procs):
    deadline = time.monotonic() + timeout
    while time.monotonic() < deadline:
        for proc in procs:
            if proc.poll() is not None:
                raise RuntimeError(f"exit {proc.returncode}: {proc.args[0]}")
        value = condition()
        if value:
            return value
        time.sleep(0.08)
    raise TimeoutError(str(condition))


def screenshot(env):
    if env["XDG_CURRENT_DESKTOP"] == "KDE":
        path = Path(env["XDG_RUNTIME_DIR"]) / "screen.png"
        path.unlink(missing_ok=True)
        sp.run(
            ["spectacle", "-b", "-n", "-f", "-o", str(path)],
            env=env,
            timeout=8,
            check=True,
        )
        return Image.open(path).convert("RGB")
    raw = sp.check_output(
        ["magick", "import", "-window", "root", "png:-"], env=env, timeout=5
    )
    return Image.open(BytesIO(raw)).convert("RGB")


def bbox(image, color):
    # These solid surface colors identify the two private test windows.
    rgb = image.split()
    from PIL import ImageChops

    masks = [
        ch.point([255 if k == val else 0 for k in range(256)])
        for ch, val in zip(rgb, color)
    ]
    return ImageChops.multiply(ImageChops.multiply(*masks[:2]), masks[2]).getbbox()


class KWinInput:
    """Drive only our private KWin virtual seat via org_kde_kwin_fake_input v4."""

    def __init__(self, way, server):
        import socket

        self.server = server
        self.sock = socket.socket(socket.AF_UNIX)
        self.sock.settimeout(4)
        self.sock.connect(str(way))
        if self.sock.getsockopt(socket.SOL_SOCKET, socket.SO_PEERCRED, 12)[
            :4
        ] != self.uint(server.pid):
            raise RuntimeError("wrong KWin peer")
        self.send(1, 1, self.uint(2))  # wl_display.get_registry
        self.send(1, 0, self.uint(3))  # sync
        bound = False
        while True:
            obj, code = struct.unpack("=II", self.sock.recv(8, socket.MSG_WAITALL))
            data = self.sock.recv((code >> 16) - 8, socket.MSG_WAITALL)
            if obj == 3:
                break
            if obj == 2 and b"org_kde_kwin_fake_input" in data:
                self.send(
                    2,
                    0,
                    data[:4]
                    + self.string(b"org_kde_kwin_fake_input")
                    + self.uint(4, 4),
                )
                bound = True
        if not bound:
            raise RuntimeError("KWin test input unavailable")
        self.send(4, 0, self.string(b"P12") + self.string(b"isolated virtual seat"))

    @staticmethod
    def uint(*args):
        return struct.pack("=" + len(args) * "I", *args)

    def string(self, data):
        return self.uint(len(data) + 1) + data + bytes(4 - len(data) % 4)

    def send(self, obj, op, data):
        self.sock.sendall(self.uint(obj, op + ((len(data) + 8) << 16)) + data)

    def keys(self, *events):
        codes = {
            "n": 49,
            "i": 23,
            "h": 35,
            "a": 30,
            "o": 24,
            "space": 57,
            "Tab": 15,
            "F4": 62,
            "Return": 28,
            "b": 48,
            "Control_L": 29,
            "BackSpace": 14,
            "c": 46,
            "v": 47,
            "Alt_L": 56,
            "Escape": 1,
        }
        for item in events:
            if self.server.poll() is not None:
                raise RuntimeError("virtual seat gone")
            if isinstance(item, tuple):
                self.send(4, 9, self.uint(item[0] * 256, item[1] * 256))
            elif item in ("down", "up"):
                self.send(4, 2, self.uint(272, int(item == "down")))
            else:
                code = codes[item.lstrip("+-")]
                if not item.startswith("-"):
                    self.send(4, 10, self.uint(code, 1))
                    time.sleep(0.05)
                if not item.startswith("+"):
                    self.send(4, 10, self.uint(code, 0))
            time.sleep(0.11)

    def close(self):
        self.sock.close()


class Input:
    def __init__(self, env, xvfb, lock, server):
        self.xvfb, self.lock, self.server = xvfb, lock, server
        self.verify()
        os.environ["XAUTHORITY"] = env["XAUTHORITY"]
        x = self.x = ct.CDLL("libX11.so.6")
        self.xt = ct.CDLL("libXtst.so.6")
        x.XOpenDisplay.restype = ct.c_void_p
        self.d = ct.c_void_p(x.XOpenDisplay(env["DISPLAY"].encode()))
        if not self.d:
            raise RuntimeError("private display unavailable")
        x.XAutoRepeatOff(self.d)
        x.XStringToKeysym.restype = ct.c_ulong

    def verify(self):
        if (
            self.xvfb.poll() is not None
            or self.server.poll() is not None
            or int(self.lock.read_text()) != self.xvfb.pid
        ):
            raise RuntimeError("test display is no longer private")

    def keys(self, *events):
        self.verify()
        x, d, xt = self.x, self.d, self.xt
        for item in events:
            if isinstance(item, tuple):
                xt.XTestFakeMotionEvent(d, 0, *item, 0)
            elif item in ("down", "up"):
                xt.XTestFakeButtonEvent(d, 1, int(item == "down"), 0)
            else:
                key = x.XKeysymToKeycode(
                    d, x.XStringToKeysym(item.lstrip("+-").encode())
                )
                if not key:
                    raise ValueError(item)
                if not item.startswith("-"):
                    xt.XTestFakeKeyEvent(d, key, 1, 0)
                    x.XSync(d, False)
                    time.sleep(0.05)
                if not item.startswith("+"):
                    xt.XTestFakeKeyEvent(d, key, 0, 0)
            x.XSync(d, False)
            time.sleep(0.11)

    def close(self):
        self.x.XCloseDisplay(self.d)


def desktop(backend, work, env, prefix, xsock):
    home = work / "home"
    if backend == "gnome":
        # GNOME Shell 51 runs Mutter Devkit on Xvfb. Its virtual monitor uses
        # a private PipeWire daemon. The union /usr exists only in this process.
        rime = home / ".config/ibus/rime"
        rime.mkdir(parents=True)
        (rime / "default.custom.yaml").write_text(
            "patch:\n  schema_list:\n    - schema: pinyin_simp\n"
        )
        (work / "start").write_text("""set -eu
export LD_LIBRARY_PATH=/usr/lib/gnome-shell:/usr/lib/mutter-51
glib-compile-schemas /usr/share/glib-2.0/schemas
gsettings set org.gnome.desktop.interface enable-animations false
gsettings set org.gnome.desktop.input-sources sources "[('xkb', 'us'), ('ibus', 'rime')]"
pipewire >pipewire.log 2>&1 &
wireplumber >wireplumber.log 2>&1 &
sleep 1
export IBUS_USE_PORTAL=0
ibus-daemon -dr --panel disable --config disable --emoji-extension disable >ibus.log 2>&1
exec gnome-shell --wayland --no-x11 --devkit --devkit-args=--monitor-size=1280x900 --wayland-display=wayland-gnome
""")
        cmd = [
            "bwrap",
            "--unshare-net",
            "--die-with-parent",
            "--unshare-pid",
            "--overlay-src",
            "/usr",
            "--overlay-src",
            str(prefix / "usr"),
            "--tmp-overlay",
            "/usr",
            "--symlink",
            "usr/lib",
            "/lib",
            "--symlink",
            "usr/lib",
            "/lib64",
            "--symlink",
            "usr/bin",
            "/bin",
            "--ro-bind",
            "/etc",
            "/etc",
            "--ro-bind",
            "/sys",
            "/sys",
            "--dev",
            "/dev",
            "--proc",
            "/proc",
            "--tmpfs",
            "/tmp",
            "--bind",
            str(work),
            str(work),
            "--ro-bind",
            str(xsock),
            str(xsock),
            "--chdir",
            str(work),
            "--",
            "/bin/bash",
            "start",
        ]
    else:
        rime = home / ".local/share/fcitx5/rime"
        rime.mkdir(parents=True)
        (rime / "default.custom.yaml").write_text(
            "patch:\n  schema_list:\n    - schema: pinyin_simp\n"
        )
        cfg = home / ".config/fcitx5"
        cfg.mkdir(parents=True)
        (cfg / "profile").write_text("""[Groups/0]
Name=Default
Default Layout=us
DefaultIM=rime

[Groups/0/Items/0]
Name=keyboard-us
Layout=

[Groups/0/Items/1]
Name=rime
Layout=

[GroupOrder]
0=Default
""")
        ime = work / "ime"
        ime.write_text("""#!/bin/sh
exec fcitx5 -D --disable xcb,xim,notificationitem,notifications,kimpanel,clipboard,ibusfrontend,fcitx4frontend -u classicui >fcitx.log 2>&1
""")
        ime.chmod(0o700)
        cmd = [
            "kwin_wayland",
            "--virtual",
            "--width",
            "1280",
            "--height",
            "900",
            "--no-lockscreen",
            "--no-global-shortcuts",
            "--no-kactivities",
            "--socket",
            "wayland-plasma",
            "--inputmethod",
            str(ime),
        ]
    return cmd, rime


def exercise(o, work, children, result):
    def start(name, *args, env):
        with (work / (name + ".log")).open("w") as output:
            child = sp.Popen(
                args,
                env=env,
                cwd=work,
                stdout=output,
                stderr=sp.STDOUT,
                start_new_session=True,
            )
        children.append(child)
        return child

    number = 500 + secrets.randbelow(10000)
    display = ":" + str(number)
    lock = Path(f"/tmp/.X{number}-lock")
    xsock = Path(f"/tmp/.X11-unix/X{number}")
    if lock.exists() or xsock.exists():
        raise RuntimeError("X display already in use")
    run, home = work / "run", work / "home"
    run.mkdir(mode=0o700)
    home.mkdir()
    bus = run / "bus"
    if len(str(run / "wayland-plasma").encode()) >= 107:
        raise ValueError("shorter --out path required for Unix sockets")
    address = "unix:path=" + str(bus)
    (work / "bus.conf").write_text(f"""<busconfig><type>session</type>
<listen>{address}</listen><auth>EXTERNAL</auth>
<policy context="default"><allow send_destination="*"/><allow receive_sender="*"/>
<allow own="*"/></policy></busconfig>""")
    auth = work / "auth"
    auth.touch(mode=0o600)
    env = {
        "PATH": os.defpath,
        "HOME": str(home),
        "XDG_RUNTIME_DIR": str(run),
        "DISPLAY": display,
        "XAUTHORITY": str(auth),
        "XDG_CURRENT_DESKTOP": "GNOME" if o.backend == "gnome" else "KDE",
        "XDG_SESSION_TYPE": "wayland",
        "GSETTINGS_BACKEND": "keyfile",
        "GTK_A11Y": "none",
        "LIBGL_ALWAYS_SOFTWARE": "1",
        "LANG": "C.UTF-8",
        "GSK_RENDERER": "cairo",
        "DBUS_SESSION_BUS_ADDRESS": address,
        "DBUS_SYSTEM_BUS_ADDRESS": address,
    }
    sp.run(["xauth", "add", display, ".", secrets.token_hex(16)], env=env, check=True)
    xvfb = start(
        "xvfb",
        o.xvfb,
        display,
        "-screen",
        "0",
        "1600x1200x24",
        "-noreset",
        "-auth",
        auth,
        "-nolisten",
        "tcp",
        env=env,
    )
    wait_for(
        lambda: (
            xsock.is_socket()
            and lock.exists()
            and str(xvfb.pid) == lock.read_text().strip()
        ),
        5,
        xvfb,
    )
    dbus = start("bus", "dbus-daemon", "--nofork", "--config-file=bus.conf", env=env)
    wait_for(bus.is_socket, 5, dbus)
    if o.backend == "plasma":
        env.pop("DISPLAY")
    cmd, rime = desktop(o.backend, work, env, o.gnome_prefix, xsock)
    server = start("shell", *cmd, env=env)
    env["WAYLAND_DISPLAY"] = "wayland-" + o.backend
    way = run / env["WAYLAND_DISPLAY"]
    wait_for(way.is_socket, 20, server)

    def monitor():
        raw = sp.check_output(["wayland-info"], env=env, text=True, timeout=4)
        return "interface: 'wl_output'" in raw

    wait_for(monitor, 25, server)
    time.sleep(1.8)
    print(o.backend, "virtual monitor ready", flush=True)
    control = (
        Input(env, xvfb, lock, server)
        if o.backend == "gnome"
        else KWinInput(way, server)
    )
    keys = control.keys
    try:
        src, dst = [work / d for d in ("茶绘 素材", "导出 目录")]
        src.mkdir()
        dst.mkdir()
        (src / "预览.svo").touch()
        guest = {k: v for k, v in env.items() if k not in ("DISPLAY", "XAUTHORITY")}
        command = [
            sys.executable,
            "-B",
            HERE / "client.py",
            "--root",
            o.root,
            "--fonts",
            o.fonts,
            "--expose",
            src,
            "--expose",
            dst,
            o.program,
            "--trace",
        ]
        client = start("client", *command, env=guest)

        def trace():
            return (work / "client.log").read_text(errors="replace")

        def expect(token, timeout=6):
            wait_for(lambda: token in trace(), timeout, server, client)

        expect("FRAME w=", 12)
        time.sleep(0.65)
        keys((635, 405), "down", "up", "Escape")
        time.sleep(0.45)

        def shot(name):
            img = screenshot(env)
            img.save(work / (name + ".png"))
            return img

        img = shot("initial")
        rect = bbox(img, (243, 246, 245))
        print("window rectangle", rect, flush=True)
        assert rect and rect[2] - rect[0] == 680 and rect[3] - rect[1] == 560, rect
        left, top, right, _bottom = rect
        result["window"] = list(rect)
        first = (left + 85, top + 97)
        second = (left + 85, top + 177)
        keys(first, "down", "up")
        if o.backend == "gnome":
            keys("+Super_L", "space", "-Super_L")
        else:
            sp.run(["fcitx5-remote", "-s", "rime"], env=guest, check=True, timeout=4)
        wait_for(
            lambda: (
                (rime / "user.yaml").exists()
                and "last_build_time" in (rime / "user.yaml").read_text()
            ),
            45,
            server,
            client,
        )
        time.sleep(0.7)
        keys(*"nihao")
        time.sleep(0.45)
        shot("candidate")
        keys("space")
        expect("IME id=1 commit=[你好]")
        assert trace().count("commit=[你好]") == 1
        result["ime"] = "你好"
        print("Rime single commit", flush=True)
        if o.backend == "gnome":
            keys("+Super_L", "space", "-Super_L")
        else:
            sp.run(["fcitx5-remote", "-c"], env=guest, check=True, timeout=4)
        time.sleep(0.4)
        keys("Tab", "F4", "Return")
        expect("rows=2")
        keys("a", "b")
        expect("KEY id=2 state=1 sym=62")
        shot("manual")
        result["portal"] = "no bus, F4, Return, manual typing"
        keys("+Control_L", "a", "-Control_L", "BackSpace")
        empty = trace().count("commit=[] preedit=[]")
        time.sleep(0.65)
        result["idle_empty_ime_batches"] = trace().count("commit=[] preedit=[]") - empty
        peer = start(
            "peer",
            work / "peer",
            *(str(p.as_uri()) + "\r\n" for p in (src, dst, src, dst)),
            env={**guest, "LAB": str(work), "AUI_LAB_NIRI_PID": str(server.pid)},
        )

        def peer_rect():
            return bbox(screenshot(env), (19, 73, 73))

        region = wait_for(peer_rect, 8, peer, server, client)
        time.sleep(0.35)
        region = bbox(shot("source"), (19, 73, 73))
        print("peer rectangle", region, flush=True)
        x0, y0, x1, y1 = region
        # Choose any area of the first field that is not obscured by the source.
        target = next(
            (
                pt
                for pt in [(left + 80, top + 98), (right - 155, top + 98)]
                if not (x0 <= pt[0] < x1 and y0 <= pt[1] < y1)
            ),
            None,
        )
        assert target
        keys(
            "c",
            ((x0 + x1) // 2, (y0 + y1) // 2),
            "down",
            ((x0 + x1) // 2 + 16, (y0 + y1) // 2 - 10),
            (target[0] + 5, target[1] + 4),
            target,
            "up",
        )
        expect("DROP id=1")
        assert f"[{src}]" in trace()
        result["drop"] = src.name
        keys(
            second,
            "down",
            "up",
            "+Control_L",
            "a",
            "-Control_L",
            "+Control_L",
            "v",
            "-Control_L",
        )
        expect("PASTE id=2")
        result["paste"] = "PASTE id=2 [路径/🙂]" in trace()
        assert result["paste"] or "PASTE id=2 []" in trace(), "unexpected paste content"
        print(
            "paste",
            result["paste"],
            "empty IME batches",
            result["idle_empty_ime_batches"],
            flush=True,
        )
        shot("result")
        if o.backend == "gnome":
            keys("+Alt_L", "F4", "-Alt_L")
        else:
            sp.run(
                [
                    "busctl",
                    "--user",
                    "call",
                    "org.kde.KWin",
                    "/component/kwin",
                    "org.kde.kglobalaccel.Component",
                    "invokeShortcut",
                    "s",
                    "Window Close",
                ],
                env=env,
                check=True,
                timeout=5,
            )
        if client.poll() is None and o.backend == "gnome":
            time.sleep(0.4)
            if client.poll() is None:
                keys((right - 24, top + 22), "down", "up")
        assert client.wait(timeout=4) == 0
        assert f"FINAL 1=[{src}] 2=" in trace()
        if result["paste"]:
            assert f"FINAL 1=[{src}] 2=[路径/🙂]" in trace()
        result["close"] = "normal"
        assert (
            list(src.iterdir()) == [src / "预览.svo"]
            and (src / "预览.svo").read_bytes() == b""
        )
        assert not list(dst.iterdir())
        result["unchanged"] = True
    finally:
        control.close()


def main():
    p = argparse.ArgumentParser(description=__doc__)
    p.add_argument("backend", choices=["gnome", "plasma"])
    p.add_argument("--xvfb", type=Path, required=True)
    p.add_argument("--program", type=Path, required=True)
    p.add_argument("--root", type=Path, required=True)
    p.add_argument("--fonts", type=Path, required=True)
    p.add_argument("--gnome-prefix", type=Path, help="Arch overlay directory with usr/")
    p.add_argument("--out", type=Path, required=True)
    p.add_argument("--strict", action="store_true")
    o = p.parse_args()
    for name in ("root", "xvfb", "program", "fonts", "gnome_prefix"):
        if getattr(o, name):
            setattr(o, name, getattr(o, name).resolve(strict=True))
    if o.backend == "gnome" and not o.gnome_prefix:
        p.error("pass --gnome-prefix for this display")
    work = o.out.resolve()
    work.mkdir(mode=0o700, parents=True, exist_ok=False)
    folder = work / "static"
    sp.run(
        [
            sys.executable,
            "build.py",
            "static",
            "--manifest",
            "profiles/tea-preview.json",
            "--output",
            folder,
        ],
        cwd=ROOT,
        check=True,
        stdout=sp.DEVNULL,
    )
    sp.run(
        [
            "cc",
            "-O2",
            "-Wall",
            "-Werror",
            "-I",
            ROOT / "include",
            HERE.parent / "input/tea_source.c",
            folder / "libaui.a",
            "-lwayland-client",
            "-lxkbcommon",
            "-o",
            work / "peer",
        ],
        check=True,
    )
    result = {
        "backend": o.backend,
        "sha256": hashlib.sha256(o.program.read_bytes()).hexdigest(),
    }
    children = []
    try:
        exercise(o, work, children, result)
    finally:
        for process in reversed(children):
            if process.poll() is None:
                os.killpg(process.pid, signal.SIGTERM)
                try:
                    process.wait(timeout=3)
                except sp.TimeoutExpired:
                    os.killpg(process.pid, signal.SIGKILL)
                    process.wait()
        (work / "result.json").write_text(
            json.dumps(result, ensure_ascii=False, indent=2) + "\n"
        )
    print(result, flush=True)
    if o.strict and (not result["paste"] or result["idle_empty_ime_batches"] > 1):
        raise SystemExit("unexpected stale paste or repeated empty IME response")


if __name__ == "__main__":
    main()
