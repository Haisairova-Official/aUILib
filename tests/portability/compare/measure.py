"""P12 form comparison. All clients, input, clipboard and files stay in a private session."""

import argparse
import hashlib
import json
import os
import re
import statistics
import subprocess as sp
import sys
import time
from contextlib import ExitStack
from pathlib import Path

HERE = Path(__file__).resolve().parent
TESTS = HERE.parents[1]
sys.path.insert(0, str(TESTS / "decoration"))
from run import compositor


def processes(root):
    """Follow children of every thread, including Chromium zygote descendants."""
    found = set()
    pending = [root]
    while pending:
        pid = pending.pop()
        if pid in found:
            continue
        found.add(pid)
        for entry in Path(f"/proc/{pid}/task").glob("*/children"):
            try:
                pending.extend(map(int, entry.read_text().split()))
            except FileNotFoundError:
                pass
    return sorted(found)


def snapshot(pid):
    mem = {}
    ticks = {}
    threads = {}
    unavailable = []
    for child in processes(pid):
        proc = Path(f"/proc/{child}")
        try:
            fields = (proc / "stat").read_text().rsplit(")", 1)[1].split()
            if fields[0] == "Z":
                continue
            ticks[child] = int(fields[11]) + int(fields[12])
            for stat in (proc / "task").glob("*/schedstat"):
                try:
                    threads[stat.parent.name] = int(stat.read_text().split()[2])
                except FileNotFoundError:
                    pass
            data = (proc / "smaps_rollup").read_text()
            mem[child] = int(re.search(r"^Pss:\s+(\d+)", data, re.MULTILINE)[1])
        except (PermissionError, FileNotFoundError, ProcessLookupError):
            unavailable.append(child)
    return {
        "ticks": ticks,
        "schedules": threads,
        "memory": mem,
        "unavailable": unavailable,
    }


def profile(p, args, directory):
    snapshots = [snapshot(p.pid)]
    time.sleep(args.idle)
    snapshots.append(snapshot(p.pid))
    (directory / "processes.json").write_text(json.dumps(snapshots, indent=2))
    first, last = snapshots
    result = {"idle_s": args.idle, "processes": len(first["ticks"])}
    for name in ["ticks", "schedules"]:
        one, two = first[name], last[name]
        result[name + "_delta"] = sum(two[k] - one[k] for k in one.keys() & two.keys())
        result[name + "_changes"] = len(one.keys() ^ two.keys())
    result["pss_kib"] = None if first["unavailable"] else sum(first["memory"].values())
    result["pss_readable_kib"] = sum(first["memory"].values())
    result["pss_missing"] = len(first["unavailable"])
    return result


def launch(env, name, command, directory, args, workflow):
    directory.mkdir()
    display = env["DISPLAY"]
    private = dict(env, GDK_BACKEND="wayland", QT_QPA_PLATFORM="wayland")
    del private["DISPLAY"]
    host = Path(f"/tmp/.X{display[1:]}-lock").read_text().strip()
    nested = Path(env["NIRI_SOCKET"]).stem.split(".")[-1]

    def niri(*cmd):
        return sp.check_output(["niri", "msg", *cmd], env=private, timeout=4, text=True)

    def keys(*names):
        helper = dict(private, LAB="1", AUI_LAB_XVFB_PID=host, AUI_LAB_NIRI_PID=nested)
        sp.run(
            [args.output / "keys", display, host, nested, *names],
            env=helper,
            timeout=5,
            check=True,
        )

    log = directory / "app.log"
    with log.open("w") as f, ExitStack() as stack:
        t0 = time.monotonic_ns()
        p = sp.Popen(command, env=private, cwd=args.output, stdout=f, stderr=sp.STDOUT)
        try:
            deadline = time.monotonic() + 30
            while time.monotonic() < deadline and p.poll() is None:
                windows = json.loads(niri("-j", "windows"))
                window = next((w for w in windows if w["pid"] == p.pid), None)
                if window is not None:
                    break
                time.sleep(0.004)
            else:
                raise RuntimeError(f"Window not mapped. See {log}")
            result = {
                "map_ms": round((time.monotonic_ns() - t0) / 1e6, 3),
                "geometry": window["layout"]["window_size"],
            }
            if workflow:
                time.sleep(1)
                for i, folder in enumerate([args.source, args.dest]):
                    clip = sp.Popen(
                        [
                            "wl-copy",
                            "--foreground",
                            "--type",
                            "text/plain;charset=utf-8",
                            folder.name,
                        ],
                        env=private,
                        stdout=sp.DEVNULL,
                        stderr=f,
                    )
                    stack.callback(stop, clip)
                    time.sleep(0.15)
                    assert clip.poll() is None
                    if i:
                        keys("Tab")
                    keys("press:Control_L", "v", "release:Control_L")
                    time.sleep(0.15)
                keys("Return")
                deadline = time.monotonic() + 8
                while time.monotonic() < deadline and p.poll() is None:
                    trace = log.read_text(errors="replace")
                    if (
                        "PREVIEW progress=1000 done=1 retry=0" in trace
                        or "DONE count=80 error=0" in trace
                    ):
                        break
                    time.sleep(0.05)
                else:
                    raise RuntimeError(f"Preview failed. See {log}")
                assert (
                    f"[{args.source.name}]" in trace and f"[{args.dest.name}]" in trace
                )
                items = re.findall(r"\[(茶绘样例-\d+\.dat)\]", trace)
                assert sorted(items) == sorted(
                    item.name for item in args.source.iterdir()
                )
                assert not list(args.dest.iterdir())
                time.sleep(0.6)
                sp.run(
                    ["grim", directory / "before.png"],
                    env=private,
                    timeout=4,
                    check=True,
                )
                keys("at:300,638", "wheelup", "wheelup", "wheelup")
                time.sleep(1)
                sp.run(
                    ["grim", directory / "scroll.png"],
                    env=private,
                    timeout=4,
                    check=True,
                )
                if (directory / "before.png").read_bytes() == (
                    directory / "scroll.png"
                ).read_bytes():
                    raise RuntimeError(f"Unchanged window after scroll in {directory}")
                result.update(profile(p, args, directory))
            else:
                time.sleep(0.35)
            niri("action", "close-window", "--id", str(window["id"]))
            assert p.wait(timeout=8) == 0
            return result
        finally:
            stop(p)


