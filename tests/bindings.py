"""Linux x86-64 cross-language integration checks. Native core built once."""
import argparse
import ctypes as ct
import os
from pathlib import Path
import shutil
import subprocess as sp
import sys

root = Path(__file__).resolve().parents[1]
os.chdir(root)
out = root / "build" / "language-tests"
out.mkdir(parents=True, exist_ok=True)
parser = argparse.ArgumentParser(description=__doc__)
parser.add_argument("--strict", action="store_true", help="require all seven toolchains")
args = parser.parse_args()

def run(*cmd, capture=False, **kwargs):
    return sp.run(cmd, check=True, stdout=sp.PIPE if capture else None, text=True, **kwargs).stdout

def verify(name, *cmd):
    actual = run(*cmd, capture=True).strip().splitlines()[-1]
    if actual != "e46c560f":
        raise RuntimeError(f"{name} unexpected pixel hash {actual}")
    print(f"{name}: {actual}", flush=True)

def absent(name):
    if args.strict:
        raise SystemExit(f"missing {name} toolchain")
    print("SKIP", name)

run(sys.executable, "tools/bindings.py", "--check")
run(sys.executable, "build.py", "lib", "--manifest", "profiles/bindings.json", "--output", out)
lib = out / "libaui.so"
os.environ["AUILIB_DIR"] = str(out)
os.environ["AUILIB_PATH"] = str(lib)
os.environ["LD_LIBRARY_PATH"] = os.pathsep.join([str(out), *filter(None,[os.getenv("LD_LIBRARY_PATH")])])
sys.path[:0] = [str(root),str(root / "bindings/python")]
from auilib import raw, Editor
native = raw.load(lib)
assert not hasattr(native,"aui_blur") and hasattr(native,"aui_round")
from tools.modules import definitions, exports
from tools.platforms import ADAPTERS, symbols
assert set(raw.SIGNATURES)==set(exports(definitions())+symbols(ADAPTERS))
edit=Editor(native,5)
edit.insert("🙂")
try:
    edit.insert("x")
except ValueError:
    assert edit.text=="🙂"
else:
    raise AssertionError("overflow")
# Compare every field against the C compiler, including pointer padding.
code = ['#include "aui_actions.h"', '#include "aui_touch.h"', '#include "aui_transaction.h"',
        '#include "aui_damage.h"', '#include "aui_frame.h"',
        '#include "aui_multiedit.h"', '#include "aui_pango_geometry.h"',
        '#include "aui_portal.h"', '#include "aui_atspi.h"', '#include "aui_android_picker.h"',
        '#include "aui_android_access.h"', '#include "aui_ios_picker.h"', '#include "aui_ios_access.h"',
        '#include "aui_field.h"', '#include "aui_history.h"', '#include "aui_flex.h"', '#include "aui_virtual.h"',
        '#include "aui_geometry.h"', '#include "aui_widgets.h"', '#include "aui_native.h"', '#include "aui_route.h"', '#include "aui_wayland.h"',
        '#include "aui_wait.h"', '#include "aui_wlgroup.h"', '#include "aui_decoration.h"',
        '#include "aui_android.h"', '#include "aui_android_ime.h"', '#include "aui_android_label.h"', '#include "aui_ios.h"',
        '#include <stddef.h>', 'int main(void) {']
for name, typ in vars(raw).items():
    if name.startswith("Aui") and isinstance(typ,type) and issubclass(typ,ct.Structure):
        code.append(f'_Static_assert(sizeof({name})=={ct.sizeof(typ)},"{name}");')
        for field,_ in typ._fields_:
            code.append(f'_Static_assert(offsetof({name},{field})=={getattr(typ,field).offset},"{name}.{field}");')
    if name.startswith("AUI_"):
        code.append(f'_Static_assert({name}=={typ},"{name}");')
code.append("return 0;}")
run("gcc","-Iinclude","-std=c11","-x","c","-fsyntax-only","-",input="\n".join(code))
for name, compiler, suffix, std in [("c","gcc","c","c11"),("cpp","g++","cpp","c++17")]:
    run(compiler,"-Wall","-Wextra","-Werror","-std="+std,"-Iinclude",
        f"bindings/{name}/example.{suffix}","-L"+str(out),"-laui","-o",out/name)
    verify(name,out/name)
verify("Python",sys.executable,"bindings/python/example.py")
if shutil.which("cargo"):
    verify("Rust","cargo","run","--offline","--quiet","--locked","--manifest-path",
           "bindings/rust/Cargo.toml","--target-dir",out/"rust","--example","draw")
else: absent("Rust")
if shutil.which("luajit"):
    os.environ["LUA_PATH"]=str(root/"bindings/luajit/?.lua")+";;"
    verify("LuaJIT","luajit","bindings/luajit/example.lua")
else: absent("LuaJIT")
if shutil.which("javac") and shutil.which("java") and int(run("javac","-version",capture=True).split()[1].split(".")[0])>=22:
    run("javac","--release","22","-d",out,"bindings/java/auilib/Aui.java","bindings/java/Example.java")
    verify("Java","java","--enable-native-access=ALL-UNNAMED","-cp",out,"Example",lib)
else: absent("Java 22+")
if os.getenv("MONO_PREFIX") or (shutil.which("mcs") and shutil.which("mono")):
    if os.getenv("MONO_PREFIX"):
        base=Path(os.environ["MONO_PREFIX"]).resolve()
        mono=base/"bin/mono-sgen"
        mcs=[mono,base/"lib/mono/4.5/mcs.exe"]
        os.environ["MONO_CFG_DIR"]=str(base.parent/"etc")
        os.environ["LD_LIBRARY_PATH"]+=os.pathsep+str(base/"lib")
    else:
        mono="mono"
        mcs=["mcs"]
    run(*mcs,"-unsafe","-target:library","-out:"+str(out/"AuiLib.dll"),
        "bindings/csharp/Aui.cs","bindings/csharp/Canvas.cs")
    run(*mcs,"-unsafe","-r:"+str(out/"AuiLib.dll"),"-out:"+str(out/"Example.exe"),
        "bindings/csharp/example/Example.cs")
    verify("C# (Mono)",mono,out/"Example.exe")
elif shutil.which("dotnet"):
    verify("C# (.NET)","dotnet","run","--project","bindings/csharp/example/Example.csproj")
else: absent("C#")
