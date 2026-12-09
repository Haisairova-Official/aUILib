"""Static-link delta for one iOS test host. --sdk requires Xcode on macOS.

Default = linker model only. No SDK libraries are provided in that mode.
"""
import argparse
import json
from pathlib import Path
import plistlib
import re
import subprocess as sp
import sys

ROOT = Path(__file__).resolve().parents[2]


def run(*cmd):
    sp.run(cmd,cwd=ROOT,check=True)


def read(*cmd):
    return sp.check_output(cmd,cwd=ROOT,text=True)


def main():
    parser=argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--output",type=Path,required=True)
    parser.add_argument("--sdk",action="store_true",help="real SDK link on macOS")
    args=parser.parse_args()
    output=args.output.resolve()
    output.mkdir(parents=True,exist_ok=True)
    result={"mode":"SDK" if args.sdk else "unresolved SDK imports, not runnable"}
    for sdk,platform,triple in (("iphoneos","ios","arm64-apple-ios15.0"),
                               ("iphonesimulator","ios-simulator","arm64-apple-ios15.0-simulator")):
        out=output/sdk
        out.mkdir(exist_ok=True)
        run(sys.executable,"build.py","static","--target-triple",triple,
            "--manifest","profiles/ios-ime.json","--output",out)
        archive=out/"libaui.a"
        result[sdk]={"archive":archive.stat().st_size}
        for mode,name in enumerate(("empty","canvas","ime")):
            folder=out/name
            folder.mkdir(exist_ok=True)
            linkmap=folder/"link.map"
            obj=folder/"host.o"
            binary=folder/"AuiProbe"
            flags=["-target",triple,"-Os","-fobjc-arc","-Wall","-Werror","-Iinclude",
                   "-DAUI_MOBILE="+str(mode),"-c","tests/release/mobile_ios.m","-o",obj]
            if args.sdk:
                app=folder/"AuiProbe.app"
                app.mkdir(exist_ok=True)
                binary=app/"AuiProbe"
                plist=plistlib.loads((ROOT/"tests/ios/Info.plist").read_bytes())
                plist.pop("UIApplicationSceneManifest")
                plist["CFBundleIdentifier"]="org.auilib.p11mobile"
                (app/"Info.plist").write_bytes(plistlib.dumps(plist))
                root=read("xcrun","--sdk",sdk,"--show-sdk-path").strip()
                cc=["xcrun","--sdk",sdk,"clang","-isysroot",root]
                run(*cc,*flags)
                run(*cc,"-target",triple,obj,archive,"-framework","UIKit","-framework","Foundation",
                    "-framework","CoreGraphics","-lobjc","-Wl,-dead_strip","-Wl,-map,"+str(linkmap),"-o",binary)
                syms=read("xcrun","nm","-u",binary)
                sizes=read("xcrun","size","-m",binary)
            else:
                run("clang","-ffreestanding","-DAUI_LINK_MODEL",*flags)
                run("ld64.lld","-arch","arm64","-platform_version",platform,"15.0","15.0",
                    "-undefined","dynamic_lookup","-no_adhoc_codesign","-dead_strip",
                    obj,archive,"-map",linkmap,"-o",binary)
                syms=read("llvm-nm","-u",binary)
                sizes=read("llvm-size","-m",binary)
            (folder/"imports.txt").write_text(syms)
            (folder/"sizes.txt").write_text(sizes)
            assert "_aui_" not in syms
            linked=linkmap.read_text().split("# Dead Stripped Symbols:")[0]
            assert ("_aui_ios_create" in linked)==bool(mode)
            assert ("_aui_ios_text_create" in linked)==(mode==2)
            assert "_aui_text_index" not in linked
            metrics={"bytes":binary.stat().st_size,"host":obj.stat().st_size,
                     "text":int(re.search(r"Section .*?__text.*?: (\d+)",sizes)[1])}
            if mode:
                metrics["delta"]=metrics["bytes"]-result[sdk]["empty"]["bytes"]
            result[sdk][name]=metrics
    print(json.dumps(result,indent=2))
    (output/"ios.json").write_text(json.dumps(result,indent=2)+"\n")


if __name__=="__main__":
    main()
