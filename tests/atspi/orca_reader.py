"""Verify Orca 51's silent speech output and the reader's AT-SPI method calls.

Run with Xvfb and Orca installed, or pass --xvfb PATH and --prefix /path/to/usr
for locally unpacked packages. Requires dbus-monitor, xauth and check.py's
desktop prerequisites. --output DIR preserves the logs in a new directory.

The host has no window manager. Request progress updates for all applications.
The separate gdbus driver supplies focus, editing and button activation. Orca
must independently read the changed objects and generate the expected output.
No real audio server, user preferences or existing graphical session are used.
"""
import argparse
import ast
from contextlib import ExitStack
import os
from pathlib import Path
import re
import secrets
import shutil
import subprocess as sp
import sys
import tempfile
import time

import check


def wait(process, ready, label):
    deadline = time.monotonic() + 12
    while process.poll() is None and time.monotonic() < deadline:
        if ready():
            return
        time.sleep(.03)
    raise RuntimeError(f"Failed waiting for {label}, child status {process.poll()}")


def reader_env(d, prefix):
    # Use a new environment throughout, including for D-Bus activation.
    env = dict(PATH=os.defpath, HOME=str(d), TMPDIR=str(d), LANG="C.UTF-8",
               XDG_CONFIG_HOME=str(d), XDG_CACHE_HOME=str(d), XDG_RUNTIME_DIR=str(d),
               XDG_SESSION_TYPE="x11", GDK_BACKEND="x11", GIO_USE_VFS="local",
               GSETTINGS_BACKEND="keyfile", PYTHONDONTWRITEBYTECODE="1",
               ALSA_CONFIG_PATH=str(d / "alsa.conf"), GST_AUDIO_SINK="fakesink",
               PULSE_SERVER=f"unix:{d}/no-pulse", PIPEWIRE_REMOTE="no-pipewire",
               SPEECHD_ADDRESS=f"unix_socket:{d}/no-speech", SPEECHD_CMD="/usr/bin/false",
               BRLAPI_HOST=":65430", DBUS_SYSTEM_BUS_ADDRESS=f"unix:path={d}/no-system")
    (d / "alsa.conf").write_text("pcm.!default { type null }\n")
    if prefix:
        lib = prefix / "lib"
        py = f"python{sys.version_info.major}.{sys.version_info.minor}"
        env.update(PATH=f"{prefix}/bin:{os.defpath}", LD_LIBRARY_PATH=str(lib),
                   GI_TYPELIB_PATH=str(lib / "girepository-1.0"),
                   PYTHONPATH=str(lib / py / "site-packages"),
                   XDG_DATA_DIRS=f"{prefix}/share:/usr/share")
        schema = prefix / "share/glib-2.0/schemas/org.gnome.Orca.gschema.xml"
        shutil.copyfile(schema, d / schema.name)
        sp.run(["glib-compile-schemas", "--strict", d], env=env, check=True)
        env["GSETTINGS_SCHEMA_DIR"] = str(d)
    for group, key, value in [("Braille", "enabled", "false"), ("Sound", "enabled", "false"),
                              ("Speech", "speak-progress-bar-updates", "true"),
                              ("Speech", "progress-bar-speech-interval", "0"),
                              ("Speech", "progress-bar-speech-verbosity", "all")]:
        schema = f"org.gnome.Orca.{group}:/org/gnome/orca/default/{group.lower()}/"
        sp.run(["gsettings", "set", schema, key, value], env=env, check=True)
    return env


