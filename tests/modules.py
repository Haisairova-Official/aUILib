"""Build every module alone and verify its complete public ABI (Linux)."""
import json
import os
from pathlib import Path
import subprocess as sp
import sys
from tempfile import TemporaryDirectory

root = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(root))
from tools.manifest import generate
from tools.modules import MODULES, exports, sources, resolve


def check(tmp, name, flags):
    manifest = tmp / "auimanifest.json"
    manifest.write_text(json.dumps({"modules": flags}))
    header = tmp / "flags.inc"
    enabled = generate(manifest, header)
    lib = tmp / "libaui.so"
    sp.run([os.environ.get("CC", "gcc"), "-shared", "-nostdlib", "-s", "-fPIC",
            "-include", header, *(root / "src" / (k + ".S") for k in sources(enabled)),
            "-Wl,-Bsymbolic-functions,-z,defs,-z,noexecstack,-z,noseparate-code,-soname,libaui.so",
            "-o", lib], check=True)
    public = sp.check_output(["nm", "-D", "--defined-only", lib], text=True)
    actual = sorted(line.split()[-1] for line in public.splitlines())
    assert actual == exports(enabled), (name, actual, exports(enabled))
    sections = sp.check_output(["size", "-A", lib], text=True)
    code = next(int(line.split()[1]) for line in sections.splitlines() if line.startswith(".text "))
    print(f"{name:16} {lib.stat().st_size:6} B   .text {code:5} B   {len(actual):2} exports")
    return code


with TemporaryDirectory() as folder:
    tmp = Path(folder)
    sizes = {key: check(tmp, key, {key: True}) for key in MODULES}
    full = check(tmp, "full", dict.fromkeys(MODULES, True))
    assert sizes["button"] < sizes["switch"] < full
    assert sizes["edit"] < sizes["editPaint"] < full
    assert sizes["scroll"] < sizes["scrollPaint"] < full
    assert set(exports(MODULES)) == set((root / "src/aui.def").read_text().split()[3:])
    for bad in ({}, {"button": 1}, {"typo": True}, {"glass": True, "blur": False}):
        try:
            resolve(bad)
        except ValueError:
            continue
        raise AssertionError(bad)
