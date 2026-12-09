"""Linux/GCC audit of actual assembler inputs for both full library targets."""
import os
from pathlib import Path
import re
import subprocess as sp
import sys
import tempfile

root = Path(__file__).resolve().parents[1]
expected = {p.name for p in (root / "src").glob("*.S")}
assert not any(p.suffix.lower() in {".c",".cpp",".cc",".cxx"} for p in (root/"src").rglob("*"))
with tempfile.TemporaryDirectory() as tmp:
    out = Path(tmp)
    for target in ("lib", "static"):
        log = out / "exec.log"
        sp.run(["strace", "-qq", "-f", "-s", "32768", "-e", "trace=execve", "-o", log,
                sys.executable, root / "build.py", target, "--full", "--output", out],
               cwd=root, env={**os.environ, "CC": "gcc"}, check=True, stdout=sp.DEVNULL)
        records = log.read_text().splitlines()
        passes = [line for line in records if '/cc1",' in line]
        assert len(passes) == len(expected)
        assert all('"-lang-asm"' in line and '"-E"' in line for line in passes)
        inputs = set(re.findall(r'"src/([^"]+\.S)"', "\n".join(passes)))
        assert inputs == expected, inputs ^ expected
        assert not re.search(r'"[^"]+\.(c|C|cc|cpp|cxx)"', "\n".join(records))
        print(f"{target}: {len(inputs)} assembly inputs, 0 C/C++ inputs")
    archive = sp.check_output(["ar", "t", out / "libaui.a"], text=True)
    assert set(archive.split()) == {Path(f).stem + ".o" for f in expected}
    dynamic = sp.check_output(["readelf", "-d", out / "libaui.so"], text=True)
    assert "NEEDED" not in dynamic
    assert not sp.check_output(["nm", "-D", "-u", out / "libaui.so"], text=True).strip()
    print("No shared dependencies or undefined dynamic symbols.")

    cases = {"input-full":{"wlkeyboard","wlwindow","wlrepeat","wlclipboard","wldnd",
                            "wldata","wlpayload","wlime","pangotext"},
             "repeat":{"wlrepeat","wlkeyboard","wlwindow"},
             "drag":{"wldnd","wldata","wlpayload","wlwindow"},
             "clipboard":{"wlclipboard","wldata","wlpayload","wlwindow"},
             "native":{"wayland","wlwindow","wlkeyboard","pangotext"},
             "input":{"wlime","wlwindow","wlkeyboard","wlpayload","pangotext"}}
    for profile,adapters in cases.items():
        for target in ("lib","static"):
            log=out/(profile+".log")
            sp.run(["strace","-qq","-f","-s","32768","-e","trace=execve","-o",log,
                    sys.executable,root/"build.py",target,"--manifest",f"profiles/{profile}.json",
                    "--full","--output",out],cwd=root,env={**os.environ,"CC":"gcc"},check=True,stdout=sp.DEVNULL)
            records=log.read_text()
            inputs=set(re.findall(r'"src/([^"]+\.S)"',records))
            assert inputs==expected|{"platform/"+x+".S" for x in adapters}
            assert not re.search(r'"[^"]+\.(c|C|cc|cpp|cxx)"', records)
            passes=[line for line in records.splitlines() if '/cc1",' in line]
            assert len(passes)==len(inputs) and all('"-lang-asm"' in line and '"-E"' in line for line in passes)
            print(f"{profile} {target}: {len(inputs)} assembly sources, no C/C++ inputs")
