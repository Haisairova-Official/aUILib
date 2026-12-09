"""Start a private X server and run niri with an isolated runtime and session bus."""

import argparse
import json
import os
import secrets
import signal
import subprocess as sp
import sys
import time
from pathlib import Path

root = Path(__file__).resolve().parent
work = Path(os.environ["LAB"])
invocation = Path.cwd()
os.chdir(work)


class Clients:
    """Only the aUILib test clients run under QEMU. Keep niri, XTest and
    independent reference programs on the host."""
    def __init__(self, args):
        self.output = (invocation / args.build_dir).resolve(strict=True)
        self.guest = []
        if args.runtime_root:
            if args.sysroot or not (args.tea or args.form):
                raise ValueError("use --runtime-root only with native --tea or --form")
            self.guest = [sys.executable, root.parents[1] / "portability/client.py", "--root",
                          (invocation / args.runtime_root).resolve(strict=True)]
            if args.runtime_fonts:
                self.guest += ["--fonts", (invocation / args.runtime_fonts).resolve(strict=True)]
            if args.hide_fonts:
                self.guest += ["--hide-fonts"]
        self.cc = ["gcc"]
        self.prefix = []
        if args.sysroot:
            path = (invocation / args.sysroot).resolve(strict=True)
            if path.name not in ("aarch64-linux-gnu", "riscv64-linux-gnu"):
                raise ValueError("--sysroot should end with a supported target triple")
            self.cc = ["clang", "--target=" + path.name, "--sysroot=" + str(path), "-fuse-ld=lld"]
            self.prefix = ["qemu-" + path.name.split("-")[0], "-L", str(path)]
            print("QEMU clients:", path.name)



def run(*cmd, **kw):
    return sp.check_output(cmd, stderr=sp.STDOUT, text=True, timeout=4, **kw)


children = []


def start(name, *cmd, **kw):
    with open(name + ".log", "w") as log:
        x = sp.Popen(cmd, stdout=log, stderr=log, **kw)
    children.append(x)
    return x


def await_result(f, proc, delay=6):
    end = time.monotonic() + delay
    while time.monotonic() < end:
        assert proc.poll() is None, (proc.args, proc.returncode)
        v = f()
        if v:
            return v
        time.sleep(0.05)
    raise RuntimeError(proc.args)


