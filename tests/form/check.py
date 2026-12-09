"""P9: exercise the real application controller in both library formats."""
import argparse
from pathlib import Path
import platform
import sys
import tempfile

ROOT=Path(__file__).resolve().parents[2]
sys.path[:0]=[str(ROOT),str(ROOT/'tests')]
from arch_modules import ARCHES,run,defined
from tools.manifest import generate
from tools.modules import exports

def main():
    cli=argparse.ArgumentParser(description=__doc__)
    cli.add_argument('--sysroots',type=Path,required=True)
    cli.add_argument('--arch',choices=ARCHES)
    args=cli.parse_args()
    results={}
    with tempfile.TemporaryDirectory() as tmp:
        for arch in ([args.arch] if args.arch else ARCHES):
            triple=arch+'-linux-gnu'
            cc=['clang','--target='+triple,'-fuse-ld=lld','-std=c11','-O2','-Wall','-Wextra','-Werror',
                '-Iinclude','-Iexamples/form']
            runner=[]
            if arch!=platform.machine():
                sysroot=args.sysroots.resolve()/triple
                runner=['qemu-'+arch,'-L',sysroot]
                cc+=['--sysroot='+str(sysroot)]
            for profile in ('form','form-lean'):
                folder=Path(tmp)/arch/profile
                manifest=ROOT/'profiles'/(profile+'.json')
                expected=generate(manifest,folder/'expected.inc',target=triple)
                cases=['replay','field','flex']
                if profile=='form': cases+=['history','menu','softwrap','virtual']
                for mode in ('lib','static'):
                    run(sys.executable,'build.py',mode,'--target-triple',triple,'--manifest',manifest,
                        '--output',folder,*(['--compact'] if mode=='lib' else []))
                    if mode=='lib':
                        so=folder/'libaui.so'
                        assert defined(so)==exports(expected)
                        assert 'NEEDED' not in run('llvm-readelf','-d',so)
                        link=['-L'+str(folder),'-laui','-Wl,-rpath,$ORIGIN']
                        print(arch,profile,so.stat().st_size,'bytes',flush=True)
                    else:
                        link=[folder/'libaui.a']
                    for case in cases:
                        extras=['examples/form/form.c'] if case=='replay' else []
                        exe=folder/case
                        run(*cc,'-include',folder/'auimanifest.inc','tests/form/'+case+'.c',*extras,*link,'-o',exe)
                        result=run(*runner,exe).strip()
                        assert result and result==results.setdefault((profile,case),result)
                        print(arch,profile,mode,result,flush=True)
                        if case=='replay':
                            if profile=='form-lean':
                                symbols=run('llvm-nm',exe)
                                assert not any(name in symbols for name in ('aui_history','aui_menu','aui_virtual_list','aui_soft_wrap'))
                                assert int(result.split()[2])<int(results['form','replay'].split()[2])
                            if mode=='static':
                                assert 'aui_soft_wrap' not in run('llvm-nm',exe)
    print('Form, native/translated static and shared replay, opt-out and host state PASS')

if __name__=='__main__':main()
