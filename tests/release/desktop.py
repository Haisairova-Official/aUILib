"""Measure a Linux x86-64 TeaGFX preview form inside private Xvfb + niri.

Build the preview form with the wlWake platform before running this test.
Pass the example executable and --output NEW_DIR. Set --xvfb PATH when Xvfb is
not on PATH. For a separate peak heap measurement pass --heaptrack /path/to/usr
with heaptrack 1.5.0's standard Arch directory layout. Requires XTest, xauth,
niri and libwayland debug logs with microsecond timestamps. Leaves raw traces
and desktop.json in NEW_DIR. No system cache drops or user session access.
"""

import argparse
import ctypes as ct
import hashlib
import json
import math
import os
import platform
import re
import shutil
import statistics
import subprocess as sp
import sys
import time
from pathlib import Path

HERE = Path(__file__).resolve().parent
sys.path.insert(0, str(HERE.parent / "decoration"))
import itertools

from run import compositor


def stats(pid):
    proc = Path(f"/proc/{pid}")
    data = {}
    for t in (proc / "task").iterdir():
        data[t.name] = [int(n) for n in (t / "schedstat").read_text().split()]
    return data


def driver(env, out, sock):
    display = env["DISPLAY"]
    pid = Path(f"/tmp/.X{display[1:]}-lock").read_text().strip()
    niri = sock.stem.split(".")[-1]
    keys = out / "keys"
    sp.run(
        ["cc", HERE.parent / "input/lab/keys.c", "-o", keys, "-lX11", "-lXtst"],
        check=True,
    )
    private = dict(env, LAB="1", AUI_LAB_NIRI_PID=niri, AUI_LAB_XVFB_PID=pid)
    del private["DISPLAY"]
    sp.run([keys, display, pid, niri, "at:320,400"], env=private, check=True)
    old_auth = os.environ.get("XAUTHORITY")
    os.environ["XAUTHORITY"] = env["XAUTHORITY"]
    xlib = ct.CDLL("libX11.so.6")
    xtest = ct.CDLL("libXtst.so.6")
    xlib.XOpenDisplay.restype = ct.c_void_p
    x = ct.c_void_p(xlib.XOpenDisplay(display.encode()))
    if old_auth is None:
        del os.environ["XAUTHORITY"]
    else:
        os.environ["XAUTHORITY"] = old_auth
    assert x.value
    enter = xlib.XKeysymToKeycode(x, 0xFF0D)
    assert enter

    def press(button=0, key=0):
        fn = xtest.XTestFakeButtonEvent if button else xtest.XTestFakeKeyEvent
        for state in [1, 0]:
            if not fn(
                x,
                button or (xlib.XKeysymToKeycode(x, key) if key else enter),
                state,
                ct.c_ulong(0),
            ):
                raise RuntimeError("XTest input failed")
        xlib.XSync(x, 0)

    return press, lambda: xlib.XCloseDisplay(x)


def until(p, log, pattern):
    end = time.monotonic() + 12
    while time.monotonic() < end and p.poll() is None:
        if re.search(pattern, log.read_text(errors="replace"), re.DOTALL):
            return time.monotonic_ns()
        time.sleep(0.0005)
    raise RuntimeError(f"{pattern} missing in {log}, status {p.poll()}")


