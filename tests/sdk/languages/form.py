"""Launch with python3 -I -S -B. Use only the binding and library next to this script."""
from ctypes import byref
from pathlib import Path
import sys

app = Path(__file__).resolve().parent
sys.path.insert(0, str(app))
from auilib import raw

aui = raw.load(app / "libaui.so")
form = raw.AuiFlex(raw.AuiRect(10, 20, 300, 72), 8, 8, 0, 1)
field = raw.AuiFlexItem(80, 180, 1, 32)
browse = raw.AuiFlexItem(64, 80, 0, 32)
items = (raw.AuiFlexItem * 4)(field, browse, field, browse)
lines = aui.aui_flex(byref(form), items, len(items))

log = raw.AuiVirtualList()
rows = raw.AuiVirtualSource(None, 1, 100000, 20, 105, 65)
fetch = aui.aui_virtual_list(byref(log), byref(rows))
coords = (v for item in items for v in (item.rect.x, item.rect.y, item.rect.w, item.rect.h))
print(lines, *coords, fetch, log.first, log.last, log.visible_first, log.visible_last,
      log.first_y, flush=True)
if sys.argv[1:] == ["--hold"]:
    sys.stdin.readline()
