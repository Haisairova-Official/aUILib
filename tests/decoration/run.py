"""Run the decoration example on private niri and KWin compositors.

Pass --sysroots DIR for all three architectures, --xvfb PATH for a private
Xvfb binary, or --private-only to run just the no-protocol regression.
"""
import argparse
from contextlib import ExitStack, contextmanager
import json
import os
from pathlib import Path
import re
import secrets
import shutil
import subprocess as sp
import sys
import tempfile
import time

HERE = Path(__file__).resolve().parent
ROOT = HERE.parents[1]
sys.path.insert(0, str(HERE.parent / "input"))
import check


def build(out, root, handoff=False):
    name = root.name if root else "host"
    folder = out / (name + ("-handoff" if handoff else ""))
    folder.mkdir()
    target, cc, prefix = [], ["cc"], []
    if root:
        target = ["--target-triple", root.name, "--sysroot", root]
        cc = ["clang", "--target=" + root.name, "--sysroot=" + str(root), "-fuse-ld=lld"]
        prefix = ["qemu-" + root.name.split("-")[0], "-L", root]
    cc += ["-Os", "-Wall", "-Wextra", "-Werror", "-std=gnu11"]
    profile = ROOT / "profiles/decoration.json"
    if handoff:
        data = json.loads(profile.read_text())
        data["handoffWindowControls"] = True
        profile = folder / "manifest.json"
        profile.write_text(json.dumps(data))
    sp.run([sys.executable, "build.py", "lib", "--compact", *target, "--manifest",
            profile, "--output", folder], cwd=ROOT, check=True)
    lib = folder / "libaui.so"
    if not handoff:
        check.compile_client(out, lib, cc, HERE / "missing.c")
        # The existing fixture's ime-missing path closes after one frame.
        check.exercise(out, "ime-missing", [*prefix, out / "client"])
    demo = folder / "demo"
    sp.run([*cc, "-I", ROOT / "include", ROOT / "examples/decoration.c", lib,
            "-Wl,-rpath," + str(folder), "-o", demo], check=True)
    return [*prefix, demo, "--probe"]


@contextmanager
def service(directory, env, command, ready):
    log = directory / (Path(command[0]).name + ".log")
    with log.open("w") as output, sp.Popen(command, env=env, cwd=directory,
                                          stdout=output, stderr=sp.STDOUT) as process:
        try:
            deadline = time.monotonic() + 10
            while process.poll() is None and time.monotonic() < deadline:
                result = ready(process)
                if result:
                    yield result
                    return
                time.sleep(.04)
            raise RuntimeError(f"Service failed to start: {command}")
        except BaseException:
            print(log.read_text(errors="replace")[-2500:], file=sys.stderr)
            raise
        finally:
            if process.poll() is None:
                process.terminate()
                try:
                    process.wait(timeout=3)
                except sp.TimeoutExpired:
                    process.kill()


@contextmanager
def compositor(name, xvfb):
    with tempfile.TemporaryDirectory(prefix="aui-dec-") as tmp, ExitStack() as stack:
        d = Path(tmp)
        home, run = d / "home", d / "run"
        home.mkdir()
        run.mkdir(mode=0o700)
        env = dict(PATH=os.defpath, HOME=str(home), XDG_RUNTIME_DIR=str(run),
                   XDG_CURRENT_DESKTOP=name, XDG_SESSION_TYPE="wayland", TMPDIR=tmp,
                   LANG="C.UTF-8", LIBGL_ALWAYS_SOFTWARE="1")
        (d / "bus.conf").write_text(f"""<busconfig><type>session</type>
<listen>unix:path={run}/bus</listen><auth>EXTERNAL</auth>
<policy context="default"><allow send_destination="*"/>
<allow receive_sender="*"/><allow own="*"/></policy></busconfig>""")
        stack.enter_context(service(d, env, ["dbus-daemon", "--nofork", "--config-file=bus.conf"],
                                    lambda _: (run / "bus").is_socket()))
        env["DBUS_SESSION_BUS_ADDRESS"] = "unix:path=" + str(run / "bus")
        if name == "niri":
            number = 500 + secrets.randbelow(10000)
            display = ":" + str(number)
            lock = Path(f"/tmp/.X{number}-lock")
            sock = Path(f"/tmp/.X11-unix/X{number}")
            env.update(DISPLAY=display, XAUTHORITY=str(d / "auth"))
            (d / "auth").touch(mode=0o600)
            sp.run(["xauth", "add", display, ".", secrets.token_hex(16)], env=env, check=True)
            stack.enter_context(service(d, env, [xvfb, display, "-screen", "0", "1600x1200x24",
                "-noreset", "-auth", str(d / "auth"), "-nolisten", "tcp"],
                lambda p: sock.is_socket() and lock.exists() and lock.read_text().strip() == str(p.pid)))
            (d / "niri.kdl").write_text('output "winit" { scale 1.75; }\nanimations { off; }\n')
            cmd = ["niri", "--config", str(d / "niri.kdl")]
        else:
            cmd = ["kwin_wayland", "--virtual", "--no-lockscreen", "--no-global-shortcuts",
                   "--no-kactivities", "--socket", "wayland-kwin", "--width", "1000", "--height", "740"]
        env["WAYLAND_DISPLAY"] = stack.enter_context(service(d, env, cmd,
            lambda _: next((p.name for p in run.glob("wayland-*") if p.is_socket()), None)))
        yield env


def exercise(name, env, command, handoff):
    data = sp.check_output(command, text=True, env=env, timeout=10)
    print(name, "handoff" if handoff else "auto", command[-2], flush=True)
    print(data, end="", flush=True)
    frames = {}
    for line in data.splitlines():
        stage, flags, count, scale = map(int, re.fullmatch(
            r"stage=(\d+) flags=(\d+) buttons=(\d+) scale=(\d+)", line).groups())
        assert not flags & 64
        assert bool(flags & 1) == (not handoff and not flags & (2 | 8))
        assert count == (3 if flags & 1 else 0)
        frames[stage] = (flags, scale)
    assert set(frames) == {0, 1, 2, 3, 4}
    assert frames[1][0] & 4 and not frames[2][0] & 4
    if name == "niri":
        assert frames[0][1] == 210
        assert not frames[0][0] & 2
    else:
        assert frames[0][0] & 2 and frames[0][0] & 32
        assert bool(frames[3][0] & 2) == handoff
        assert frames[4][0] & 2


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--xvfb", default=shutil.which("Xvfb"))
    parser.add_argument("--sysroots", type=Path)
    parser.add_argument("--private-only", action="store_true")
    args = parser.parse_args()
    if not args.xvfb and not args.private_only:
        parser.error("Install Xvfb or provide --xvfb PATH")
    with tempfile.TemporaryDirectory() as tmp:
        out = Path(tmp)
        check.compile_server(out)
        targets = [None]
        if args.sysroots:
            targets += [(args.sysroots / (a + "-linux-gnu")).resolve(strict=True)
                        for a in ("aarch64", "riscv64")]
        probes = [build(out, t) for t in targets]
        if not args.private_only:
            forced = build(out, None, True)
            for name in ("niri", "kwin"):
                with compositor(name, Path(args.xvfb).resolve(strict=True)) as env:
                    for command in probes:
                        exercise(name, env, command, False)
                    exercise(name, env, forced, True)
    print("Decoration tests PASS")


if __name__ == "__main__":
    main()