def trial(args, env, out, mode, press, idle=0):
    log = out / (mode + ".wire")
    trace = out / (mode + ".trace")
    options = dict(env, WAYLAND_DEBUG="client")
    if mode == "heap":
        options.update(
            LD_PRELOAD=str(args.heaptrack / "lib/heaptrack/libheaptrack_preload.so"),
            DUMP_HEAPTRACK_OUTPUT=str(out / "heap.raw"),
        )
    result = {}
    with trace.open("wb") as stdout, log.open("wb") as stderr:
        start = time.monotonic_ns()
        p = sp.Popen(
            [args.example, "--trace"],
            env=options,
            stdout=stdout,
            stderr=stderr,
            cwd=out / "fixtures",
        )
        try:
            t = until(
                p,
                log,
                r"wl_surface[#@]\d+\.attach\(wl_buffer.*?wl_surface[#@]\d+\.commit\(",
            )
            result["first_ms"] = round((t - start) / 1e6, 3)
            time.sleep(0.4)
            if idle:
                pre = stats(p.pid)
                before = log.stat().st_size
                time.sleep(idle)
                post = stats(p.pid)
                assert pre.keys() == post.keys()
                result["idle"] = {
                    "seconds": idle,
                    "threads": len(pre),
                    "cpu_ns": sum(post[k][0] - v[0] for k, v in pre.items()),
                    "runs": sum(post[k][2] - v[2] for k, v in pre.items()),
                    "wire_bytes": log.stat().st_size - before,
                }
            if mode in ("scroll", "heap"):
                for key in (ord("."), 0xFF09, ord("."), 0xFF0D):
                    press(key=key)
                    time.sleep(0.08)
                until(p, trace, "PREVIEW progress=1000 done=1 retry=0")
                time.sleep(0.25)
                before_scroll = stats(p.pid)
                for i in range(args.frames):
                    press(4 + (i // 10) % 2)
                    time.sleep(0.06)
                time.sleep(0.3)
                after_scroll = stats(p.pid)
                assert before_scroll.keys() == after_scroll.keys()
                result["scroll_cpu_ns"] = sum(
                    after_scroll[k][0] - v[0] for k, v in before_scroll.items()
                )
            proc = Path(f"/proc/{p.pid}")
            result["memory_kib"] = {
                k: int(v)
                for k, v in re.findall(
                    r"^(VmHWM|VmRSS|RssAnon|RssFile|RssShmem):\s+(\d+)",
                    (proc / "status").read_text(),
                    re.MULTILINE,
                )
            }
            (out / (mode + ".maps")).write_text((proc / "maps").read_text())
            sp.run(
                ["niri", "msg", "action", "close-window"],
                env=env,
                check=True,
                stdout=sp.DEVNULL,
            )
            if p.wait(timeout=8):
                raise RuntimeError(f"Form exited with status {p.returncode}")
        finally:
            if p.poll() is None:
                p.kill()
                p.wait()
    print(mode, result, flush=True)
    return result


def heap_peak(out, prefix):
    """Integrate heaptrack v3 requested allocation sizes. Each index references one 'a' row."""
    interpreter = prefix / "lib/heaptrack/libexec/heaptrack_interpret"
    data = out / "heap.txt"
    with (out / "heap.raw").open("rb") as raw, data.open("wb") as text:
        sp.run(
            [interpreter], stdin=raw, stdout=text, env={"PATH": os.defpath}, check=True
        )
    size = high = count = 0
    allocations = []
    with data.open(errors="replace") as rows:
        if next(rows).split()[-1] != "3":
            raise RuntimeError("Expected heaptrack file format 3")
        for line in rows:
            if line.startswith("a "):
                allocations.append(int(line.split()[1], 16))
            elif line.startswith(("+ ", "- ")):
                amount = allocations[int(line.split()[1], 16)]
                count += line[0] == "+"
                size += amount if line[0] == "+" else -amount
                assert size >= 0
                high = max(high, size)
    assert high > 0
    # Independently check the byte count against the tool's rounded display.
    printer = prefix / "bin/heaptrack_print"
    report = out / "heap.report"
    with report.open("wb") as log:
        sp.run([printer, data], stdout=log, env={"PATH": os.defpath}, check=True)
    shown = re.search(
        r"peak heap memory consumption: ([\d.]+)([KMG])", report.read_text()
    )
    assert (
        shown and abs(float(shown[1]) - high / 1000 ** (" KMG".index(shown[2]))) < 0.01
    )
    version = sp.check_output([printer, "--version"], text=True).strip()
    return {
        "peak_requested_bytes": high,
        "allocations": count,
        "profiler": version,
        "scope": "Separate run of the whole client with heaptrack preload, excluding mmap buffers.",
    }


def clock_us(line):
    # Recent libwayland uses HH:MM:SS.uuuuuu. Crossing midnight is valid.
    match = re.match(r"\[(\d+):(\d+):(\d+)\.(\d{6})\]", line)
    if not match:
        raise RuntimeError(
            f"Expected a microsecond libwayland debug timestamp in {line!r}"
        )
    h, m, s, us = map(int, match.groups())
    return ((h * 60 + m) * 60 + s) * 1000000 + us


def frames(out, n):
    trace = (out / "scroll.trace").read_text()
    assert (
        "FINAL 1=[.] 2=[.]" in trace and "PREVIEW progress=1000 done=1 retry=0" in trace
    )
    assert len(re.findall(r"PREVIEW .*?\[茶绘样例-\d+\.dat\]", trace)) == 128
    state = re.findall(r"^FRAME .*? rows=(\d+) pos=(\d+)", trace, re.MULTILINE)[
        -n - 1 :
    ]
    assert len(state) == n + 1 and len({x[0] for x in state}) == 1
    positions = [int(x[1]) for x in state]
    assert all(a != b for a, b in itertools.pairwise(positions)), (
        "Unexpected no-op scroll frame"
    )
    wire = (out / "scroll.wire").read_text()
    assert "preferred_scale(210)" in wire
    pools = [int(b) for b in re.findall(r"\.create_pool\(.*?, fd \d+, (\d+)\)", wire)]
    buffers = re.findall(
        r"\.create_buffer\(new id wl_buffer[#@]\d+, 0, (\d+), (\d+), (\d+), \d+\)", wire
    )
    assert len(pools) == len(buffers) == 2 and len(set(buffers)) == 1
    w, h, stride = map(int, buffers[0])
    assert pools == [h * stride] * 2 and stride == 4 * w
    durations = []
    areas = []
    attached_ids = []
    start = None
    attached = False
    for line in wire.splitlines():
        if "wl_pointer" in line and ".axis(" in line:
            assert start is None, "Overlapping scroll gestures"
            start = clock_us(line)
            attached = False
            area = None
        elif start is not None and ".attach(wl_buffer" in line:
            attached = True
            attached_ids.append(int(re.search(r"attach\(wl_buffer[#@](\d+)", line)[1]))
        elif start is not None and ".damage_buffer(" in line:
            x, y, rw, rh = map(
                int, re.search(r"damage_buffer\((.*?)\)", line)[1].split(", ")
            )
            assert 0 <= x < x + rw <= w and 0 <= y < y + rh <= h
            area = rw * rh
        elif start is not None and ".damage(" in line:
            # The legacy path always repaints the entire buffer. Its damage
            # protocol uses logical surface coordinates instead of pixels.
            assert ".damage(0, 0, " in line
            area = w * h
        elif start is not None and "wl_surface" in line and ".commit(" in line:
            assert attached, "Scroll commit had no attached pixel buffer"
            dt = (clock_us(line) - start) % 86_400_000_000
            assert dt < 1_000_000, "Unexpected clock jump or delayed frame"
            assert area is not None
            areas.append(area)
            durations.append(dt)
            start = None
    assert len(durations) == n and start is None
    (out / "scroll-us.json").write_text(
        json.dumps(
            {
                "axis_to_commit_us": durations,
                "positions": positions,
                "dirty_pixels": areas,
                "buffer_ids": attached_ids,
            }
        )
    )
    return {
        "buffer": {
            "width": w,
            "height": h,
            "stride": stride,
            "count": 2,
            "total_shm_bytes": sum(pools),
        },
        "scroll": {
            "axis_events": n,
            "submitted_pixels": sum(areas),
            "surface_pixels": n * w * h,
            "buffer_switches": sum(a != b for a, b in itertools.pairwise(attached_ids)),
            "commits": len(durations),
            "rows": int(state[-1][0]),
            "min_pos": min(positions),
            "max_pos": max(positions),
            "p50_us": statistics.median(durations),
            "p95_us": sorted(durations)[math.ceil(0.95 * n) - 1],
            "max_us": max(durations),
            "scope": "libwayland client axis to matching attached-buffer commit. No compositor or display timing.",
        },
    }


def describe(args, out, values, digest):
    assert hashlib.sha256(args.example.read_bytes()).hexdigest() == digest, (
        "Executable changed during test"
    )
    dmi = Path("/sys/class/dmi/id")
    model = " ".join(
        (dmi / k).read_text().strip()
        for k in ("sys_vendor", "product_version", "product_name")
        if (dmi / k).exists()
    )
    cpu = re.search(r"model name\s+: (.*)", Path("/proc/cpuinfo").read_text())[1]
    startup = [x["first_ms"] for x in values[: args.runs]]
    run = values[args.runs]
    info = dict(
        machine=model,
        cpu=cpu,
        os=platform.freedesktop_os_release()["PRETTY_NAME"],
        kernel=platform.release(),
        niri=sp.check_output(["niri", "--version"], text=True).strip(),
        setup="Private Xvfb, niri at 175%, software rendering, WAYLAND_DEBUG=client, --trace.",
        executable_bytes=args.example.stat().st_size,
        sha256=digest,
        startup={
            "samples_ms": startup,
            "median_ms": statistics.median(startup),
            "scope": "Fresh process launch to observing first nonempty surface commit, 0.5 ms polling. No page cache eviction.",
        },
        idle=dict(
            **run["idle"],
            scope="Delta of /proc/PID/task/TID/schedstat for every persistent thread. Runs count scheduling, not hardware wakeups.",
        ),
        rss=dict(
            **run["memory_kib"],
            scope="/proc/PID/status KiB after preview and scrolling, before exit, no heaptrack.",
        ),
        scroll_cpu={
            "ns": run["scroll_cpu_ns"],
            "scope": "Sum of per-thread schedstat runtime from before the first scroll to 300 ms after the input sequence. No heaptrack.",
        },
        **frames(out, args.frames),
    )
    if args.heaptrack:
        info["heap"] = heap_peak(out, args.heaptrack)
    text = json.dumps(info, indent=2, ensure_ascii=False)
    (out / "desktop.json").write_text(text + "\n")
    print(text)


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("example", type=Path)
    parser.add_argument("--xvfb", default=shutil.which("Xvfb"))
    parser.add_argument("--output", type=Path, required=True)
    parser.add_argument("--heaptrack", type=Path)
    parser.add_argument("--idle", type=int, default=5)
    parser.add_argument("--frames", type=int, default=60)
    parser.add_argument("--runs", type=int, default=7)
    args = parser.parse_args()
    args.example = args.example.resolve(strict=True)
    if not args.xvfb or min(args.idle, args.frames, args.runs) < 1:
        parser.error("Supply --xvfb and positive sample counts")
    digest = hashlib.sha256(args.example.read_bytes()).hexdigest()
    if args.heaptrack:
        args.heaptrack = args.heaptrack.resolve(strict=True)
    out = args.output.resolve()
    out.mkdir(parents=True)
    (out / "fixtures").mkdir()
    for item in range(144):
        (out / "fixtures" / f"茶绘样例-{item:03d}.dat").touch()
    with compositor("niri", str(Path(args.xvfb).resolve(strict=True))) as env:
        sock = next(Path(env["XDG_RUNTIME_DIR"]).glob("niri.*.sock"))
        env["NIRI_SOCKET"] = str(sock)
        env["XDG_CACHE_HOME"] = str(Path(env["HOME"]) / ".cache")
        time.sleep(0.4)
        press, close = driver(env, out, sock)
        try:
            values = [
                trial(args, env, out, f"start{i}", press) for i in range(args.runs)
            ]
            values.append(trial(args, env, out, "scroll", press, args.idle))
            if args.heaptrack:
                values.append(trial(args, env, out, "heap", press))
            (out / "values.json").write_text(json.dumps(values, indent=2))
        finally:
            close()
    describe(args, out, values, digest)


if __name__ == "__main__":
    main()
