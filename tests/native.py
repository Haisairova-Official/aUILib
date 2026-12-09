"""Linux x86-64 optional adapters and feature isolation. --live requires Wayland."""
from pathlib import Path
import ctypes as c
import json, os, subprocess as sp, sys, tempfile
root = Path(__file__).resolve().parents[1]
os.chdir(root)
sys.path.insert(0,str(root/"bindings/python"))
from auilib import raw as a

def build(profile,*flags):
    out=tmp/profile
    cmd=[sys.executable,"build.py","lib","--compact","--manifest",f"profiles/{profile}.json","--output",out,*flags]
    sp.run(cmd,check=True,stdout=sp.DEVNULL)
    report=json.loads((out/"libaui.so.json").read_text())
    deps=" ".join(report["needed"])
    assert not any(x in deps for x in ("libSDL","libgtk","libQt"))
    print(profile,report["bytes"],deps or "standalone")
    return a.load(out/"libaui.so"),deps

with tempfile.TemporaryDirectory() as d:
    tmp=Path(d)
    tiny,deps=build("window")
    assert "libwayland-client" in deps and "libxkb" not in deps and "pango" not in deps
    assert not hasattr(tiny,"aui_label") and not hasattr(tiny,"aui_wl_apply")
    bitmap,deps=build("bitmap")
    assert not deps and not hasattr(bitmap,"aui_round")
    rows=(c.c_uint32*3)(2,5,7)
    font=a.AuiBitmapFont(rows,3,3,65,1,4,0xffffffff)
    pixels=(c.c_uint32*32)()
    surf=a.AuiSurface(pixels,6,4,8)
    rect=a.AuiRect(-1,-1,7,3)
    assert bitmap.aui_bitmap_text(surf,rect,b"AA",font)==2
    assert [i for i,x in enumerate(pixels) if x]==[1,3,5,8,9,11,12,13]
    font.width=33
    assert not bitmap.aui_bitmap_text(surf,rect,b"A",font)
    lib,deps=build("native")
    assert "libxkbcommon" in deps and "libpangocairo" in deps
    assert not lib.aui_window_create(None,None,-1,20)
    assert not lib.aui_window_present(None)
    lib.aui_window_destroy(None)
    f=a.AuiFont(b"sans",19,500,0xffffffff,a.AUI_LABEL_ELLIPSIS)
    size=a.AuiRect()
    text="原生窗口 · aUILib".encode()
    assert lib.aui_text_measure(text,f,size) and size.w>40 and size.h>0
    pixels=(c.c_uint32*(96*48))()
    surf=a.AuiSurface(pixels,88,48,96)
    rect=a.AuiRect(9,5,64,32)
    assert lib.aui_label(surf,rect,text,f)
    drawn=[i for i,x in enumerate(pixels) if x]
    assert drawn and all(9<=i%96<73 and 5<=i//96<37 for i in drawn)
    surf.stride=80
    assert not lib.aui_label(surf,rect,text,f)
    out=tmp/"native"
    exe=out/"example"
    sp.run(["gcc","-Wall","-Wextra","-Werror","-Os","-Iinclude","examples/native.c","-L"+str(out),"-laui","-Wl,-rpath,$ORIGIN","-o",exe],check=True)
    assert sp.run([exe,"--smoke"],env={**os.environ,"WAYLAND_DISPLAY":str(tmp/"absent")},timeout=6).returncode==1
    if "--live" in sys.argv:
        result=sp.check_output([exe,"--smoke"],timeout=8,text=True)
        assert result.count("frame ")==8
        print("8 frames:",result.splitlines()[-1])
    print("Clipping, text, invalid arguments, missing display and dependency isolation OK")
