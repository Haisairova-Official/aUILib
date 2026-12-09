"""Exercise the built Wayland host on a private socket, with no user session."""
from pathlib import Path
import os
import shlex
import shutil
import subprocess as sp

base = Path(__file__).resolve().parent
os.chdir(base.parents[1])
out = Path("build/waytest").resolve()
out.mkdir(parents=True, exist_ok=True)
app = Path("build/linux-x64/MaterialStudio").resolve()
if not app.is_file():
    raise SystemExit("Build the Linux demo first with python3 build.py demo.")
protocols = Path(sp.check_output(["pkg-config", "--variable=pkgdatadir",
                                   "wayland-protocols"], text=True).strip())
sources = []
for xml in ("stable/xdg-shell/xdg-shell.xml", "stable/viewporter/viewporter.xml",
            "staging/fractional-scale/fractional-scale-v1.xml",
            "staging/ext-background-effect/ext-background-effect-v1.xml"):
    name = Path(xml).stem
    source = out / (name + "-protocol.c")
    sp.run(["wayland-scanner", "server-header", protocols/xml, out/(name+".h")], check=True)
    sp.run(["wayland-scanner", "private-code", protocols/xml, source], check=True)
    sources.append(source)
flags = shlex.split(sp.check_output(["pkg-config", "--cflags", "--libs",
                                      "wayland-server", "cairo"], text=True))
sp.run(["gcc", "-std=gnu11", "-Wall", "-Wextra", "-Werror", "-Os", "-I", out,
        base/"server.c", *sources, *flags, "-o", out/"server"], check=True)
env = {k:v for k,v in os.environ.items() if k in
       ("LD_LIBRARY_PATH", "FONTCONFIG_FILE", "XCURSOR_PATH", "LC_ALL", "HOME")}
env["PATH"] = str(out)
for tool in ("niri", "hyprctl"):
    shutil.copyfile(base/"fake.py", out/tool)
    (out/tool).chmod(0o755)

def check(**extra):
    sp.run([out/"server", app, "--wayland"], check=True, timeout=16, env={**env, **extra})

check()
check(WAYTEST_LOCAL="1")
check(WAYTEST_CAPS="1")
for tool, case, count in (("niri","normal",1), ("hyprctl","normal",1),
                          ("hyprctl","legacy",2), ("niri","none",0)):
    log, error = out/"dispatch.log", out/"fail.log"
    log.write_text("")
    error.write_text("")
    key = "NIRI_SOCKET" if tool=="niri" else "HYPRLAND_INSTANCE_SIGNATURE"
    check(WAYTEST_CLICK="1", TCASE=case, **{key:"private-test"})
    if len(log.read_text().splitlines()) != count or error.read_text():
        raise SystemExit(f"Title bar dispatch failed for {tool}/{case}")
print("Wayland scale, blur, fallback and isolated title bar checks passed.")
