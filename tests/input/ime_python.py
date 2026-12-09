"""Exercise real ctypes pointers, byte offsets and packet lifetime on a private socket."""
import ctypes as c
import os
from pathlib import Path
import subprocess as sp
import sys
import tempfile
from check import ROOT, compile_server, exercise

sys.path.insert(0,str(ROOT/"bindings/python"))
from auilib import raw as a

def client():
    assert "WAYLAND_SOCKET" in os.environ
    lib=a.load(sys.argv[1])
    w=lib.aui_window_create(b"Python IME",b"org.auilib.ImeTest",100,100)
    assert w
    event=a.AuiWindowEvent()
    def receive(kind):
        for _ in range(40):
            n=lib.aui_window_poll(w,event,50)
            assert n>=0
            if n and event.kind==kind:
                return
        raise TimeoutError(kind)
    def batch(field,serial,commit="",preedit=""):
        receive(a.AUI_WIN_IME)
        length=c.c_int()
        ptr=lib.aui_window_payload(w,length)
        assert ptr and length.value>=c.sizeof(a.AuiImeBatch)+2
        data=c.string_at(ptr,length.value)
        b=a.AuiImeBatch.from_buffer_copy(data)
        assert b.id==field and (serial is None or b.serial==serial)
        assert data[c.sizeof(b):]==(commit+"\0"+preedit+"\0").encode()
        return b
    receive(a.AUI_WIN_RESIZE)
    surface=a.AuiSurface()
    assert lib.aui_window_begin(w,surface)==1
    state=a.AuiImeState("你🙂好".encode(),3,3,70,35,7,28,1,0)
    assert lib.aui_ime_focus(w,state)==1
    assert lib.aui_window_present(w)
    first=batch(1,0,"中文🙂","nǐ")
    assert (first.before,first.after,first.begin,first.end)==(3,4,1,3)
    state.text="中文🙂好".encode()
    state.caret=state.anchor=10
    assert lib.aui_ime_focus(w,state)==1
    assert lib.aui_window_action(w,a.AUI_WIN_MAXIMIZE,0)
    batch(1,1,preedit="nihao")
    batch(1,2)
    state.text=("文"*1500+"中"+"文"*1499).encode()
    state.caret=4500
    state.anchor=4503
    assert lib.aui_ime_focus(w,state)==1
    batch(1,3,preedit="pin")
    state.id=2
    state.flags=a.AUI_IME_PASSWORD
    state.text=b"not-on-wire"
    state.caret=state.anchor=len(state.text)
    assert lib.aui_ime_focus(w,state)==1
    batch(1,None)
    batch(2,5,preedit="mi")
    batch(2,None)
    batch(2,6,preedit="shi")
    assert lib.aui_ime_focus(w,None)==1
    batch(2,None)
    receive(a.AUI_WIN_CLOSE)
    fd=int(os.environ["AUI_CONTROL"])
    os.write(fd,b"D")
    assert os.read(fd,1)==b"D"
    lib.aui_window_destroy(w)

if __name__=="__main__":
    if len(sys.argv)>1:
        client()
    else:
        with tempfile.TemporaryDirectory() as folder:
            out=Path(folder)
            compile_server(out)
            sp.run([sys.executable,"build.py","lib","--manifest","profiles/window.json",
                    "--platform","wlime","--output",out],cwd=ROOT,check=True)
            exercise(out,"ime",[sys.executable,Path(__file__).resolve(),out/"libaui.so"])
