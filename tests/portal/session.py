"""Run under dbus-run-session with private working directory."""
import os,subprocess as sp,sys,time
from pathlib import Path
assert os.environ["AUI_PRIVATE_BUS"]=="yes"
client=sys.argv[1:]
def run(case):sp.run([*client,case],check=True,timeout=25)
run("noservice")
srv=sp.Popen([sys.executable,str(Path(__file__).with_name("server.py")),'.'])
try:
    for trial in range(500):
        if Path('ready').exists():break
        assert srv.poll() is None
        time.sleep(.01)
    else:raise RuntimeError('portal startup failed')
    run('all')
    assert srv.wait(timeout=5)==0
finally:
    if srv.poll() is None:srv.terminate();srv.wait()
