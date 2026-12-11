"""Exercise the assembly server on an isolated AT-SPI desktop.

Requires dbus-daemon, gdbus, the org.a11y.Bus service and at-spi2-core with
its registry and development headers. Only the test client links libatspi.
Pass --sysroots PATH to repeat against AArch64 and RV64 under qemu-user.
"""
import argparse
import ast
from contextlib import contextmanager
import os
from pathlib import Path
import re
import select
import shlex
import shutil
import subprocess as sp
import sys
import tempfile
import time

HERE = Path(__file__).resolve().parent
ROOT = HERE.parents[1]
APATH = "/org/a11y/atspi/accessible/"
REGISTRY = "org.a11y.atspi.Registry"
WARN = ["-O2", "-Wall", "-Wextra", "-Werror"]
MISSING_CACHE = re.compile(
    r'\(process:[1-9][0-9]*\): dbind-WARNING \*\*: [0-9]{2}:[0-9]{2}:[0-9]{2}\.[0-9]{3}: '
    r'AT-SPI: Error in GetItems, sender=:[0-9]+\.[0-9]+, '
    r'error=Object does not exist at path “/org/a11y/atspi/cache”')


@contextmanager
def server(command, env):
    p = sp.Popen(command, env=env, stdout=sp.PIPE, text=True)
    try:
        yield p
    finally:
        if p.poll() is None:
            p.terminate()
            try:
                p.wait(timeout=3)
            except sp.TimeoutExpired:
                p.kill()
                p.wait()
        p.stdout.close()


def line(p):
    if not select.select([p.stdout], [], [], 10)[0]:
        raise RuntimeError(f"startup timeout: {p.args}")
    result = p.stdout.readline().strip()
    if not result:
        raise RuntimeError(f"startup failed: {p.args}, status {p.poll()}")
    return result


def call(env, dest, path, method, *args, reject=None):
    result = sp.run(["gdbus", "call", "--address", env["AT_SPI_BUS_ADDRESS"],
                     "--dest", dest, "--object-path", path, "--method", method, "--", *args],
                    capture_output=True, text=True, timeout=6, env=env)
    if reject:
        assert result.returncode and reject in result.stderr, result
    elif result.returncode:
        raise RuntimeError(result.stderr)
    return result.stdout.strip()


def wait_desktop(env, expected):
    # Check NameHasOwner first to avoid activating the systemd-based registry
    # service in a private session on distributions using dbus-broker.
    for _ in range(150):
        owner = call(env, "org.freedesktop.DBus", "/org/freedesktop/DBus",
                     "org.freedesktop.DBus.NameHasOwner", REGISTRY)
        if owner == "(true,)":
            rows = call(env, REGISTRY, APATH + "root", "org.a11y.atspi.Accessible.GetChildren")
            if rows == "(@a(so) [],)" and not expected:
                return
            if expected and expected in rows:
                return
        time.sleep(0.01)
    raise RuntimeError("registry did not reach expected state")


def run_client(client, env, allow_missing_cache=False):
    if not allow_missing_cache:
        sp.run([client], env=env, check=True, timeout=15)
        return
    # Only the external libatspi client gets this fallback. The assembly host
    # keeps fatal-warnings, and unexpected client diagnostics still fail.
    client_env = dict(env, G_DEBUG="fatal-criticals")
    result = sp.run([client], env=client_env, stderr=sp.PIPE, text=True, timeout=15)
    sys.stderr.write(result.stderr)
    sys.stderr.flush()
    result.check_returncode()
    for message in result.stderr.splitlines():
        if message and not MISSING_CACHE.fullmatch(message):
            raise AssertionError(f"unexpected libatspi client diagnostic: {message}")


def trial(env, command, client, explicit, allow_missing_cache=False):
    with server([*command, *([env["AT_SPI_BUS_ADDRESS"]] if explicit else [])], env) as host:
        name = line(host)
        assert name.startswith(":")
        wait_desktop(env, name)
        # Don't trust GetInterfaces alone. Direct D-Bus calls must fail too.
        call(env, name, APATH+"14", "org.a11y.atspi.Text.GetText", "0", "-1", reject="UnknownMethod")
        call(env, name, APATH+"14", "org.a11y.atspi.EditableText.SetTextContents",
             "forbidden", reject="UnknownMethod")
        for offset in ("-1", "4"):
            call(env, name, APATH+"11", "org.a11y.atspi.Text.GetAttributeRun",
                 offset, "false", reject="InvalidArgs")
        call(env, name, APATH+"14", "org.a11y.atspi.Text.GetAttributeRun",
             "0", "true", reject="UnknownMethod")
        assert "org.a11y.atspi.Text" not in call(
            env, name, APATH+"14", "org.a11y.atspi.Accessible.GetInterfaces")
        assert "click" in call(env, name, APATH+"12", "org.a11y.atspi.Action.GetActions")
        run_client(client, env, allow_missing_cache)
        assert host.wait(timeout=5) == 0
        wait_desktop(env, None)


