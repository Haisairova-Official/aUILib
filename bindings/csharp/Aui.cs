// Generated from include/ by tools/bindings.py. Edit headers, then regenerate.
using System;
using System.Runtime.InteropServices;
namespace AuiLib {
[StructLayout(LayoutKind.Sequential)]
public unsafe struct AuiManifest {
    public int handoff_window_controls;
    public int open_window;
    public int initial_layout;
    public int transparent;
}
[StructLayout(LayoutKind.Sequential)]
public unsafe struct AuiSurface {
    public uint* pixels;
    public int width;
    public int height;
    public int stride;
}
[StructLayout(LayoutKind.Sequential)]
public unsafe struct AuiRect {
    public int x;
    public int y;
    public int w;
    public int h;
}
[StructLayout(LayoutKind.Sequential)]
public unsafe struct AuiBitmapFont {
    public uint* rows;
    public int width;
    public int height;
    public int first;
    public int count;
    public int advance;
    public uint argb;
}
[StructLayout(LayoutKind.Sequential)]
public unsafe struct AuiControl {
    public AuiRect bounds;
    public int kind;
    public int value;
}
[StructLayout(LayoutKind.Sequential)]
public unsafe struct AuiInput {
    public int hot;
    public int active;
    public int focus;
    public int down;
}
[StructLayout(LayoutKind.Sequential)]
public unsafe struct AuiEvent {
    public int x;
    public int y;
    public int down;
    public int key;
}
[StructLayout(LayoutKind.Sequential)]
public unsafe struct AuiTheme {
    public uint accent;
    public uint hover;
    public uint pressed;
    public uint track;
    public uint thumb;
    public uint focus;
}
[StructLayout(LayoutKind.Sequential)]
public unsafe struct AuiMotion {
    public int value;
    public int start;
    public int target;
    public uint elapsed;
}
[StructLayout(LayoutKind.Sequential)]
public unsafe struct AuiEdit {
    public byte* text;
    public int capacity;
    public int length;
    public int caret;
    public int anchor;
    public int offset;
}
[StructLayout(LayoutKind.Sequential)]
public unsafe struct AuiScroll {
    public int content;
    public int page;
    public int pos;
    public int drag;
    public int grab;
}
[StructLayout(LayoutKind.Sequential)]
public unsafe struct AuiBox {
    public AuiRect bounds;
    public int gap;
    public int vertical;
}
[StructLayout(LayoutKind.Sequential)]
public unsafe struct AuiSlot {
    public int minimum;
    public int weight;
    public AuiRect rect;
}
[StructLayout(LayoutKind.Sequential)]
public unsafe struct AuiGrid {
    public AuiRect bounds;
    public int columns;
    public int rows;
    public int gap;
}
[StructLayout(LayoutKind.Sequential)]
public unsafe struct AuiFrame {
    public int width;
    public int height;
    public int border;
    public int dragWidth;
    public int dragHeight;
}
[StructLayout(LayoutKind.Sequential)]
public unsafe struct AuiCaption {
    public int right;
    public int top;
    public int width;
    public int height;
    public int toggleWidth;
    public int gap;
}
[StructLayout(LayoutKind.Sequential)]
public unsafe struct AuiSelect {
    public int selected;
    public int highlight;
    public int open;
}
[StructLayout(LayoutKind.Sequential)]
public unsafe struct AuiMessage {
    public int type;
    public int x;
    public int y;
    public int value;
    public byte* text;
}
[UnmanagedFunctionPointer(CallingConvention.Cdecl)]
public unsafe delegate int AuiHandler(IntPtr data, int id, AuiMessage* message);
[StructLayout(LayoutKind.Sequential)]
public unsafe struct AuiNode {
    public AuiRect rect;
    public int parent;
    public int flags;
    public IntPtr handler;
    public IntPtr data;
}
[StructLayout(LayoutKind.Sequential)]
public unsafe struct AuiRoute {
    public int hot;
    public int capture;
    public int focus;
}
[StructLayout(LayoutKind.Sequential)]
public unsafe struct AuiWindowEvent {
    public int kind;
    public int x;
    public int y;
    public int value;
    public uint code;
    public uint modifiers;
    public uint unicode;
    public uint serial;
}
[StructLayout(LayoutKind.Sequential)]
public unsafe struct AuiImeState {
    public byte* text;
    public int caret;
    public int anchor;
    public int x;
    public int y;
    public int w;
    public int h;
    public int id;
    public int flags;
}
[StructLayout(LayoutKind.Sequential)]
public unsafe struct AuiImeBatch {
    public int id;
    public int before;
    public int after;
    public int begin;
    public int end;
    public int commit_bytes;
    public int preedit_bytes;
    public uint serial;
}
[StructLayout(LayoutKind.Sequential)]
public unsafe struct AuiFont {
    public byte* family;
    public int size;
    public int weight;
    public uint argb;
    public int flags;
}
[StructLayout(LayoutKind.Sequential)]
public unsafe struct AuiWaylandBlur {
    public IntPtr ext;
    public IntPtr kde;
    public IntPtr effect;
    public IntPtr surface;
    public uint ext_id;
    public uint kde_id;
    public uint capabilities;
    public int provider;
    public int width;
    public int height;
}
[StructLayout(LayoutKind.Sequential)]
public unsafe struct AuiActionEvent {
    public int source;
    public int code;
    public int state;
    public int modifiers;
    public uint serial;
    public int action;
    public int scope;
}
[StructLayout(LayoutKind.Sequential)]
public unsafe struct AuiActionBinding {
    public int source;
    public int code;
    public int modifiers;
    public int action;
    public int flags;
}
[StructLayout(LayoutKind.Sequential)]
public unsafe struct AuiContact {
    public int state;
    public int id;
    public int start_x;
    public int start_y;
    public int x;
    public int y;
    public uint start_ms;
    public uint last_ms;
}
[StructLayout(LayoutKind.Sequential)]
public unsafe struct AuiTouchEvent {
    public int kind;
    public int id;
    public int x;
    public int y;
    public uint time_ms;
    public int slop;
}
[StructLayout(LayoutKind.Sequential)]
public unsafe struct AuiTouchResult {
    public int kind;
    public int id;
    public int x;
    public int y;
    public int dx;
    public int dy;
    public uint time_ms;
    public uint elapsed_ms;
}
[StructLayout(LayoutKind.Sequential)]
public unsafe struct AuiKinetic {
    public int mode;
    public int id;
    public int speed;
    public int carry;
    public uint stamp_ms;
}
[StructLayout(LayoutKind.Sequential)]
public unsafe struct AuiTextMap {
    public byte* text;
    public int* breaks;
    public int count;
    public int bytes;
}
[StructLayout(LayoutKind.Sequential)]
public unsafe struct AuiComposition {
    public byte* preedit;
    public ulong revision;
    public int id;
    public int capacity;
    public int length;
    public int caret;
    public int anchor;
}
[StructLayout(LayoutKind.Sequential)]
public unsafe struct AuiChange {
    public byte* text;
    public ulong revision;
    public int id;
    public int kind;
    public int before;
    public int after;
    public int caret;
    public int anchor;
}
[StructLayout(LayoutKind.Sequential)]
public unsafe struct AuiTextCell {
    public int left;
    public int right;
    public AuiRect bounds;
}
[StructLayout(LayoutKind.Sequential)]
public unsafe struct AuiGeometry {
    public int kind;
    public int first;
    public int last;
    public int capacity;
    public AuiRect* rects;
}
[StructLayout(LayoutKind.Sequential)]
public unsafe struct AuiSemantic {
    public int id;
    public int parent;
    public int role;
    public int flags;
    public AuiRect bounds;
    public byte* name;
    public byte* value;
    public int action;
    public int caret;
    public int anchor;
    public int level;
}
[StructLayout(LayoutKind.Sequential)]
public unsafe struct AuiField {
    public AuiEdit* edit;
    public AuiComposition* composition;
    public AuiRect inner;
    public int focused;
    public int dragging;
}
[StructLayout(LayoutKind.Sequential)]
public unsafe struct AuiFieldEvent {
    public int kind;
    public int x;
    public int y;
    public int key;
    public int modifiers;
    public int affinity;
    public AuiChange* change;
}
[StructLayout(LayoutKind.Sequential)]
public unsafe struct AuiFieldView {
    public AuiTextCell* cells;
    public AuiRect* rects;
    public byte* text;
    public int count;
    public int capacity;
    public int size;
    public int bytes;
    public AuiRect caret;
    public int required;
    public int first;
    public int last;
    public int marked_first;
    public int marked_last;
    public int visible;
}
[StructLayout(LayoutKind.Sequential)]
public unsafe struct AuiHistory {
    public AuiEdit* slots;
    public int capacity;
    public int next;
    public int undo;
    public int redo;
    public int pending;
    public int id;
}
[StructLayout(LayoutKind.Sequential)]
public unsafe struct AuiFlex {
    public AuiRect bounds;
    public int gap;
    public int line_gap;
    public int vertical;
    public int wrap;
}
[StructLayout(LayoutKind.Sequential)]
public unsafe struct AuiFlexItem {
    public int minimum;
    public int natural;
    public int grow;
    public int cross;
    public int margin_start;
    public int margin_end;
    public int margin_before;
    public int margin_after;
    public AuiRect rect;
}
[StructLayout(LayoutKind.Sequential)]
public unsafe struct AuiMenu {
    public AuiSelect choice;
    public int saved_focus;
    public AuiRect rect;
    public int first;
    public int visible;
}
[StructLayout(LayoutKind.Sequential)]
public unsafe struct AuiMenuSpec {
    public AuiRect viewport;
    public AuiRect anchor;
    public ulong enabled;
    public int count;
    public int row_height;
    public int width;
    public int gap;
    public int focus_id;
}
[StructLayout(LayoutKind.Sequential)]
public unsafe struct AuiMenuEvent {
    public int kind;
    public int x;
    public int y;
}
[StructLayout(LayoutKind.Sequential)]
public unsafe struct AuiVirtualList {
    public ulong anchor_id;
    public ulong selected_id;
    public int offset;
    public int follow;
    public int first;
    public int last;
    public int visible_first;
    public int visible_last;
    public int first_y;
    public int selected_index;
}
[StructLayout(LayoutKind.Sequential)]
public unsafe struct AuiVirtualSource {
    public ulong* ids;
    public ulong first_id;
    public int count;
    public int row_height;
    public int height;
    public int delta;
}
[StructLayout(LayoutKind.Sequential)]
public unsafe struct AuiSoftWrap {
    public int width;
    public int line_height;
}
[StructLayout(LayoutKind.Sequential)]
public unsafe struct AuiMultiEdit {
    public AuiEdit* edit;
    public AuiComposition* composition;
    public AuiHistory* history;
    public AuiTextCell* cells;
    public int* breaks;
    public int count;
    public AuiSoftWrap wrap;
}
[StructLayout(LayoutKind.Sequential)]
public unsafe struct AuiMultiEvent {
    public int kind;
    public int x;
    public int y;
    public int extend;
    public int affinity;
    public int capacity;
    public AuiRect* rects;
    public AuiChange* change;
}
[StructLayout(LayoutKind.Sequential)]
public unsafe struct AuiDamage {
    public int width;
    public int height;
    public int left0;
    public int top0;
    public int right0;
    public int bottom0;
    public int left1;
    public int top1;
    public int right1;
    public int bottom1;
}
[StructLayout(LayoutKind.Sequential)]
public unsafe struct AuiWaitSource {
    public IntPtr window;
    public ulong deadline_ms;
    public int fd;
    public int events;
    public int revents;
    public int reserved;
}
[StructLayout(LayoutKind.Sequential)]
public unsafe struct AuiAndroidContent {
    public int left;
    public int top;
    public int right;
    public int bottom;
}
[StructLayout(LayoutKind.Sequential)]
public unsafe struct AuiAndroidImeRange {
    public int anchor;
    public int caret;
    public int composing_start;
    public int composing_end;
}
[StructLayout(LayoutKind.Sequential)]
public unsafe struct AuiIosLayout {
    public int width;
    public int height;
    public int scale_milli;
    public int top;
    public int left;
    public int bottom;
    public int right;
}
[StructLayout(LayoutKind.Sequential)]
public unsafe struct AuiIosText {
    public int bytes;
    public int selection_start;
    public int selection_length;
    public int marked_start;
    public int marked_length;
    public AuiRect caret;
}
[StructLayout(LayoutKind.Sequential)]
public unsafe struct AuiPortalWait {
    public ulong deadline_us;
    public int fd;
    public int events;
}
[StructLayout(LayoutKind.Sequential)]
public unsafe struct AuiAndroidTree {
    public byte* uri;
    public int capacity;
    public int bytes;
    public int flags;
}
[StructLayout(LayoutKind.Sequential)]
public unsafe struct AuiAndroidAction {
    public int id;
    public int action;
    public int operation;
    public int reserved;
}
[StructLayout(LayoutKind.Sequential)]
public unsafe struct AuiIosAccessItem {
    public AuiSemantic semantic;
    public IntPtr field;
}
public static unsafe class Native {
    static Native() { if (IntPtr.Size != 8 || !BitConverter.IsLittleEndian)
        throw new PlatformNotSupportedException("aUILib requires a little-endian 64-bit process"); }
    public const int AUI_LAYOUT_SYSTEM = 0;
    public const int AUI_LAYOUT_FLOATING = 1;
    public const int AUI_LAYOUT_TILED = 2;
    public const int AUI_BUTTON = 1;
    public const int AUI_SWITCH = 2;
    public const int AUI_SLIDER = 3;
    public const int AUI_CHECKBOX = 4;
    public const int AUI_RADIO = 5;
    public const int AUI_TAB = 9;
    public const int AUI_BACKTAB = -9;
    public const int AUI_ENTER = 13;
    public const int AUI_SPACE = 32;
    public const int AUI_LEFT = 37;
    public const int AUI_RIGHT = 39;
    public const int AUI_HOT = 1;
    public const int AUI_PRESSED = 2;
    public const int AUI_FOCUSED = 4;
    public const int AUI_SWITCH_TWEEN = 8;
    public const int AUI_EDIT_LEFT = 1;
    public const int AUI_EDIT_RIGHT = 2;
    public const int AUI_EDIT_HOME = 3;
    public const int AUI_EDIT_END = 4;
    public const int AUI_EDIT_BACKSPACE = 5;
    public const int AUI_EDIT_DELETE = 6;
    public const int AUI_EDIT_ALL = 7;
    public const int AUI_LINE_HOME = 1;
    public const int AUI_LINE_END = 2;
    public const int AUI_LINE_UP = 3;
    public const int AUI_LINE_DOWN = 4;
    public const int AUI_CLIENT = 0;
    public const int AUI_DRAG = 1;
    public const int AUI_NW = 2;
    public const int AUI_N = 3;
    public const int AUI_NE = 4;
    public const int AUI_E = 5;
    public const int AUI_SE = 6;
    public const int AUI_S = 7;
    public const int AUI_SW = 8;
    public const int AUI_W = 9;
    public const int AUI_OPEN = -1;
    public const int AUI_NEXT = -2;
    public const int AUI_PREV = -3;
    public const int AUI_COMMIT = -4;
    public const int AUI_CANCEL = -5;
    public const int AUI_MOVE = 1;
    public const int AUI_DOWN = 2;
    public const int AUI_UP = 3;
    public const int AUI_WHEEL = 4;
    public const int AUI_KEY = 5;
    public const int AUI_TEXT = 6;
    public const int AUI_LOST = 7;
    public const int AUI_DISABLED = 1;
    public const int AUI_HIDDEN = 2;
    public const int AUI_FOCUSABLE = 4;
    public const int AUI_PASS_THROUGH = 8;
    public const int AUI_WIN_RESIZE = 1;
    public const int AUI_WIN_CLOSE = 2;
    public const int AUI_WIN_MOTION = 3;
    public const int AUI_WIN_BUTTON = 4;
    public const int AUI_WIN_WHEEL = 5;
    public const int AUI_WIN_KEY = 6;
    public const int AUI_WIN_BLUR = 7;
    public const int AUI_WIN_LEAVE = 8;
    public const int AUI_WIN_READY = 9;
    public const int AUI_WIN_RESET = 10;
    public const int AUI_WIN_IME = 11;
    public const int AUI_WIN_SELECTION = 12;
    public const int AUI_WIN_PASTE = 13;
    public const int AUI_WIN_DRAG_ENTER = 14;
    public const int AUI_WIN_DRAG_MOTION = 15;
    public const int AUI_WIN_DRAG_LEAVE = 16;
    public const int AUI_WIN_DROP = 17;
    public const int AUI_WIN_DRAG_FINISHED = 18;
    public const int AUI_WIN_DRAG_CANCELLED = 19;
    public const int AUI_WIN_SENT = 20;
    public const int AUI_KEY_RELEASE = 0;
    public const int AUI_KEY_PRESS = 1;
    public const int AUI_KEY_REPEAT = 2;
    public const int AUI_DATA_INVALID = -1;
    public const int AUI_DATA_IO = -2;
    public const int AUI_DATA_TOO_LARGE = -3;
    public const int AUI_DATA_TIMEOUT = -4;
    public const int AUI_DATA_BUSY = -5;
    public const int AUI_DATA_UNAVAILABLE = -6;
    public const int AUI_WIN_MINIMIZE = 1;
    public const int AUI_WIN_MAXIMIZE = 2;
    public const int AUI_WIN_RESTORE = 3;
    public const int AUI_WIN_MOVE = 4;
    public const int AUI_WIN_RESIZE_EDGE = 5;
    public const int AUI_WIN_GLASS = 6;
    public const int AUI_IME_PASSWORD = 1;
    public const int AUI_IME_EXTERNAL = 2;
    public const int AUI_DRAG_TEXT = 1;
    public const int AUI_DRAG_URI = 2;
    public const int AUI_LABEL_CENTER = 1;
    public const int AUI_LABEL_RIGHT = 2;
    public const int AUI_LABEL_ELLIPSIS = 4;
    public const int AUI_WL_NONE = 0;
    public const int AUI_WL_EXT = 1;
    public const int AUI_WL_KDE = 2;
    public const int AUI_ACTION_KEY = 1;
    public const int AUI_ACTION_BUTTON = 2;
    public const int AUI_ACTION_MENU = 3;
    public const int AUI_ACTION_FOCUS = 4;
    public const int AUI_ACTION_CAPTURE_LOST = 5;
    public const int AUI_ACTION_RESET = 6;
    public const int AUI_ACTION_RELEASE = 0;
    public const int AUI_ACTION_PRESS = 1;
    public const int AUI_ACTION_REPEAT = 2;
    public const int AUI_MOD_SHIFT = 1;
    public const int AUI_MOD_CTRL = 2;
    public const int AUI_MOD_ALT = 4;
    public const int AUI_MOD_META = 8;
    public const int AUI_BIND_REPEAT = 1;
    public const int AUI_BIND_DISABLED = 2;
    public const int AUI_TOUCH_INVALID = -1;
    public const int AUI_TOUCH_NONE = 0;
    public const int AUI_TOUCH_DOWN = 1;
    public const int AUI_TOUCH_MOVE = 2;
    public const int AUI_TOUCH_UP = 3;
    public const int AUI_TOUCH_CANCEL = 4;
    public const int AUI_TOUCH_CANCEL_ALL = 5;
    public const int AUI_TOUCH_TIMER = 6;
    public const int AUI_TOUCH_DRAG = 7;
    public const int AUI_TOUCH_TAP = 8;
    public const int AUI_TOUCH_END = 9;
    public const int AUI_TOUCH_HELD = 10;
    public const int AUI_INDEX_UTF8 = 0;
    public const int AUI_INDEX_UTF16 = 1;
    public const int AUI_INDEX_SCALAR = 2;
    public const int AUI_INDEX_GRAPHEME = 3;
    public const int AUI_TX_PREEDIT = 1;
    public const int AUI_TX_COMMIT = 2;
    public const int AUI_TX_SELECT = 3;
    public const int AUI_TX_CANCEL = 4;
    public const int AUI_TX_PASTE = 5;
    public const int AUI_TX_STALE = -1;
    public const int AUI_TX_REJECT = 0;
    public const int AUI_TX_OK = 1;
    public const int AUI_GEOM_MEASURE = 1;
    public const int AUI_GEOM_HIT = 2;
    public const int AUI_GEOM_CARET = 3;
    public const int AUI_GEOM_SELECTION = 4;
    public const int AUI_ROLE_BUTTON = 1;
    public const int AUI_ROLE_FIELD = 2;
    public const int AUI_ROLE_TOGGLE = 3;
    public const int AUI_ROLE_PROGRESS = 4;
    public const int AUI_ROLE_MENU = 5;
    public const int AUI_ROLE_LIST = 6;
    public const int AUI_ROLE_ITEM = 7;
    public const int AUI_ROLE_LABEL = 8;
    public const int AUI_SEM_PROTECTED = 1;
    public const int AUI_SEM_DISABLED = 2;
    public const int AUI_SEM_FOCUSED = 4;
    public const int AUI_SEM_CHECKED = 8;
    public const int AUI_SEM_HIDDEN = 16;
    public const int AUI_FIELD_FOCUS = 1;
    public const int AUI_FIELD_BLUR = 2;
    public const int AUI_FIELD_DOWN = 3;
    public const int AUI_FIELD_DRAG = 4;
    public const int AUI_FIELD_UP = 5;
    public const int AUI_FIELD_KEY = 6;
    public const int AUI_FIELD_CHANGE = 7;
    public const int AUI_FIELD_DISPLAY = 8;
    public const int AUI_FIELD_LAYOUT = 9;
    public const int AUI_FIELD_SHIFT = 1;
    public const int AUI_FIELD_SHORTCUT = 2;
    public const int AUI_FIELD_STALE = -1;
    public const int AUI_FIELD_IGNORED = 0;
    public const int AUI_FIELD_OK = 1;
    public const int AUI_FIELD_CHANGED = 2;
    public const int AUI_FIELD_COPY = 3;
    public const int AUI_FIELD_CUT = 4;
    public const int AUI_FIELD_PASTE = 5;
    public const int AUI_FIELD_UNDO = 6;
    public const int AUI_FIELD_REDO = 7;
    public const int AUI_HISTORY_BEGIN = 1;
    public const int AUI_HISTORY_END = 2;
    public const int AUI_HISTORY_UNDO = 3;
    public const int AUI_HISTORY_REDO = 4;
    public const int AUI_MENU_HOVER = -6;
    public const int AUI_MENU_TAP = -7;
    public const int AUI_MENU_BLUR = -8;
    public const int AUI_MENU_LAYOUT = -9;
    public const int AUI_MENU_HANDLED = -1;
    public const int AUI_MENU_CLOSED = -2;
    public const int AUI_WRAP_AVOID = 0;
    public const int AUI_WRAP_ALLOW = 1;
    public const int AUI_WRAP_FORCE = 2;
    public const int AUI_MULTI_WRAP = 1;
    public const int AUI_MULTI_CHANGE = 2;
    public const int AUI_MULTI_UNDO = 3;
    public const int AUI_MULTI_REDO = 4;
    public const int AUI_MULTI_SELECTION = 5;
    public const int AUI_MULTI_CARET = 6;
    public const int AUI_MULTI_HIT = 7;
    public const int AUI_MULTI_UP = 8;
    public const int AUI_MULTI_DOWN = 9;
    public const int AUI_WIN_FRAME = 21;
    public const int AUI_WAIT_READ = 1;
    public const int AUI_WAIT_WRITE = 4;
    public const int AUI_WAIT_ERROR = 8;
    public const int AUI_WAIT_HANGUP = 16;
    public const int AUI_WAIT_INVALID = 32;
    public const int AUI_WAIT_TIMER = 65536;
    public const int AUI_WAIT_WINDOW = 131072;
    public const int AUI_WAIT_MAX = 16;
    public const int AUI_DECOR_QUERY = -1;
    public const int AUI_DECOR_AUTO = 0;
    public const int AUI_DECOR_CLIENT = 1;
    public const int AUI_DECOR_HANDOFF = 2;
    public const int AUI_DECOR_DRAW = 1;
    public const int AUI_DECOR_SERVER = 2;
    public const int AUI_DECOR_MAXIMIZED = 4;
    public const int AUI_DECOR_FULLSCREEN = 8;
    public const int AUI_DECOR_ACTIVE = 16;
    public const int AUI_DECOR_PROTOCOL = 32;
    public const int AUI_DECOR_WAITING = 64;
    public const int AUI_ANDROID_CREATE = 1;
    public const int AUI_ANDROID_START = 2;
    public const int AUI_ANDROID_RESUME = 3;
    public const int AUI_ANDROID_SAVE = 4;
    public const int AUI_ANDROID_PAUSE = 5;
    public const int AUI_ANDROID_STOP = 6;
    public const int AUI_ANDROID_DESTROY = 7;
    public const int AUI_ANDROID_FOCUS = 8;
    public const int AUI_ANDROID_BLUR = 9;
    public const int AUI_ANDROID_WINDOW = 10;
    public const int AUI_ANDROID_WINDOW_LOST = 11;
    public const int AUI_ANDROID_DRAW = 12;
    public const int AUI_ANDROID_CONTENT = 13;
    public const int AUI_ANDROID_CONFIG = 14;
    public const int AUI_ANDROID_LOW_MEMORY = 15;
    public const int AUI_ANDROID_TOUCH = 16;
    public const int AUI_ANDROID_BACK = 17;
    public const int AUI_ANDROID_HANDLED = 1;
    public const int AUI_ANDROID_REDRAW = 2;
    public const int AUI_IOS_LAYOUT = 1;
    public const int AUI_IOS_DRAW = 2;
    public const int AUI_IOS_TOUCH = 3;
    public const int AUI_IOS_ACTIVE = 4;
    public const int AUI_IOS_INACTIVE = 5;
    public const int AUI_IOS_BACKGROUND = 6;
    public const int AUI_IOS_FOREGROUND = 7;
    public const int AUI_IOS_LOW_MEMORY = 8;
    public const int AUI_IOS_TEXT = 9;
    public const int AUI_PORTAL_ERROR = -1;
    public const int AUI_PORTAL_WAIT = 0;
    public const int AUI_PORTAL_OK = 1;
    public const int AUI_PORTAL_CANCELLED = 2;
    public const int AUI_ATSPI_FOCUS = 101;
    public const int AUI_ATSPI_ACTIVATE = 102;
    public const int AUI_ATSPI_SET_TEXT = 103;
    public const int AUI_ATSPI_SELECT = 104;
    public const int AUI_ATSPI_INSERT = 105;
    public const int AUI_ATSPI_DELETE = 106;
    public const int AUI_TREE_READ = 1;
    public const int AUI_TREE_WRITE = 2;
    public const int AUI_TREE_PERSISTABLE = 64;
    public const int AUI_TREE_ERROR = -1;
    public const int AUI_TREE_IDLE = 0;
    public const int AUI_TREE_PENDING = 1;
    public const int AUI_TREE_READY = 2;
    public const int AUI_TREE_CANCELLED = 3;
    public const int AUI_ANDROID_ACCESS_ACTION = 18;
    public const int AUI_ACCESS_FOCUS = 1;
    public const int AUI_ACCESS_CLEAR_FOCUS = 2;
    public const int AUI_ACCESS_CLICK = 16;
    public const int AUI_IOS_PICK_FILE = 1;
    public const int AUI_IOS_PICK_FOLDER = 2;
    public const int AUI_IOS_PICK_RESULT = 100;
    public const int AUI_IOS_PICK_INVALID = -2;
    public const int AUI_IOS_PICK_DENIED = -1;
    public const int AUI_IOS_PICK_CANCELLED = 0;
    public const int AUI_IOS_PICK_GRANTED = 1;
    public const int AUI_IOS_ACCESS_ACTIVATE = 101;
    public const int AUI_IOS_ACCESS_FOCUS = 102;
    [DllImport("aui", CallingConvention = CallingConvention.Cdecl, ExactSpelling = true)]
    public static extern AuiManifest* aui_manifest();
    [DllImport("aui", CallingConvention = CallingConvention.Cdecl, ExactSpelling = true)]
    public static extern int aui_bitmap_text(AuiSurface* p0, AuiRect* p1, byte* p2, AuiBitmapFont* p3);
    [DllImport("aui", CallingConvention = CallingConvention.Cdecl, ExactSpelling = true)]
    public static extern void aui_round(AuiSurface* p0, AuiRect* p1, int p2, uint p3);
    [DllImport("aui", CallingConvention = CallingConvention.Cdecl, ExactSpelling = true)]
    public static extern void aui_blur(uint* p0, uint* p1, int p2, int p3, int p4);
    [DllImport("aui", CallingConvention = CallingConvention.Cdecl, ExactSpelling = true)]
    public static extern int aui_glass(AuiSurface* p0, AuiRect* p1, int p2, int p3, uint p4, uint* p5, uint* p6);
    [DllImport("aui", CallingConvention = CallingConvention.Cdecl, ExactSpelling = true)]
    public static extern int aui_event(AuiInput* p0, AuiControl* p1, int p2, AuiEvent* p3);
    [DllImport("aui", CallingConvention = CallingConvention.Cdecl, ExactSpelling = true)]
    public static extern AuiTheme* aui_theme();
    [DllImport("aui", CallingConvention = CallingConvention.Cdecl, ExactSpelling = true)]
    public static extern void aui_paint(AuiSurface* p0, AuiControl* p1, AuiTheme* p2, int p3);
    [DllImport("aui", CallingConvention = CallingConvention.Cdecl, ExactSpelling = true)]
    public static extern void aui_paint_dpi(AuiSurface* p0, AuiControl* p1, AuiTheme* p2, int p3, int p4);
    [DllImport("aui", CallingConvention = CallingConvention.Cdecl, ExactSpelling = true)]
    public static extern int aui_event_dpi(AuiInput* p0, AuiControl* p1, int p2, AuiEvent* p3, int p4);
    [DllImport("aui", CallingConvention = CallingConvention.Cdecl, ExactSpelling = true)]
    public static extern int aui_animate(AuiMotion* p0, int p1, uint p2, uint p3);
    [DllImport("aui", CallingConvention = CallingConvention.Cdecl, ExactSpelling = true)]
    public static extern void aui_crossfade(uint* p0, uint* p1, int p2, int p3);
    [DllImport("aui", CallingConvention = CallingConvention.Cdecl, ExactSpelling = true)]
    public static extern void aui_matte(uint* p0, uint* p1, int p2);
    [DllImport("aui", CallingConvention = CallingConvention.Cdecl, ExactSpelling = true)]
    public static extern int aui_edit_init(AuiEdit* p0, byte* p1, int p2);
    [DllImport("aui", CallingConvention = CallingConvention.Cdecl, ExactSpelling = true)]
    public static extern int aui_edit_insert(AuiEdit* p0, byte* p1);
    [DllImport("aui", CallingConvention = CallingConvention.Cdecl, ExactSpelling = true)]
    public static extern int aui_edit_apply_ime(AuiEdit* p0, int p1, int p2, byte* p3);
    [DllImport("aui", CallingConvention = CallingConvention.Cdecl, ExactSpelling = true)]
    public static extern int aui_edit_insert_lines(AuiEdit* p0, byte* p1);
    [DllImport("aui", CallingConvention = CallingConvention.Cdecl, ExactSpelling = true)]
    public static extern void aui_edit_line_key(AuiEdit* p0, int p1, int p2);
    [DllImport("aui", CallingConvention = CallingConvention.Cdecl, ExactSpelling = true)]
    public static extern void aui_edit_move(AuiEdit* p0, int p1, int p2);
    [DllImport("aui", CallingConvention = CallingConvention.Cdecl, ExactSpelling = true)]
    public static extern void aui_edit_key(AuiEdit* p0, int p1, int p2);
    [DllImport("aui", CallingConvention = CallingConvention.Cdecl, ExactSpelling = true)]
    public static extern void aui_edit_reveal(AuiEdit* p0, int p1, int p2);
    [DllImport("aui", CallingConvention = CallingConvention.Cdecl, ExactSpelling = true)]
    public static extern void aui_edit_paint(AuiSurface* p0, AuiRect* p1, AuiRect* p2, AuiEdit* p3, int p4, int p5, int p6, int p7, AuiTheme* p8);
    [DllImport("aui", CallingConvention = CallingConvention.Cdecl, ExactSpelling = true)]
    public static extern void aui_scroll_range(AuiScroll* p0, int p1, int p2);
    [DllImport("aui", CallingConvention = CallingConvention.Cdecl, ExactSpelling = true)]
    public static extern void aui_scroll_by(AuiScroll* p0, int p1);
    [DllImport("aui", CallingConvention = CallingConvention.Cdecl, ExactSpelling = true)]
    public static extern void aui_scroll_thumb(AuiScroll* p0, AuiRect* p1, AuiRect* p2);
    [DllImport("aui", CallingConvention = CallingConvention.Cdecl, ExactSpelling = true)]
    public static extern int aui_scroll_pointer(AuiScroll* p0, AuiRect* p1, int p2, int p3, int p4);
    [DllImport("aui", CallingConvention = CallingConvention.Cdecl, ExactSpelling = true)]
    public static extern void aui_scroll_paint(AuiSurface* p0, AuiScroll* p1, AuiRect* p2, AuiTheme* p3);
    [DllImport("aui", CallingConvention = CallingConvention.Cdecl, ExactSpelling = true)]
    public static extern int aui_hscroll_pointer(AuiScroll* p0, AuiRect* p1, int p2, int p3, int p4);
    [DllImport("aui", CallingConvention = CallingConvention.Cdecl, ExactSpelling = true)]
    public static extern void aui_hscroll_paint(AuiSurface* p0, AuiScroll* p1, AuiRect* p2, AuiTheme* p3);
    [DllImport("aui", CallingConvention = CallingConvention.Cdecl, ExactSpelling = true)]
    public static extern int aui_box(AuiBox* p0, AuiSlot* p1, int p2);
    [DllImport("aui", CallingConvention = CallingConvention.Cdecl, ExactSpelling = true)]
    public static extern int aui_grid_cell(AuiGrid* p0, int p1, AuiRect* p2);
    [DllImport("aui", CallingConvention = CallingConvention.Cdecl, ExactSpelling = true)]
    public static extern int aui_focus_next(ulong p0, int p1, int p2);
    [DllImport("aui", CallingConvention = CallingConvention.Cdecl, ExactSpelling = true)]
    public static extern int aui_hit(AuiRect* p0, int p1, int p2, int p3);
    [DllImport("aui", CallingConvention = CallingConvention.Cdecl, ExactSpelling = true)]
    public static extern int aui_frame_hit(AuiFrame* p0, int p1, int p2);
    [DllImport("aui", CallingConvention = CallingConvention.Cdecl, ExactSpelling = true)]
    public static extern int aui_caption_layout(AuiCaption* p0, AuiRect* p1);
    [DllImport("aui", CallingConvention = CallingConvention.Cdecl, ExactSpelling = true)]
    public static extern void aui_caption_icon(AuiSurface* p0, AuiRect* p1, int p2, uint p3);
    [DllImport("aui", CallingConvention = CallingConvention.Cdecl, ExactSpelling = true)]
    public static extern int aui_viewport(AuiScroll* p0, int p1, int p2, int p3);
    [DllImport("aui", CallingConvention = CallingConvention.Cdecl, ExactSpelling = true)]
    public static extern int aui_step(int* p0, int p1, int p2, int p3);
    [DllImport("aui", CallingConvention = CallingConvention.Cdecl, ExactSpelling = true)]
    public static extern int aui_select(AuiSelect* p0, ulong p1, int p2);
    [DllImport("aui", CallingConvention = CallingConvention.Cdecl, ExactSpelling = true)]
    public static extern int aui_popup(AuiRect* p0, AuiRect* p1, AuiRect* p2, int p3);
    [DllImport("aui", CallingConvention = CallingConvention.Cdecl, ExactSpelling = true)]
    public static extern int aui_align(AuiRect* p0, AuiRect* p1, int p2, int p3);
    [DllImport("aui", CallingConvention = CallingConvention.Cdecl, ExactSpelling = true)]
    public static extern void aui_progress(AuiSurface* p0, AuiRect* p1, int p2, AuiTheme* p3);
    [DllImport("aui", CallingConvention = CallingConvention.Cdecl, ExactSpelling = true)]
    public static extern int aui_dispatch(AuiRoute* p0, AuiNode* p1, int p2, AuiMessage* p3);
    [DllImport("aui", CallingConvention = CallingConvention.Cdecl, ExactSpelling = true)]
    public static extern IntPtr aui_window_create(byte* p0, byte* p1, int p2, int p3);
    [DllImport("aui", CallingConvention = CallingConvention.Cdecl, ExactSpelling = true)]
    public static extern void aui_window_destroy(IntPtr p0);
    [DllImport("aui", CallingConvention = CallingConvention.Cdecl, ExactSpelling = true)]
    public static extern int aui_window_poll(IntPtr p0, AuiWindowEvent* p1, int p2);
    [DllImport("aui", CallingConvention = CallingConvention.Cdecl, ExactSpelling = true)]
    public static extern IntPtr aui_window_payload(IntPtr p0, int* p1);
    [DllImport("aui", CallingConvention = CallingConvention.Cdecl, ExactSpelling = true)]
    public static extern int aui_ime_focus(IntPtr p0, AuiImeState* p1);
    [DllImport("aui", CallingConvention = CallingConvention.Cdecl, ExactSpelling = true)]
    public static extern int aui_clipboard_set(IntPtr p0, byte* p1, uint p2);
    [DllImport("aui", CallingConvention = CallingConvention.Cdecl, ExactSpelling = true)]
    public static extern int aui_clipboard_request(IntPtr p0);
    [DllImport("aui", CallingConvention = CallingConvention.Cdecl, ExactSpelling = true)]
    public static extern int aui_drag_target(IntPtr p0, int p1);
    [DllImport("aui", CallingConvention = CallingConvention.Cdecl, ExactSpelling = true)]
    public static extern int aui_drag_start(IntPtr p0, int p1, byte* p2, uint p3);
    [DllImport("aui", CallingConvention = CallingConvention.Cdecl, ExactSpelling = true)]
    public static extern int aui_window_begin(IntPtr p0, AuiSurface* p1);
    [DllImport("aui", CallingConvention = CallingConvention.Cdecl, ExactSpelling = true)]
    public static extern int aui_window_present(IntPtr p0);
    [DllImport("aui", CallingConvention = CallingConvention.Cdecl, ExactSpelling = true)]
    public static extern int aui_window_action(IntPtr p0, int p1, int p2);
    [DllImport("aui", CallingConvention = CallingConvention.Cdecl, ExactSpelling = true)]
    public static extern int aui_window_scale(IntPtr p0);
    [DllImport("aui", CallingConvention = CallingConvention.Cdecl, ExactSpelling = true)]
    public static extern int aui_text_measure(byte* p0, AuiFont* p1, AuiRect* p2);
    [DllImport("aui", CallingConvention = CallingConvention.Cdecl, ExactSpelling = true)]
    public static extern int aui_label(AuiSurface* p0, AuiRect* p1, byte* p2, AuiFont* p3);
    [DllImport("aui", CallingConvention = CallingConvention.Cdecl, ExactSpelling = true)]
    public static extern void aui_wl_clear(AuiWaylandBlur* p0);
    [DllImport("aui", CallingConvention = CallingConvention.Cdecl, ExactSpelling = true)]
    public static extern void aui_wl_capabilities(IntPtr p0, IntPtr p1, uint p2);
    [DllImport("aui", CallingConvention = CallingConvention.Cdecl, ExactSpelling = true)]
    public static extern void aui_wl_global(AuiWaylandBlur* p0, IntPtr p1, uint p2, byte* p3, uint p4);
    [DllImport("aui", CallingConvention = CallingConvention.Cdecl, ExactSpelling = true)]
    public static extern void aui_wl_remove(AuiWaylandBlur* p0, uint p1);
    [DllImport("aui", CallingConvention = CallingConvention.Cdecl, ExactSpelling = true)]
    public static extern int aui_wl_available(AuiWaylandBlur* p0);
    [DllImport("aui", CallingConvention = CallingConvention.Cdecl, ExactSpelling = true)]
    public static extern int aui_wl_apply(AuiWaylandBlur* p0, IntPtr p1, IntPtr p2, int p3, int p4, int p5);
    [DllImport("aui", CallingConvention = CallingConvention.Cdecl, ExactSpelling = true)]
    public static extern void aui_wl_dispose(AuiWaylandBlur* p0);
    [DllImport("aui", CallingConvention = CallingConvention.Cdecl, ExactSpelling = true)]
    public static extern IntPtr aui_x11_argb_visual(IntPtr p0, int p1);
    [DllImport("aui", CallingConvention = CallingConvention.Cdecl, ExactSpelling = true)]
    public static extern int aui_x11_composited(IntPtr p0, int p1);
    [DllImport("aui", CallingConvention = CallingConvention.Cdecl, ExactSpelling = true)]
    public static extern int aui_x11_blur_available(IntPtr p0, int p1);
    [DllImport("aui", CallingConvention = CallingConvention.Cdecl, ExactSpelling = true)]
    public static extern void aui_x11_set_blur(IntPtr p0, ulong p1, int p2, int p3, uint p4, uint p5);
    [DllImport("aui", CallingConvention = CallingConvention.Cdecl, ExactSpelling = true)]
    public static extern int aui_win32_can_blur();
    [DllImport("aui", CallingConvention = CallingConvention.Cdecl, ExactSpelling = true)]
    public static extern int aui_win32_backdrop(IntPtr p0, int p1);
    [DllImport("aui", CallingConvention = CallingConvention.Cdecl, ExactSpelling = true)]
    public static extern int aui_action_match(AuiActionEvent* p0, AuiActionBinding* p1, int p2);
    [DllImport("aui", CallingConvention = CallingConvention.Cdecl, ExactSpelling = true)]
    public static extern int aui_focus_route(AuiRoute* p0, AuiNode* p1, int p2, AuiActionEvent* p3);
    [DllImport("aui", CallingConvention = CallingConvention.Cdecl, ExactSpelling = true)]
    public static extern int aui_touch(AuiContact* p0, int p1, AuiTouchEvent* p2, AuiTouchResult* p3);
    [DllImport("aui", CallingConvention = CallingConvention.Cdecl, ExactSpelling = true)]
    public static extern int aui_gesture_scroll(AuiScroll* p0, AuiTouchResult* p1, int p2);
    [DllImport("aui", CallingConvention = CallingConvention.Cdecl, ExactSpelling = true)]
    public static extern int aui_long_press(AuiContact* p0, int p1, AuiTouchEvent* p2, uint p3);
    [DllImport("aui", CallingConvention = CallingConvention.Cdecl, ExactSpelling = true)]
    public static extern int aui_inertia(AuiKinetic* p0, AuiTouchResult* p1, uint p2, int p3);
    [DllImport("aui", CallingConvention = CallingConvention.Cdecl, ExactSpelling = true)]
    public static extern int aui_text_index(AuiTextMap* p0, int p1, int p2, int p3);
    [DllImport("aui", CallingConvention = CallingConvention.Cdecl, ExactSpelling = true)]
    public static extern int aui_transaction(AuiEdit* p0, AuiComposition* p1, AuiChange* p2);
    [DllImport("aui", CallingConvention = CallingConvention.Cdecl, ExactSpelling = true)]
    public static extern int aui_text_geometry(AuiTextCell* p0, int p1, AuiGeometry* p2);
    [DllImport("aui", CallingConvention = CallingConvention.Cdecl, ExactSpelling = true)]
    public static extern int aui_semantic_snapshot(AuiSemantic* p0, AuiSemantic* p1);
    [DllImport("aui", CallingConvention = CallingConvention.Cdecl, ExactSpelling = true)]
    public static extern int aui_field(AuiField* p0, AuiFieldEvent* p1, AuiFieldView* p2);
    [DllImport("aui", CallingConvention = CallingConvention.Cdecl, ExactSpelling = true)]
    public static extern int aui_history(AuiHistory* p0, AuiEdit* p1, AuiComposition* p2, int p3);
    [DllImport("aui", CallingConvention = CallingConvention.Cdecl, ExactSpelling = true)]
    public static extern int aui_flex(AuiFlex* p0, AuiFlexItem* p1, int p2);
    [DllImport("aui", CallingConvention = CallingConvention.Cdecl, ExactSpelling = true)]
    public static extern int aui_menu(AuiMenu* p0, AuiMenuSpec* p1, AuiMenuEvent* p2, int* p3);
    [DllImport("aui", CallingConvention = CallingConvention.Cdecl, ExactSpelling = true)]
    public static extern int aui_virtual_list(AuiVirtualList* p0, AuiVirtualSource* p1);
    [DllImport("aui", CallingConvention = CallingConvention.Cdecl, ExactSpelling = true)]
    public static extern int aui_soft_wrap(AuiTextCell* p0, int p1, int* p2, AuiSoftWrap* p3);
    [DllImport("aui", CallingConvention = CallingConvention.Cdecl, ExactSpelling = true)]
    public static extern int aui_multi_edit(AuiMultiEdit* p0, AuiMultiEvent* p1);
    [DllImport("aui", CallingConvention = CallingConvention.Cdecl, ExactSpelling = true)]
    public static extern int aui_pango_geometry(IntPtr p0, AuiTextCell* p1, int p2, int p3);
    [DllImport("aui", CallingConvention = CallingConvention.Cdecl, ExactSpelling = true)]
    public static extern int aui_damage(AuiDamage* p0, int p1, int p2, int p3, AuiRect* p4, AuiRect* p5);
    [DllImport("aui", CallingConvention = CallingConvention.Cdecl, ExactSpelling = true)]
    public static extern int aui_window_slot(IntPtr p0);
    [DllImport("aui", CallingConvention = CallingConvention.Cdecl, ExactSpelling = true)]
    public static extern int aui_window_frame(IntPtr p0, AuiRect* p1);
    [DllImport("aui", CallingConvention = CallingConvention.Cdecl, ExactSpelling = true)]
    public static extern ulong aui_wait_now();
    [DllImport("aui", CallingConvention = CallingConvention.Cdecl, ExactSpelling = true)]
    public static extern int aui_wait(AuiWaitSource* p0, int p1, int p2);
    [DllImport("aui", CallingConvention = CallingConvention.Cdecl, ExactSpelling = true)]
    public static extern int aui_wake_open();
    [DllImport("aui", CallingConvention = CallingConvention.Cdecl, ExactSpelling = true)]
    public static extern int aui_wake_signal(int p0);
    [DllImport("aui", CallingConvention = CallingConvention.Cdecl, ExactSpelling = true)]
    public static extern int aui_wake_take(int p0);
    [DllImport("aui", CallingConvention = CallingConvention.Cdecl, ExactSpelling = true)]
    public static extern int aui_wake_close(int p0);
    [DllImport("aui", CallingConvention = CallingConvention.Cdecl, ExactSpelling = true)]
    public static extern IntPtr aui_window_child(IntPtr p0, byte* p1, byte* p2, int p3, int p4);
    [DllImport("aui", CallingConvention = CallingConvention.Cdecl, ExactSpelling = true)]
    public static extern IntPtr aui_window_parent(IntPtr p0);
    [DllImport("aui", CallingConvention = CallingConvention.Cdecl, ExactSpelling = true)]
    public static extern IntPtr aui_window_popup(IntPtr p0, AuiRect* p1, int p2, int p3);
    [DllImport("aui", CallingConvention = CallingConvention.Cdecl, ExactSpelling = true)]
    public static extern int aui_window_decoration(IntPtr p0, int p1);
    [DllImport("aui", CallingConvention = CallingConvention.Cdecl, ExactSpelling = true)]
    public static extern IntPtr aui_android_data(IntPtr p0);
    [DllImport("aui", CallingConvention = CallingConvention.Cdecl, ExactSpelling = true)]
    public static extern void aui_android_set_data(IntPtr p0, IntPtr p1);
    [DllImport("aui", CallingConvention = CallingConvention.Cdecl, ExactSpelling = true)]
    public static extern int aui_android_draw(IntPtr p0);
    [DllImport("aui", CallingConvention = CallingConvention.Cdecl, ExactSpelling = true)]
    public static extern IntPtr aui_android_ime_open(IntPtr p0, AuiRect* p1, byte* p2);
    [DllImport("aui", CallingConvention = CallingConvention.Cdecl, ExactSpelling = true)]
    public static extern int aui_android_ime_layout(IntPtr p0, IntPtr p1, AuiRect* p2);
    [DllImport("aui", CallingConvention = CallingConvention.Cdecl, ExactSpelling = true)]
    public static extern int aui_android_ime_focus(IntPtr p0, IntPtr p1, int p2);
    [DllImport("aui", CallingConvention = CallingConvention.Cdecl, ExactSpelling = true)]
    public static extern int aui_android_ime_read(IntPtr p0, IntPtr p1, byte* p2, int p3, AuiAndroidImeRange* p4);
    [DllImport("aui", CallingConvention = CallingConvention.Cdecl, ExactSpelling = true)]
    public static extern int aui_android_ime_close(IntPtr p0, IntPtr p1);
    [DllImport("aui", CallingConvention = CallingConvention.Cdecl, ExactSpelling = true)]
    public static extern int aui_android_label(IntPtr p0, AuiSurface* p1, AuiRect* p2, byte* p3, AuiFont* p4);
    [DllImport("aui", CallingConvention = CallingConvention.Cdecl, ExactSpelling = true)]
    public static extern IntPtr aui_ios_create(IntPtr p0, IntPtr p1);
    [DllImport("aui", CallingConvention = CallingConvention.Cdecl, ExactSpelling = true)]
    public static extern void aui_ios_destroy(IntPtr p0);
    [DllImport("aui", CallingConvention = CallingConvention.Cdecl, ExactSpelling = true)]
    public static extern int aui_ios_redraw(IntPtr p0);
    [DllImport("aui", CallingConvention = CallingConvention.Cdecl, ExactSpelling = true)]
    public static extern IntPtr aui_ios_text_create(IntPtr p0, AuiRect* p1);
    [DllImport("aui", CallingConvention = CallingConvention.Cdecl, ExactSpelling = true)]
    public static extern int aui_ios_text_frame(IntPtr p0, AuiRect* p1);
    [DllImport("aui", CallingConvention = CallingConvention.Cdecl, ExactSpelling = true)]
    public static extern int aui_ios_text_set(IntPtr p0, byte* p1, int p2, int p3);
    [DllImport("aui", CallingConvention = CallingConvention.Cdecl, ExactSpelling = true)]
    public static extern int aui_ios_text_read(IntPtr p0, byte* p1, int p2, AuiIosText* p3);
    [DllImport("aui", CallingConvention = CallingConvention.Cdecl, ExactSpelling = true)]
    public static extern int aui_ios_text_focus(IntPtr p0, int p1);
    [DllImport("aui", CallingConvention = CallingConvention.Cdecl, ExactSpelling = true)]
    public static extern void aui_ios_text_destroy(IntPtr p0);
    [DllImport("aui", CallingConvention = CallingConvention.Cdecl, ExactSpelling = true)]
    public static extern IntPtr aui_portal_choose(byte* p0, byte* p1, int p2);
    [DllImport("aui", CallingConvention = CallingConvention.Cdecl, ExactSpelling = true)]
    public static extern byte* aui_portal_uri(IntPtr p0);
    [DllImport("aui", CallingConvention = CallingConvention.Cdecl, ExactSpelling = true)]
    public static extern IntPtr aui_portal_open_uri(byte* p0, byte* p1);
    [DllImport("aui", CallingConvention = CallingConvention.Cdecl, ExactSpelling = true)]
    public static extern int aui_portal_poll(IntPtr p0, AuiPortalWait* p1);
    [DllImport("aui", CallingConvention = CallingConvention.Cdecl, ExactSpelling = true)]
    public static extern void aui_portal_free(IntPtr p0);
    [DllImport("aui", CallingConvention = CallingConvention.Cdecl, ExactSpelling = true)]
    public static extern byte* aui_window_export(IntPtr p0);
    [DllImport("aui", CallingConvention = CallingConvention.Cdecl, ExactSpelling = true)]
    public static extern void aui_window_unexport(IntPtr p0);
    [DllImport("aui", CallingConvention = CallingConvention.Cdecl, ExactSpelling = true)]
    public static extern IntPtr aui_atspi_open(byte* p0, byte* p1, AuiSemantic* p2, int p3, IntPtr p4, IntPtr p5);
    [DllImport("aui", CallingConvention = CallingConvention.Cdecl, ExactSpelling = true)]
    public static extern byte* aui_atspi_name(IntPtr p0);
    [DllImport("aui", CallingConvention = CallingConvention.Cdecl, ExactSpelling = true)]
    public static extern int aui_atspi_update(IntPtr p0, AuiSemantic* p1);
    [DllImport("aui", CallingConvention = CallingConvention.Cdecl, ExactSpelling = true)]
    public static extern int aui_atspi_dispatch(IntPtr p0, int p1);
    [DllImport("aui", CallingConvention = CallingConvention.Cdecl, ExactSpelling = true)]
    public static extern void aui_atspi_close(IntPtr p0);
    [DllImport("aui", CallingConvention = CallingConvention.Cdecl, ExactSpelling = true)]
    public static extern IntPtr aui_atspi_context(IntPtr p0);
    [DllImport("aui", CallingConvention = CallingConvention.Cdecl, ExactSpelling = true)]
    public static extern int aui_android_tree_open(IntPtr p0, int p1);
    [DllImport("aui", CallingConvention = CallingConvention.Cdecl, ExactSpelling = true)]
    public static extern int aui_android_tree_result(IntPtr p0, AuiAndroidTree* p1);
    [DllImport("aui", CallingConvention = CallingConvention.Cdecl, ExactSpelling = true)]
    public static extern int aui_android_tree_cancel(IntPtr p0);
    [DllImport("aui", CallingConvention = CallingConvention.Cdecl, ExactSpelling = true)]
    public static extern int aui_android_tree_grant(IntPtr p0, byte* p1, int p2, int p3);
    [DllImport("aui", CallingConvention = CallingConvention.Cdecl, ExactSpelling = true)]
    public static extern IntPtr aui_android_access_open(IntPtr p0);
    [DllImport("aui", CallingConvention = CallingConvention.Cdecl, ExactSpelling = true)]
    public static extern int aui_android_access_update(IntPtr p0, IntPtr p1, AuiSemantic* p2, int p3);
    [DllImport("aui", CallingConvention = CallingConvention.Cdecl, ExactSpelling = true)]
    public static extern int aui_android_access_close(IntPtr p0, IntPtr p1);
    [DllImport("aui", CallingConvention = CallingConvention.Cdecl, ExactSpelling = true)]
    public static extern IntPtr aui_ios_picker_open(IntPtr p0, int p1, int p2, IntPtr p3, IntPtr p4);
    [DllImport("aui", CallingConvention = CallingConvention.Cdecl, ExactSpelling = true)]
    public static extern IntPtr aui_ios_picker_url(IntPtr p0);
    [DllImport("aui", CallingConvention = CallingConvention.Cdecl, ExactSpelling = true)]
    public static extern int aui_ios_picker_cancel(IntPtr p0);
    [DllImport("aui", CallingConvention = CallingConvention.Cdecl, ExactSpelling = true)]
    public static extern void aui_ios_picker_close(IntPtr p0);
    [DllImport("aui", CallingConvention = CallingConvention.Cdecl, ExactSpelling = true)]
    public static extern IntPtr aui_ios_access_create(IntPtr p0, IntPtr p1, IntPtr p2);
    [DllImport("aui", CallingConvention = CallingConvention.Cdecl, ExactSpelling = true)]
    public static extern int aui_ios_access_update(IntPtr p0, AuiIosAccessItem* p1, int p2);
    [DllImport("aui", CallingConvention = CallingConvention.Cdecl, ExactSpelling = true)]
    public static extern void aui_ios_access_destroy(IntPtr p0);
}
}
