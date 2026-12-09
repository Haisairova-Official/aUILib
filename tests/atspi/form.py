"""Drive the real Wayland preview using a private keyboard and Orca 51.

The only form input in the workflow is XTest sent through private nested niri.
Check reader-process queries on the isolated accessibility bus, before synthesis.
"""

import argparse
import json
import re
import shlex
import shutil
import subprocess as sp
import sys
import tempfile
from contextlib import ExitStack
from pathlib import Path

import check
from orca_reader import private_desktop, reader_env, reader_names, wait

HERE = Path(__file__).resolve().parent
ROOT = HERE.parents[1]


def context_probes(args, d, env):
    manifest = d / "context.json"
    manifest.write_text(json.dumps({"version": 2, "platforms": ["atspiwait"]}))
    for arch in ["native", "aarch64", "riscv64"] if args.sysroots else ["native"]:
        folder = d / arch
        target = []
        prefix = []
        cc = ["cc"]
        if arch == "native":
            cc += shlex.split(
                sp.check_output(["pkg-config", "--cflags", "glib-2.0"], text=True)
            )
        else:
            triple = arch + "-linux-gnu"
            root = args.sysroots / triple
            target = ["--target-triple", triple, "--sysroot", root]
            cc = [
                "clang",
                "--target=" + triple,
                "--sysroot=" + str(root),
                "-fuse-ld=lld",
                "-I" + str(root / "usr/include/glib-2.0"),
                "-I" + str(root / "usr/lib" / triple / "glib-2.0/include"),
            ]
            prefix = ["qemu-" + arch, "-L", root]
        sp.run(
            [
                sys.executable,
                "-B",
                "build.py",
                "static",
                "--manifest",
                manifest,
                "--output",
                folder,
                *target,
            ],
            cwd=ROOT,
            check=True,
            stdout=sp.DEVNULL,
        )
        sp.run(
            [
                *cc,
                "-Wall",
                "-Werror",
                "-Iinclude",
                HERE / "form_context.c",
                folder / "libaui.a",
                "-lgio-2.0",
                "-lgobject-2.0",
                "-lglib-2.0",
                "-o",
                folder / "context",
            ],
            cwd=ROOT,
            check=True,
        )
        print("AT-SPI context", arch, flush=True)
        sp.run(
            [*prefix, folder / "context", env["AT_SPI_BUS_ADDRESS"]],
            env=env,
            check=True,
            timeout=15,
        )
        check.wait_desktop(env, None)


