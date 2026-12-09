"""Convenience helpers. The complete C ABI is available as auilib.raw."""
import ctypes as ct
from . import raw

load = raw.load
Rect = raw.AuiRect


class Canvas:
    def __init__(self, lib, width, height, background=0xff000000):
        if not (1 <= width <= 16384 and 1 <= height <= 16384):
            raise ValueError("canvas dimensions must be 1..16384")
        self._lib = lib
        self.pixels = (ct.c_uint32 * (width * height))()
        self._surface = raw.AuiSurface(self.pixels, width, height, width)
        self.round(0, 0, width, height, 0, background)

    def round(self, x, y, width, height, radius, color):
        if not (abs(x) <= 16384 and abs(y) <= 16384 and
                0 <= width <= 16384 and 0 <= height <= 16384 and 0 <= radius <= 16384):
            raise ValueError("invalid aUILib rectangle")
        rect = Rect(x, y, width, height)
        self._lib.aui_round(ct.byref(self._surface), ct.byref(rect), radius, color)


class Editor:
    def __init__(self, lib, capacity=4096):
        if not 1 <= capacity <= 0x7fffffff:
            raise ValueError("invalid capacity")
        self._lib = lib
        self._buffer = ct.create_string_buffer(capacity)
        self._state = raw.AuiEdit()
        if not lib.aui_edit_init(ct.byref(self._state), self._buffer, capacity):
            raise ValueError("editor initialization failed")

    def insert(self, text):
        if "\0" in text or not self._lib.aui_edit_insert(ct.byref(self._state), text.encode("utf-8")):
            raise ValueError("invalid text or insufficient buffer space")

    def key(self, command, extend=False):
        self._lib.aui_edit_key(ct.byref(self._state), command, int(extend))

    @property
    def text(self):
        return self._buffer.value.decode("utf-8")
