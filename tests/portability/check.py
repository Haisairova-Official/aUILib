"""P12. Check the exact same ELF with isolated glibc loaders and private niri."""
import argparse
import hashlib
import json
import os
from pathlib import Path
import re
import shutil
import subprocess as sp
import sys
from tempfile import TemporaryDirectory
from client import command
ROOT=Path(__file__).resolve().parents[2]
sys.path.insert(0,str(ROOT))
from tools.runtime_report import report


def check_loader(root, exe, out):
    result=report(exe,root)
    assert not result["missing"] and not result["incompatible"], result
    assert not result["search_paths_not_followed"]
    assert len(result["direct"]) == 8 and "libaui.so" not in result["dependencies"]
    assert "FileChooser" in result["optional_services"]
    loaded=sp.check_output(command(root,exe,loader=True),text=True)
    names=set(re.findall(r"^\s*(\S+) => /",loaded,re.M))
    expected=set(result["dependencies"])-{"ld-linux-x86-64.so.2"}
    assert names == expected,(names-expected,expected-names)
    (out/"dependencies.json").write_text(json.dumps(result,indent=2)+"\n")
    (out/"loader.txt").write_text(loaded)
    print(root.name,result["sha256"],len(names),"libraries (excluding interpreter)",flush=True)
    # Override just one file inside the mount namespace. Do not mutate the image.
    argv=command(root,exe,loader=True)
    bad=out/"empty"
    bad.write_bytes(b"")
    lib=result["dependencies"]["libwayland-client.so.0"]["path"]
    failed=sp.run([*argv[:-3],"--ro-bind",str(bad),lib,*argv[-3:]],capture_output=True,text=True)
    assert failed.returncode and "libwayland-client.so.0" in failed.stderr,failed
    (out/"missing-library.txt").write_text(failed.stderr)
    bad.unlink()


def workflow(root,build,fonts,xvfb,out,mode):
    flags=["--tea"] if mode=="drop" else ["--form","--second"]
    if mode=="no-fonts":
        flags.append("--hide-fonts")
    elif mode!="default":
        flags+=["--runtime-fonts",fonts]
    path=out/(mode+".log")
    with open(path,"w") as log:
        result=sp.run(["sh","tests/input/lab/start","--xvfb",xvfb,"--build-dir",build,
                       "--runtime-root",root,*flags],cwd=ROOT,env=dict(os.environ,AUI_LAB_TMP=str(Path(os.getenv("AUI_LAB_TMP",out)).resolve())),
                      stdout=log,stderr=sp.STDOUT,timeout=110)
    text=path.read_text()
    lab=Path(text.splitlines()[0])
    if result.returncode or "PASS" not in text:
        raise RuntimeError(f"{path}\n{text[-850:]}")
    shot=lab/("tea.png" if mode=="drop" else "manual.png")
    shutil.copy2(shot,out/(mode+".png"))
    print(root.name,mode,"input trace passed. Check glyphs separately.",flush=True)


def main():
    p=argparse.ArgumentParser(description=__doc__)
    p.add_argument("--roots",type=Path,required=True)
    p.add_argument("--output",type=Path,required=True)
    p.add_argument("--xvfb",type=Path,default=shutil.which("Xvfb"))
    p.add_argument("--loader-only",action="store_true")
    p.add_argument("--only",choices=("gnome","plasma","niri"))
    args=p.parse_args()
    base=args.roots.resolve(strict=True)
    out=args.output.resolve()
    out.mkdir(parents=True,exist_ok=True)
    exe=base/"build/example"
    digest=hashlib.sha256(exe.read_bytes()).digest()
    with TemporaryDirectory(dir=out) as tmp:
        build=Path(tmp)
        (build/"form").symlink_to(exe.parent)
        for name in ([args.only] if args.only else ["gnome","plasma","niri"]):
            folder=out/name
            folder.mkdir(exist_ok=True)
            root=base/name
            assert (root/"usr/lib").is_dir() and not (root/"usr/include/stdio.h").exists()
            assert not list(root.rglob("libaui.*"))
            check_loader(root,exe,folder)
            if not args.loader_only:
                for mode in ["default","input","drop",*(["no-fonts"] if name=="gnome" else [])]:
                    workflow(root,build,base/"fonts",args.xvfb.resolve(strict=True),folder,mode)
            assert hashlib.sha256(exe.read_bytes()).digest()==digest
    print("Single-file checks passed. Desktop services and font coverage are separate conditions.")


if __name__ == "__main__":
    main()
