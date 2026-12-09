# Generated from include/ by tools/bindings.py. Edit headers, then regenerate.
from ctypes import (CDLL, Structure, CFUNCTYPE, POINTER, sizeof, c_char, c_char_p,
                    c_uint32, c_uint64, c_int, c_void_p)
import os
import sys

if sizeof(c_void_p) != 8 or sys.byteorder != "little": raise ImportError("aUILib requires a little-endian 64-bit process")


class AuiManifest(Structure):
    _fields_ = [
        ("handoff_window_controls", c_int),
        ("open_window", c_int),
        ("initial_layout", c_int),
        ("transparent", c_int),
    ]
assert sizeof(AuiManifest) == 16

class AuiSurface(Structure):
    _fields_ = [
        ("pixels", POINTER(c_uint32)),
        ("width", c_int),
        ("height", c_int),
        ("stride", c_int),
    ]
assert sizeof(AuiSurface) == 24

class AuiRect(Structure):
    _fields_ = [
        ("x", c_int),
        ("y", c_int),
        ("w", c_int),
        ("h", c_int),
    ]
assert sizeof(AuiRect) == 16

class AuiBitmapFont(Structure):
    _fields_ = [
        ("rows", POINTER(c_uint32)),
        ("width", c_int),
        ("height", c_int),
        ("first", c_int),
        ("count", c_int),
        ("advance", c_int),
        ("argb", c_uint32),
    ]
assert sizeof(AuiBitmapFont) == 32

class AuiControl(Structure):
    _fields_ = [
        ("bounds", AuiRect),
        ("kind", c_int),
        ("value", c_int),
    ]
assert sizeof(AuiControl) == 24

class AuiInput(Structure):
    _fields_ = [
        ("hot", c_int),
        ("active", c_int),
        ("focus", c_int),
        ("down", c_int),
    ]
assert sizeof(AuiInput) == 16

class AuiEvent(Structure):
    _fields_ = [
        ("x", c_int),
        ("y", c_int),
        ("down", c_int),
        ("key", c_int),
    ]
assert sizeof(AuiEvent) == 16

class AuiTheme(Structure):
    _fields_ = [
        ("accent", c_uint32),
        ("hover", c_uint32),
        ("pressed", c_uint32),
        ("track", c_uint32),
        ("thumb", c_uint32),
        ("focus", c_uint32),
    ]
assert sizeof(AuiTheme) == 24

class AuiMotion(Structure):
    _fields_ = [
        ("value", c_int),
        ("start", c_int),
        ("target", c_int),
        ("elapsed", c_uint32),
    ]
assert sizeof(AuiMotion) == 16

class AuiEdit(Structure):
    _fields_ = [
        ("text", POINTER(c_char)),
        ("capacity", c_int),
        ("length", c_int),
        ("caret", c_int),
        ("anchor", c_int),
        ("offset", c_int),
    ]
assert sizeof(AuiEdit) == 32

class AuiScroll(Structure):
    _fields_ = [
        ("content", c_int),
        ("page", c_int),
        ("pos", c_int),
        ("drag", c_int),
        ("grab", c_int),
    ]
assert sizeof(AuiScroll) == 20

class AuiBox(Structure):
    _fields_ = [
        ("bounds", AuiRect),
        ("gap", c_int),
        ("vertical", c_int),
    ]
assert sizeof(AuiBox) == 24

class AuiSlot(Structure):
    _fields_ = [
        ("minimum", c_int),
        ("weight", c_int),
        ("rect", AuiRect),
    ]
assert sizeof(AuiSlot) == 24

class AuiGrid(Structure):
    _fields_ = [
        ("bounds", AuiRect),
        ("columns", c_int),
        ("rows", c_int),
        ("gap", c_int),
    ]
assert sizeof(AuiGrid) == 28

class AuiFrame(Structure):
    _fields_ = [
        ("width", c_int),
        ("height", c_int),
        ("border", c_int),
        ("dragWidth", c_int),
        ("dragHeight", c_int),
    ]
assert sizeof(AuiFrame) == 20

class AuiCaption(Structure):
    _fields_ = [
        ("right", c_int),
        ("top", c_int),
        ("width", c_int),
        ("height", c_int),
        ("toggleWidth", c_int),
        ("gap", c_int),
    ]
assert sizeof(AuiCaption) == 24

class AuiSelect(Structure):
    _fields_ = [
        ("selected", c_int),
        ("highlight", c_int),
        ("open", c_int),
    ]
assert sizeof(AuiSelect) == 12

class AuiMessage(Structure):
    _fields_ = [
        ("type", c_int),
        ("x", c_int),
        ("y", c_int),
        ("value", c_int),
        ("text", c_char_p),
    ]
assert sizeof(AuiMessage) == 24
AuiHandler = CFUNCTYPE(c_int, c_void_p, c_int, POINTER(AuiMessage))

class AuiNode(Structure):
    _fields_ = [
        ("rect", AuiRect),
        ("parent", c_int),
        ("flags", c_int),
        ("handler", AuiHandler),
        ("data", c_void_p),
    ]
assert sizeof(AuiNode) == 40

class AuiRoute(Structure):
    _fields_ = [
        ("hot", c_int),
        ("capture", c_int),
        ("focus", c_int),
    ]
assert sizeof(AuiRoute) == 12

class AuiWindowEvent(Structure):
    _fields_ = [
        ("kind", c_int),
        ("x", c_int),
        ("y", c_int),
        ("value", c_int),
        ("code", c_uint32),
        ("modifiers", c_uint32),
        ("unicode", c_uint32),
        ("serial", c_uint32),
    ]
assert sizeof(AuiWindowEvent) == 32

