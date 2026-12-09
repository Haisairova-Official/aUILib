"""Read the dependency graph of a final Linux ELF without executing its code.

The runtime root is a standard distro lib tree, independent of the build sysroot.
Searches standard directories, not a private RUNPATH or the system ld.so cache.
Use a real launch in the target root as the compatibility test.
"""
import argparse
import hashlib
import json
import os
from pathlib import Path
import re
import subprocess as sp

TRIPLES = {'Advanced Micro Devices X86-64':'x86_64-linux-gnu','AArch64':'aarch64-linux-gnu',
           'RISC-V':'riscv64-linux-gnu'}


def inspect(file):
    raw = sp.check_output(['readelf','-WhdlV',str(file)],text=True,env={**os.environ,'LC_ALL':'C'})
    machine = re.search(r'Machine:\s+(.+)',raw)[1].strip()
    loader = re.search(r'Requesting program interpreter: ([^\]]+)',raw)
    needs = {}
    part = raw.partition('Version needs section')[2]
    for line in part.splitlines():
        lib = re.search(r'File: (\S+)',line)
        if lib:
            name = lib[1]
            needs[name] = []
        ver = re.search(r'Name: (\S+)',line)
        if ver:
            needs[name].append(ver[1])
    return dict(machine=machine, interpreter=loader[1] if loader else None,
                needed=re.findall(r'\(NEEDED\).*?\[([^]]+)\]',raw),
                versions=needs, definitions=set(re.findall(r'Name: (\S+)', raw.partition('Version needs section')[0])),
                nonstandard_paths=re.findall(r'\(R(?:UN)?PATH\).*?\[([^]]+)\]',raw))


def inside(root, path):
    """Resolve even absolute symlinks relative to the target root."""
    parts = list(Path(path).parts)
    current = root
    links = 0
    while parts:
        name = parts.pop(0)
        if name == '/':
            current = root
        elif name == '..':
            current = current.parent if current != root else root
        elif name != '.':
            nxt = current/name
            if nxt.is_symlink():
                links += 1
                if links>40:
                    raise ValueError('symlink cycle: '+str(nxt))
                parts[0:0] = Path(os.readlink(nxt)).parts
            else:
                current = nxt
    return current


def report(elf, root):
    root = root.resolve(strict=True)
    exe = inspect(elf)
    triple = TRIPLES[exe['machine']]
    libdirs = [f'/lib/{triple}',f'/usr/lib/{triple}','/lib64','/usr/lib64','/lib','/usr/lib']
    queue = list(exe['needed'])
    missing, mismatched, resolved = [], [], {}
    interp = exe['interpreter']
    if interp and not inside(root, interp).is_file():
        missing.append(interp)
    while queue:
        lib = queue.pop(0)
        if lib in resolved or lib in missing:
            continue
        file = next((p for p in (inside(root, f'{d}/{lib}') for d in libdirs) if p.is_file()),None)
        if not file:
            missing.append(lib)
            continue
        data = inspect(file)
        if data['machine'] != exe['machine']:
            mismatched.append(lib)
        data['path'] = '/'+str(file.relative_to(root))
        resolved[lib] = data
        queue.extend(data['needed'])
    for owner, info in [('<application>',exe), *resolved.items()]:
        for lib, versions in info['versions'].items():
            if lib in resolved:
                for v in versions:
                    if v not in resolved[lib]['definitions']:
                        mismatched.append(f'{owner} needs {v} from {lib}')
    versions = [v for vv in exe['versions'].values() for v in vv if re.fullmatch(r'GLIBC_[0-9.]+',v)]
    glibc = max(versions,key=lambda s:tuple(map(int,s[6:].split('.'))), default=None)
    raw = elf.read_bytes()
    optional = {}
    if b'org.freedesktop.portal.FileChooser' in raw:
        optional['FileChooser'] = 'Desktop portal and sd-bus. Fall back to manual paths in the form.'
    if b'org.freedesktop.portal.OpenURI' in raw:
        optional['OpenURI'] = 'Desktop portal and sd-bus.'
    if b'zwp_text_input_manager_v3' in raw:
        optional['IME'] = 'Compositor text-input-v3 and an active input method for Chinese composition.'
    if b'zxdg_exporter_v2' in raw:
        optional['parent'] = 'xdg-foreign-v2, otherwise the portal may be unparented.'
    warnings = {n:x['nonstandard_paths'] for n,x in [('<application>',exe),*resolved.items()] if x['nonstandard_paths']}
    return dict(file=elf.name, sha256=hashlib.sha256(raw).hexdigest(), bytes=len(raw), target=triple,
                interpreter=interp, direct=exe['needed'], versions=exe['versions'], highest_glibc=glibc,
                transitive=sorted(set(resolved)-set(exe['needed'])), missing=missing,
                incompatible=mismatched, search_paths_not_followed=warnings,
                dependencies={n:{k:v[k] for k in ('path','needed','versions')} for n,v in resolved.items()},
                optional_services=optional,
                text='System fontconfig and fonts covering displayed text, including CJK for Chinese'
                     if any('pango' in n for n in resolved) else 'No Pango dependency detected',
                compositor='Wayland' if 'libwayland-client.so.0' in exe['needed'] else None)


if __name__ == '__main__':
    parser=argparse.ArgumentParser(description=__doc__)
    parser.add_argument('elf',type=Path)
    parser.add_argument('--root',type=Path,default=Path('/'))
    parser.add_argument('--output',type=Path)
    opts=parser.parse_args()
    data=report(opts.elf,opts.root)
    body=json.dumps(data, indent=2, ensure_ascii=False)+'\n'
    if opts.output:
        opts.output.write_text(body)
    else:
        print(body,end='')
    if data['missing'] or data['incompatible']:
        raise SystemExit(1)
