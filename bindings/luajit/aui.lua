-- Generated from include/ by tools/bindings.py. Edit headers, then regenerate.
local ffi = require("ffi")
assert(ffi.abi("64bit") and ffi.abi("le"), "aUILib requires a little-endian 64-bit process")
ffi.cdef[[
typedef struct {
    int handoff_window_controls;
    int open_window;
    int initial_layout;
    int transparent;
} AuiManifest;
typedef struct {
    uint32_t* pixels;
    int width;
    int height;
    int stride;
} AuiSurface;
typedef struct {
    int x;
    int y;
    int w;
    int h;
} AuiRect;
typedef struct {
    const uint32_t* rows;
    int width;
    int height;
    int first;
    int count;
    int advance;
    uint32_t argb;
} AuiBitmapFont;
typedef struct {
    AuiRect bounds;
    int kind;
    int value;
} AuiControl;
typedef struct {
    int hot;
    int active;
    int focus;
    int down;
} AuiInput;
typedef struct {
    int x;
    int y;
    int down;
    int key;
} AuiEvent;
typedef struct {
    uint32_t accent;
    uint32_t hover;
    uint32_t pressed;
    uint32_t track;
    uint32_t thumb;
    uint32_t focus;
} AuiTheme;
typedef struct {
    int value;
    int start;
    int target;
    uint32_t elapsed;
} AuiMotion;
typedef struct {
    char* text;
    int capacity;
    int length;
    int caret;
    int anchor;
    int offset;
} AuiEdit;
typedef struct {
    int content;
    int page;
    int pos;
    int drag;
    int grab;
} AuiScroll;
typedef struct {
    AuiRect bounds;
    int gap;
    int vertical;
} AuiBox;
typedef struct {
    int minimum;
    int weight;
    AuiRect rect;
} AuiSlot;
typedef struct {
    AuiRect bounds;
    int columns;
    int rows;
    int gap;
} AuiGrid;
typedef struct {
    int width;
    int height;
    int border;
    int dragWidth;
    int dragHeight;
} AuiFrame;
typedef struct {
    int right;
    int top;
    int width;
    int height;
    int toggleWidth;
    int gap;
} AuiCaption;
typedef struct {
    int selected;
    int highlight;
    int open;
} AuiSelect;
typedef struct {
    int type;
    int x;
    int y;
    int value;
    const char* text;
} AuiMessage;
typedef int (*AuiHandler)(void*,int,const AuiMessage*);
typedef struct {
    AuiRect rect;
    int parent;
    int flags;
    AuiHandler handler;
    void * data;
} AuiNode;
typedef struct {
    int hot;
    int capture;
    int focus;
} AuiRoute;
typedef struct {
    int kind;
    int x;
    int y;
    int value;
    uint32_t code;
    uint32_t modifiers;
    uint32_t unicode;
    uint32_t serial;
} AuiWindowEvent;
typedef struct {
    const char* text;
    int caret;
    int anchor;
    int x;
    int y;
    int w;
    int h;
    int id;
    int flags;
} AuiImeState;
typedef struct {
    int id;
    int before;
    int after;
    int begin;
    int end;
    int commit_bytes;
    int preedit_bytes;
    uint32_t serial;
} AuiImeBatch;
typedef struct {
    const char* family;
    int size;
    int weight;
    uint32_t argb;
    int flags;
} AuiFont;
typedef struct {
    void * ext;
    void * kde;
    void * effect;
    void * surface;
    uint32_t ext_id;
    uint32_t kde_id;
    uint32_t capabilities;
    int provider;
    int width;
    int height;
} AuiWaylandBlur;
typedef struct {
    int source;
    int code;
    int state;
    int modifiers;
    uint32_t serial;
    int action;
    int scope;
} AuiActionEvent;
typedef struct {
    int source;
    int code;
    int modifiers;
    int action;
    int flags;
} AuiActionBinding;
typedef struct {
    int state;
    int id;
    int start_x;
    int start_y;
    int x;
    int y;
    uint32_t start_ms;
    uint32_t last_ms;
} AuiContact;
typedef struct {
    int kind;
    int id;
    int x;
    int y;
    uint32_t time_ms;
    int slop;
} AuiTouchEvent;
typedef struct {
    int kind;
    int id;
    int x;
    int y;
    int dx;
    int dy;
    uint32_t time_ms;
    uint32_t elapsed_ms;
} AuiTouchResult;
typedef struct {
    int mode;
    int id;
    int speed;
    int carry;
    uint32_t stamp_ms;
} AuiKinetic;
typedef struct {
    const char* text;
    const int* breaks;
    int count;
    int bytes;
} AuiTextMap;
typedef struct {
    char* preedit;
    uint64_t revision;
    int id;
    int capacity;
    int length;
    int caret;
    int anchor;
} AuiComposition;
typedef struct {
    const char* text;
    uint64_t revision;
    int id;
    int kind;
    int before;
    int after;
    int caret;
    int anchor;
} AuiChange;
typedef struct {
    int left;
    int right;
    AuiRect bounds;
} AuiTextCell;
typedef struct {
    int kind;
    int first;
    int last;
    int capacity;
    AuiRect* rects;
} AuiGeometry;
typedef struct {
    int id;
    int parent;
    int role;
    int flags;
    AuiRect bounds;
    const char* name;
    const char* value;
    int action;
    int caret;
    int anchor;
    int level;
} AuiSemantic;
typedef struct {
    AuiEdit* edit;
    AuiComposition* composition;
    AuiRect inner;
    int focused;
    int dragging;
} AuiField;
typedef struct {
    int kind;
    int x;
    int y;
    int key;
    int modifiers;
    int affinity;
    const AuiChange* change;
} AuiFieldEvent;
typedef struct {
    const AuiTextCell* cells;
    AuiRect* rects;
    char* text;
    int count;
    int capacity;
    int size;
    int bytes;
    AuiRect caret;
    int required;
    int first;
    int last;
    int marked_first;
    int marked_last;
    int visible;
} AuiFieldView;
typedef struct {
    AuiEdit* slots;
    int capacity;
    int next;
    int undo;
    int redo;
    int pending;
    int id;
} AuiHistory;
typedef struct {
    AuiRect bounds;
    int gap;
    int line_gap;
    int vertical;
    int wrap;
} AuiFlex;
typedef struct {
    int minimum;
    int natural;
    int grow;
    int cross;
    int margin_start;
    int margin_end;
    int margin_before;
    int margin_after;
    AuiRect rect;
} AuiFlexItem;
typedef struct {
    AuiSelect choice;
    int saved_focus;
    AuiRect rect;
    int first;
    int visible;
} AuiMenu;
typedef struct {
    AuiRect viewport;
    AuiRect anchor;
    uint64_t enabled;
    int count;
    int row_height;
    int width;
    int gap;
    int focus_id;
} AuiMenuSpec;
typedef struct {
    int kind;
    int x;
    int y;
} AuiMenuEvent;
typedef struct {
    uint64_t anchor_id;
    uint64_t selected_id;
    int offset;
    int follow;
    int first;
    int last;
    int visible_first;
    int visible_last;
    int first_y;
    int selected_index;
} AuiVirtualList;
typedef struct {
    const uint64_t* ids;
    uint64_t first_id;
    int count;
    int row_height;
    int height;
    int delta;
} AuiVirtualSource;
typedef struct {
    int width;
    int line_height;
} AuiSoftWrap;
typedef struct {
    AuiEdit* edit;
    AuiComposition* composition;
    AuiHistory* history;
    AuiTextCell* cells;
    const int* breaks;
    int count;
    AuiSoftWrap wrap;
} AuiMultiEdit;
typedef struct {
    int kind;
    int x;
    int y;
    int extend;
    int affinity;
    int capacity;
    AuiRect* rects;
    const AuiChange* change;
} AuiMultiEvent;
typedef struct {
    int width;
    int height;
    int left0;
    int top0;
    int right0;
    int bottom0;
    int left1;
    int top1;
    int right1;
    int bottom1;
} AuiDamage;
typedef struct {
    void * window;
    uint64_t deadline_ms;
    int fd;
    int events;
    int revents;
    int reserved;
} AuiWaitSource;
typedef struct {
    int left;
    int top;
    int right;
    int bottom;
} AuiAndroidContent;
typedef struct {
    int anchor;
    int caret;
    int composing_start;
    int composing_end;
} AuiAndroidImeRange;
typedef struct {
    int width;
    int height;
    int scale_milli;
    int top;
    int left;
    int bottom;
    int right;
} AuiIosLayout;
typedef struct {
    int bytes;
    int selection_start;
    int selection_length;
    int marked_start;
    int marked_length;
    AuiRect caret;
} AuiIosText;
typedef struct {
    uint64_t deadline_us;
    int fd;
    int events;
} AuiPortalWait;
typedef struct {
    char* uri;
    int capacity;
    int bytes;
    int flags;
} AuiAndroidTree;
typedef struct {
    int id;
    int action;
    int operation;
    int reserved;
} AuiAndroidAction;
typedef struct {
    AuiSemantic semantic;
    void * field;
} AuiIosAccessItem;
enum {
    AUI_LAYOUT_SYSTEM = 0,
    AUI_LAYOUT_FLOATING = 1,
    AUI_LAYOUT_TILED = 2,
    AUI_BUTTON = 1,
    AUI_SWITCH = 2,
    AUI_SLIDER = 3,
    AUI_CHECKBOX = 4,
    AUI_RADIO = 5,
    AUI_TAB = 9,
    AUI_BACKTAB = -9,
    AUI_ENTER = 13,
    AUI_SPACE = 32,
    AUI_LEFT = 37,
    AUI_RIGHT = 39,
    AUI_HOT = 1,
    AUI_PRESSED = 2,
    AUI_FOCUSED = 4,
    AUI_SWITCH_TWEEN = 8,
    AUI_EDIT_LEFT = 1,
    AUI_EDIT_RIGHT = 2,
    AUI_EDIT_HOME = 3,
    AUI_EDIT_END = 4,
    AUI_EDIT_BACKSPACE = 5,
    AUI_EDIT_DELETE = 6,
    AUI_EDIT_ALL = 7,
    AUI_LINE_HOME = 1,
    AUI_LINE_END = 2,
    AUI_LINE_UP = 3,
    AUI_LINE_DOWN = 4,
    AUI_CLIENT = 0,
    AUI_DRAG = 1,
    AUI_NW = 2,
    AUI_N = 3,
    AUI_NE = 4,
    AUI_E = 5,
    AUI_SE = 6,
    AUI_S = 7,
    AUI_SW = 8,
    AUI_W = 9,
    AUI_OPEN = -1,
    AUI_NEXT = -2,
    AUI_PREV = -3,
    AUI_COMMIT = -4,
    AUI_CANCEL = -5,
    AUI_MOVE = 1,
    AUI_DOWN = 2,
    AUI_UP = 3,
    AUI_WHEEL = 4,
    AUI_KEY = 5,
    AUI_TEXT = 6,
    AUI_LOST = 7,
    AUI_DISABLED = 1,
    AUI_HIDDEN = 2,
    AUI_FOCUSABLE = 4,
    AUI_PASS_THROUGH = 8,
    AUI_WIN_RESIZE = 1,
    AUI_WIN_CLOSE = 2,
    AUI_WIN_MOTION = 3,
    AUI_WIN_BUTTON = 4,
    AUI_WIN_WHEEL = 5,
    AUI_WIN_KEY = 6,
    AUI_WIN_BLUR = 7,
    AUI_WIN_LEAVE = 8,
    AUI_WIN_READY = 9,
    AUI_WIN_RESET = 10,
    AUI_WIN_IME = 11,
    AUI_WIN_SELECTION = 12,
    AUI_WIN_PASTE = 13,
    AUI_WIN_DRAG_ENTER = 14,
    AUI_WIN_DRAG_MOTION = 15,
    AUI_WIN_DRAG_LEAVE = 16,
    AUI_WIN_DROP = 17,
    AUI_WIN_DRAG_FINISHED = 18,
    AUI_WIN_DRAG_CANCELLED = 19,
    AUI_WIN_SENT = 20,
    AUI_KEY_RELEASE = 0,
    AUI_KEY_PRESS = 1,
    AUI_KEY_REPEAT = 2,
    AUI_DATA_INVALID = -1,
    AUI_DATA_IO = -2,
    AUI_DATA_TOO_LARGE = -3,
    AUI_DATA_TIMEOUT = -4,
    AUI_DATA_BUSY = -5,
    AUI_DATA_UNAVAILABLE = -6,
    AUI_WIN_MINIMIZE = 1,
    AUI_WIN_MAXIMIZE = 2,
    AUI_WIN_RESTORE = 3,
    AUI_WIN_MOVE = 4,
    AUI_WIN_RESIZE_EDGE = 5,
    AUI_WIN_GLASS = 6,
    AUI_IME_PASSWORD = 1,
    AUI_IME_EXTERNAL = 2,
    AUI_DRAG_TEXT = 1,
    AUI_DRAG_URI = 2,
    AUI_LABEL_CENTER = 1,
    AUI_LABEL_RIGHT = 2,
    AUI_LABEL_ELLIPSIS = 4,
    AUI_WL_NONE = 0,
    AUI_WL_EXT = 1,
    AUI_WL_KDE = 2,
    AUI_ACTION_KEY = 1,
    AUI_ACTION_BUTTON = 2,
    AUI_ACTION_MENU = 3,
    AUI_ACTION_FOCUS = 4,
    AUI_ACTION_CAPTURE_LOST = 5,
    AUI_ACTION_RESET = 6,
    AUI_ACTION_RELEASE = 0,
    AUI_ACTION_PRESS = 1,
    AUI_ACTION_REPEAT = 2,
    AUI_MOD_SHIFT = 1,
    AUI_MOD_CTRL = 2,
    AUI_MOD_ALT = 4,
    AUI_MOD_META = 8,
    AUI_BIND_REPEAT = 1,
    AUI_BIND_DISABLED = 2,
    AUI_TOUCH_INVALID = -1,
    AUI_TOUCH_NONE = 0,
    AUI_TOUCH_DOWN = 1,
    AUI_TOUCH_MOVE = 2,
    AUI_TOUCH_UP = 3,
    AUI_TOUCH_CANCEL = 4,
    AUI_TOUCH_CANCEL_ALL = 5,
    AUI_TOUCH_TIMER = 6,
    AUI_TOUCH_DRAG = 7,
    AUI_TOUCH_TAP = 8,
    AUI_TOUCH_END = 9,
    AUI_TOUCH_HELD = 10,
    AUI_INDEX_UTF8 = 0,
    AUI_INDEX_UTF16 = 1,
    AUI_INDEX_SCALAR = 2,
    AUI_INDEX_GRAPHEME = 3,
    AUI_TX_PREEDIT = 1,
    AUI_TX_COMMIT = 2,
    AUI_TX_SELECT = 3,
    AUI_TX_CANCEL = 4,
    AUI_TX_PASTE = 5,
    AUI_TX_STALE = -1,
    AUI_TX_REJECT = 0,
    AUI_TX_OK = 1,
    AUI_GEOM_MEASURE = 1,
    AUI_GEOM_HIT = 2,
    AUI_GEOM_CARET = 3,
    AUI_GEOM_SELECTION = 4,
    AUI_ROLE_BUTTON = 1,
    AUI_ROLE_FIELD = 2,
    AUI_ROLE_TOGGLE = 3,
    AUI_ROLE_PROGRESS = 4,
    AUI_ROLE_MENU = 5,
    AUI_ROLE_LIST = 6,
    AUI_ROLE_ITEM = 7,
    AUI_ROLE_LABEL = 8,
    AUI_SEM_PROTECTED = 1,
    AUI_SEM_DISABLED = 2,
    AUI_SEM_FOCUSED = 4,
    AUI_SEM_CHECKED = 8,
    AUI_SEM_HIDDEN = 16,
    AUI_FIELD_FOCUS = 1,
    AUI_FIELD_BLUR = 2,
    AUI_FIELD_DOWN = 3,
    AUI_FIELD_DRAG = 4,
    AUI_FIELD_UP = 5,
    AUI_FIELD_KEY = 6,
    AUI_FIELD_CHANGE = 7,
    AUI_FIELD_DISPLAY = 8,
    AUI_FIELD_LAYOUT = 9,
    AUI_FIELD_SHIFT = 1,
    AUI_FIELD_SHORTCUT = 2,
    AUI_FIELD_STALE = -1,
    AUI_FIELD_IGNORED = 0,
    AUI_FIELD_OK = 1,
    AUI_FIELD_CHANGED = 2,
    AUI_FIELD_COPY = 3,
    AUI_FIELD_CUT = 4,
    AUI_FIELD_PASTE = 5,
    AUI_FIELD_UNDO = 6,
    AUI_FIELD_REDO = 7,
    AUI_HISTORY_BEGIN = 1,
    AUI_HISTORY_END = 2,
    AUI_HISTORY_UNDO = 3,
    AUI_HISTORY_REDO = 4,
    AUI_MENU_HOVER = -6,
    AUI_MENU_TAP = -7,
    AUI_MENU_BLUR = -8,
    AUI_MENU_LAYOUT = -9,
    AUI_MENU_HANDLED = -1,
    AUI_MENU_CLOSED = -2,
    AUI_WRAP_AVOID = 0,
    AUI_WRAP_ALLOW = 1,
    AUI_WRAP_FORCE = 2,
    AUI_MULTI_WRAP = 1,
    AUI_MULTI_CHANGE = 2,
    AUI_MULTI_UNDO = 3,
    AUI_MULTI_REDO = 4,
    AUI_MULTI_SELECTION = 5,
    AUI_MULTI_CARET = 6,
    AUI_MULTI_HIT = 7,
    AUI_MULTI_UP = 8,
    AUI_MULTI_DOWN = 9,
    AUI_WIN_FRAME = 21,
    AUI_WAIT_READ = 1,
    AUI_WAIT_WRITE = 4,
    AUI_WAIT_ERROR = 8,
    AUI_WAIT_HANGUP = 16,
    AUI_WAIT_INVALID = 32,
    AUI_WAIT_TIMER = 65536,
    AUI_WAIT_WINDOW = 131072,
    AUI_WAIT_MAX = 16,
    AUI_DECOR_QUERY = -1,
    AUI_DECOR_AUTO = 0,
    AUI_DECOR_CLIENT = 1,
    AUI_DECOR_HANDOFF = 2,
    AUI_DECOR_DRAW = 1,
    AUI_DECOR_SERVER = 2,
    AUI_DECOR_MAXIMIZED = 4,
    AUI_DECOR_FULLSCREEN = 8,
    AUI_DECOR_ACTIVE = 16,
    AUI_DECOR_PROTOCOL = 32,
    AUI_DECOR_WAITING = 64,
    AUI_ANDROID_CREATE = 1,
    AUI_ANDROID_START = 2,
    AUI_ANDROID_RESUME = 3,
    AUI_ANDROID_SAVE = 4,
    AUI_ANDROID_PAUSE = 5,
    AUI_ANDROID_STOP = 6,
    AUI_ANDROID_DESTROY = 7,
    AUI_ANDROID_FOCUS = 8,
    AUI_ANDROID_BLUR = 9,
    AUI_ANDROID_WINDOW = 10,
    AUI_ANDROID_WINDOW_LOST = 11,
    AUI_ANDROID_DRAW = 12,
    AUI_ANDROID_CONTENT = 13,
    AUI_ANDROID_CONFIG = 14,
    AUI_ANDROID_LOW_MEMORY = 15,
    AUI_ANDROID_TOUCH = 16,
    AUI_ANDROID_BACK = 17,
    AUI_ANDROID_HANDLED = 1,
    AUI_ANDROID_REDRAW = 2,
    AUI_IOS_LAYOUT = 1,
    AUI_IOS_DRAW = 2,
    AUI_IOS_TOUCH = 3,
    AUI_IOS_ACTIVE = 4,
    AUI_IOS_INACTIVE = 5,
    AUI_IOS_BACKGROUND = 6,
    AUI_IOS_FOREGROUND = 7,
    AUI_IOS_LOW_MEMORY = 8,
    AUI_IOS_TEXT = 9,
    AUI_PORTAL_ERROR = -1,
    AUI_PORTAL_WAIT = 0,
    AUI_PORTAL_OK = 1,
    AUI_PORTAL_CANCELLED = 2,
    AUI_ATSPI_FOCUS = 101,
    AUI_ATSPI_ACTIVATE = 102,
    AUI_ATSPI_SET_TEXT = 103,
    AUI_ATSPI_SELECT = 104,
    AUI_ATSPI_INSERT = 105,
    AUI_ATSPI_DELETE = 106,
    AUI_TREE_READ = 1,
    AUI_TREE_WRITE = 2,
    AUI_TREE_PERSISTABLE = 64,
    AUI_TREE_ERROR = -1,
    AUI_TREE_IDLE = 0,
    AUI_TREE_PENDING = 1,
    AUI_TREE_READY = 2,
    AUI_TREE_CANCELLED = 3,
    AUI_ANDROID_ACCESS_ACTION = 18,
    AUI_ACCESS_FOCUS = 1,
    AUI_ACCESS_CLEAR_FOCUS = 2,
    AUI_ACCESS_CLICK = 16,
    AUI_IOS_PICK_FILE = 1,
    AUI_IOS_PICK_FOLDER = 2,
    AUI_IOS_PICK_RESULT = 100,
    AUI_IOS_PICK_INVALID = -2,
    AUI_IOS_PICK_DENIED = -1,
    AUI_IOS_PICK_CANCELLED = 0,
    AUI_IOS_PICK_GRANTED = 1,
    AUI_IOS_ACCESS_ACTIVATE = 101,
    AUI_IOS_ACCESS_FOCUS = 102,
};
const AuiManifest* aui_manifest(void);
int aui_bitmap_text(const AuiSurface* p0, const AuiRect* p1, const char* p2, const AuiBitmapFont* p3);
void aui_round(const AuiSurface* p0, const AuiRect* p1, int p2, uint32_t p3);
void aui_blur(uint32_t* p0, uint32_t* p1, int p2, int p3, int p4);
int aui_glass(const AuiSurface* p0, const AuiRect* p1, int p2, int p3, uint32_t p4, uint32_t* p5, uint32_t* p6);
int aui_event(AuiInput* p0, AuiControl* p1, int p2, const AuiEvent* p3);
const AuiTheme* aui_theme(void);
void aui_paint(const AuiSurface* p0, const AuiControl* p1, const AuiTheme* p2, int p3);
void aui_paint_dpi(const AuiSurface* p0, const AuiControl* p1, const AuiTheme* p2, int p3, int p4);
int aui_event_dpi(AuiInput* p0, AuiControl* p1, int p2, const AuiEvent* p3, int p4);
int aui_animate(AuiMotion* p0, int p1, uint32_t p2, uint32_t p3);
void aui_crossfade(uint32_t* p0, const uint32_t* p1, int p2, int p3);
void aui_matte(uint32_t* p0, const uint32_t* p1, int p2);
int aui_edit_init(AuiEdit* p0, char* p1, int p2);
int aui_edit_insert(AuiEdit* p0, const char* p1);
int aui_edit_apply_ime(AuiEdit* p0, int p1, int p2, const char* p3);
int aui_edit_insert_lines(AuiEdit* p0, const char* p1);
void aui_edit_line_key(AuiEdit* p0, int p1, int p2);
void aui_edit_move(AuiEdit* p0, int p1, int p2);
void aui_edit_key(AuiEdit* p0, int p1, int p2);
void aui_edit_reveal(AuiEdit* p0, int p1, int p2);
void aui_edit_paint(const AuiSurface* p0, const AuiRect* p1, const AuiRect* p2, const AuiEdit* p3, int p4, int p5, int p6, int p7, const AuiTheme* p8);
void aui_scroll_range(AuiScroll* p0, int p1, int p2);
void aui_scroll_by(AuiScroll* p0, int p1);
void aui_scroll_thumb(const AuiScroll* p0, const AuiRect* p1, AuiRect* p2);
int aui_scroll_pointer(AuiScroll* p0, const AuiRect* p1, int p2, int p3, int p4);
void aui_scroll_paint(const AuiSurface* p0, const AuiScroll* p1, const AuiRect* p2, const AuiTheme* p3);
int aui_hscroll_pointer(AuiScroll* p0, const AuiRect* p1, int p2, int p3, int p4);
void aui_hscroll_paint(const AuiSurface* p0, const AuiScroll* p1, const AuiRect* p2, const AuiTheme* p3);
int aui_box(const AuiBox* p0, AuiSlot* p1, int p2);
int aui_grid_cell(const AuiGrid* p0, int p1, AuiRect* p2);
int aui_focus_next(uint64_t p0, int p1, int p2);
int aui_hit(const AuiRect* p0, int p1, int p2, int p3);
int aui_frame_hit(const AuiFrame* p0, int p1, int p2);
int aui_caption_layout(const AuiCaption* p0, AuiRect* p1);
void aui_caption_icon(const AuiSurface* p0, const AuiRect* p1, int p2, uint32_t p3);
int aui_viewport(AuiScroll* p0, int p1, int p2, int p3);
int aui_step(int* p0, int p1, int p2, int p3);
int aui_select(AuiSelect* p0, uint64_t p1, int p2);
int aui_popup(const AuiRect* p0, const AuiRect* p1, AuiRect* p2, int p3);
int aui_align(const AuiRect* p0, AuiRect* p1, int p2, int p3);
void aui_progress(const AuiSurface* p0, const AuiRect* p1, int p2, const AuiTheme* p3);
int aui_dispatch(AuiRoute* p0, const AuiNode* p1, int p2, const AuiMessage* p3);
void * aui_window_create(const char* p0, const char* p1, int p2, int p3);
void aui_window_destroy(void * p0);
int aui_window_poll(void * p0, AuiWindowEvent* p1, int p2);
void * aui_window_payload(void * p0, int* p1);
int aui_ime_focus(void * p0, const AuiImeState* p1);
int aui_clipboard_set(void * p0, const char* p1, uint32_t p2);
int aui_clipboard_request(void * p0);
int aui_drag_target(void * p0, int p1);
int aui_drag_start(void * p0, int p1, const char* p2, uint32_t p3);
int aui_window_begin(void * p0, AuiSurface* p1);
int aui_window_present(void * p0);
int aui_window_action(void * p0, int p1, int p2);
int aui_window_scale(void * p0);
int aui_text_measure(const char* p0, const AuiFont* p1, AuiRect* p2);
int aui_label(const AuiSurface* p0, const AuiRect* p1, const char* p2, const AuiFont* p3);
void aui_wl_clear(AuiWaylandBlur* p0);
void aui_wl_capabilities(void * p0, void * p1, uint32_t p2);
void aui_wl_global(AuiWaylandBlur* p0, void * p1, uint32_t p2, const char* p3, uint32_t p4);
void aui_wl_remove(AuiWaylandBlur* p0, uint32_t p1);
int aui_wl_available(const AuiWaylandBlur* p0);
int aui_wl_apply(AuiWaylandBlur* p0, void * p1, void * p2, int p3, int p4, int p5);
void aui_wl_dispose(AuiWaylandBlur* p0);
void * aui_x11_argb_visual(void * p0, int p1);
int aui_x11_composited(void * p0, int p1);
int aui_x11_blur_available(void * p0, int p1);
void aui_x11_set_blur(void * p0, uint64_t p1, int p2, int p3, uint32_t p4, uint32_t p5);
int aui_win32_can_blur(void);
int aui_win32_backdrop(void * p0, int p1);
int aui_action_match(AuiActionEvent* p0, const AuiActionBinding* p1, int p2);
int aui_focus_route(AuiRoute* p0, const AuiNode* p1, int p2, const AuiActionEvent* p3);
int aui_touch(AuiContact* p0, int p1, const AuiTouchEvent* p2, AuiTouchResult* p3);
int aui_gesture_scroll(AuiScroll* p0, const AuiTouchResult* p1, int p2);
int aui_long_press(AuiContact* p0, int p1, const AuiTouchEvent* p2, uint32_t p3);
int aui_inertia(AuiKinetic* p0, const AuiTouchResult* p1, uint32_t p2, int p3);
int aui_text_index(const AuiTextMap* p0, int p1, int p2, int p3);
int aui_transaction(AuiEdit* p0, AuiComposition* p1, const AuiChange* p2);
int aui_text_geometry(const AuiTextCell* p0, int p1, const AuiGeometry* p2);
int aui_semantic_snapshot(const AuiSemantic* p0, AuiSemantic* p1);
int aui_field(AuiField* p0, const AuiFieldEvent* p1, AuiFieldView* p2);
int aui_history(AuiHistory* p0, AuiEdit* p1, AuiComposition* p2, int p3);
int aui_flex(const AuiFlex* p0, AuiFlexItem* p1, int p2);
int aui_menu(AuiMenu* p0, const AuiMenuSpec* p1, const AuiMenuEvent* p2, int* p3);
int aui_virtual_list(AuiVirtualList* p0, const AuiVirtualSource* p1);
int aui_soft_wrap(AuiTextCell* p0, int p1, const int* p2, const AuiSoftWrap* p3);
int aui_multi_edit(AuiMultiEdit* p0, const AuiMultiEvent* p1);
int aui_pango_geometry(void * p0, AuiTextCell* p1, int p2, int p3);
int aui_damage(AuiDamage* p0, int p1, int p2, int p3, const AuiRect* p4, AuiRect* p5);
int aui_window_slot(void * p0);
int aui_window_frame(void * p0, const AuiRect* p1);
uint64_t aui_wait_now(void);
int aui_wait(AuiWaitSource* p0, int p1, int p2);
int aui_wake_open(void);
int aui_wake_signal(int p0);
int aui_wake_take(int p0);
int aui_wake_close(int p0);
void * aui_window_child(void * p0, const char* p1, const char* p2, int p3, int p4);
void * aui_window_parent(void * p0);
void * aui_window_popup(void * p0, const AuiRect* p1, int p2, int p3);
int aui_window_decoration(void * p0, int p1);
void * aui_android_data(void * p0);
void aui_android_set_data(void * p0, void * p1);
int aui_android_draw(void * p0);
void * aui_android_ime_open(void * p0, const AuiRect* p1, const char* p2);
int aui_android_ime_layout(void * p0, void * p1, const AuiRect* p2);
int aui_android_ime_focus(void * p0, void * p1, int p2);
int aui_android_ime_read(void * p0, void * p1, char* p2, int p3, AuiAndroidImeRange* p4);
int aui_android_ime_close(void * p0, void * p1);
int aui_android_label(void * p0, const AuiSurface* p1, const AuiRect* p2, const char* p3, const AuiFont* p4);
void * aui_ios_create(void * p0, void * p1);
void aui_ios_destroy(void * p0);
int aui_ios_redraw(void * p0);
void * aui_ios_text_create(void * p0, const AuiRect* p1);
int aui_ios_text_frame(void * p0, const AuiRect* p1);
int aui_ios_text_set(void * p0, const char* p1, int p2, int p3);
int aui_ios_text_read(void * p0, char* p1, int p2, AuiIosText* p3);
int aui_ios_text_focus(void * p0, int p1);
void aui_ios_text_destroy(void * p0);
void * aui_portal_choose(const char* p0, const char* p1, int p2);
const char* aui_portal_uri(void * p0);
void * aui_portal_open_uri(const char* p0, const char* p1);
int aui_portal_poll(void * p0, AuiPortalWait* p1);
void aui_portal_free(void * p0);
const char* aui_window_export(void * p0);
void aui_window_unexport(void * p0);
void * aui_atspi_open(const char* p0, const char* p1, const AuiSemantic* p2, int p3, AuiHandler p4, void * p5);
const char* aui_atspi_name(void * p0);
int aui_atspi_update(void * p0, const AuiSemantic* p1);
int aui_atspi_dispatch(void * p0, int p1);
void aui_atspi_close(void * p0);
void * aui_atspi_context(void * p0);
int aui_android_tree_open(void * p0, int p1);
int aui_android_tree_result(void * p0, AuiAndroidTree* p1);
int aui_android_tree_cancel(void * p0);
int aui_android_tree_grant(void * p0, const char* p1, int p2, int p3);
void * aui_android_access_open(void * p0);
int aui_android_access_update(void * p0, void * p1, const AuiSemantic* p2, int p3);
int aui_android_access_close(void * p0, void * p1);
void * aui_ios_picker_open(void * p0, int p1, int p2, AuiHandler p3, void * p4);
void * aui_ios_picker_url(void * p0);
int aui_ios_picker_cancel(void * p0);
void aui_ios_picker_close(void * p0);
void * aui_ios_access_create(void * p0, AuiHandler p1, void * p2);
int aui_ios_access_update(void * p0, const AuiIosAccessItem* p1, int p2);
void aui_ios_access_destroy(void * p0);
]]
return { C = ffi.C, load = function(path) return ffi.load(path or os.getenv("AUILIB_PATH") or "aui") end }