class AuiImeState(Structure):
    _fields_ = [
        ("text", c_char_p),
        ("caret", c_int),
        ("anchor", c_int),
        ("x", c_int),
        ("y", c_int),
        ("w", c_int),
        ("h", c_int),
        ("id", c_int),
        ("flags", c_int),
    ]
assert sizeof(AuiImeState) == 40

class AuiImeBatch(Structure):
    _fields_ = [
        ("id", c_int),
        ("before", c_int),
        ("after", c_int),
        ("begin", c_int),
        ("end", c_int),
        ("commit_bytes", c_int),
        ("preedit_bytes", c_int),
        ("serial", c_uint32),
    ]
assert sizeof(AuiImeBatch) == 32

class AuiFont(Structure):
    _fields_ = [
        ("family", c_char_p),
        ("size", c_int),
        ("weight", c_int),
        ("argb", c_uint32),
        ("flags", c_int),
    ]
assert sizeof(AuiFont) == 24

class AuiWaylandBlur(Structure):
    _fields_ = [
        ("ext", c_void_p),
        ("kde", c_void_p),
        ("effect", c_void_p),
        ("surface", c_void_p),
        ("ext_id", c_uint32),
        ("kde_id", c_uint32),
        ("capabilities", c_uint32),
        ("provider", c_int),
        ("width", c_int),
        ("height", c_int),
    ]
assert sizeof(AuiWaylandBlur) == 56

class AuiActionEvent(Structure):
    _fields_ = [
        ("source", c_int),
        ("code", c_int),
        ("state", c_int),
        ("modifiers", c_int),
        ("serial", c_uint32),
        ("action", c_int),
        ("scope", c_int),
    ]
assert sizeof(AuiActionEvent) == 28

class AuiActionBinding(Structure):
    _fields_ = [
        ("source", c_int),
        ("code", c_int),
        ("modifiers", c_int),
        ("action", c_int),
        ("flags", c_int),
    ]
assert sizeof(AuiActionBinding) == 20

class AuiContact(Structure):
    _fields_ = [
        ("state", c_int),
        ("id", c_int),
        ("start_x", c_int),
        ("start_y", c_int),
        ("x", c_int),
        ("y", c_int),
        ("start_ms", c_uint32),
        ("last_ms", c_uint32),
    ]
assert sizeof(AuiContact) == 32

class AuiTouchEvent(Structure):
    _fields_ = [
        ("kind", c_int),
        ("id", c_int),
        ("x", c_int),
        ("y", c_int),
        ("time_ms", c_uint32),
        ("slop", c_int),
    ]
assert sizeof(AuiTouchEvent) == 24

class AuiTouchResult(Structure):
    _fields_ = [
        ("kind", c_int),
        ("id", c_int),
        ("x", c_int),
        ("y", c_int),
        ("dx", c_int),
        ("dy", c_int),
        ("time_ms", c_uint32),
        ("elapsed_ms", c_uint32),
    ]
assert sizeof(AuiTouchResult) == 32

class AuiKinetic(Structure):
    _fields_ = [
        ("mode", c_int),
        ("id", c_int),
        ("speed", c_int),
        ("carry", c_int),
        ("stamp_ms", c_uint32),
    ]
assert sizeof(AuiKinetic) == 20

class AuiTextMap(Structure):
    _fields_ = [
        ("text", c_char_p),
        ("breaks", POINTER(c_int)),
        ("count", c_int),
        ("bytes", c_int),
    ]
assert sizeof(AuiTextMap) == 24

class AuiComposition(Structure):
    _fields_ = [
        ("preedit", POINTER(c_char)),
        ("revision", c_uint64),
        ("id", c_int),
        ("capacity", c_int),
        ("length", c_int),
        ("caret", c_int),
        ("anchor", c_int),
    ]
assert sizeof(AuiComposition) == 40

class AuiChange(Structure):
    _fields_ = [
        ("text", c_char_p),
        ("revision", c_uint64),
        ("id", c_int),
        ("kind", c_int),
        ("before", c_int),
        ("after", c_int),
        ("caret", c_int),
        ("anchor", c_int),
    ]
assert sizeof(AuiChange) == 40

class AuiTextCell(Structure):
    _fields_ = [
        ("left", c_int),
        ("right", c_int),
        ("bounds", AuiRect),
    ]
assert sizeof(AuiTextCell) == 24

class AuiGeometry(Structure):
    _fields_ = [
        ("kind", c_int),
        ("first", c_int),
        ("last", c_int),
        ("capacity", c_int),
        ("rects", POINTER(AuiRect)),
    ]
assert sizeof(AuiGeometry) == 24

class AuiSemantic(Structure):
    _fields_ = [
        ("id", c_int),
        ("parent", c_int),
        ("role", c_int),
        ("flags", c_int),
        ("bounds", AuiRect),
        ("name", c_char_p),
        ("value", c_char_p),
        ("action", c_int),
        ("caret", c_int),
        ("anchor", c_int),
        ("level", c_int),
    ]
assert sizeof(AuiSemantic) == 64

class AuiField(Structure):
    _fields_ = [
        ("edit", POINTER(AuiEdit)),
        ("composition", POINTER(AuiComposition)),
        ("inner", AuiRect),
        ("focused", c_int),
        ("dragging", c_int),
    ]
assert sizeof(AuiField) == 40

class AuiFieldEvent(Structure):
    _fields_ = [
        ("kind", c_int),
        ("x", c_int),
        ("y", c_int),
        ("key", c_int),
        ("modifiers", c_int),
        ("affinity", c_int),
        ("change", POINTER(AuiChange)),
    ]
assert sizeof(AuiFieldEvent) == 32

