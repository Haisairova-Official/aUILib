"""Build and exercise the native client against a private, scripted compositor.

No DISPLAY, named Wayland socket, virtual input device or system clipboard is used.
Pass --lib to test a prebuilt libaui.so implementing the selected tests.
"""
import argparse
import os
from pathlib import Path
import shlex
import socket
import subprocess as sp
import sys
import tempfile

BASE = Path(__file__).resolve().parent
ROOT = BASE.parents[1]
XML = ["stable/xdg-shell/xdg-shell.xml", "stable/viewporter/viewporter.xml",
       "staging/fractional-scale/fractional-scale-v1.xml",
       "unstable/text-input/text-input-unstable-v3.xml"]
SUITES = [
    ("wlkeyboard", "client.c", ["v1", "seats"]),
    ("wlime", "ime_client.c", ["ime", "ime-missing", "ime-rebind"]),
    ("wlclipboard", "clipboard_client.c", ["clipboard", "clipboard-missing"]),
    ("wldnd", "dnd_client.c", ["dnd-v1", "dnd-v3"]),
    ("wlrepeat", "repeat_client.c", ["repeat-v1", "repeat-v4"]),
]


def compile_server(out):
    protocols = Path(sp.check_output(["pkg-config", "--variable=pkgdatadir",
                                      "wayland-protocols"], text=True).strip())
    generated = []
    for name in XML:
        src = protocols / name
        dest = out / (src.stem + "-protocol.c")
        sp.run(["wayland-scanner", "server-header", src, out / (src.stem + ".h")], check=True)
        sp.run(["wayland-scanner", "private-code", src, dest], check=True)
        generated.append(dest)
    cc = [os.environ.get("CC", "gcc"), "-std=gnu11", "-Wall", "-Wextra", "-Werror", "-Os"]
    flags = shlex.split(sp.check_output(["pkg-config", "--cflags", "--libs",
                                         "wayland-server", "xkbcommon"], text=True))
    sp.run([*cc, "-I", out, BASE / "server.c", *generated, *flags, "-o", out / "server"],
           check=True)
    return cc


def compile_client(out, lib, cc, client):
    sp.run([*cc, "-I", ROOT / "include", BASE / client, lib,
            "-Wl,-rpath," + str(lib.parent), "-o", out / "client"], check=True)


def exercise(out, case, command=None):
    # One socket for real Wayland messages, one for explicit test barriers.
    # No timing sleeps. Only the linked library dispatches Wayland in the client.
    ws, wc = socket.socketpair()
    cs, cc = socket.socketpair()
    with ws, wc, cs, cc:
        env = {"PATH": os.defpath, "WAYLAND_DISPLAY": str(out / "no-display"),
               "WAYLAND_SOCKET": str(wc.fileno()), "AUI_CONTROL": str(cc.fileno())}
        if "WAYLAND_DEBUG" in os.environ:
            env["WAYLAND_DEBUG"] = os.environ["WAYLAND_DEBUG"]
        with sp.Popen([out / "server", str(ws.fileno()), str(cs.fileno()), case],
                      pass_fds=(ws.fileno(), cs.fileno())) as server:
            ws.close()
            cs.close()
            try:
                sp.run(command or [out / "client", case], env=env, pass_fds=(wc.fileno(), cc.fileno()),
                       check=True, timeout=8)
                wc.close()
                cc.close()
                assert server.wait(timeout=3) == 0
            finally:
                if server.poll() is None:
                    server.kill()
    print("Private Wayland:", case, "PASS", flush=True)


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--lib", type=Path)
    parser.add_argument("--case", choices=[c for _, _, cases in SUITES for c in cases])
    args = parser.parse_args()
    with tempfile.TemporaryDirectory() as folder:
        out = Path(folder)
        cc = compile_server(out)
        for adapter, client, cases in SUITES:
            if args.case and args.case not in cases:
                continue
            if args.lib:
                lib = args.lib.resolve(strict=True)
            else:
                sp.run([sys.executable, "build.py", "lib", "--manifest", "profiles/window.json",
                        "--platform", adapter, "--output", out / adapter], cwd=ROOT, check=True)
                lib = out / adapter / "libaui.so"
            compile_client(out, lib, cc, client)
            for case in ([args.case] if args.case else cases):
                exercise(out, case)


if __name__ == "__main__":
    main()