def lab():
    assert all(
        not os.getenv(k)
        for k in ["DISPLAY", "WAYLAND_DISPLAY", "NIRI_SOCKET", "WAYLAND_SOCKET"]
    )
    assert (
        work.name.startswith("aui.")
        and Path(os.environ["XDG_RUNTIME_DIR"]) == work / "run"
    )
    assert os.environ.get("DBUS_SESSION_BUS_ADDRESS", "").startswith(
        "unix:path=" + str(work / "run/bus")
    )
    run(
        "gcc",
        "-Wall",
        "-Wextra",
        "-Werror",
        root / "keys.c",
        "-o",
        work / "keys",
        "-lX11",
        "-lXtst",
    )
    number = secrets.randbelow(10000) + 500
    display = ":" + str(number)
    os.environ["DISPLAY"] = display
    Path("auth").touch(mode=0o600)
    run("xauth", "-f", str(work / "auth"), "add", display, ".", secrets.token_hex(16))
    xvfb = start(
        "xvfb",
        os.environ["AUI_XVFB"],
        display,
        "-screen",
        "0",
        "1600x1200x24",
        "-noreset",
        "-auth",
        str(work / "auth"),
        "-nolisten",
        "tcp",
    )

    def ready():
        lock = Path(f"/tmp/.X{number}-lock")
        return (
            lock.exists()
            and lock.read_text().strip() == str(xvfb.pid)
            and Path(f"/tmp/.X11-unix/X{number}").exists()
        )

    await_result(ready, xvfb)
    time.sleep(0.2)
    print("Xvfb PID", xvfb.pid, display)
    print([l for l in run("xdpyinfo").splitlines() if "dimensions" in l])
    Path("niri.kdl").write_text("""input {
 keyboard {
  repeat-delay 250
  repeat-rate 35
 }
}
output "winit" {
 scale 1.75
}
animations { off; }
layout { default-column-width { proportion 1.0; }; }
""")
    if "--drag" in sys.argv or "--tea" in sys.argv:
        p = Path("niri.kdl")
        p.write_text(p.read_text().replace("proportion 1.0", "proportion 0.5"))
    niri = start("niri", "niri", "--config", str(work / "niri.kdl"))
    runtime = work / "run"
    sock = await_result(lambda: next(runtime.glob("niri.*.sock"), None), niri)
    way = await_result(
        lambda: next((p for p in runtime.glob("wayland-*") if p.is_socket()), None),
        niri,
    )
    assert sock.name.endswith(f".{niri.pid}.sock")
    os.environ.update(AUI_LAB_XVFB_PID=str(xvfb.pid), AUI_LAB_NIRI_PID=str(niri.pid))
    os.environ.update(NIRI_SOCKET=str(sock), WAYLAND_DISPLAY=way.name)
    print("nested niri", sock, way)
    outputs = run("niri", "msg", "-j", "outputs")
    Path("outputs.json").write_text(outputs)
    assert json.loads(outputs)["winit"]["logical"]["scale"] == 1.75
    print(outputs)

    print(
        [
            l
            for l in run("wayland-info").splitlines()
            if "text_input" in l or "input_method" in l
        ]
    )
    os.environ.pop("DISPLAY")
    if "--tea" in sys.argv:
        import tea
        return tea.test(root, work, run, start, await_result, niri, xvfb, display, ready, way, clients)
    if "--waitset" in sys.argv:
        import waitset

        return waitset.test(root, work, run, start, niri, way, clients)
    if "--group" in sys.argv:
        import group

        return group.test(root, work, run, start, niri, way, clients)
    if "--repeat" in sys.argv:
        import repeat

        return repeat.test(
            root, work, run, start, await_result, niri, xvfb, display, ready, way, clients
        )
    if "--drag" in sys.argv:
        import drag

        return drag.test(
            root, work, run, start, await_result, niri, xvfb, display, ready, way, clients
        )
    if "--clipboard" in sys.argv:
        import clip

        return clip.test(
            root, work, run, start, await_result, niri, xvfb, display, ready, way, clients
        )
    home = Path.home()
    config = home / ".config/fcitx5"
    config.mkdir(parents=True)
    (config / "profile").write_text("""[Groups/0]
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
    data = home / ".local/share/fcitx5/rime"
    data.mkdir(parents=True)
    (data / "default.custom.yaml").write_text("""patch:
  schema_list:
    - schema: pinyin_simp
""")
    fc = start(
        "fcitx",
        "fcitx5",
        "-D",
        "--disable",
        "xcb,xim,notificationitem,notifications,kimpanel,clipboard,ibusfrontend,fcitx4frontend",
        "-u",
        "classicui",
        "--verbose",
        "key_trace=5,waylandim=5",
    )
    time.sleep(1.2)
    # Cross userspace builds the font cache in this lab's empty home.
    # Use the target-compatible fontconfig syntax and allow a cold start.
    fonts = {"FONTCONFIG_FILE": str(root.parents[1] / "platform/fonts.conf")} if clients.prefix else {}
    app = start(
        "example",
        *clients.prefix, *clients.guest,
        clients.output
        / ("form" if "--form" in sys.argv else "mini" if "--mini" in sys.argv else ("all-input" if "--all-input" in sys.argv else "input"))
        / "example",
        "--trace",
        env={**os.environ, **fonts, "WAYLAND_DEBUG": "1"},
    )
    await_result(lambda: "org.auilib.Input" in run("niri", "msg", "-j", "windows"), app, 45 if clients.prefix else 6)
    time.sleep(0.5)

    def keys(*names):
        assert (
            xvfb.poll() is None
            and niri.poll() is None
            and app.poll() is None
            and ready()
        )
        run(work / "keys", display, str(xvfb.pid), str(niri.pid), *names)

    print("fcitx", run("fcitx5-remote", "-s", "rime"), run("fcitx5-remote", "-n"))
    await_result(
        lambda: (
            (data / "user.yaml").exists()
            and "last_build_time" in (data / "user.yaml").read_text()
        ),
        fc,
        15,
    )
    time.sleep(0.8)
    assert run("fcitx5-remote", "-n").strip() == "rime"
    keys(*"nihao")
    # Hold the active composition open longer than the configured repeat delay.
    time.sleep(0.8)
    run("grim", "before.png")
    keys("space")
    time.sleep(0.6)
    run("grim", "after.png")
    if "--second" in sys.argv:
        keys("Tab")
        time.sleep(0.4)
        run("fcitx5-remote", "-s", "rime")
        time.sleep(0.4)
        keys(*"nihao")
        time.sleep(0.6)
        run("grim", "second.png")
        keys("Escape")
        time.sleep(0.5)
        run("grim", "cancel.png")
    if clients.guest:
        # The isolated client cannot access the session bus. The menu must
        # hand focus back and allow actual keyboard input after failure.
        run("fcitx5-remote", "-c")
        await_result(lambda: run("fcitx5-remote").strip() == "1", fc)
        marker = Path("example.log").stat().st_size
        keys("F4")
        await_result(lambda: b"FOCUS id=3 " in Path("example.log").read_bytes()[marker:], app)
        keys("Return")
        await_result(lambda: b"FOCUS id=2 " in Path("example.log").read_bytes()[marker:], app)
        keys("slash","t","m","p")
        run("grim", "manual.png")
    if "--portal" in sys.argv:
        assert "--form" in sys.argv and "--second" in sys.argv
        helper=start("portal",sys.executable,root.parents[1]/"portal/server.py",work,
                     env={**os.environ,"AUI_PRIVATE_BUS":"yes"})
        await_result(lambda: (work/"ready").exists(),helper)
        run("fcitx5-remote","-c")
        keys("F4","Return")
        await_result(lambda: (work/"parent_verified").exists(),helper)
        assert (work/"parent_verified").read_text()=="选择输出目录"
        time.sleep(.5)
        run("grim","directory.png")
    print("rime", run("fcitx5-remote", "-n"))
    print(run("niri", "msg", "-j", "windows")[:500])
    run(
        "niri",
        "msg",
        "action",
        "close-window",
        "--id",
        str(
            next(
                w["id"]
                for w in json.loads(run("niri", "msg", "-j", "windows"))
                if w["pid"] == app.pid or (clients.guest and w["app_id"] == "org.auilib.Input")
            )
        ),
    )
    assert app.wait(timeout=2) == 0
    trace = (
        "\n".join(
            l
            for l in Path("example.log").read_text().splitlines()
            if l.startswith(("IME", "KEY", "FOCUS", "FINAL"))
        )
        + "\n"
    )
    Path("trace.txt").write_text(trace)
    assert "scale=210" in trace and "failed=1" not in trace
    assert "preedit=[ni hao]" in trace and trace.count("commit=[你好]") == 1
    if "--portal" in sys.argv:
        assert "FINAL 1=[你好] 2=[/tmp/茶 绘/资料]" in trace
    elif clients.guest:
        assert "FINAL 1=[你好] 2=[/tmp]" in trace
        print("PASS Rime commit, preedit cancellation, manual path with no session bus")
    elif "--mini" in sys.argv:
        assert "FINAL text=[你好] preedit=[]" in trace
    else:
        assert "FINAL 1=[你好] 2=[]" in trace
    assert " state=2 " not in trace
    if "--all-input" in sys.argv:
        assert "repeat_info(35, 250)" in Path("example.log").read_text()
    if "--second" in sys.argv:
        assert any(
            "IME id=2 " in l and "preedit=[ni hao]" in l for l in trace.splitlines()
        )
    print(trace, end="")


if __name__ == "__main__":
    signal.signal(signal.SIGTERM, lambda *_: sys.exit(143))
    parser = argparse.ArgumentParser(description="Isolated nested niri and Xvfb tests")
    tests = parser.add_mutually_exclusive_group()
    tests.add_argument("--mini", action="store_true")
    tests.add_argument("--tea", action="store_true")
    tests.add_argument("--form", action="store_true")
    parser.add_argument("--portal", action="store_true")
    tests.add_argument("--waitset", action="store_true")
    tests.add_argument("--group", action="store_true")
    for option in ("--repeat", "--clipboard", "--drag", "--all-input"):
        tests.add_argument(option, action="store_true")
    parser.add_argument(
        "--second", action="store_true", help="Rime only: move preedit and cancel"
    )
    parser.add_argument("--build-dir", type=Path, default=root.parents[2] / "build")
    parser.add_argument("--sysroot", type=Path, help="cross client sysroot ending in target triple")
    parser.add_argument("--runtime-root",type=Path)
    parser.add_argument("--runtime-fonts",type=Path)
    parser.add_argument("--hide-fonts",action="store_true")
    args = parser.parse_args()
    if args.runtime_root and args.form and (not args.second or args.portal):
        parser.error("an isolated IME run requires --form --second without --portal")
    clients = Clients(args)
    try:
        lab()
    finally:
        for c in reversed(children):
            if c.poll() is None:
                c.terminate()
            try:
                c.wait(timeout=1)
            except sp.TimeoutExpired:
                c.kill()
                c.wait()