class AuiFieldView(Structure):
    _fields_ = [
        ("cells", POINTER(AuiTextCell)),
        ("rects", POINTER(AuiRect)),
        ("text", POINTER(c_char)),
        ("count", c_int),
        ("capacity", c_int),
        ("size", c_int),
        ("bytes", c_int),
        ("caret", AuiRect),
        ("required", c_int),
        ("first", c_int),
        ("last", c_int),
        ("marked_first", c_int),
        ("marked_last", c_int),
        ("visible", c_int),
    ]
assert sizeof(AuiFieldView) == 80

class AuiHistory(Structure):
    _fields_ = [
        ("slots", POINTER(AuiEdit)),
        ("capacity", c_int),
        ("next", c_int),
        ("undo", c_int),
        ("redo", c_int),
        ("pending", c_int),
        ("id", c_int),
    ]
assert sizeof(AuiHistory) == 32

class AuiFlex(Structure):
    _fields_ = [
        ("bounds", AuiRect),
        ("gap", c_int),
        ("line_gap", c_int),
        ("vertical", c_int),
        ("wrap", c_int),
    ]
assert sizeof(AuiFlex) == 32

class AuiFlexItem(Structure):
    _fields_ = [
        ("minimum", c_int),
        ("natural", c_int),
        ("grow", c_int),
        ("cross", c_int),
        ("margin_start", c_int),
        ("margin_end", c_int),
        ("margin_before", c_int),
        ("margin_after", c_int),
        ("rect", AuiRect),
    ]
assert sizeof(AuiFlexItem) == 48

class AuiMenu(Structure):
    _fields_ = [
        ("choice", AuiSelect),
        ("saved_focus", c_int),
        ("rect", AuiRect),
        ("first", c_int),
        ("visible", c_int),
    ]
assert sizeof(AuiMenu) == 40

class AuiMenuSpec(Structure):
    _fields_ = [
        ("viewport", AuiRect),
        ("anchor", AuiRect),
        ("enabled", c_uint64),
        ("count", c_int),
        ("row_height", c_int),
        ("width", c_int),
        ("gap", c_int),
        ("focus_id", c_int),
    ]
assert sizeof(AuiMenuSpec) == 64

class AuiMenuEvent(Structure):
    _fields_ = [
        ("kind", c_int),
        ("x", c_int),
        ("y", c_int),
    ]
assert sizeof(AuiMenuEvent) == 12

class AuiVirtualList(Structure):
    _fields_ = [
        ("anchor_id", c_uint64),
        ("selected_id", c_uint64),
        ("offset", c_int),
        ("follow", c_int),
        ("first", c_int),
        ("last", c_int),
        ("visible_first", c_int),
        ("visible_last", c_int),
        ("first_y", c_int),
        ("selected_index", c_int),
    ]
assert sizeof(AuiVirtualList) == 48

class AuiVirtualSource(Structure):
    _fields_ = [
        ("ids", POINTER(c_uint64)),
        ("first_id", c_uint64),
        ("count", c_int),
        ("row_height", c_int),
        ("height", c_int),
        ("delta", c_int),
    ]
assert sizeof(AuiVirtualSource) == 32

class AuiSoftWrap(Structure):
    _fields_ = [
        ("width", c_int),
        ("line_height", c_int),
    ]
assert sizeof(AuiSoftWrap) == 8

class AuiMultiEdit(Structure):
    _fields_ = [
        ("edit", POINTER(AuiEdit)),
        ("composition", POINTER(AuiComposition)),
        ("history", POINTER(AuiHistory)),
        ("cells", POINTER(AuiTextCell)),
        ("breaks", POINTER(c_int)),
        ("count", c_int),
        ("wrap", AuiSoftWrap),
    ]
assert sizeof(AuiMultiEdit) == 56

class AuiMultiEvent(Structure):
    _fields_ = [
        ("kind", c_int),
        ("x", c_int),
        ("y", c_int),
        ("extend", c_int),
        ("affinity", c_int),
        ("capacity", c_int),
        ("rects", POINTER(AuiRect)),
        ("change", POINTER(AuiChange)),
    ]
assert sizeof(AuiMultiEvent) == 40

class AuiDamage(Structure):
    _fields_ = [
        ("width", c_int),
        ("height", c_int),
        ("left0", c_int),
        ("top0", c_int),
        ("right0", c_int),
        ("bottom0", c_int),
        ("left1", c_int),
        ("top1", c_int),
        ("right1", c_int),
        ("bottom1", c_int),
    ]
assert sizeof(AuiDamage) == 40

class AuiWaitSource(Structure):
    _fields_ = [
        ("window", c_void_p),
        ("deadline_ms", c_uint64),
        ("fd", c_int),
        ("events", c_int),
        ("revents", c_int),
        ("reserved", c_int),
    ]
assert sizeof(AuiWaitSource) == 32

class AuiAndroidContent(Structure):
    _fields_ = [
        ("left", c_int),
        ("top", c_int),
        ("right", c_int),
        ("bottom", c_int),
    ]
assert sizeof(AuiAndroidContent) == 16

class AuiAndroidImeRange(Structure):
    _fields_ = [
        ("anchor", c_int),
        ("caret", c_int),
        ("composing_start", c_int),
        ("composing_end", c_int),
    ]
assert sizeof(AuiAndroidImeRange) == 16

class AuiIosLayout(Structure):
    _fields_ = [
        ("width", c_int),
        ("height", c_int),
        ("scale_milli", c_int),
        ("top", c_int),
        ("left", c_int),
        ("bottom", c_int),
        ("right", c_int),
    ]
assert sizeof(AuiIosLayout) == 28