def build(out, arch, sysroots):
    path = out / arch
    prefix, cc, target = [], ["cc"], []
    if arch != "native":
        triple = arch + "-linux-gnu"
        root = (sysroots / triple).resolve(strict=True)
        cc = ["clang", "--target=" + triple, "--sysroot=" + str(root), "-fuse-ld=lld"]
        target = ["--target-triple", triple, "--sysroot", root]
        prefix = ["qemu-" + arch, "-L", root]
    sp.run([sys.executable, "build.py", "lib", "--compact", *target, "--manifest",
            "profiles/atspi.json", "--output", path], check=True, cwd=ROOT)
    sp.run([*cc, *WARN, "-Iinclude", HERE / "host.c", "-L", path, "-laui",
            "-Wl,-rpath," + str(path), "-o", path / "host"], check=True, cwd=ROOT)
    return [*prefix, path / "host"]


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--sysroots", type=Path)
    parser.add_argument("--rounds", type=int, default=1)
    parser.add_argument("--registry", type=Path)
    parser.add_argument(
        "--allow-missing-cache", action="store_true",
        help="allow only libatspi's missing Cache.GetItems warning; checks direct "
             "interface fallback, not Cache compatibility (default: strict warnings)")
    args = parser.parse_args()
    if args.rounds < 1:
        parser.error("--rounds must be positive")
    registry = args.registry or shutil.which("at-spi2-registryd") or next(
        (p for p in (Path("/usr/lib/at-spi2-registryd"),
                     Path("/usr/libexec/at-spi2-registryd")) if p.is_file()), None)
    if not registry:
        parser.error("supply --registry /path/to/at-spi2-registryd")
    with tempfile.TemporaryDirectory() as temp:
        out = Path(temp)
        # Avoid inheriting a user session, display or activation environment.
        env = {"PATH": os.environ["PATH"], "LANG": "C.UTF-8", "HOME": temp,
               "XDG_RUNTIME_DIR": temp, "XDG_CONFIG_HOME": temp, "XDG_CACHE_HOME": temp,
               "GSETTINGS_BACKEND": "memory", "GIO_USE_VFS": "local"}
        flags = shlex.split(sp.check_output(
            ["pkg-config", "--cflags", "--libs", "atspi-2", "gobject-2.0"], text=True))
        client = out / "client"
        sp.run(["cc", *WARN, HERE / "client.c", *flags, "-o", client], check=True)
        arches = ["native", "aarch64", "riscv64"] if args.sysroots else ["native"]
        commands = {a: build(out, a, args.sysroots) for a in arches}
        with server(["dbus-daemon", "--session", "--nofork", "--print-address=1"], env) as session:
            env["DBUS_SESSION_BUS_ADDRESS"] = line(session)
            answer = sp.check_output(["gdbus", "call", "--session", "--dest", "org.a11y.Bus",
                                      "--object-path", "/org/a11y/bus", "--method",
                                      "org.a11y.Bus.GetAddress"], env=env, text=True, timeout=10)
            env["AT_SPI_BUS_ADDRESS"] = ast.literal_eval(answer)[0]
            assert env["AT_SPI_BUS_ADDRESS"].startswith("unix:")
            with server([registry], env):
                wait_desktop(env, None)
                env["G_DEBUG"] = "fatal-warnings"
                for arch, command in commands.items():
                    print(f"{arch} private AT-SPI desktop", flush=True)
                    for n in range(args.rounds):
                        trial(env, command, client, explicit=(n % 2 == 1),
                              allow_missing_cache=args.allow_missing_cache)
                    sp.run([*command, env["AT_SPI_BUS_ADDRESS"], "cycles"],
                           env=env, timeout=20, check=True)
                    wait_desktop(env, None)
                # Also test explicit bus selection on a single-round invocation.
                if args.rounds == 1:
                    trial(env, commands["native"], client, explicit=True,
                          allow_missing_cache=args.allow_missing_cache)
        # Terminate a separate disposable bus, with all three clients blocked
        # in dispatch, and ensure they can detect EOF and release their state.
        from contextlib import ExitStack
        with ExitStack() as stack:
            bus = stack.enter_context(server(["dbus-daemon", "--session", "--nofork",
                                              "--print-address=1"], env))
            env["DBUS_SESSION_BUS_ADDRESS"] = env["AT_SPI_BUS_ADDRESS"] = line(bus)
            stack.enter_context(server([registry], env))
            wait_desktop(env, None)
            hosts = []
            for command in commands.values():
                p = stack.enter_context(server([*command, env["AT_SPI_BUS_ADDRESS"],
                                                "disconnect"], env))
                assert line(p).startswith(":")
                hosts.append(p)
            bus.terminate()
            for p in hosts:
                assert p.wait(timeout=5) == 0
            print("Blocking dispatch wakes on private bus disconnection")


if __name__ == "__main__":
    main()
