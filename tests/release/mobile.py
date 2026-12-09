"""Link identical Android shells against the same P9 ARM64 archive.

Without --serial only builds packages. --serial opts into installing two
versions of the dedicated benchmark app on an isolated test emulator.
"""
import argparse
from pathlib import Path
import json
import os
import re
import statistics
import struct
import subprocess as sp
import sys
import time
from zipfile import ZipFile

ROOT = Path(__file__).resolve().parents[2]
TARGET = "aarch64-linux-android24"
APP = "org.auilib.p11mobile"


def run(*cmd):
    sp.run(cmd, cwd=ROOT, check=True)


def read(*cmd):
    return sp.check_output(cmd, cwd=ROOT, text=True)


def elf(file, tools):
    section = {}
    for line in read(tools / "llvm-readelf", "-SW", file).splitlines():
        fields = re.match(r"\s*\[\s*\d+\]\s+(\.[^ ]+)\s+\S+\s+\w+\s+\w+\s+(\w+)", line)
        if fields:
            section[fields[1]] = int(fields[2], 16)
    assert ".text" in section
    needed = re.findall(r"Shared library: \[(.*?)\]", read(tools / "llvm-readelf", "-d", file))
    return {"ELF": file.stat().st_size, "sections": section, "needed": needed}


def text_cost(linkmap):
    # lld lists input section extents in hexadecimal. Exclude CRT and
    # alignment padding from the application/assembly sub-totals.
    totals = {"assembly":0, "application":0, "crt":0}
    for line in linkmap.splitlines():
        m = re.match(r"\s*[0-9a-f]+\s+[0-9a-f]+\s+([0-9a-f]+)\s+\d+\s+(.+):\(\.text(?:[.)])", line)
        if m:
            obj = m[2]
            owner = "assembly" if "libaui.a(" in obj else "crt" if "/crt" in obj else "application"
            totals[owner] += int(m[1],16)
    return totals


def build(sdk, ndk, out):
    sysroot, = (sdk / "ndk" / ndk / "toolchains/llvm/prebuilt").glob("*/sysroot")
    tools = sysroot.parent / "bin"
    cc = tools / (TARGET + "-clang")
    run(sys.executable, "build.py", "static", "--target-triple", TARGET, "--sysroot", sysroot,
        "--manifest", "profiles/form-android.json", "--output", out)
    common = [cc, "-Os", "-Wall", "-Wextra", "-Werror", "-ffunction-sections", "-fdata-sections",
              "-fPIC", "-fvisibility=hidden", "-Iinclude", "-include", out / "auimanifest.inc"]
    run(*common, "-c", "tests/release/mobile_size.c", "-o", out / "sizes.o")
    run(tools / "llvm-objcopy", "-O", "binary", "--only-section=.aui_sizes",
        out / "sizes.o", out / "sizes.bin")
    sizes = dict(zip(("Activity", "Saved", "Form", "rows", "history", "path_preedit"),
                     struct.unpack("<6I", (out / "sizes.bin").read_bytes())))
    result = {"host_sizes": sizes, "archive": (out / "libaui.a").stat().st_size}
    for tag, cfiles in [("empty", ["tests/release/mobile_empty.c"]),
                        ("form", ["examples/form/form.c", "examples/form/android.c"])]:
        dest = out / tag
        dest.mkdir(exist_ok=True)
        so = dest / "libaui.so"
        run(*common, "-shared", *cfiles, out / "libaui.a", "-landroid", "-lc",
            "-Wl,--gc-sections,-z,defs,-z,max-page-size=16384,-z,common-page-size=16384",
            "-Wl,-u,ANativeActivity_onCreate", "-Wl,-Map=" + str(dest / "link.map"), "-s", "-o", so)
        run(sys.executable, "tools/android_dex.py", "--sdk", sdk, "--so", so, "--output", dest,
            "--report", out / "libaui.a.json", "--key", out / "key.jks", "--package", APP)
        apk = dest / (APP + ".apk")
        with ZipFile(apk) as z:
            assert not any(n.endswith(".dex") for n in z.namelist())
            assert z.read("lib/arm64-v8a/libaui.so") == so.read_bytes()
            if tag == "empty":
                manifest = z.read("AndroidManifest.xml")
            else:
                assert manifest == z.read("AndroidManifest.xml")
        members = sorted(set(re.findall(r"libaui\.a\(([^)]+)\)", (dest / "link.map").read_text())))
        assert "android.o" in members and ("androidime.o" in members) == (tag == "form")
        report = dict(elf(so, tools), APK=apk.stat().st_size, linked=members)
        report["text_cost"] = text_cost((dest / "link.map").read_text())
        assert 0 < sum(report["text_cost"].values()) <= report["sections"][".text"]
        result[tag] = report
    result["delta"] = {name:result["form"][name]-result["empty"][name] for name in ("ELF","APK")}
    return result