class AuiIosText(Structure):
    _fields_ = [
        ("bytes", c_int),
        ("selection_start", c_int),
        ("selection_length", c_int),
        ("marked_start", c_int),
        ("marked_length", c_int),
        ("caret", AuiRect),
    ]
assert sizeof(AuiIosText) == 36

class AuiPortalWait(Structure):
    _fields_ = [
        ("deadline_us", c_uint64),
        ("fd", c_int),
        ("events", c_int),
    ]
assert sizeof(AuiPortalWait) == 16

class AuiAndroidTree(Structure):
    _fields_ = [
        ("uri", POINTER(c_char)),
        ("capacity", c_int),
        ("bytes", c_int),
        ("flags", c_int),
    ]
assert sizeof(AuiAndroidTree) == 24

class AuiAndroidAction(Structure):
    _fields_ = [
        ("id", c_int),
        ("action", c_int),
        ("operation", c_int),
        ("reserved", c_int),
    ]
assert sizeof(AuiAndroidAction) == 16

class AuiIosAccessItem(Structure):
    _fields_ = [
        ("semantic", AuiSemantic),
        ("field", c_void_p),
    ]
assert sizeof(AuiIosAccessItem) == 72
AUI_LAYOUT_SYSTEM = 0
AUI_LAYOUT_FLOATING = 1
AUI_LAYOUT_TILED = 2
AUI_BUTTON = 1
AUI_SWITCH = 2
AUI_SLIDER = 3
AUI_CHECKBOX = 4
AUI_RADIO = 5
AUI_TAB = 9
AUI_BACKTAB = -9
AUI_ENTER = 13
AUI_SPACE = 32
AUI_LEFT = 37
AUI_RIGHT = 39
AUI_HOT = 1
AUI_PRESSED = 2
AUI_FOCUSED = 4
AUI_SWITCH_TWEEN = 8
AUI_EDIT_LEFT = 1
AUI_EDIT_RIGHT = 2
AUI_EDIT_HOME = 3
AUI_EDIT_END = 4
AUI_EDIT_BACKSPACE = 5
AUI_EDIT_DELETE = 6
AUI_EDIT_ALL = 7
AUI_LINE_HOME = 1
AUI_LINE_END = 2
AUI_LINE_UP = 3
AUI_LINE_DOWN = 4
AUI_CLIENT = 0
AUI_DRAG = 1
AUI_NW = 2
AUI_N = 3
AUI_NE = 4
AUI_E = 5
AUI_SE = 6
AUI_S = 7
AUI_SW = 8
AUI_W = 9
AUI_OPEN = -1
AUI_NEXT = -2
AUI_PREV = -3
AUI_COMMIT = -4
AUI_CANCEL = -5
AUI_MOVE = 1
AUI_DOWN = 2
AUI_UP = 3
AUI_WHEEL = 4
AUI_KEY = 5
AUI_TEXT = 6
AUI_LOST = 7
AUI_DISABLED = 1
AUI_HIDDEN = 2
AUI_FOCUSABLE = 4
AUI_PASS_THROUGH = 8
AUI_WIN_RESIZE = 1
AUI_WIN_CLOSE = 2
AUI_WIN_MOTION = 3
AUI_WIN_BUTTON = 4
AUI_WIN_WHEEL = 5
AUI_WIN_KEY = 6
AUI_WIN_BLUR = 7
AUI_WIN_LEAVE = 8
AUI_WIN_READY = 9
AUI_WIN_RESET = 10
AUI_WIN_IME = 11
AUI_WIN_SELECTION = 12
AUI_WIN_PASTE = 13
AUI_WIN_DRAG_ENTER = 14
AUI_WIN_DRAG_MOTION = 15
AUI_WIN_DRAG_LEAVE = 16
AUI_WIN_DROP = 17
AUI_WIN_DRAG_FINISHED = 18
AUI_WIN_DRAG_CANCELLED = 19
AUI_WIN_SENT = 20
AUI_KEY_RELEASE = 0
AUI_KEY_PRESS = 1
AUI_KEY_REPEAT = 2
AUI_DATA_INVALID = -1
AUI_DATA_IO = -2
AUI_DATA_TOO_LARGE = -3
AUI_DATA_TIMEOUT = -4
AUI_DATA_BUSY = -5
AUI_DATA_UNAVAILABLE = -6
AUI_WIN_MINIMIZE = 1
AUI_WIN_MAXIMIZE = 2
AUI_WIN_RESTORE = 3
AUI_WIN_MOVE = 4
AUI_WIN_RESIZE_EDGE = 5
AUI_WIN_GLASS = 6
AUI_IME_PASSWORD = 1
AUI_IME_EXTERNAL = 2
AUI_DRAG_TEXT = 1
AUI_DRAG_URI = 2
AUI_LABEL_CENTER = 1
AUI_LABEL_RIGHT = 2
AUI_LABEL_ELLIPSIS = 4
AUI_WL_NONE = 0
AUI_WL_EXT = 1
AUI_WL_KDE = 2
AUI_ACTION_KEY = 1
AUI_ACTION_BUTTON = 2
AUI_ACTION_MENU = 3
AUI_ACTION_FOCUS = 4
AUI_ACTION_CAPTURE_LOST = 5
AUI_ACTION_RESET = 6
AUI_ACTION_RELEASE = 0
AUI_ACTION_PRESS = 1
AUI_ACTION_REPEAT = 2
AUI_MOD_SHIFT = 1
AUI_MOD_CTRL = 2
AUI_MOD_ALT = 4
AUI_MOD_META = 8
AUI_BIND_REPEAT = 1
AUI_BIND_DISABLED = 2
AUI_TOUCH_INVALID = -1
AUI_TOUCH_NONE = 0
AUI_TOUCH_DOWN = 1
AUI_TOUCH_MOVE = 2
AUI_TOUCH_UP = 3
AUI_TOUCH_CANCEL = 4
AUI_TOUCH_CANCEL_ALL = 5
AUI_TOUCH_TIMER = 6
AUI_TOUCH_DRAG = 7
AUI_TOUCH_TAP = 8
AUI_TOUCH_END = 9
AUI_TOUCH_HELD = 10
AUI_INDEX_UTF8 = 0
AUI_INDEX_UTF16 = 1
AUI_INDEX_SCALAR = 2
AUI_INDEX_GRAPHEME = 3
AUI_TX_PREEDIT = 1
AUI_TX_COMMIT = 2
AUI_TX_SELECT = 3
AUI_TX_CANCEL = 4
AUI_TX_PASTE = 5
AUI_TX_STALE = -1
AUI_TX_REJECT = 0
AUI_TX_OK = 1
AUI_GEOM_MEASURE = 1
AUI_GEOM_HIT = 2
AUI_GEOM_CARET = 3
AUI_GEOM_SELECTION = 4
AUI_ROLE_BUTTON = 1
AUI_ROLE_FIELD = 2
AUI_ROLE_TOGGLE = 3
AUI_ROLE_PROGRESS = 4
AUI_ROLE_MENU = 5
AUI_ROLE_LIST = 6
AUI_ROLE_ITEM = 7
AUI_ROLE_LABEL = 8
AUI_SEM_PROTECTED = 1
AUI_SEM_DISABLED = 2
AUI_SEM_FOCUSED = 4
AUI_SEM_CHECKED = 8
AUI_SEM_HIDDEN = 16
AUI_FIELD_FOCUS = 1
AUI_FIELD_BLUR = 2
AUI_FIELD_DOWN = 3
AUI_FIELD_DRAG = 4
AUI_FIELD_UP = 5
AUI_FIELD_KEY = 6
AUI_FIELD_CHANGE = 7
AUI_FIELD_DISPLAY = 8
AUI_FIELD_LAYOUT = 9
AUI_FIELD_SHIFT = 1
AUI_FIELD_SHORTCUT = 2
AUI_FIELD_STALE = -1
AUI_FIELD_IGNORED = 0
AUI_FIELD_OK = 1
AUI_FIELD_CHANGED = 2
AUI_FIELD_COPY = 3
AUI_FIELD_CUT = 4
AUI_FIELD_PASTE = 5
AUI_FIELD_UNDO = 6
AUI_FIELD_REDO = 7
AUI_HISTORY_BEGIN = 1
AUI_HISTORY_END = 2
AUI_HISTORY_UNDO = 3
AUI_HISTORY_REDO = 4
AUI_MENU_HOVER = -6
AUI_MENU_TAP = -7
AUI_MENU_BLUR = -8
AUI_MENU_LAYOUT = -9
AUI_MENU_HANDLED = -1
AUI_MENU_CLOSED = -2
AUI_WRAP_AVOID = 0
AUI_WRAP_ALLOW = 1
AUI_WRAP_FORCE = 2
AUI_MULTI_WRAP = 1
AUI_MULTI_CHANGE = 2
AUI_MULTI_UNDO = 3
AUI_MULTI_REDO = 4
AUI_MULTI_SELECTION = 5
AUI_MULTI_CARET = 6
AUI_MULTI_HIT = 7
AUI_MULTI_UP = 8
AUI_MULTI_DOWN = 9
AUI_WIN_FRAME = 21
AUI_WAIT_READ = 1
AUI_WAIT_WRITE = 4
AUI_WAIT_ERROR = 8
AUI_WAIT_HANGUP = 16
AUI_WAIT_INVALID = 32
AUI_WAIT_TIMER = 65536
AUI_WAIT_WINDOW = 131072
AUI_WAIT_MAX = 16
AUI_DECOR_QUERY = -1
AUI_DECOR_AUTO = 0
AUI_DECOR_CLIENT = 1
AUI_DECOR_HANDOFF = 2
AUI_DECOR_DRAW = 1
AUI_DECOR_SERVER = 2
AUI_DECOR_MAXIMIZED = 4
AUI_DECOR_FULLSCREEN = 8
AUI_DECOR_ACTIVE = 16
AUI_DECOR_PROTOCOL = 32
AUI_DECOR_WAITING = 64
AUI_ANDROID_CREATE = 1
AUI_ANDROID_START = 2
AUI_ANDROID_RESUME = 3
AUI_ANDROID_SAVE = 4
AUI_ANDROID_PAUSE = 5
AUI_ANDROID_STOP = 6
AUI_ANDROID_DESTROY = 7
AUI_ANDROID_FOCUS = 8
AUI_ANDROID_BLUR = 9
AUI_ANDROID_WINDOW = 10
AUI_ANDROID_WINDOW_LOST = 11
AUI_ANDROID_DRAW = 12
AUI_ANDROID_CONTENT = 13
AUI_ANDROID_CONFIG = 14
AUI_ANDROID_LOW_MEMORY = 15
AUI_ANDROID_TOUCH = 16
AUI_ANDROID_BACK = 17
AUI_ANDROID_HANDLED = 1
AUI_ANDROID_REDRAW = 2
AUI_IOS_LAYOUT = 1
AUI_IOS_DRAW = 2
AUI_IOS_TOUCH = 3
AUI_IOS_ACTIVE = 4
AUI_IOS_INACTIVE = 5
AUI_IOS_BACKGROUND = 6
AUI_IOS_FOREGROUND = 7
AUI_IOS_LOW_MEMORY = 8
AUI_IOS_TEXT = 9
AUI_PORTAL_ERROR = -1
AUI_PORTAL_WAIT = 0
AUI_PORTAL_OK = 1
AUI_PORTAL_CANCELLED = 2
AUI_ATSPI_FOCUS = 101
AUI_ATSPI_ACTIVATE = 102
AUI_ATSPI_SET_TEXT = 103
AUI_ATSPI_SELECT = 104
AUI_ATSPI_INSERT = 105
AUI_ATSPI_DELETE = 106
AUI_TREE_READ = 1
AUI_TREE_WRITE = 2
AUI_TREE_PERSISTABLE = 64
AUI_TREE_ERROR = -1
AUI_TREE_IDLE = 0
AUI_TREE_PENDING = 1
AUI_TREE_READY = 2
AUI_TREE_CANCELLED = 3
AUI_ANDROID_ACCESS_ACTION = 18
AUI_ACCESS_FOCUS = 1
AUI_ACCESS_CLEAR_FOCUS = 2
AUI_ACCESS_CLICK = 16
AUI_IOS_PICK_FILE = 1
AUI_IOS_PICK_FOLDER = 2
AUI_IOS_PICK_RESULT = 100
AUI_IOS_PICK_INVALID = -2
AUI_IOS_PICK_DENIED = -1
AUI_IOS_PICK_CANCELLED = 0
AUI_IOS_PICK_GRANTED = 1
AUI_IOS_ACCESS_ACTIVATE = 101
AUI_IOS_ACCESS_FOCUS = 102

