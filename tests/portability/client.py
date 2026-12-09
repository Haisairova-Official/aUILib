"""Run one ELF with only a specified read-only desktop runtime and Wayland socket."""
import argparse
import os
from pathlib import Path
import shutil


def command(root, program, *, expose=(), fonts=None, hide_fonts=False, loader=False):
    root = Path(root).resolve(strict=True)
    program = Path(program).resolve(strict=True)
    if root == Path('/') or not (root/'usr').is_dir() or not program.is_file():
        raise ValueError('expected an extracted runtime root and a single executable')
    bubble = shutil.which('bwrap')
    if not bubble:
        raise SystemExit('Bubblewrap is required, refusing to fall back to the host')
    args = [bubble, '--die-with-parent', '--unshare-all', '--unshare-net',
            '--new-session', '--clearenv', '--proc', '/proc', '--dev', '/dev',
            '--tmpfs', '/tmp', '--dir', '/home/user', '--dir', '/run/aui']
    # Mount only runtime subtrees. Absolute symlinks in the image must resolve
    # inside the namespace, never via the host's /lib or /usr.
    for name in ('usr', 'lib', 'lib64', 'etc', 'var'):
        d = root/name
        if d.is_symlink():
            args += ['--symlink', os.readlink(d), '/'+name]
        elif d.is_dir():
            args += ['--ro-bind', str(d), '/'+name]
    if hide_fonts:
        args += ['--tmpfs', '/usr/share/fonts']
    if fonts:
        args += ['--ro-bind', str(Path(fonts).resolve(strict=True)), '/usr/share/fonts/aui-cjk']
    for path in expose:
        path = Path(path).resolve(strict=True)
        if not path.is_dir() or len(path.parts)<4 or path.parts[1] not in ('home','tmp','run','mnt','var'):
            raise ValueError('only expose individual fixture directories')
        args += ['--ro-bind', str(path), str(path)]
    args += ['--ro-bind', str(program), '/app/tea', '--chdir', '/home/user']
    env = dict(LANG='C.UTF-8', LC_ALL='C.UTF-8', HOME='/home/user',
               XDG_RUNTIME_DIR='/run/aui', XDG_SESSION_TYPE='wayland', WAYLAND_DISPLAY='wayland-0',
               DBUS_SESSION_BUS_ADDRESS='unix:path=/run/aui/no-bus')
    if not loader:
        way = Path(os.environ['XDG_RUNTIME_DIR']) / os.environ['WAYLAND_DISPLAY']
        if not way.is_socket():
            raise ValueError('private compositor socket required')
        args += ['--ro-bind', str(way), '/run/aui/wayland-0']
    for key, value in env.items():
        args += ['--setenv', key, value]
    if loader:
        args += ['/lib64/ld-linux-x86-64.so.2', '--list']
    return [*args, '/app/tea']


def main():
    ap=argparse.ArgumentParser(description=__doc__)
    ap.add_argument('--root', required=True, type=Path)
    ap.add_argument('--fonts', type=Path)
    ap.add_argument('--hide-fonts', action='store_true')
    ap.add_argument('--list', action='store_true', help='use guest x86-64 glibc loader to list dependencies')
    ap.add_argument('--expose', action='append', default=[])
    ap.add_argument('program', type=Path)
    ap.add_argument('args', nargs=argparse.REMAINDER)
    o=ap.parse_args()
    argv=command(o.root, o.program, expose=o.expose, fonts=o.fonts, hide_fonts=o.hide_fonts, loader=o.list)
    os.execv(argv[0], [*argv, *o.args])


if __name__=='__main__':
    main()