def stop(process):
    if process.poll() is None:
        process.terminate()
        try:
            process.wait(timeout=3)
        except sp.TimeoutExpired:
            process.kill()
            process.wait()


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--aui", type=Path, required=True)
    parser.add_argument("--build", type=Path, required=True)
    parser.add_argument("--electron", type=Path, help="Extracted runtime directory")
    parser.add_argument("--output", type=Path, required=True, help="Fresh directory")
    parser.add_argument("--xvfb", type=Path, required=True)
    parser.add_argument("--runs", type=int, default=5)
    parser.add_argument("--idle", type=int, default=5)
    parser.add_argument("--only", choices=["aui", "gtk", "qt", "electron"])
    args = parser.parse_args()
    if args.runs < 1 or args.idle < 1:
        parser.error("Choose positive run counts and durations")
    args.output = args.output.resolve()
    args.output.mkdir(parents=True)
    args.source, args.dest = args.output / "茶绘 素材", args.output / "导出 目录"
    args.source.mkdir()
    args.dest.mkdir()
    for i in range(80):
        (args.source / f"茶绘样例-{i:03d}.dat").touch()
    sp.run(
        [
            "cc",
            TESTS / "input/lab/keys.c",
            "-o",
            args.output / "keys",
            "-lX11",
            "-lXtst",
        ],
        check=True,
    )
    commands = {
        "aui": [args.aui.resolve(), "--trace"],
        "gtk": [args.build.resolve() / "gtk"],
        "qt": [args.build.resolve() / "qt"],
    }
    if args.electron:
        commands["electron"] = [
            args.electron.resolve() / "electron",
            "--ozone-platform=wayland",
            HERE / "electron",
        ]
    if args.only:
        commands = {args.only: commands[args.only]}
    results = {}
    for name, cmd in commands.items():
        exe = cmd[0]
        files = [exe]
        if name == "electron":
            files = sorted((HERE / "electron").glob("*"))
        results[name] = {
            "host_bytes": sum(f.stat().st_size for f in files),
            "sha256": hashlib.sha256(exe.read_bytes()).hexdigest(),
            "map_samples_ms": [],
            "clock_ticks_s": os.sysconf("SC_CLK_TCK"),
        }
        if name == "electron":
            results[name]["runtime_bytes"] = sum(
                f.stat().st_size for f in args.electron.rglob("*") if f.is_file()
            )
    with compositor("niri", str(args.xvfb.resolve())) as env:
        env["NIRI_SOCKET"] = str(next(Path(env["XDG_RUNTIME_DIR"]).glob("niri.*.sock")))
        for name, cmd in commands.items():
            initial = launch(
                env, name, cmd, args.output / f"{name}-warmup", args, False
            )
            results[name]["warmup_ms"] = initial["map_ms"]
            print("warmup", name, initial, flush=True)
        for i in range(args.runs + 1):
            order = list(commands)
            k = i % len(order)
            for name in order[k:] + order[:k]:
                workflow = i == args.runs
                trial = launch(
                    env,
                    name,
                    commands[name],
                    args.output / f"{name}-{i}",
                    args,
                    workflow,
                )
                if workflow:
                    results[name]["workflow"] = trial
                    results[name]["map_median_ms"] = statistics.median(
                        results[name]["map_samples_ms"]
                    )
                else:
                    results[name]["map_samples_ms"].append(trial["map_ms"])
                print(i, name, trial, flush=True)
                (args.output / "summary.json").write_text(
                    json.dumps(results, indent=2) + "\n"
                )
                time.sleep(0.1)


if __name__ == "__main__":
    main()
