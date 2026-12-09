"""Build real extension singles, every pair, none and all for each supported Linux CPU."""
from concurrent.futures import ThreadPoolExecutor
from itertools import combinations
import json
from pathlib import Path
import sys
from tempfile import TemporaryDirectory

root = Path(__file__).resolve().parents[2]
sys.path[:0] = [str(root),str(root/"tests")]
from arch_modules import ARCHES, run, defined
from tools.modules import EXTENSIONS, exports, sources
from tools.manifest import generate

# Independent expected closure. Unknown future extensions must add a test declaration.
DEPS = {
    "actions": [], "focusRoute": ["route"], "touch": [],
    "gestureScroll": ["touch","scroll"], "longPress": ["touch"],
    "inertia": ["gestureScroll"], "textIndex": [],
    "transaction": ["textIndex","imeEdit"], "imeEdit": ["edit"],
    "semantics": [], "textGeometry": [],
    "field": ["transaction","textGeometry"], "history": [], "softWrap": [],
    "flex": [], "menu": ["popup","select"], "select": ["focus"], "virtualList": []
}


def closure(keys):
    out = set(keys)
    pending = list(keys)
    while pending:
        for dep in DEPS.get(pending.pop(),[]):
            if dep not in out:
                out.add(dep)
                pending.append(dep)
    return out


def build(task):
    arch, keys = task
    triple = arch+"-linux-gnu"
    data = {"version":2, "extensions":dict.fromkeys(keys,True)}
    if not keys:
        data["modules"]={"step":True}
    expected = closure(keys or ["step"])
    with TemporaryDirectory() as tmp:
        d = Path(tmp)
        manifest = d/"app.json"
        manifest.write_text(json.dumps(data))
        opts = ["--manifest",manifest,"--output",d,"--target-triple",triple]
        for mode in ("lib","static"):
            run(sys.executable,"build.py",mode,*opts,*(["--compact"] if mode=="lib" else []))
        so, ar = d/"libaui.so", d/"libaui.a"
        assert defined(so)==exports(expected), (task,defined(so),exports(expected))
        assert b"NEEDED" not in run("llvm-readelf","-d",so).encode()
        assert run("llvm-ar","t",ar).split()==[Path(s).name+".o" for s in sources(expected)]
        run("clang","--target="+triple,"-fuse-ld=lld","-shared","-nostdlib",
            "-Wl,-z,defs,--whole-archive",ar,"-Wl,--no-whole-archive","-o",d/"whole.so")
        assert defined(d/"whole.so")==exports(expected)
        for p in (so, ar):
            report=json.loads(Path(str(p)+".json").read_text())
            assert set(report["modules"])==expected
            assert set(report["extensions"])==EXTENSIONS.keys() & expected
            assert not report["window_state_bytes"] and not report["platforms"]
        return arch, "+".join(keys) or "none", so.stat().st_size


def main():
    assert EXTENSIONS.keys() == DEPS.keys()-{"imeEdit","select"}
    with TemporaryDirectory() as tmp:
        config=Path(tmp)/"app.json"
        for key in EXTENSIONS:
            for dep in closure([key])-{key}:
                obj={"version":2, "extensions":{key:True},"modules":{}}
                obj["extensions" if dep in EXTENSIONS else "modules"][dep]=False
                config.write_text(json.dumps(obj))
                try:
                    generate(config,Path(tmp)/"x.inc")
                except SystemExit as e:
                    assert "disabled dependency" in str(e) and key in str(e) and dep in str(e)
                else:
                    raise AssertionError((key,dep))
    cases=[(),*combinations(EXTENSIONS,1),*combinations(EXTENSIONS,2),tuple(EXTENSIONS)]
    with ThreadPoolExecutor(max_workers=5) as pool:
        for result in pool.map(build, ((a,keys) for a in ARCHES for keys in cases)):
            print(*result,flush=True)
    print(f"{len(cases)*len(ARCHES)} static/shared extension pairs and dependency conflicts PASS")


if __name__=="__main__":
    main()
