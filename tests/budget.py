"""Check the 100,000-byte release ceiling on Windows and Linux.

The integration cases use the real compiler and binary inspection tools. A
child-process wrapper appends inert bytes only after a successful library or
demo link, so the check exercises the candidate file that build.py would publish.
No repository source is rewritten and no padded binary is executed.
"""
import argparse
from contextlib import redirect_stdout
import io
import json
import os
from pathlib import Path
import shutil
import subprocess as sp
import sys
from tempfile import TemporaryDirectory

ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT))
from tools.footprint import RELEASE_LIMIT, enforce_release_budget


# Run in a separate interpreter so compiler instrumentation cannot leak into
# another test or the application. Preserve all real linker diagnostics.
PAD_LINK = r"""
import os, runpy, subprocess, sys
from pathlib import Path
size = int(sys.argv.pop(1))
mode = sys.argv.pop(1)
script = sys.argv[1]
sys.argv = sys.argv[1:]
real_run = subprocess.run
def run(command, *args, **kwargs):
    result = real_run(command, *args, **kwargs)
    words = [os.fspath(item) for item in command]
    if result.returncode == 0 and '-o' in words:
        output = Path(words[words.index('-o') + 1])
        target = None
        if mode == 'library' and '-shared' in words and output.suffix in ('.so', '.dll'):
            target = size
        elif mode == 'demo' and output.name in ('MaterialStudio', 'MaterialStudio.exe'):
            library = 'aui.dll' if os.name == 'nt' else 'libaui.so'
            target = size - (output.parent.parent / library).stat().st_size
        if target is not None:
            assert output.stat().st_size < target
            with output.open('ab') as stream:
                stream.write(bytes(target - output.stat().st_size))
    return result
subprocess.run = run
runpy.run_path(script, run_name='__main__')
"""


def failure(function, exception):
    try:
        with redirect_stdout(io.StringIO()):
            function()
    except exception as exc:
        return str(exc)
    raise AssertionError(f"Expected {exception.__name__}")


def boundaries():
    assert RELEASE_LIMIT == 100_000
    for actual in (0, 1, 99_999, 100_000):
        assert enforce_release_budget(actual) == 100_000
    assert enforce_release_budget(32, 32) == 32
    assert enforce_release_budget(100_000, 100_000) == 100_000
    for actual, budget in ((100_001, None), (100_001, 100_000), (33, 32)):
        message = failure(lambda: enforce_release_budget(actual, budget), SystemExit)
        assert str(actual) in message
    for requested in (0, -1, 100_001, 102_400, 2**63):
        failure(lambda: enforce_release_budget(1, requested), ValueError)


def build(out, kind='lib', extra=(), pad=None, fail=False, mode='library'):
    profile = ROOT / ('auimanifest.json' if kind == 'demo' else 'profiles/raster.json')
    args = [ROOT / 'build.py', kind, '--manifest', profile,
            '--output', out, *extra]
    command = [sys.executable, '-B']
    if pad is not None:
        command += ['-c', PAD_LINK, str(pad), mode]
    result = sp.run([*command, *args], cwd=ROOT, capture_output=True, text=True)
    diagnostic = result.stdout + result.stderr
    if fail:
        assert result.returncode != 0, (args, diagnostic)
        assert 'budget' in diagnostic.lower() or 'limit' in diagnostic.lower(), diagnostic
        assert 'Traceback' not in diagnostic, diagnostic
    else:
        assert result.returncode == 0, (args, diagnostic)
    return diagnostic


def snapshot(out):
    return {p.relative_to(out).as_posix(): p.read_bytes()
            for p in out.rglob('*') if p.is_file()}


