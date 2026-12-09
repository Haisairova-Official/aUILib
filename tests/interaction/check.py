"""P7 replay against both library formats. The Pango test is an independent native client."""
import argparse
import os
from pathlib import Path
import platform
import subprocess as sp
import sys
from tempfile import TemporaryDirectory

root=Path(__file__).resolve().parents[2]
sys.path[:0]=[str(root),str(root/"tests")]
from arch_modules import ARCHES, run, defined
from tools.modules import EXTENSIONS, MODULES, exports
from tools.manifest import generate

def main():
    ap=argparse.ArgumentParser(description=__doc__)
    ap.add_argument("--sysroots",type=Path,default=os.getenv("AUI_SYSROOTS"))
    args=ap.parse_args()
    if not args.sysroots:
        ap.error("set --sysroots or AUI_SYSROOTS")
    reference={}
    with TemporaryDirectory() as folder:
        for arch in ARCHES:
            triple=arch+"-linux-gnu"
            out=Path(folder)/arch
            opts=["--target-triple", triple, "--output",out]
            cases=["actions", "touch", "transaction", "geometry", "replay"]
            cc=["clang","--target="+triple,"-fuse-ld=lld","-O2","-std=c11","-Wall","-Wextra","-Werror","-Iinclude"]
            runner=[]
            if arch!=platform.machine().lower():
                sysroot=args.sysroots.resolve()/triple
                runner=["qemu-"+arch,"-L",sysroot]
                cc+=["--sysroot="+str(sysroot)]
            else:
                cases+=["shaping"]
            profile=root/"profiles/interaction.json"
            expected=generate(profile,out/"expected.inc",target=triple)
            assert EXTENSIONS.keys() & expected == set("actions focusRoute touch gestureScroll longPress inertia textIndex transaction textGeometry semantics".split())
            for mode in ("lib","static"):
                run(sys.executable,"build.py",mode,*opts,"--manifest",profile,
                    *(["--compact"] if mode=="lib" else []))
                if mode=="lib":
                    so=out/"libaui.so"
                    assert defined(so)==exports(expected)
                    assert "NEEDED" not in run("llvm-readelf","-d",so)
                    link=["-L"+str(out),"-laui","-Wl,-rpath,$ORIGIN"]
                else:
                    link=[out/"libaui.a"]
                for case in cases:
                    exe=out/case
                    extra=run("pkg-config","--cflags","--libs","pangocairo").split() if case=="shaping" else []
                    run(*cc,"tests/interaction/"+case+".c",*link,*extra,"-o",exe)
                    result=run(*runner,exe).strip()
                    assert result and result==reference.setdefault(case,result), (arch,case,result)
                    print(arch,mode,case,result,flush=True)
            run(sys.executable,"build.py","lib","--compact",*opts,"--manifest","profiles/all-extensions.json")
            assert defined(out/"libaui.so")==exports({*MODULES,*EXTENSIONS})
            print(arch,"all-extensions",(out/"libaui.so").stat().st_size,"bytes",flush=True)
    print("Shared and static interaction replay, ABI exports and native shaping PASS")


if __name__=="__main__":
    main()
