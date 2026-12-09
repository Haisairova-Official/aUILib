"""Regression checks for the dependency report, without running untrusted ELFs."""
from pathlib import Path
import sys
import tempfile
from unittest.mock import patch

sys.path.insert(0,str(Path(__file__).resolve().parents[2]))
from tools import runtime_report as runtime


def info(*needed, defs=(), versions=None, machine='Advanced Micro Devices X86-64'):
    return dict(machine=machine, needed=list(needed), versions=versions or {},
                definitions=set(defs), interpreter=None, nonstandard_paths=[])


with tempfile.TemporaryDirectory() as base:
    root = Path(base)
    lib = root / 'usr/lib'
    lib.mkdir(parents=True)
    (root / 'lib').symlink_to('/usr/lib')
    (lib / 'a').symlink_to('/usr/lib/b')
    (lib / 'b').touch()
    (lib / 'c').touch()
    (lib / 'cycle').symlink_to('./cycle')
    assert runtime.inside(root,'/lib/../../lib/a') == lib / 'b'
    try:
        runtime.inside(root,'/lib/cycle')
    except ValueError:
        pass
    else:
        raise AssertionError('loop accepted')
    app = root / 'program'
    app.write_bytes(b'zwp_text_input_manager_v3')
    records = {app: info('a', versions={'a':['GLIBC_2.9', 'GLIBC_2.34']}),
               lib/'b': info('c', defs=['GLIBC_2.9']),
               lib/'c': info('a','missing',machine='AArch64')}
    with patch.object(runtime,'inspect',side_effect=records.__getitem__):
        data = runtime.report(app,root)
        assert data['missing']==['missing']
        assert data['incompatible']==['c','<application> needs GLIBC_2.34 from a']
        assert data['transitive']==['c'] and data['highest_glibc']=='GLIBC_2.34'
        assert list(data['optional_services'])==['IME']
print('Runtime report root confinement, cycles, ABI and missing dependencies passed')