def published_candidates(tmp, compact):
    flags = ['--compact'] if compact else []
    name = 'compact' if compact else 'ordinary'
    out = tmp / name
    binary = 'aui.dll' if os.name == 'nt' else 'libaui.so'
    build(out, extra=flags)
    original = snapshot(out)
    assert binary in original and 'auimanifest.inc' in original

    for extra, padding in (([], 100_001), (['--budget', '100000'], 100_001),
                           (['--budget', '99999'], 100_000),
                           (['--budget', '1'], None),
                           (['--budget', '102400'], None)):
        build(out, extra=[*flags, *extra], pad=padding, fail=True)
        assert snapshot(out) == original, f'{name}: failed build changed published files'
        assert not any(p.is_dir() for p in out.iterdir()), 'temporary build left behind'

    fresh = tmp / (name + '-fresh')
    build(fresh, extra=flags, pad=100_001, fail=True)
    assert not (fresh / binary).exists()
    assert not (fresh / 'auimanifest.inc').exists()
    assert not (fresh / '.aui-target').read_text().strip()

    boundary = tmp / (name + '-boundary')
    build(boundary, extra=[*flags, '--budget', '100000'], pad=100_000)
    metadata = json.loads((boundary / (binary + '.json')).read_text())
    assert metadata['bytes'] == (boundary / binary).stat().st_size == 100_000
    assert metadata['budget_bytes'] == 100_000
    print(f'budget: {name} shared-library boundary, rejection and publication rollback passed')


def developer_archive(tmp):
    out = tmp / 'archive'
    build(out, 'static', ['--budget', '102400'])
    original = snapshot(out)
    assert 'libaui.a' in original
    build(out, 'static', ['--budget', '1'], fail=True)
    assert snapshot(out) == original
    print('budget: developer archive uses its explicit budget and preserves failed output')


def shipping_total(tmp):
    files = [tmp / 'application', tmp / 'library']
    files[0].write_bytes(bytes(60_000))
    files[1].write_bytes(bytes(40_000))
    command = [sys.executable, '-B', ROOT / 'tools/budget.py', *files]
    good = sp.run(command, cwd=ROOT, capture_output=True, text=True)
    assert good.returncode == 0 and '100,000' in good.stdout
    files[1].write_bytes(bytes(40_001))
    bad = sp.run(command, cwd=ROOT, capture_output=True, text=True)
    assert bad.returncode and '100001' in bad.stdout + bad.stderr
    print('budget: application and private library are checked together')


def demo_candidate(tmp):
    out = tmp / 'demo'
    build(out, 'demo')
    exe = out / ('MaterialStudio.exe' if os.name == 'nt' else 'MaterialStudio')
    original = snapshot(out)
    total = 90_000 + exe.stat().st_size
    assert total > RELEASE_LIMIT, 'demo fixture must exceed the combined limit'
    # Exercise both sides of the release: an enlarged executable, then a library
    # which passes its own limit but makes the ordinary demo exceed the total.
    for mode, padding, expected in (('demo', 100_001, 100_001),
                                    ('library', 90_000, total)):
        diagnostic = build(out, 'demo', ['--budget', '100000'],
                           pad=padding, fail=True, mode=mode)
        assert f'{expected} bytes exceeds 100000 byte budget' in diagnostic, diagnostic
        assert snapshot(out) == original, 'failed demo build changed published files'
        assert not any(p.is_dir() for p in out.iterdir()), 'temporary demo left behind'
    print('budget: oversized library-plus-demo preserves the entire published release')


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--unit-only', action='store_true', help='check policy without a compiler')
    parser.add_argument('--demo', action='store_true', help='also build Material Studio; needs desktop development packages')
    args = parser.parse_args()
    boundaries()
    with TemporaryDirectory(prefix='aui-budget-') as folder:
        tmp = Path(folder)
        shipping_total(tmp)
        if args.unit_only:
            print('budget: decimal ceiling and explicit limits passed')
            return
        published_candidates(tmp, False)
        if sys.platform.startswith('linux') and shutil.which('ld.lld'):
            published_candidates(tmp, True)
        else:
            print('budget: compact linker cases require Linux and ld.lld')
        developer_archive(tmp)
        if args.demo:
            demo_candidate(tmp)


if __name__ == '__main__':
    main()
