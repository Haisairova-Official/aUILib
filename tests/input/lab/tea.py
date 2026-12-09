"""Exercise the shipped preview under nested niri. No access to real paths."""
import json
import os
import re
import time


def test(root, work, run, start, wait, niri, xvfb, display, ready, way, clients):
    assert way.parent == work / "run" and way.is_socket()
    assert os.environ["NIRI_SOCKET"].startswith(str(work / "run") + "/niri.")
    folder = clients.output / "form"
    run(*clients.cc, "-Wall", "-Wextra", "-Werror", "-I" + str(root.parents[2] / "include"),
        root.parent / "tea_source.c", folder / "libaui.a", "-lwayland-client", "-lxkbcommon",
        "-o", work / "source")
    source, dest, missing = [work / s for s in ("茶绘 素材", "导出 目录", "不存在")]
    source.mkdir()
    dest.mkdir()
    for i in range(80):
        (source / f"图片 {i:03}.svo").touch()

    def contents():
        return [(f.name, f.stat().st_size, f.stat().st_mtime_ns) for f in sorted(source.iterdir())]

    original = contents()
    if clients.prefix:
        os.environ["FONTCONFIG_FILE"] = str(root.parents[1] / "platform/fonts.conf")
    guest = list(clients.guest)
    if guest:
        guest += ["--expose", source, "--expose", dest]
    app = start("example", *clients.prefix, *guest, folder / "example", "--trace")
    def trace():
        return (work / "example.log").read_text()
    def expect(value, mark=0):
        wait(lambda: value in trace()[mark:], app, 60 if clients.prefix else 10)
    def window(pid):
        return next((w for w in json.loads(run("niri", "msg", "-j", "windows")) if w["pid"] == pid or
                    (guest and pid==app.pid and w["app_id"]=="org.auilib.Input")), None)
    def focus(client):
        view = wait(lambda: window(client.pid), client)
        run("niri", "msg", "action", "focus-window", "--id", str(view["id"]))
        wait(lambda: window(client.pid)["is_focused"], client)
        time.sleep(.12)
    def keys(*args):
        assert ready() and all(p.poll() is None for p in (app, peer, niri, xvfb))
        run(work / "keys", display, str(xvfb.pid), str(niri.pid), *args)
    def frame():
        fields = re.findall(r'FRAME w=(\d+) h=(\d+) unit=(\d+) offsets=(\d+),(\d+) rows=(\d+) pos=(\d+) focus=(\d+)',trace())
        return [int(v) for v in fields[-1]]
    def shortcut(c):
        return ("press:Control_L", c, "release:Control_L")

    expect("FRAME w=")
    peer = start("peer", *clients.prefix, work / "source",
                 *(p.as_uri() + "\r\n" for p in (missing, dest, source)), "file://otherhost/etc\r\n")
    focus(peer)
    time.sleep(.3)
    assert window(app.pid)["layout"]["pos_in_scrolling_layout"][0] == 1
    w, h, u = frame()[:3]
    left = (640-w)//2
    top = (800-h)//2
    print("TeaGFX window", w, h, "unit", u, "origin", left,top)
    keys("c")
    focus(app)
    keys(*shortcut("v"),"BackSpace",*shortcut("a"),*shortcut("c"),"Tab",*shortcut("v"))
    time.sleep(.25)
    assert frame()[-1] == 2
    assert "PASTE id=1 [路径/🙂]" in trace() and "PASTE id=2 [路径/]" in trace()
    for i in range(6):
        keys(*shortcut("v"))
    assert frame()[4] > 0, frame()
    keys("Home")
    assert frame()[4] == 0
    print("Paste, emoji Backspace, copy, Tab, paste, overflow and Home passed")

    def drop(which, field, path):
        focus(peer)
        y = top + (24 + (field-1)*20)*u
        mark = len(trace())
        keys(str(which),"at:960,350","down", f"at:240,{y}", f"at:250,{y}", "up")
        expect("DROP id=" + str(field if path else 0),mark)
        if path:
            assert "["+str(path)+"]" in trace()[mark:]
        print("Dropped", which, "into field", field, "accepted", bool(path))

    drop(4,1,None)
    drop(1,1,missing)
    drop(2,2,dest)
    focus(app)
    keys("Return")
    expect("done=1 retry=1")
    assert not missing.exists()
    drop(3,1,source)
    focus(app)
    keys("Return")
    expect("progress=1000 done=1 retry=0 [预览完成，共 80 项，未写入文件]")
    time.sleep(.25)
    pos = frame()[6]
    assert pos == frame()[5]*6*u - (h-83*u) and pos > 0,frame()
    keys("at:240,650","wheelup")
    assert frame()[6] == pos-18*u, (pos,frame())
    x = left+w-7*u
    keys(f"at:{x},{top+h-9*u}", "down", f"at:{x},{top+78*u}", "up")
    assert frame()[6] == 0,frame()
    run("niri", "msg", "action", "close-window", "--id", str(window(peer.pid)["id"]))
    assert peer.wait(timeout=4) == 0
    time.sleep(.35)
    run("grim", "tea.png")
    run("niri", "msg", "action", "close-window", "--id", str(window(app.pid)["id"]))
    assert app.wait(timeout=4) == 0
    assert f"FINAL 1=[{source}] 2=[{dest}]" in trace()
    assert contents() == original and not list(dest.iterdir())
    print("PASS directory drag, worker wake, failure/retry, progress, 80 log rows, wheel, thumb, no writes")
