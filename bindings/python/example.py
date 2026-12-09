import ctypes as ct
import auilib as a
from auilib import raw

lib = a.load()
canvas = a.Canvas(lib, 32, 24, 0xff101820)
canvas.round(3, 4, 25, 15, 6, 0xff36d9ba)
h = 2166136261
for pixel in canvas.pixels:
    h = ((h ^ pixel) * 16777619) & 0xffffffff

editor = a.Editor(lib, 64)
editor.insert("茶🙂")
editor.key(raw.AUI_EDIT_BACKSPACE)
assert editor.text == "茶"
assert lib.aui_focus_next(1 << 63, -1, 0) == 63
seen = []


@raw.AuiHandler
def handle(_, node, message):
    seen.append((node, message.contents.type))
    return 1


route = raw.AuiRoute()
node = raw.AuiNode(a.Rect(3, 4, 25, 15), 0, raw.AUI_FOCUSABLE, handle, None)
message = raw.AuiMessage(raw.AUI_DOWN, 5, 6, 0, None)
assert lib.aui_dispatch(ct.byref(route), ct.byref(node), 1, ct.byref(message)) == 1
assert seen == [(1, raw.AUI_DOWN)]
print(f"{h:08x}")