def private_desktop(d, env, args, stack, start):
    n = 500 + secrets.randbelow(10000)
    display, auth = f":{n}", d / "auth"
    auth.touch(mode=0o600)
    env.update(DISPLAY=display, XAUTHORITY=str(auth))
    sp.run(["xauth", "add", display, ".", secrets.token_hex(16)], env=env, check=True)
    xvfb = start([args.xvfb, display, "-screen", "0", "1280x960x24", "-auth", auth,
                  "-noreset", "-nolisten", "tcp"], "xvfb")
    lock = Path(f"/tmp/.X{n}-lock")
    sock = Path(f"/tmp/.X11-unix/X{n}")
    wait(xvfb, lambda: sock.is_socket() and lock.exists() and
         lock.read_text().strip() == str(xvfb.pid), "our private X server")
    # Allow only the accessibility bus launcher to auto-start on this session.
    service = Path("/usr/share/dbus-1/services/org.a11y.Bus.service")
    (d / service.name).symlink_to(service.resolve(strict=True))
    cfg = d / "bus.conf"
    cfg.write_text(f"""<busconfig><type>session</type><listen>unix:tmpdir={d}</listen>
<servicedir>{d}</servicedir><auth>EXTERNAL</auth><policy context="default">
<allow send_destination="*"/><allow receive_sender="*"/><allow own="*"/>
</policy></busconfig>""")
    session = stack.enter_context(check.server(
        ["dbus-daemon", f"--config-file={cfg}", "--nofork", "--print-address=1"], env))
    env["DBUS_SESSION_BUS_ADDRESS"] = check.line(session)
    answer = sp.check_output(["gdbus", "call", "--session", "--dest", "org.a11y.Bus",
                              "--object-path", "/org/a11y/bus", "--method",
                              "org.a11y.Bus.GetAddress"], env=env, text=True, timeout=10)
    env["AT_SPI_BUS_ADDRESS"] = ast.literal_eval(answer)[0]
    assert env["AT_SPI_BUS_ADDRESS"].startswith("unix:")
    start([args.registry], "registry")
    check.wait_desktop(env, None)


def reader_names(env, pid):
    def dbus(method, *args):
        return check.call(env, "org.freedesktop.DBus", "/org/freedesktop/DBus",
                          "org.freedesktop.DBus." + method, *args)

    names = []
    for name in re.findall(r"':\d+\.\d+'", dbus("ListNames")):
        name = name.strip("'")
        try:
            owner = dbus("GetConnectionUnixProcessID", name)
        except RuntimeError as exc:
            # The short-lived ListNames caller has already disconnected.
            if "NameHasNoOwner" in str(exc):
                continue
            raise
        if owner == f"(uint32 {pid},)":
            names.append(name)
    assert names, f"No AT-SPI connection from Orca pid {pid}"
    return names