def run(args, d, out, stack):
    env = reader_env(d, args.prefix)
    processes = {}

    def start(argv, name, extra=None):
        log = stack.enter_context((out / f"{name}.log").open("w"))
        proc = sp.Popen(argv, cwd=d, env=extra or env, stdout=log, stderr=sp.STDOUT)
        processes[name] = proc

        def stop():
            if proc.poll() is None:
                proc.terminate()
                try:
                    proc.wait(timeout=4)
                except sp.TimeoutExpired:
                    proc.kill()
                    proc.wait()

        stack.callback(stop)
        return proc

    private_desktop(d, env, args, stack, start)
    context_probes(args, d, env)
    xvfb = processes["xvfb"]
    (d / "niri.kdl").write_text('output "winit" { scale 1; }\nanimations { off; }\n')
    niri = start(
        ["niri", "--config", d / "niri.kdl"],
        "niri",
        {**env, "LIBGL_ALWAYS_SOFTWARE": "1"},
    )
    wait(niri, lambda: next(d.glob(f"niri.*.{niri.pid}.sock"), None), "private IPC")
    ipc = next(d.glob(f"niri.*.{niri.pid}.sock"))
    way = next(p for p in d.glob("wayland-*") if p.is_socket())
    test = {
        **env,
        "NIRI_SOCKET": str(ipc),
        "WAYLAND_DISPLAY": way.name,
        "AUI_LAB_XVFB_PID": str(xvfb.pid),
        "AUI_LAB_NIRI_PID": str(niri.pid),
        "XDG_SESSION_TYPE": "wayland",
        "LAB": str(d),
    }
    display = test.pop("DISPLAY")
    sp.run(
        [
            "cc",
            "-Werror",
            "-Wall",
            HERE.parent / "input/lab/keys.c",
            "-o",
            d / "keys",
            "-lX11",
            "-lXtst",
        ],
        check=True,
        env=test,
    )
    src, dst = d / "src", d / "out"
    src.mkdir()
    dst.mkdir()
    (src / "茶绘 素材.svo").write_bytes(b"read only")
    app = start([args.program, "--trace"], "preview", test)

    def trace():
        return (out / "preview.log").read_text()

    wait(app, lambda: "AT-SPI :" in trace(), "registered form")
    name = re.search(r"AT-SPI (:\d+\.\d+)", trace()).group(1)
    check.wait_desktop(env, name)
    wire = out / "wire.log"
    monitor = start(
        [
            "stdbuf",
            "-oL",
            "dbus-monitor",
            "--address",
            env["AT_SPI_BUS_ADDRESS"],
            f"destination='{name}'",
            f"sender='{name}'",
        ],
        "wire",
    )
    wait(monitor, lambda: "NameAcquired" in wire.read_text(), "AT-SPI monitor")
    debug = out / "orca-debug.log"
    reader = start(["orca", "--debug-file", debug], "orca")

    def debug_text():
        return debug.read_text(errors="replace") if debug.exists() else ""

    wait(reader, lambda: "ORCA: Starting Atspi main event loop" in debug_text(), "Orca")
    clients = reader_names(env, reader.pid)

    def msg(*args):
        return sp.check_output(["niri", "msg", *args], env=test, text=True, timeout=4)

    def focused():
        return next(
            (
                w
                for w in json.loads(msg("-j", "windows"))
                if w["pid"] == app.pid
                and w["app_id"] == "org.auilib.Input"
                and w["is_focused"]
            ),
            None,
        )

    def keys(*events):
        if not (
            all(p.poll() is None for p in (app, xvfb, niri, reader))
            and ipc.is_socket()
            and way.is_socket()
            and focused()
        ):
            raise RuntimeError("private input seat or target lost")
        sp.run(
            [d / "keys", display, str(xvfb.pid), str(niri.pid), *events],
            env=test,
            check=True,
            timeout=12,
        )

    def speak(expected, *events):
        offset = len(debug_text())
        keys(*events)
        wait(
            reader,
            lambda: any(
                expected in text
                for text in re.findall(
                    r"SPEECH OUTPUT: '([^']+)'", debug_text()[offset:]
                )
            ),
            "speech " + expected,
        )
        print("Orca:", expected, flush=True)

    speak("输出目录", "Tab")
    speak("源目录", "press:Shift_L", "Tab", "release:Shift_L")
    speak("打开系统选择器", "F4")
    speak("示例目录", "Down")
    speak("源目录 entry /示例/茶绘素材", "Return")
    select_all = ("press:Control_L", "a", "release:Control_L")
    keys(*select_all, *"missing")
    speak("输出目录", "Tab")
    keys(*"out")
    speak("选择源目录", "Tab")
    speak("选择输出目录", "Tab")
    speak("预览 button", "Tab")
    speak("源目录。无法读取源目录，请重新选择 entry missing", "Return")
    assert "done=1 retry=1 [无法读取源目录，请重新选择]" in trace()
    keys(*select_all, *"src")
    speak("进度 100 percent", "Return")
    assert "progress=1000 done=1 retry=0 [预览完成，共 1 项，未写入文件]" in trace()
    assert (
        not list(dst.iterdir()) and (src / "茶绘 素材.svo").read_bytes() == b"read only"
    )
    transcript = wire.read_text()
    senders = "|".join(map(re.escape, clients))
    calls = re.findall(
        rf"^method call .*?sender=(?:{senders}) -> destination={re.escape(name)} "
        r".*?path=/org/a11y/atspi/accessible/(\d+); interface=(\S+); "
        r"member=(\w+)((?:\n   string [^\n]*)*)",
        transcript,
        re.MULTILINE,
    )
    for node, interface, method, detail in [
        ("1", "org.a11y.atspi.Text", "GetText", ""),
        ("2", "org.a11y.atspi.Text", "GetText", ""),
        ("5", "org.a11y.atspi.Action", "GetName", ""),
        (
            "6",
            "org.freedesktop.DBus.Properties",
            "Get",
            'string "org.a11y.atspi.Value"\n   string "CurrentValue"',
        ),
    ]:
        assert any(
            (i, j, k) == (node, interface, method) and detail in args
            for i, j, k, args in calls
        ), (node, interface, method)

    # After completing the keyboard-only workflow, exercise the form callback,
    # not just the synthetic bridge fixture. Restore the values before close.
    def request(node, method, *values):
        return check.call(
            env, name, check.APATH + str(node), "org.a11y.atspi." + method, *values
        )

    assert request(2, "Component.GrabFocus") == "(true,)"
    assert request(2, "EditableText.SetTextContents", "路径🙂") == "(true,)"
    assert request(2, "EditableText.InsertText", "1", "茶", "3") == "(true,)"
    assert "路茶径🙂" in request(2, "Text.GetText", "0", "-1")
    assert request(2, "EditableText.DeleteText", "1", "2") == "(true,)"
    assert "路径🙂" in request(2, "Text.GetText", "0", "-1")
    assert request(2, "EditableText.SetTextContents", "out") == "(true,)"
    msg("action", "close-window", "--id", str(focused()["id"]))
    assert app.wait(timeout=5) == 0 and "FINAL 1=[src] 2=[out]" in trace()
    speech = re.findall(r"SPEECH OUTPUT: '([^']+)'", debug_text())
    summary = [
        f"Orca {reader.pid} {clients}, preview {app.pid} {name}, {len(calls)} verified queries",
        "Private XTest keyboard, nested niri, progress scope all, synthesis disabled.",
        *speech,
    ]
    (out / "summary.log").write_text("\n".join(summary) + "\n")
    print(summary[0])