SIGNATURES = {
    "aui_manifest": (POINTER(AuiManifest), []),
    "aui_bitmap_text": (c_int, [POINTER(AuiSurface), POINTER(AuiRect), c_char_p, POINTER(AuiBitmapFont)]),
    "aui_round": (None, [POINTER(AuiSurface), POINTER(AuiRect), c_int, c_uint32]),
    "aui_blur": (None, [POINTER(c_uint32), POINTER(c_uint32), c_int, c_int, c_int]),
    "aui_glass": (c_int, [POINTER(AuiSurface), POINTER(AuiRect), c_int, c_int, c_uint32, POINTER(c_uint32), POINTER(c_uint32)]),
    "aui_event": (c_int, [POINTER(AuiInput), POINTER(AuiControl), c_int, POINTER(AuiEvent)]),
    "aui_theme": (POINTER(AuiTheme), []),
    "aui_paint": (None, [POINTER(AuiSurface), POINTER(AuiControl), POINTER(AuiTheme), c_int]),
    "aui_paint_dpi": (None, [POINTER(AuiSurface), POINTER(AuiControl), POINTER(AuiTheme), c_int, c_int]),
    "aui_event_dpi": (c_int, [POINTER(AuiInput), POINTER(AuiControl), c_int, POINTER(AuiEvent), c_int]),
    "aui_animate": (c_int, [POINTER(AuiMotion), c_int, c_uint32, c_uint32]),
    "aui_crossfade": (None, [POINTER(c_uint32), POINTER(c_uint32), c_int, c_int]),
    "aui_matte": (None, [POINTER(c_uint32), POINTER(c_uint32), c_int]),
    "aui_edit_init": (c_int, [POINTER(AuiEdit), POINTER(c_char), c_int]),
    "aui_edit_insert": (c_int, [POINTER(AuiEdit), c_char_p]),
    "aui_edit_apply_ime": (c_int, [POINTER(AuiEdit), c_int, c_int, c_char_p]),
    "aui_edit_insert_lines": (c_int, [POINTER(AuiEdit), c_char_p]),
    "aui_edit_line_key": (None, [POINTER(AuiEdit), c_int, c_int]),
    "aui_edit_move": (None, [POINTER(AuiEdit), c_int, c_int]),
    "aui_edit_key": (None, [POINTER(AuiEdit), c_int, c_int]),
    "aui_edit_reveal": (None, [POINTER(AuiEdit), c_int, c_int]),
    "aui_edit_paint": (None, [POINTER(AuiSurface), POINTER(AuiRect), POINTER(AuiRect), POINTER(AuiEdit), c_int, c_int, c_int, c_int, POINTER(AuiTheme)]),
    "aui_scroll_range": (None, [POINTER(AuiScroll), c_int, c_int]),
    "aui_scroll_by": (None, [POINTER(AuiScroll), c_int]),
    "aui_scroll_thumb": (None, [POINTER(AuiScroll), POINTER(AuiRect), POINTER(AuiRect)]),
    "aui_scroll_pointer": (c_int, [POINTER(AuiScroll), POINTER(AuiRect), c_int, c_int, c_int]),
    "aui_scroll_paint": (None, [POINTER(AuiSurface), POINTER(AuiScroll), POINTER(AuiRect), POINTER(AuiTheme)]),
    "aui_hscroll_pointer": (c_int, [POINTER(AuiScroll), POINTER(AuiRect), c_int, c_int, c_int]),
    "aui_hscroll_paint": (None, [POINTER(AuiSurface), POINTER(AuiScroll), POINTER(AuiRect), POINTER(AuiTheme)]),
    "aui_box": (c_int, [POINTER(AuiBox), POINTER(AuiSlot), c_int]),
    "aui_grid_cell": (c_int, [POINTER(AuiGrid), c_int, POINTER(AuiRect)]),
    "aui_focus_next": (c_int, [c_uint64, c_int, c_int]),
    "aui_hit": (c_int, [POINTER(AuiRect), c_int, c_int, c_int]),
    "aui_frame_hit": (c_int, [POINTER(AuiFrame), c_int, c_int]),
    "aui_caption_layout": (c_int, [POINTER(AuiCaption), POINTER(AuiRect)]),
    "aui_caption_icon": (None, [POINTER(AuiSurface), POINTER(AuiRect), c_int, c_uint32]),
    "aui_viewport": (c_int, [POINTER(AuiScroll), c_int, c_int, c_int]),
    "aui_step": (c_int, [POINTER(c_int), c_int, c_int, c_int]),
    "aui_select": (c_int, [POINTER(AuiSelect), c_uint64, c_int]),
    "aui_popup": (c_int, [POINTER(AuiRect), POINTER(AuiRect), POINTER(AuiRect), c_int]),
    "aui_align": (c_int, [POINTER(AuiRect), POINTER(AuiRect), c_int, c_int]),
    "aui_progress": (None, [POINTER(AuiSurface), POINTER(AuiRect), c_int, POINTER(AuiTheme)]),
    "aui_dispatch": (c_int, [POINTER(AuiRoute), POINTER(AuiNode), c_int, POINTER(AuiMessage)]),
    "aui_window_create": (c_void_p, [c_char_p, c_char_p, c_int, c_int]),
    "aui_window_destroy": (None, [c_void_p]),
    "aui_window_poll": (c_int, [c_void_p, POINTER(AuiWindowEvent), c_int]),
    "aui_window_payload": (c_void_p, [c_void_p, POINTER(c_int)]),
    "aui_ime_focus": (c_int, [c_void_p, POINTER(AuiImeState)]),
    "aui_clipboard_set": (c_int, [c_void_p, c_char_p, c_uint32]),
    "aui_clipboard_request": (c_int, [c_void_p]),
    "aui_drag_target": (c_int, [c_void_p, c_int]),
    "aui_drag_start": (c_int, [c_void_p, c_int, c_char_p, c_uint32]),
    "aui_window_begin": (c_int, [c_void_p, POINTER(AuiSurface)]),
    "aui_window_present": (c_int, [c_void_p]),
    "aui_window_action": (c_int, [c_void_p, c_int, c_int]),
    "aui_window_scale": (c_int, [c_void_p]),
    "aui_text_measure": (c_int, [c_char_p, POINTER(AuiFont), POINTER(AuiRect)]),
    "aui_label": (c_int, [POINTER(AuiSurface), POINTER(AuiRect), c_char_p, POINTER(AuiFont)]),
    "aui_wl_clear": (None, [POINTER(AuiWaylandBlur)]),
    "aui_wl_capabilities": (None, [c_void_p, c_void_p, c_uint32]),
    "aui_wl_global": (None, [POINTER(AuiWaylandBlur), c_void_p, c_uint32, c_char_p, c_uint32]),
    "aui_wl_remove": (None, [POINTER(AuiWaylandBlur), c_uint32]),
    "aui_wl_available": (c_int, [POINTER(AuiWaylandBlur)]),
    "aui_wl_apply": (c_int, [POINTER(AuiWaylandBlur), c_void_p, c_void_p, c_int, c_int, c_int]),
    "aui_wl_dispose": (None, [POINTER(AuiWaylandBlur)]),
    "aui_x11_argb_visual": (c_void_p, [c_void_p, c_int]),
    "aui_x11_composited": (c_int, [c_void_p, c_int]),
    "aui_x11_blur_available": (c_int, [c_void_p, c_int]),
    "aui_x11_set_blur": (None, [c_void_p, c_uint64, c_int, c_int, c_uint32, c_uint32]),
    "aui_win32_can_blur": (c_int, []),
    "aui_win32_backdrop": (c_int, [c_void_p, c_int]),
    "aui_action_match": (c_int, [POINTER(AuiActionEvent), POINTER(AuiActionBinding), c_int]),
    "aui_focus_route": (c_int, [POINTER(AuiRoute), POINTER(AuiNode), c_int, POINTER(AuiActionEvent)]),
    "aui_touch": (c_int, [POINTER(AuiContact), c_int, POINTER(AuiTouchEvent), POINTER(AuiTouchResult)]),
    "aui_gesture_scroll": (c_int, [POINTER(AuiScroll), POINTER(AuiTouchResult), c_int]),
    "aui_long_press": (c_int, [POINTER(AuiContact), c_int, POINTER(AuiTouchEvent), c_uint32]),
    "aui_inertia": (c_int, [POINTER(AuiKinetic), POINTER(AuiTouchResult), c_uint32, c_int]),
    "aui_text_index": (c_int, [POINTER(AuiTextMap), c_int, c_int, c_int]),
    "aui_transaction": (c_int, [POINTER(AuiEdit), POINTER(AuiComposition), POINTER(AuiChange)]),
    "aui_text_geometry": (c_int, [POINTER(AuiTextCell), c_int, POINTER(AuiGeometry)]),
    "aui_semantic_snapshot": (c_int, [POINTER(AuiSemantic), POINTER(AuiSemantic)]),
    "aui_field": (c_int, [POINTER(AuiField), POINTER(AuiFieldEvent), POINTER(AuiFieldView)]),
    "aui_history": (c_int, [POINTER(AuiHistory), POINTER(AuiEdit), POINTER(AuiComposition), c_int]),
    "aui_flex": (c_int, [POINTER(AuiFlex), POINTER(AuiFlexItem), c_int]),
    "aui_menu": (c_int, [POINTER(AuiMenu), POINTER(AuiMenuSpec), POINTER(AuiMenuEvent), POINTER(c_int)]),
    "aui_virtual_list": (c_int, [POINTER(AuiVirtualList), POINTER(AuiVirtualSource)]),
    "aui_soft_wrap": (c_int, [POINTER(AuiTextCell), c_int, POINTER(c_int), POINTER(AuiSoftWrap)]),
    "aui_multi_edit": (c_int, [POINTER(AuiMultiEdit), POINTER(AuiMultiEvent)]),
    "aui_pango_geometry": (c_int, [c_void_p, POINTER(AuiTextCell), c_int, c_int]),
    "aui_damage": (c_int, [POINTER(AuiDamage), c_int, c_int, c_int, POINTER(AuiRect), POINTER(AuiRect)]),
    "aui_window_slot": (c_int, [c_void_p]),
    "aui_window_frame": (c_int, [c_void_p, POINTER(AuiRect)]),
    "aui_wait_now": (c_uint64, []),
    "aui_wait": (c_int, [POINTER(AuiWaitSource), c_int, c_int]),
    "aui_wake_open": (c_int, []),
    "aui_wake_signal": (c_int, [c_int]),
    "aui_wake_take": (c_int, [c_int]),
    "aui_wake_close": (c_int, [c_int]),
    "aui_window_child": (c_void_p, [c_void_p, c_char_p, c_char_p, c_int, c_int]),
    "aui_window_parent": (c_void_p, [c_void_p]),
    "aui_window_popup": (c_void_p, [c_void_p, POINTER(AuiRect), c_int, c_int]),
    "aui_window_decoration": (c_int, [c_void_p, c_int]),
    "aui_android_data": (c_void_p, [c_void_p]),
    "aui_android_set_data": (None, [c_void_p, c_void_p]),
    "aui_android_draw": (c_int, [c_void_p]),
    "aui_android_ime_open": (c_void_p, [c_void_p, POINTER(AuiRect), c_char_p]),
    "aui_android_ime_layout": (c_int, [c_void_p, c_void_p, POINTER(AuiRect)]),
    "aui_android_ime_focus": (c_int, [c_void_p, c_void_p, c_int]),
    "aui_android_ime_read": (c_int, [c_void_p, c_void_p, POINTER(c_char), c_int, POINTER(AuiAndroidImeRange)]),
    "aui_android_ime_close": (c_int, [c_void_p, c_void_p]),
    "aui_android_label": (c_int, [c_void_p, POINTER(AuiSurface), POINTER(AuiRect), c_char_p, POINTER(AuiFont)]),
    "aui_ios_create": (c_void_p, [c_void_p, c_void_p]),
    "aui_ios_destroy": (None, [c_void_p]),
    "aui_ios_redraw": (c_int, [c_void_p]),
    "aui_ios_text_create": (c_void_p, [c_void_p, POINTER(AuiRect)]),
    "aui_ios_text_frame": (c_int, [c_void_p, POINTER(AuiRect)]),
    "aui_ios_text_set": (c_int, [c_void_p, c_char_p, c_int, c_int]),
    "aui_ios_text_read": (c_int, [c_void_p, POINTER(c_char), c_int, POINTER(AuiIosText)]),
    "aui_ios_text_focus": (c_int, [c_void_p, c_int]),
    "aui_ios_text_destroy": (None, [c_void_p]),
    "aui_portal_choose": (c_void_p, [c_char_p, c_char_p, c_int]),
    "aui_portal_uri": (c_char_p, [c_void_p]),
    "aui_portal_open_uri": (c_void_p, [c_char_p, c_char_p]),
    "aui_portal_poll": (c_int, [c_void_p, POINTER(AuiPortalWait)]),
    "aui_portal_free": (None, [c_void_p]),
    "aui_window_export": (c_char_p, [c_void_p]),
    "aui_window_unexport": (None, [c_void_p]),
    "aui_atspi_open": (c_void_p, [c_char_p, c_char_p, POINTER(AuiSemantic), c_int, AuiHandler, c_void_p]),
    "aui_atspi_name": (c_char_p, [c_void_p]),
    "aui_atspi_update": (c_int, [c_void_p, POINTER(AuiSemantic)]),
    "aui_atspi_dispatch": (c_int, [c_void_p, c_int]),
    "aui_atspi_close": (None, [c_void_p]),
    "aui_atspi_context": (c_void_p, [c_void_p]),
    "aui_android_tree_open": (c_int, [c_void_p, c_int]),
    "aui_android_tree_result": (c_int, [c_void_p, POINTER(AuiAndroidTree)]),
    "aui_android_tree_cancel": (c_int, [c_void_p]),
    "aui_android_tree_grant": (c_int, [c_void_p, c_char_p, c_int, c_int]),
    "aui_android_access_open": (c_void_p, [c_void_p]),
    "aui_android_access_update": (c_int, [c_void_p, c_void_p, POINTER(AuiSemantic), c_int]),
    "aui_android_access_close": (c_int, [c_void_p, c_void_p]),
    "aui_ios_picker_open": (c_void_p, [c_void_p, c_int, c_int, AuiHandler, c_void_p]),
    "aui_ios_picker_url": (c_void_p, [c_void_p]),
    "aui_ios_picker_cancel": (c_int, [c_void_p]),
    "aui_ios_picker_close": (None, [c_void_p]),
    "aui_ios_access_create": (c_void_p, [c_void_p, AuiHandler, c_void_p]),
    "aui_ios_access_update": (c_int, [c_void_p, POINTER(AuiIosAccessItem), c_int]),
    "aui_ios_access_destroy": (None, [c_void_p]),
}

def load(path=None):
    """Load a full or pruned binary. Missing exports stay absent."""
    path = path or os.getenv("AUILIB_PATH") or ("aui.dll" if os.name == "nt" else "libaui.so")
    lib = CDLL(os.fspath(path))
    for name, (ret, args) in SIGNATURES.items():
        fn = getattr(lib, name, None)
        if fn is not None:
            fn.restype, fn.argtypes = ret, args
    return lib
