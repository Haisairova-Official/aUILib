"""Exercise portal requests on a private bus with all service activation disabled."""
import argparse
from pathlib import Path
import os
import subprocess as sp
import sys
import tempfile
HERE=Path(__file__).resolve().parent
ROOT=HERE.parents[1]
sys.path.insert(0,str(ROOT/'tests/decoration'))
from run import compositor

def run(*cmd,**kw):
    return sp.run(cmd,check=True,timeout=85,**kw)

def main():
    ap=argparse.ArgumentParser(description=__doc__)
    ap.add_argument('--sysroots',type=Path,help="--portal --wayland roots, both AArch64 and RV64")
    ap.add_argument('--xvfb',type=Path,help='also run nested niri and KWin')
    ap.add_argument('--qemu-peer-fallback',action='store_true',help='test-only workaround for repeated QEMU SO_PEERGROUPS ERANGE')
    args=ap.parse_args()
    with tempfile.TemporaryDirectory() as tmp:
        probes=[]
        for cpu in (['x86_64','aarch64','riscv64'] if args.sysroots else ['x86_64']):
            folder=Path(tmp)/cpu
            folder.mkdir()
            triple=cpu+'-linux-gnu'
            target=['--target-triple',triple]
            cc=['clang','-fuse-ld=lld','--target='+triple,'-O2','-Wall','-Wextra','-Werror','-I',ROOT/'include']
            prefix=[]
            if cpu!='x86_64':
                sysroot=(args.sysroots/triple).resolve(strict=True)
                target+=['--sysroot',sysroot]
                cc+=['--sysroot='+str(sysroot)]
                prefix=['qemu-'+cpu,'-L',sysroot]
            print('Testing',cpu,flush=True)
            for profile in ['portal-file','portal-uri','portal','portal-parent']:
                out=folder/profile
                opts=[*target,'--manifest','profiles/'+profile+'.json','--output',out]
                for mode in ['lib','static']:
                    run(sys.executable,'build.py',mode,*opts,*(['--compact'] if mode=='lib' else []),
                        cwd=ROOT,stdout=sp.DEVNULL)
                so=out/'libaui.so'
                data=so.read_bytes()
                assert (b'org.freedesktop.portal.FileChooser' in data)==(profile in ('portal-file','portal'))
                assert (b'org.freedesktop.portal.OpenURI' in data)==(profile in ('portal-uri','portal'))
                if profile=='portal-uri':assert b'directory\x00' not in data and b'uris\x00' not in data
                needed=sp.check_output(['llvm-readelf','-d',so])
                for forbidden in ('libsystemd','libdbus','libgio','libgtk','libQt'):
                    assert forbidden.encode() not in needed
                print(profile,so.stat().st_size,'bytes',flush=True)
                if profile=='portal-parent':
                    run(*cc,HERE/'parent.c',so,'-Wl,-rpath,'+str(out),'-o',out/'parent')
                    probes.append([*prefix,out/'parent'])
            out=folder/'portal'
            if prefix and args.qemu_peer_fallback:
                run(*cc,'-shared','-fPIC',HERE/'qemu_socket.c','-ldl','-o',out/'peer.so')
                prefix+=['-E','LD_PRELOAD='+str(out/'peer.so')]
                print('Test only: QEMU SO_PEERGROUPS fallback enabled',flush=True)
            dummy=out/'missing'
            dummy.mkdir()
            (dummy/'libsystemd.so.0').write_bytes(b'unavailable')
            for mode in ['shared','static']:
                cwd=out/mode;cwd.mkdir()
                link=[out/'libaui.a','-ldl'] if mode=='static' else [out/'libaui.so','-Wl,-rpath,'+str(out)]
                run(*cc,HERE/'client.c',HERE/'flags.S',*link,'-o',cwd/'client')
                env=dict(PATH=os.defpath,HOME=str(cwd),LANG='C.UTF-8',AUI_PRIVATE_BUS='yes')
                run(*prefix,cwd/'client','nolib',env=dict(env,LD_LIBRARY_PATH=str(dummy)),cwd=cwd)
                run('dbus-run-session','--config-file='+str(HERE/'bus.conf'),'--',sys.executable,
                    HERE/'session.py',*prefix,cwd/'client',cwd=cwd,env=env)
        if args.xvfb:
            supported=0
            for name in ['niri','kwin']:
                with compositor(name,args.xvfb.resolve(strict=True)) as env:
                    present=int(b'zxdg_exporter_v2' in sp.check_output(['wayland-info'],env=env))
                    supported+=present
                    print(name,'advertised',present,flush=True)
                    for probe in probes:run(*probe,str(present),env=env)
            assert supported,'need a compositor with xdg-foreign-v2'
    print('Portal dispatch, service and library fallback, isolation and selection PASS')
if __name__=='__main__':main()
