"""Rebuild the original compact profiles. Extra exports in old profiles are regressions."""
import ctypes as c
import json, os, subprocess as sp, sys, tempfile
from pathlib import Path

root=Path(__file__).resolve().parents[1]
os.chdir(root)
sys.path.insert(0,str(root/"bindings/python"))
from auilib import raw

baseline=json.loads(Path("tests/input-baseline.json").read_text())
abi=baseline["abi"]
for name,layout in abi["structs"].items():
    typ=getattr(raw,name)
    assert (c.sizeof(typ),c.alignment(typ))==(layout["size"],layout["alignment"])
    assert {field:getattr(typ,field).offset for field,_ in typ._fields_}==layout["offsets"]
for name,value in abi["constants"].items():
    assert getattr(raw,name)==value
for name,signature in abi["signatures"].items():
    ret,args=raw.SIGNATURES[name]
    assert [t.__name__ if t else "void" for t in [ret,*args]]==signature, name
print("Original event, editor, geometry, constants and function ABI OK")

with tempfile.TemporaryDirectory() as folder:
    out=Path(folder)
    for name,old in baseline["profiles"].items():
        flags=["--full"] if name in ("core","native-full") else []
        if name!="core":
            flags.extend(["--manifest","profiles/"+name.split("-")[0]+".json"])
        sp.run([sys.executable,"build.py","lib","--compact","--output",out,*flags],
               check=True,stdout=sp.DEVNULL)
        report=json.loads((out/"libaui.so.json").read_text())
        exports=sp.check_output(["nm","-D","--defined-only",out/"libaui.so"],text=True)
        additions={"aui_edit_apply_ime"} if "--full" in flags else set()
        assert {line.split()[-1] for line in exports.splitlines()}==set(old["exports"])|additions
        assert sorted(report["needed"])==sorted(old["needed"])
        if name=="core":
            assert report["bytes"]<=16384
            mem=0
        else:
            obj=out/"window.o"
            sp.run(["gcc","-include",out/"auimanifest.inc","-c","src/platform/wlwindow.S","-o",obj],check=True)
            mem=next(int(x.split()[0],16) for x in sp.check_output(["nm",obj],text=True).splitlines() if x.endswith(" WINDOW_BYTES"))
        assert mem==old["window_state_bytes"]
        print(f"{name}: {report['bytes']} B ({report['bytes']-old['bytes']:+d}), window={mem} B, exports and dependencies unchanged")