def main():
    p = argparse.ArgumentParser(description=__doc__)
    p.add_argument("--output", type=Path, required=True)
    p.add_argument("--prefix", type=Path)
    p.add_argument(
        "--sysroots",
        type=Path,
        help="also run context probes under AArch64 and RV64 QEMU",
    )
    p.add_argument(
        "--program", type=Path, help="use an existing tea-accessible executable"
    )
    p.add_argument("--xvfb", type=Path, default=shutil.which("Xvfb"))
    p.add_argument(
        "--registry",
        type=Path,
        default=next(
            (
                path
                for path in (
                    Path("/usr/lib/at-spi2-registryd"),
                    Path("/usr/libexec/at-spi2-registryd"),
                )
                if path.is_file()
            ),
            None,
        ),
    )
    args = p.parse_args()
    if not args.xvfb or not args.registry:
        p.error("supply --xvfb and --registry")
    for key in ("prefix", "program", "xvfb", "registry", "sysroots"):
        if getattr(args, key):
            setattr(args, key, getattr(args, key).resolve(strict=True))
    out = args.output.resolve()
    out.mkdir(mode=0o700, parents=True, exist_ok=False)
    if args.program is None:
        sp.run(
            [
                "sh",
                "examples/form/linux.sh",
                out / "build",
                "profiles/tea-accessible.json",
            ],
            cwd=ROOT,
            check=True,
        )
        args.program = out / "build/example"
        sp.run(
            [
                "sh",
                "examples/form/linux.sh",
                out / "plain",
                "profiles/tea-preview.json",
            ],
            cwd=ROOT,
            check=True,
            stdout=sp.DEVNULL,
        )
        states = []
        for folder, enabled in [(out / "build", True), (out / "plain", False)]:
            report = json.loads((folder / "libaui.a.json").read_text())
            states.append(report["window_state_bytes"])
            members = sp.check_output(
                ["ar", "t", folder / "libaui.a"], text=True
            ).splitlines()
            for obj in ("atspi.o", "atspiwait.o", "semantics.o"):
                assert (obj in members) == enabled
            deps = sp.check_output(["readelf", "-d", folder / "example"], text=True)
            assert ("libgio-2.0.so" in deps) == enabled
            assert (
                b"org.a11y.atspi.Accessible" in (folder / "example").read_bytes()
            ) == enabled
        assert states[0] == states[1]
        print(
            "Bytes plain, accessible, window state:",
            (out / "plain/example").stat().st_size,
            args.program.stat().st_size,
            states[0],
            flush=True,
        )
    with tempfile.TemporaryDirectory(prefix="aui-orca-") as temp, ExitStack() as stack:
        run(args, Path(temp), out, stack)
    # TeaGFX contains no password control. Exercise the real protected field in
    # the companion bridge fixture, including direct forbidden method calls.
    with (out / "protected.log").open("w") as f:
        sp.run(
            [sys.executable, "-B", HERE / "check.py", "--registry", args.registry],
            check=True,
            stdout=f,
            stderr=sp.STDOUT,
            cwd=ROOT,
            timeout=60,
        )
    print("PASS keyboard, labels, retry, progress, close and separate password fixture")


if __name__ == "__main__":
    main()
