"""Check archive replacement, selective linking, palette data and invalid manifests."""
import ctypes
from pathlib import Path
import subprocess as sp
import sys
import tempfile

root = Path(__file__).resolve().parents[1]
with tempfile.TemporaryDirectory() as tmp:
    out = Path(tmp)
    def build(target, profile, *extra):
        sp.run([sys.executable, root / "build.py", target, "--output", out,
                "--manifest", root / "profiles" / profile, *extra], check=True)

    build("static", "form.json", "--full")
    demo = out / "only.c"
    demo.write_text('#include "aui_edit.h"\nint main(void) { char b[8]; AuiEdit e; '
                    'return !aui_edit_init(&e,b,8); }\n')
    binary = out / "only"
    archive = out / "libaui.a"
    sp.run(["gcc", "-I", root / "include", demo, archive, "-Wl,--gc-sections",
            "-o", binary], check=True)
    sp.run([binary], check=True)
    listing = sp.check_output(["nm", binary], text=True)
    assert [line.split()[-1] for line in listing.splitlines() if " T aui_" in line] == ["aui_edit_init"]
    build("static", "raster.json")
    assert sp.check_output(["ar", "t", archive], text=True).split() == ["raster.o"]
    build("lib", "form.json")
    library = ctypes.CDLL(str(out / "libaui.so"))
    library.aui_theme.restype = ctypes.POINTER(ctypes.c_uint32)
    assert library.aui_theme()[:2] == [0xff016b60, 0xff007e72]
    for malformed in ('{"modules":{"blur":true,"blur":false}}',
                      '{"modules":{"theme":true},"theme":{"accent":"#oops"}}',
                      '{"modules":{"glass":true,"blur":false}}'):
        profile = out / "bad.json"
        profile.write_text(malformed)
        proc = sp.run([sys.executable, root / "build.py", "lib", "--manifest", profile,
                       "--output", out], capture_output=True, text=True)
        assert proc.returncode != 0 and "bad.json" in proc.stderr
    print("static: unused functions and stale members absent, palette and validation OK")