def measure(sdk, out, serial):
    if not re.fullmatch(r"emulator-\d+", serial):
        raise SystemExit("Select an isolated emulator, e.g. --serial emulator-5582")
    adb = [sdk / "platform-tools/adb", "-s", serial]

    def sh(cmd):
        return read(*adb, "shell", cmd).strip()

    if sh("wm size") != "Physical size: 720x1280":
        raise SystemExit("Example coordinates require an unscaled 720x1280 portrait AVD")
    info = {name: sh("getprop " + name) for name in
            ("ro.build.fingerprint", "ro.product.cpu.abilist", "ro.dalvik.vm.native.bridge")}
    info.update(page=sh("getconf PAGE_SIZE"), display=sh("wm size"), sdk=sh("getprop ro.build.version.sdk"))
    report = {"device": info}
    print(info, flush=True)

    def memory(pid, path):
        dump = sh("dumpsys meminfo " + pid)
        path.write_text(dump+"\n")
        heap = {}
        for kind in ("Native", "Dalvik"):
            row = re.search(rf"^\s*{kind} Heap\s+([\d ]+)$", dump, re.M)
            heap[kind+"_allocated_KiB"] = int(row[1].split()[-2])
        totals = re.search(r"TOTAL PSS:\s*(\d+)\s+TOTAL RSS:\s*(\d+)", dump)
        return dict(heap, pss_KiB=int(totals[1]), rss_KiB=int(totals[2]))

    def scheduler(pid):
        raw = sh(f"cat /proc/uptime /proc/{pid}/schedstat /proc/{pid}/stat /proc/{pid}/status")
        uptime, sched, process, status = raw.split("\n", 3)
        fields = process.rsplit(")", 1)[1].split()
        return dict(seconds=float(uptime.split()[0]), main_cpu_ns=int(sched.split()[0]),
                    main_timeslices=int(sched.split()[2]), process_ticks=int(fields[11])+int(fields[12]),
                    main_voluntary=int(re.search(r"voluntary_ctxt_switches:\s*(\d+)", status)[1]),
                    main_involuntary=int(re.search(r"nonvoluntary_ctxt_switches:\s*(\d+)", status)[1]))

    def latency(layer, path):
        raw = sh("dumpsys SurfaceFlinger --latency " + layer)
        path.write_text(raw+"\n")
        data = raw.splitlines()
        times = [int(line.split()[1]) for line in data[1:] if len(line.split()) == 3]
        times = sorted(set(v for v in times if 0 < v < (1 << 63)-1))
        if not times:
            raise RuntimeError("No presentation timestamps for " + layer)
        return int(data[0]), times

    def journal():
        # Only compare pixels inside the app journal, excluding system bars.
        image = sp.check_output([*adb, "exec-out", "screencap"])
        assert struct.unpack_from("<III", image) == (720, 1280, 1)
        assert len(image) == 16 + 720*1280*4
        return b"".join(image[16+(y*720+40)*4:16+(y*720+680)*4] for y in range(672,1200))

    for tag in ("empty", "form"):
        base = out / tag
        run(*adb, "install", "-r", base / (APP+".apk"))
        cold, resident = [], []
        for i in range(5):
            start = sh("am start -W -S -n " + APP + "/android.app.NativeActivity")
            assert "LaunchState: COLD" in start and "Status: ok" in start, start
            ms = int(re.search(r"TotalTime:\s*(\d+)", start)[1])
            cold.append(ms)
            time.sleep(1.1)
            pid = sh("pidof " + APP)
            assert pid.isdigit()
            printed = sh(f"logcat -d -t 500 -s ActivityTaskManager | grep 'Displayed {APP}/' | tail -1")
            (base / f"start-{i}.log").write_text(start+"\n"+printed+"\n")
            resident.append(memory(pid,base / f"mem-{i}.log"))
        time.sleep(2)
        layers = sh("dumpsys SurfaceFlinger --list")
        layer = re.search(r"(?:^|\{)(" + re.escape(APP) + r"/android.app.NativeActivity#\d+)", layers, re.M)[1]
        period, old = latency(layer,base / "idle-begin.log")
        t0 = scheduler(pid)
        time.sleep(8)
        t1 = scheduler(pid)
        _, end = latency(layer,base / "idle-end.log")
        idle = {key: round(t1[key]-value,3) for key,value in t0.items()}
        idle["new_presents"] = sum(t>old[-1] for t in end)
        idle["ticks_per_second"] = int(sh("getconf CLK_TCK"))
        data = dict(cold_ms=cold, median_ms=statistics.median(cold), memory=resident,
                    median_memory={k:statistics.median(m[k] for m in resident) for k in resident[0]},
                    refresh_ns=period, idle=idle)
        samples = list(resident)
        if tag == "form":
            # The P9 preview only updates its in-memory journal. Pick both
            # Chinese sample paths and append 24 rows, enough to scroll.
            sh("input tap 580 238; input tap 532 413; input tap 580 408; input tap 532 574; "
               "for i in $(seq 1 8); do input tap 566 534; done")
            time.sleep(.8)
            data["loaded_memory"] = memory(pid,base / "loaded.log")
            samples.append(data["loaded_memory"])
            gaps = []
            counts = []
            changed = []
            for i in range(6):
                start, stop = (728, 1112) if i % 2 == 0 else (1112, 728)
                before = journal()
                _, old = latency(layer, base / f"scroll-{i}-begin.log")
                sh(f"input swipe 340 {start} 340 {stop} 580")
                time.sleep(.6)
                _, end = latency(layer, base / f"scroll-{i}-end.log")
                new = [v for v in end if v>old[-1]]
                assert len(new)>2 and old[-1] in end
                changed.append(before!=journal())
                counts.append(len(new))
                gaps.extend((b-a)/1e6 for a,b in zip(new,new[1:]))
            assert all(changed), "Scroll produced no journal changes"
            data["scroll"] = dict(frames=counts, changes=changed, intervals=len(gaps),
                                  median_ms=round(statistics.median(gaps),3),
                                  p95_ms=round(sorted(gaps)[(95*len(gaps)+99)//100-1],3),
                                  max_ms=round(max(gaps),3))
            # Independent, deliberately instrumented workload for heap
            # samples. Do not poll dumpsys during the timed gesture pass.
            actions = ("for i in 1 2; do input swipe 340 728 340 1112 580; "
                       "input swipe 340 1112 340 728 580; done")
            with sp.Popen([*adb, "shell", actions]) as work:
                index = 0
                while work.poll() is None:
                    samples.append(memory(pid,base / f"sample-{index}.log"))
                    index += 1
                    time.sleep(.12)
                assert work.wait() == 0
            data["stress_samples"] = samples[6:]
        data["observed_max"] = {k:max(m[k] for m in samples) for k in samples[0]}
        data["last_process_VmHWM_KiB"] = int(re.search(r"VmHWM:\s*(\d+)", sh("cat /proc/"+pid+"/status"))[1])
        sf = sh("dumpsys SurfaceFlinger")
        ids = re.findall(r"ID: (\d+), size: 720x1280", sf)
        data["cached_screen_buffers"] = len({n for n in ids if int(n)>>32==int(pid)})
        data["one_visible_RGBA_bytes"] = 720*1280*4
        report[tag] = data
        (out / "run.json").write_text(json.dumps(report, indent=2)+"\n")
        print(tag, {k:v for k,v in data.items() if k not in ("memory", "stress_samples")},flush=True)
        sh("am force-stop " + APP)


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--sdk", type=Path, default=os.getenv("ANDROID_HOME"), required=not os.getenv("ANDROID_HOME"))
    parser.add_argument("--ndk", default="28.2.13676358")
    parser.add_argument("--output", type=Path, required=True)
    parser.add_argument("--serial")
    args = parser.parse_args()
    out = args.output.resolve()
    out.mkdir(exist_ok=True, parents=True)
    sdk = args.sdk.resolve(strict=True)
    report = build(sdk, args.ndk, out)
    (out / "link.json").write_text(json.dumps(report, indent=2)+"\n")
    print(json.dumps(report, indent=2))
    if args.serial:
        measure(sdk, out, args.serial)


if __name__ == "__main__":
    main()
