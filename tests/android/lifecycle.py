"""Exercise the built samples on the isolated, disposable API 30 test AVD.

Requires Pillow and Android platform-tools. From the SDK lab directory run
  python3 /path/to/tests/android/lifecycle.py --read-fds
  python3 /path/to/tests/android/lifecycle.py --read-fds --only ime --editor-cycles
Use --read-fds only on this disposable AVD. It temporarily restarts *its*
adbd with the SDK's root command to count file descriptors of the two apps.
Without that flag no privileged operation is attempted. No server is stopped.
"""
import argparse
import io
from pathlib import Path
import re
import subprocess as sp
import time

from PIL import Image

SERIAL = "emulator-5580"
AVD = "aui-30-google_apis"
APPS = {"canvas": "org.auilib.p8canvas", "ime": "org.auilib.p8demo"}
NATIVE = "android.app.NativeActivity"
BLUE = (22, 90, 202)
GREEN = (20, 172, 156)
FIELD = (210, 223, 237)


def adb(*args, binary=False):
    result = sp.run(["adb", "-s", SERIAL, *map(str, args)], check=True,
                    stdout=sp.PIPE, timeout=45)
    return result.stdout if binary else result.stdout.decode().strip()


def shell(command):
    return adb("shell", command)


def identify():
    assert adb("get-serialno") == SERIAL
    assert shell("getprop ro.kernel.qemu") == "1"
    assert shell("getprop ro.kernel.qemu.avd_name") == AVD
    assert shell("getprop sys.boot_completed") == "1"
    abis = shell("getprop ro.product.cpu.abilist64")
    if "arm64-v8a" not in abis.split(","):
        raise RuntimeError(f"{SERIAL}: arm64-v8a unavailable ({abis})")
    print(SERIAL, AVD, "API", shell("getprop ro.build.version.sdk"), "ABIs", abis,
          "bridge", shell("getprop ro.dalvik.vm.native.bridge"), flush=True)


def wait_for(probe, title, timeout=20):
    deadline = time.monotonic() + timeout
    while time.monotonic() < deadline:
        value = probe()
        if value:
            return value
        time.sleep(0.08)
    raise RuntimeError("timeout waiting for " + title)


def status(pkg, active):
    state = shell(f"dumpsys activity {pkg} | grep 'mResumed='; "
                  f"dumpsys SurfaceFlinger --list | grep -F '{pkg}/{NATIVE}' || true")
    target = f"mResumed={'true' if active else 'false'} mStopped={'false' if active else 'true'}"
    # Match the actual buffer layer. ActivityRecord and root container
    # layers remain registered even while the window has no Surface.
    surface = any(line.startswith(pkg + "/" + NATIVE + "#") for line in state.splitlines())
    panel = any(line.startswith("Panel:" + pkg + "/") for line in state.splitlines())
    return target in state and surface == active and (active or not panel)


def launch(pkg):
    result = shell(f"am start -n {pkg}/{NATIVE} -a android.intent.action.MAIN "
                   "-c android.intent.category.LAUNCHER -f 0x10200000 2>&1")
    assert "Error" not in result, result
    wait_for(lambda: status(pkg, True), pkg + " resumed with a Surface")


def foreground(pkg):
    focus = shell("dumpsys window | grep mCurrentFocus || true")
    return pkg + "/" in focus


def screen():
    png = adb("exec-out", "screencap", "-p", binary=True)
    return Image.open(io.BytesIO(png)).convert("RGB")


def locate(landscape=False):
    im = screen()
    if (im.width > im.height) != landscape:
        return None
    x = im.width // 2
    blue = [y for y in range(im.height) if im.getpixel((x, y)) == BLUE]
    if not blue:
        return None
    top, bottom = min(blue), max(blue)
    u = (bottom - top + 1) / 14
    if u < 2:
        return None
    return im, x, (bottom + top) // 2, u


def key(name):
    shell("input keyevent KEYCODE_" + name)


def tap(x, y):
    shell(f"input tap {x} {y}")


