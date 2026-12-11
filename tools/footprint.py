"""Measure linked files and pre-link contributions without executing the library."""
import json
import os
import re
import subprocess as sp
import struct
from .modules import definitions, EXTENSIONS
from .platforms import PRIVATE, libraries
from .budget import RELEASE_LIMIT, enforce_release_budget

def macho_sizes(path):
    """Read section sizes without assuming GNU size is installed alongside Xcode."""
    raw = path.read_bytes()
    text = data = bss = 0
    offset = 32
    for _ in range(struct.unpack_from("<I", raw, 16)[0]):
        cmd, size = struct.unpack_from("<II", raw, offset)
        if cmd == 0x19:  # LC_SEGMENT_64
            count, = struct.unpack_from("<I", raw, offset + 64)
            for i in range(count):
                section = offset + 72 + 80*i
                segment = raw[section + 16:section + 32].rstrip(b"\0")
                length, = struct.unpack_from("<Q", raw, section + 40)
                flags, = struct.unpack_from("<I", raw, section + 64)
                if flags & 0xff in (1, 12, 18):
                    bss += length
                elif segment == b"__TEXT":
                    text += length
                else:
                    data += length
        offset += size
    return text, data, bss


def report(path, objects, selected, adapters, budget, strict, windows, target=None, llvm=False):
    prefix = "llvm-" if llvm else ""
    static = path.suffix == ".a"
    specs = definitions()
    sizes = {}
    env = {**os.environ, "LC_ALL":"C"}
    def read(*args):
        return sp.check_output(args, text=True, env=env)
    if target and "-apple-ios" in target:
        rows = [macho_sizes(obj) for obj in objects]
    else:
        lines = read(os.getenv("SIZE",prefix+"size"), "-B", *objects).splitlines()[1:]
        rows = [tuple(map(int, row.split()[:3])) for row in lines]
    if len(rows) != len(objects):
        raise RuntimeError("unexpected size output")
    for obj,row in zip(objects,rows):
        code,data,bss = row
        owners = sorted(m for m in selected if specs[m][0].split("/")[-1]==obj.stem)
        sizes[obj.stem] = dict(modules=owners or [obj.stem],text=code,data=data,bss=bss)
    state_bytes = 0
    if "wlwindow" in adapters:
        obj = next(o for o in objects if o.stem=="wlwindow")
        state_bytes = next(int(line.split()[0],16) for line in
                           read(os.getenv("NM",prefix+"nm"),obj).splitlines() if line.endswith(" WINDOW_BYTES"))
    if static:
        deps = libraries(adapters)
    elif windows:
        deps = re.findall(r"DLL Name:\s+(\S+)",read(prefix+"objdump","-p",path))
    else:
        deps = re.findall(r"\(NEEDED\).*?\[(.*?)\]",read(prefix+"readelf","-d",path))
    actual = path.stat().st_size
    if not static:
        # Profile warnings never relax the absolute shipping limit.
        enforce_release_budget(actual)
        if budget is not None and not 1 <= budget <= RELEASE_LIMIT:
            raise ValueError(f"release budget must be between 1 and {RELEASE_LIMIT} bytes")
    data = dict(target=target,file=path.name,bytes=actual,budget_bytes=budget,window_state_bytes=state_bytes,
                modules=sorted(selected),extensions=sorted(EXTENSIONS.keys() & selected),platforms=adapters,objects=sizes,
                private_platforms=sorted(PRIVATE.intersection(adapters)),
                link_flags=deps if static else [],needed=[] if static else deps)
    dest = path.with_name(path.name+".json")
    dest.write_text(json.dumps(data,indent=2)+"\n")
    print(f"{path.name}: {actual:,} bytes.")
    print("Link flags:" if static else "Direct dependencies:",", ".join(deps) or "none")
    if budget and actual>budget:
        msg=f"{actual} bytes exceeds {budget} byte budget."
        if strict:
            raise SystemExit(msg)
        print("Warning:",msg)
