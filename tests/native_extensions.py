"""Run existing C extension tests with native GCC on Windows or Linux.

Linux also needs LLD. This does not run the Clang cross-architecture audit or GUI.
"""
import argparse
import json
import os
from pathlib import Path
import platform
import subprocess as sp
import sys

ROOT = Path(__file__).resolve().parents[1]
WIN = sys.platform == 'win32'
parser = argparse.ArgumentParser(description=__doc__)
parser.add_argument('--output', type=Path, default=ROOT / 'build/native-extensions' /
                    (('windows-' if WIN else 'linux-') + platform.machine().lower()))
args = parser.parse_args()
if not WIN and not sys.platform.startswith('linux'):
    parser.error('Run this test on native Windows or Linux with GCC.')
OUT = args.output.resolve()
OUT.mkdir(parents=True, exist_ok=True)
os.chdir(ROOT)
logs = []


def run(*cmd):
    proc = sp.run(cmd, cwd=ROOT, text=True, capture_output=True, timeout=180)
    text = proc.stdout + proc.stderr
    logs.append('$ ' + ' '.join(map(str, cmd)) + '\n' + text)
    (OUT / 'native.log').write_text('\n'.join(logs), encoding='utf-8')
    if proc.returncode:
        print(text, end='')
    proc.check_returncode()
    return text


compiler = run('gcc', '--version').splitlines()[0]
linker = run('ld' if WIN else 'ld.lld', '--version').splitlines()[0]
print(compiler, linker, sep='\n', flush=True)
manifest = OUT / 'multiedit.json'
manifest.write_text(json.dumps({'version': 2, 'modules': {},
                               'extensions': {'multiEdit': True}}))
groups = [
    ('multiedit', manifest, [('form', 'tests/multiedit/form.c', [])]),
    ('damage', ROOT / 'tests/damage/auimanifest.json', [('frames', 'tests/damage/frames.c', [])]),
]
for profile in ('form', 'form-lean'):
    cases = ['replay', 'field', 'flex']
    if profile == 'form':
        cases += ['history', 'menu', 'softwrap', 'virtual']
    groups.append((profile, ROOT / 'profiles' / (profile + '.json'),
                   [(case, 'tests/form/' + case + '.c',
                     ['examples/form/form.c'] if case == 'replay' else []) for case in cases]))

results = {}
for group, source, cases in groups:
    folder = OUT / group
    cfg = ['--manifest', source, '--output', folder]
    run(sys.executable, 'build.py', 'lib', *([] if WIN else ['--compact']), *cfg)
    run(sys.executable, 'build.py', 'static', *cfg)
    if WIN:
        assert 'DLL Name:' not in run('objdump', '-p', folder / 'aui.dll')
    else:
        assert 'NEEDED' not in run('readelf', '-d', folder / 'libaui.so')
    for case, test, extra in cases:
        outputs = []
        for mode in ('static', 'shared'):
            exe = folder / (case + '-' + mode + ('.exe' if WIN else ''))
            library = folder / ('libaui.a' if mode == 'static' else
                                ('libaui.dll.a' if WIN else 'libaui.so'))
            linking = ['-Wl,--gc-sections'] if WIN else [
                '-fuse-ld=lld', '-Wl,--as-needed,--gc-sections,--icf=safe,-z,noseparate-code,-rpath,$ORIGIN']
            run('gcc', '-std=c11', '-Os', '-Wall', '-Wextra', '-Werror', '-Iinclude',
                '-Iexamples/form', '-fno-asynchronous-unwind-tables', '-fno-unwind-tables',
                '-ffunction-sections', '-fdata-sections',
                '-include', folder / 'auimanifest.inc', test, *extra, library,
                *linking, '-o', exe)
            dependency = 'DLL Name: aui.dll' in run('objdump', '-p', exe) if WIN else (
                'libaui.so' in run('readelf', '-d', exe))
            assert dependency == (mode == 'shared')
            output = run(exe).strip()
            assert output
            outputs.append(output)
        assert outputs[0] == outputs[1], (group, case, outputs)
        results[group + '/' + case] = outputs[0]
        print(f'PASS {group}/{case}: static/shared identical | {outputs[0]}', flush=True)

report = {'scope': ('native Windows ' if WIN else 'native Linux ') + platform.machine() +
                  ', native GCC only; no cross-architecture audit or GUI',
          'compiler': compiler, 'linker': linker,
          'build': 'current build.py, ' + ('ordinary DLL and static' if WIN else 'compact shared and static'),
          'flags': 'GCC -Os, no unwind tables, function/data sections, gc-sections' +
                  ('' if WIN else ', LLD icf=safe/noseparate-code'),
          'cases': results, 'executions': len(results) * 2}
(OUT / 'report.json').write_text(json.dumps(report, ensure_ascii=False, indent=2) + '\n', encoding='utf-8')
print(f'PASS {len(results)} existing C cases, {len(results) * 2} native executions')