def rotate(pkg, n):
    shell(f"settings put system user_rotation {n}")
    wait_for(lambda: status(pkg, True), "activity after rotation")
    return wait_for(lambda: locate(bool(n)), "rendered and rotated NativeActivity")


def fds(pid):
    count = shell(f"ls /proc/{pid}/fd | wc -l")
    assert int(count) > 0, "Cannot inspect the app process"
    return int(count)


def memory(pkg):
    info = shell("dumpsys meminfo " + pkg)
    for line in info.splitlines():
        if any(label in line for label in ("Native Heap:", "Views:", "AppContexts:")):
            print(" ".join(line.split()), flush=True)


def open_editor(pkg):
    wait_for(lambda: foreground(pkg), "application focus before editing")
    def field():
        im = screen()
        x = im.width // 2
        rows = [y for y in range(im.height) if im.getpixel((x, y)) == FIELD]
        # After HOME the task snapshot can show the reduced, keyboard-
        # constrained layout for a frame. Wait for the new full-size canvas.
        if rows and max(rows) - min(rows) + 1 == 13 * (im.width // 64):
            return x, (min(rows) + max(rows)) // 2
        return None
    def stable():
        pos = field()
        if pos and field() == pos:
            return pos
        return None
    x, y = wait_for(stable, "settled editor outline")
    tap(x, y)
    # Dialog and application-panel titles differ. Check the app identity
    # and actual EditText input connection, independent of the window type.
    def connected():
        info = shell("dumpsys input_method")
        return ("mServedView=android.widget.EditText" in info and
                "mInputShown=true" in info and foreground(pkg))
    wait_for(connected, "focused system EditText with soft input shown")


def editor_bounds(pkg):
    """Compare actual API 30 dialog and IME frames, not just logical layout."""
    focus = shell("dumpsys window | grep mCurrentFocus || true")
    match = re.search(r"mCurrentFocus=Window\{(\w+) ", focus)
    if not match or pkg + "/" not in focus:
        return None
    windows = shell("dumpsys window windows")
    layer = next((w for w in windows.split("Window #")
                  if "Window{" + match[1] + " " in w.splitlines()[0]), "")
    frame = re.search(r"\bmFrame=\[\d+,(\d+)\]\[\d+,(\d+)\]", layer)
    keyboard = re.search(r"mType=ITYPE_IME, mFrame=\[\d+,(\d+)\]\[\d+,\d+\], mVisible=true",
                         windows)
    if frame and keyboard and 0 < int(frame[1]) < int(frame[2]) <= int(keyboard[1]):
        return int(frame[1]), int(frame[2]), int(keyboard[1])
    return None


def inspect_input(pkg, insert=False):
    open_editor(pkg)
    if insert:
        shell("input text Aui50")
    # A non-interactive adb shell on API 30 has no usable /dev/tty.
    def content():
        xml = shell('f=$(mktemp /data/local/tmp/aui-edit-XXXXXX) || exit 1; '
                    'uiautomator dump "$f" && cat "$f"; rm -f "$f"')
        return f'package="{pkg}"' in xml and 'text="Aui50"' in xml
    wait_for(content, "saved editor text")
    top, bottom, ime = wait_for(lambda: editor_bounds(pkg), "editor above IME")
    print(pkg, "system EditText roundtrip Aui50, y range", top, bottom,
          "keyboard starts at", ime, flush=True)


def probe(name, args):
    pkg = APPS[name]
    apk = (args.apk_dir / name / (pkg + ".apk")).resolve(strict=True)
    assert "Success" in adb("install", "-r", apk)
    assert "primaryCpuAbi=arm64-v8a" in shell("dumpsys package " + pkg)
    shell("am force-stop " + pkg)
    launch(pkg)
    wait_for(lambda: foreground(pkg), "application focus")
    pid = int(shell("pidof " + pkg))
    print(pkg, "pid", pid, "ARM64 package", flush=True)
    initial, x, y, _ = wait_for(locate, "portrait canvas")
    for _ in range(3):
        tap(x, y)
    if name == "canvas":
        assert GREEN not in dict((c, n) for n, c in initial.getcolors(1 << 24))
        wait_for(lambda: GREEN in {c for n, c in screen().getcolors(1 << 24)}, "button action")
    else:
        inspect_input(pkg, True)
    rotate(pkg, 1)
    after, _, _, _ = rotate(pkg, 0)
    if name == "canvas":
        assert GREEN in {c for n, c in after.getcolors(1 << 24)}, "rotation lost counter"
    else:
        inspect_input(pkg)
    print(pkg, "rotation portrait -> landscape -> portrait, sample state preserved", flush=True)
    memory(pkg)
    counts = []
    for i in range(1, args.rounds + 1):
        if args.editor_cycles and name == "ime" and i > 1:
            # The rotation check already opened the editor for cycle one.
            open_editor(pkg)
        key("HOME")
        wait_for(lambda: status(pkg, False), pkg + " stopped without a Surface")
        launch(pkg)
        assert int(shell("pidof " + pkg)) == pid
        if args.read_fds:
            counts.append(fds(pid))
        if i == 1 or i % 10 == 0 or i == args.rounds:
            wait_for(locate, "canvas after background cycle")
            print(pkg, "completed", i, "stop/recreate/resume cycles",
                  "with EditText" if args.editor_cycles and name == "ime" else "",
                  "FDs", counts[-1] if counts else "not sampled", flush=True)
    memory(pkg)
    if counts:
        # Ignore startup and asynchronous compositor fences, but require a
        # bounded count with no per-cycle growth across steady-state samples.
        stable = counts[5:] or counts
        print(pkg, "FD min/max/final", min(stable), max(stable), stable[-1], flush=True)
        assert max(stable) - min(stable) <= 8, counts
    if name == "canvas":
        assert GREEN in {c for n, c in screen().getcolors(1 << 24)}
    else:
        inspect_input(pkg)
        key("HOME")
        wait_for(lambda: status(pkg, False), "editor shutdown")
        launch(pkg)
    wait_for(lambda: foreground(pkg), "focus before BACK")
    key("BACK")
    wait_for(lambda: not foreground(pkg) and "mResumed=" not in shell("dumpsys activity " + pkg),
             "NativeActivity finished after BACK")
    print(pkg, "BACK closed activity PASS", flush=True)


def main():
    if not __debug__:
        raise SystemExit("Run without -O so all AVD identity checks remain enabled.")
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--read-fds", action="store_true")
    parser.add_argument("--editor-cycles", action="store_true",
                        help="open the native EditText before every IME activity stop")
    parser.add_argument("--rounds", type=int, default=50)
    parser.add_argument("--apk-dir", type=Path, default=Path.cwd())
    parser.add_argument("--only", choices=APPS)
    args = parser.parse_args()
    assert args.rounds > 0
    identify()
    prefs = ["system accelerometer_rotation", "system user_rotation"]
    if args.only != "canvas":
        prefs.append("secure show_ime_with_hard_keyboard")
    old = {name: shell("settings get " + name) for name in prefs}
    elevate = args.read_fds and shell("id -u") != "0"
    try:
        if elevate:
            print(adb("root"), flush=True)
            adb("wait-for-device")
            identify()
            assert shell("id -u") == "0", "This test AVD does not support adbd root"
        shell("settings put system accelerometer_rotation 0; settings put system user_rotation 0")
        if args.only != "canvas":
            shell("settings put secure show_ime_with_hard_keyboard 1")
        for name in ([args.only] if args.only else APPS):
            probe(name, args)
    finally:
        try:
            for name, value in old.items():
                if re.fullmatch("[0-9]+", value):
                    shell("settings put " + name + " " + value)
                elif value == "null":
                    shell("settings delete " + name)
        finally:
            if elevate:
                print(adb("unroot"), flush=True)
                adb("wait-for-device")
                assert adb("get-serialno") == SERIAL and shell("id -u") != "0"
    print("Android ARM64 application lifecycle PASS", flush=True)


if __name__ == "__main__":
    main()