def run(args, d, out, stack):
    command = check.build(d, "native", None)
    env = reader_env(d, args.prefix)

    def start(argv, name):
        log = stack.enter_context((out / f"{name}.log").open("w"))
        proc = sp.Popen(argv, cwd=d, env=env, stdout=log, stderr=sp.STDOUT)

        def finish():
            if proc.poll() is None:
                proc.terminate()
                try:
                    proc.wait(timeout=4)
                except sp.TimeoutExpired:
                    proc.kill()
                    proc.wait()
        stack.callback(finish)
        return proc

    private_desktop(d, env, args, stack, start)
    host = stack.enter_context(check.server([*command, env["AT_SPI_BUS_ADDRESS"]], env))
    name = check.line(host)
    check.wait_desktop(env, name)
    wire = out / "wire.log"
    monitor = start(["stdbuf", "-oL", "dbus-monitor", "--address", env["AT_SPI_BUS_ADDRESS"],
                     f"destination='{name}'", f"sender='{name}'"], "wire")
    wait(monitor, lambda: "NameAcquired" in wire.read_text(), "AT-SPI monitor")
    debug = out / "orca-debug.log"
    reader = start(["orca", "--debug-file", debug], "orca")

    def expect(fragment):
        wait(reader, lambda: debug.exists() and fragment in debug.read_text(errors="replace"),
             f"Orca log containing {fragment!r}")

    def send(node, method, *values):
        result = check.call(env, name, check.APATH + str(node), "org.a11y.atspi." + method,
                            *values)
        assert result == "(true,)", (node, method, result)

    expect("ORCA: Starting Atspi main event loop")
    clients = reader_names(env, reader.pid)
    send(11, "Component.GrabFocus")
    expect("SPEECH OUTPUT: '路径 entry 茶A🙂'")
    send(11, "EditableText.SetTextContents", "中文🚋")
    expect("OBJECT:TEXT-CHANGED:INSERT")
    expect("(0, 3, 中文🚋)")
    send(12, "Component.GrabFocus")
    expect("SPEECH OUTPUT: '开始 button'")
    send(12, "Action.DoAction", "0")
    expect("进度 77 percent.'")
    send(11, "Component.GrabFocus")
    expect("SPEECH OUTPUT: '路径 entry 中文🚋'")
    # Only count requests from the same PID as the launched reader. The driver
    # has a different connection for each call and cannot satisfy these checks.
    transcript = wire.read_text()
    headers = "|".join(map(re.escape, clients))
    calls = re.findall(rf"^method call .*?sender=(?:{headers}) -> destination={re.escape(name)} "
                       r".*?path=/org/a11y/atspi/accessible/(\d+); interface=(\S+); "
                       r"member=(\w+)((?:\n   string [^\n]*)*)", transcript, re.M)
    for node, iface, method, detail in [("11", "org.a11y.atspi.Text", "GetText", ""),
                                        ("12", "org.a11y.atspi.Action", "GetName", ""),
                                        ("13", "org.freedesktop.DBus.Properties", "Get",
                                         'string "org.a11y.atspi.Value"\n   string "CurrentValue"')]:
        assert any((a, b, c) == (node, iface, method) and detail in body
                   for a, b, c, body in calls), (node, iface, method, detail)
    # Orca asks for the text attributes as well. Plain text has an empty
    # dictionary and a run spanning all three Unicode characters, both times.
    runs = re.findall(rf"^method call .*?sender=({headers}) -> destination={re.escape(name)} "
                      r"serial=(\d+) path=/org/a11y/atspi/accessible/11; "
                      r"interface=org.a11y.atspi.Text; member=GetAttributeRun$", transcript, re.M)
    assert len(runs) >= 2, runs
    for client, serial in runs:
        assert re.search(rf"^method return .*?sender={re.escape(name)} -> "
                         rf"destination={re.escape(client)} .*?reply_serial={serial}\n"
                         r"   array \[\n   \]\n   int32 0\n   int32 3\n", transcript, re.M)
    speech = re.findall(r"SPEECH OUTPUT: '([^']+)'", debug.read_text())
    assert any("进度 77 percent." in line for line in speech)
    send(11, "EditableText.SetTextContents", "!stop")
    assert host.wait(timeout=5) == 0
    summary = [f"Orca PID {reader.pid}, AT-SPI {clients}, host PID {host.pid}, AT-SPI {name}",
               f"Verified {len(calls)} reader queries including Text, Action and Value",
               f"Text.GetAttributeRun: {len(runs)} replies, plain text range [0, 3)",
               "Orca progress scope: all applications. Audio and speech service disabled.",
               "Driver: gdbus focus, edit and activation. Speech output before synthesis:", *speech]
    (out / "summary.log").write_text("\n".join(summary) + "\n")
    print(*summary, sep="\n")


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--prefix", type=lambda p: Path(p).resolve(strict=True))
    parser.add_argument("--xvfb", type=lambda p: Path(p).resolve(strict=True),
                        default=shutil.which("Xvfb"))
    parser.add_argument("--registry", type=lambda p: Path(p).resolve(strict=True),
                        default=next((p for p in ("/usr/lib/at-spi2-registryd",
                                                  "/usr/libexec/at-spi2-registryd")
                                      if Path(p).is_file()), None))
    parser.add_argument("--output", type=Path)
    args = parser.parse_args()
    if not args.xvfb or not args.registry:
        parser.error("Supply --xvfb and --registry if not installed")
    with tempfile.TemporaryDirectory(prefix="aui-orca-") as temp, ExitStack() as stack:
        d = Path(temp)
        out = args.output.resolve() if args.output else d / "logs"
        out.mkdir(mode=0o700, parents=True)
        run(args, d, out, stack)


if __name__ == "__main__":
    main()
