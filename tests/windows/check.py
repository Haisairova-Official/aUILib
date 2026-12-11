"""Build and exercise the native Win64 host on a private inactive desktop."""
import argparse
import hashlib
import json
import os
from pathlib import Path
import platform
import shutil
import subprocess as sp
import sys
from tempfile import TemporaryDirectory


ROOT = Path(__file__).resolve().parents[2]
parser = argparse.ArgumentParser(description=__doc__)
parser.add_argument("--output", type=Path, default=ROOT / "build/windows-validation")
args = parser.parse_args()
if sys.platform != "win32" or platform.machine().lower() not in ("amd64", "x86_64"):
    parser.error("Run this test on native x86-64 Windows with MinGW-w64.")
out = args.output.resolve()
out.mkdir(parents=True, exist_ok=True)
cc = os.getenv("CC", "gcc")
logs = []


def run(*cmd, timeout=240):
    process = sp.run(cmd, cwd=ROOT, capture_output=True, text=True,
                     encoding="utf-8", errors="replace", timeout=timeout)
    text = process.stdout + process.stderr
    logs.append(text)
    print(text, end="", flush=True)
    (out / "native.log").write_text("\n".join(logs), encoding="utf-8")
    process.check_returncode()
    return text


run(sys.executable, "build.py", "all", "--smoke", "--probe", "--output", out)
program = out / "native-test.exe"
run(cc, "-std=c11", "-Os", "-Wall", "-Wextra", "-Werror", "-Iinclude",
    "tests/windows/host.c", "examples/demo.c", "-L" + str(out), "-laui",
    "-municode", "-lgdi32", "-luser32", "-lshell32", "-ldwmapi", "-ladvapi32",
    "-lm", "-o", program)
with TemporaryDirectory(prefix="aUILib 中文路径 ", dir=out) as temp:
    directory = Path(temp)
    for name in ("MaterialStudio.exe", "aui.dll"):
        shutil.copyfile(out / name, directory / name)
    result = run(program, directory / "MaterialStudio.exe", timeout=120)

extensions = out / "extensions"
run(sys.executable, "tests/native_extensions.py", "--output", extensions)
extension_report = json.loads((extensions / "report.json").read_text(encoding="utf-8"))

files = {}
for name in ("aui.dll", "MaterialStudio.exe"):
    data = (out / name).read_bytes()
    files[name] = {"bytes": len(data), "sha256": hashlib.sha256(data).hexdigest()}
assert sum(item["bytes"] for item in files.values()) <= 100000

report = {
    "platform": platform.platform(),
    "windows_version": list(sys.getwindowsversion()[:3]),
    "python": platform.python_version(),
    "compiler": sp.check_output([cc, "--version"], text=True).splitlines()[0],
    "files": files,
    "budget_bytes": 100000,
    "tests": ["all core fixtures", "shipped EXE at a Unicode path",
              "DPI and DIB geometry", "eight resize edges", "caption drag hit",
              "maximize, restore, minimize, close", "button cancellation",
              "84 resizes and GDI handles", "animation idle", "allocation guards"],
    "dwm_acrylic_accepted": "PASS real DWM Acrylic property" in result,
    "keyboard_desktop_toggle": "PASS keyboard focus and toggle" in result,
    "native_extensions": extension_report,
    "limitations": ["No input-desktop switch or screenshot capture",
                    "DWM visual blur, Snap popup and physical monitor migration not tested",
                    "Does not implement the planned Windows form backend"],
}
(out / "report.json").write_text(json.dumps(report, ensure_ascii=False, indent=2) + "\n",
                                 encoding="utf-8")
print("Native Windows validation passed. Report:", out / "report.json")
