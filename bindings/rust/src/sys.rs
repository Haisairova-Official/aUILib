// Generated from include/ by tools/bindings.py. Edit headers, then regenerate.
use core::ffi::{c_char, c_void};

#[repr(C)]
#[derive(Copy, Clone)]
pub struct AuiManifest {
    pub handoff_window_controls: i32,
    pub open_window: i32,
    pub initial_layout: i32,
    pub transparent: i32,
}
const _: [(); 16] = [(); core::mem::size_of::<AuiManifest>()];

#[repr(C)]
#[derive(Copy, Clone)]
pub struct AuiSurface {
    pub pixels: *mut u32,
    pub width: i32,
    pub height: i32,
    pub stride: i32,
}
const _: [(); 24] = [(); core::mem::size_of::<AuiSurface>()];

#[repr(C)]
#[derive(Copy, Clone)]
pub struct AuiRect {
    pub x: i32,
    pub y: i32,
    pub w: i32,
    pub h: i32,
}
const _: [(); 16] = [(); core::mem::size_of::<AuiRect>()];

#[repr(C)]
#[derive(Copy, Clone)]
pub struct AuiBitmapFont {
    pub rows: *const u32,
    pub width: i32,
    pub height: i32,
    pub first: i32,
    pub count: i32,
    pub advance: i32,
    pub argb: u32,
}
const _: [(); 32] = [(); core::mem::size_of::<AuiBitmapFont>()];

#[repr(C)]
#[derive(Copy, Clone)]
pub struct AuiControl {
    pub bounds: AuiRect,
    pub kind: i32,
    pub value: i32,
}
const _: [(); 24] = [(); core::mem::size_of::<AuiControl>()];

#[repr(C)]
#[derive(Copy, Clone)]
pub struct AuiInput {
    pub hot: i32,
    pub active: i32,
    pub focus: i32,
    pub down: i32,
}
const _: [(); 16] = [(); core::mem::size_of::<AuiInput>()];

#[repr(C)]
#[derive(Copy, Clone)]
pub struct AuiEvent {
    pub x: i32,
    pub y: i32,
    pub down: i32,
    pub key: i32,
}
const _: [(); 16] = [(); core::mem::size_of::<AuiEvent>()];

#[repr(C)]
#[derive(Copy, Clone)]
pub struct AuiTheme {
    pub accent: u32,
    pub hover: u32,
    pub pressed: u32,
    pub track: u32,
    pub thumb: u32,
    pub focus: u32,
}
const _: [(); 24] = [(); core::mem::size_of::<AuiTheme>()];

#[repr(C)]
#[derive(Copy, Clone)]
pub struct AuiMotion {
    pub value: i32,
    pub start: i32,
    pub target: i32,
    pub elapsed: u32,
}
const _: [(); 16] = [(); core::mem::size_of::<AuiMotion>()];

#[repr(C)]
#[derive(Copy, Clone)]
pub struct AuiEdit {
    pub text: *mut c_char,
    pub capacity: i32,
    pub length: i32,
    pub caret: i32,
    pub anchor: i32,
    pub offset: i32,
}
const _: [(); 32] = [(); core::mem::size_of::<AuiEdit>()];

#[repr(C)]
#[derive(Copy, Clone)]
pub struct AuiScroll {
    pub content: i32,
    pub page: i32,
    pub pos: i32,
    pub drag: i32,
    pub grab: i32,
}
const _: [(); 20] = [(); core::mem::size_of::<AuiScroll>()];

#[repr(C)]
#[derive(Copy, Clone)]
pub struct AuiBox {
    pub bounds: AuiRect,
    pub gap: i32,
    pub vertical: i32,
}
const _: [(); 24] = [(); core::mem::size_of::<AuiBox>()];

#[repr(C)]
#[derive(Copy, Clone)]
pub struct AuiSlot {
    pub minimum: i32,
    pub weight: i32,
    pub rect: AuiRect,
}
const _: [(); 24] = [(); core::mem::size_of::<AuiSlot>()];

#[repr(C)]
#[derive(Copy, Clone)]
pub struct AuiGrid {
    pub bounds: AuiRect,
    pub columns: i32,
    pub rows: i32,
    pub gap: i32,
}
const _: [(); 28] = [(); core::mem::size_of::<AuiGrid>()];

#[repr(C)]
#[derive(Copy, Clone)]
pub struct AuiFrame {
    pub width: i32,
    pub height: i32,
    pub border: i32,
    pub dragWidth: i32,
    pub dragHeight: i32,
}
const _: [(); 20] = [(); core::mem::size_of::<AuiFrame>()];

#[repr(C)]
#[derive(Copy, Clone)]
pub struct AuiCaption {
    pub right: i32,
    pub top: i32,
    pub width: i32,
    pub height: i32,
    pub toggleWidth: i32,
    pub gap: i32,
}
const _: [(); 24] = [(); core::mem::size_of::<AuiCaption>()];

#[repr(C)]
#[derive(Copy, Clone)]
pub struct AuiSelect {
    pub selected: i32,
    pub highlight: i32,
    pub open: i32,
}
const _: [(); 12] = [(); core::mem::size_of::<AuiSelect>()];

#[repr(C)]
#[derive(Copy, Clone)]
pub struct AuiMessage {
    pub r#type: i32,
    pub x: i32,
    pub y: i32,
    pub value: i32,
    pub text: *const c_char,
}
const _: [(); 24] = [(); core::mem::size_of::<AuiMessage>()];

pub type AuiHandler = Option<unsafe extern "C" fn(*mut c_void, i32, *const AuiMessage) -> i32>;
#[repr(C)]
#[derive(Copy, Clone)]
pub struct AuiNode {
    pub rect: AuiRect,
    pub parent: i32,
    pub flags: i32,
    pub handler: AuiHandler,
    pub data: *mut c_void,
}
const _: [(); 40] = [(); core::mem::size_of::<AuiNode>()];

#[repr(C)]
#[derive(Copy, Clone)]
pub struct AuiRoute {
    pub hot: i32,
    pub capture: i32,
    pub focus: i32,
}
const _: [(); 12] = [(); core::mem::size_of::<AuiRoute>()];

#[repr(C)]
#[derive(Copy, Clone)]
pub struct AuiWindowEvent {
    pub kind: i32,
    pub x: i32,
    pub y: i32,
    pub value: i32,
    pub code: u32,
    pub modifiers: u32,
    pub unicode: u32,
    pub serial: u32,
}
const _: [(); 32] = [(); core::mem::size_of::<AuiWindowEvent>()];

#[repr(C)]
#[derive(Copy, Clone)]
pub struct AuiImeState {
    pub text: *const c_char,
    pub caret: i32,
    pub anchor: i32,
    pub x: i32,
    pub y: i32,
    pub w: i32,
    pub h: i32,
    pub id: i32,
    pub flags: i32,
}
const _: [(); 40] = [(); core::mem::size_of::<AuiImeState>()];

#[repr(C)]
#[derive(Copy, Clone)]
pub struct AuiImeBatch {
    pub id: i32,
    pub before: i32,
    pub after: i32,
    pub begin: i32,
    pub end: i32,
    pub commit_bytes: i32,
    pub preedit_bytes: i32,
    pub serial: u32,
}
const _: [(); 32] = [(); core::mem::size_of::<AuiImeBatch>()];

#[repr(C)]
#[derive(Copy, Clone)]
pub struct AuiFont {
    pub family: *const c_char,
    pub size: i32,
    pub weight: i32,
    pub argb: u32,
    pub flags: i32,
}
const _: [(); 24] = [(); core::mem::size_of::<AuiFont>()];

#[repr(C)]
#[derive(Copy, Clone)]
pub struct AuiWaylandBlur {
    pub ext: *mut c_void,
    pub kde: *mut c_void,
    pub effect: *mut c_void,
    pub surface: *mut c_void,
    pub ext_id: u32,
    pub kde_id: u32,
    pub capabilities: u32,
    pub provider: i32,
    pub width: i32,
    pub height: i32,
}
const _: [(); 56] = [(); core::mem::size_of::<AuiWaylandBlur>()];

#[repr(C)]
#[derive(Copy, Clone)]
pub struct AuiActionEvent {
    pub source: i32,
    pub code: i32,
    pub state: i32,
    pub modifiers: i32,
    pub serial: u32,
    pub action: i32,
    pub scope: i32,
}
const _: [(); 28] = [(); core::mem::size_of::<AuiActionEvent>()];

#[repr(C)]
#[derive(Copy, Clone)]
pub struct AuiActionBinding {
    pub source: i32,
    pub code: i32,
    pub modifiers: i32,
    pub action: i32,
    pub flags: i32,
}
const _: [(); 20] = [(); core::mem::size_of::<AuiActionBinding>()];

#[repr(C)]
#[derive(Copy, Clone)]
pub struct AuiContact {
    pub state: i32,
    pub id: i32,
    pub start_x: i32,
    pub start_y: i32,
    pub x: i32,
    pub y: i32,
    pub start_ms: u32,
    pub last_ms: u32,
}
const _: [(); 32] = [(); core::mem::size_of::<AuiContact>()];

#[repr(C)]
#[derive(Copy, Clone)]
pub struct AuiTouchEvent {
    pub kind: i32,
    pub id: i32,
    pub x: i32,
    pub y: i32,
    pub time_ms: u32,
    pub slop: i32,
}
const _: [(); 24] = [(); core::mem::size_of::<AuiTouchEvent>()];

#[repr(C)]
#[derive(Copy, Clone)]
pub struct AuiTouchResult {
    pub kind: i32,
    pub id: i32,
    pub x: i32,
    pub y: i32,
    pub dx: i32,
    pub dy: i32,
    pub time_ms: u32,
    pub elapsed_ms: u32,
}
const _: [(); 32] = [(); core::mem::size_of::<AuiTouchResult>()];

#[repr(C)]
#[derive(Copy, Clone)]
pub struct AuiKinetic {
    pub mode: i32,
    pub id: i32,
    pub speed: i32,
    pub carry: i32,
    pub stamp_ms: u32,
}
const _: [(); 20] = [(); core::mem::size_of::<AuiKinetic>()];

#[repr(C)]
#[derive(Copy, Clone)]
pub struct AuiTextMap {
    pub text: *const c_char,
    pub breaks: *const i32,
    pub count: i32,
    pub bytes: i32,
}
const _: [(); 24] = [(); core::mem::size_of::<AuiTextMap>()];

#[repr(C)]
#[derive(Copy, Clone)]
pub struct AuiComposition {
    pub preedit: *mut c_char,
    pub revision: u64,
    pub id: i32,
    pub capacity: i32,
    pub length: i32,
    pub caret: i32,
    pub anchor: i32,
}
const _: [(); 40] = [(); core::mem::size_of::<AuiComposition>()];

#[repr(C)]
#[derive(Copy, Clone)]
pub struct AuiChange {
    pub text: *const c_char,
    pub revision: u64,
    pub id: i32,
    pub kind: i32,
    pub before: i32,
    pub after: i32,
    pub caret: i32,
    pub anchor: i32,
}
const _: [(); 40] = [(); core::mem::size_of::<AuiChange>()];

#[repr(C)]
#[derive(Copy, Clone)]
pub struct AuiTextCell {
    pub left: i32,
    pub right: i32,
    pub bounds: AuiRect,
}
const _: [(); 24] = [(); core::mem::size_of::<AuiTextCell>()];

#[repr(C)]
#[derive(Copy, Clone)]
pub struct AuiGeometry {
    pub kind: i32,
    pub first: i32,
    pub last: i32,
    pub capacity: i32,
    pub rects: *mut AuiRect,
}
const _: [(); 24] = [(); core::mem::size_of::<AuiGeometry>()];

#[repr(C)]
#[derive(Copy, Clone)]
pub struct AuiSemantic {
    pub id: i32,
    pub parent: i32,
    pub role: i32,
    pub flags: i32,
    pub bounds: AuiRect,
    pub name: *const c_char,
    pub value: *const c_char,
    pub action: i32,
    pub caret: i32,
    pub anchor: i32,
    pub level: i32,
}
const _: [(); 64] = [(); core::mem::size_of::<AuiSemantic>()];

#[repr(C)]
#[derive(Copy, Clone)]
pub struct AuiField {
    pub edit: *mut AuiEdit,
    pub composition: *mut AuiComposition,
    pub inner: AuiRect,
    pub focused: i32,
    pub dragging: i32,
}
const _: [(); 40] = [(); core::mem::size_of::<AuiField>()];

#[repr(C)]
#[derive(Copy, Clone)]
pub struct AuiFieldEvent {
    pub kind: i32,
    pub x: i32,
    pub y: i32,
    pub key: i32,
    pub modifiers: i32,
    pub affinity: i32,
    pub change: *const AuiChange,
}
const _: [(); 32] = [(); core::mem::size_of::<AuiFieldEvent>()];

#[repr(C)]
#[derive(Copy, Clone)]
pub struct AuiFieldView {
    pub cells: *const AuiTextCell,
    pub rects: *mut AuiRect,
    pub text: *mut c_char,
    pub count: i32,
    pub capacity: i32,
    pub size: i32,
    pub bytes: i32,
    pub caret: AuiRect,
    pub required: i32,
    pub first: i32,
    pub last: i32,
    pub marked_first: i32,
    pub marked_last: i32,
    pub visible: i32,
}
const _: [(); 80] = [(); core::mem::size_of::<AuiFieldView>()];

#[repr(C)]
#[derive(Copy, Clone)]
pub struct AuiHistory {
    pub slots: *mut AuiEdit,
    pub capacity: i32,
    pub next: i32,
    pub undo: i32,
    pub redo: i32,
    pub pending: i32,
    pub id: i32,
}
const _: [(); 32] = [(); core::mem::size_of::<AuiHistory>()];

#[repr(C)]
#[derive(Copy, Clone)]
pub struct AuiFlex {
    pub bounds: AuiRect,
    pub gap: i32,
    pub line_gap: i32,
    pub vertical: i32,
    pub wrap: i32,
}
const _: [(); 32] = [(); core::mem::size_of::<AuiFlex>()];

#[repr(C)]
#[derive(Copy, Clone)]
pub struct AuiFlexItem {
    pub minimum: i32,
    pub natural: i32,
    pub grow: i32,
    pub cross: i32,
    pub margin_start: i32,
    pub margin_end: i32,
    pub margin_before: i32,
    pub margin_after: i32,
    pub rect: AuiRect,
}
const _: [(); 48] = [(); core::mem::size_of::<AuiFlexItem>()];

#[repr(C)]
#[derive(Copy, Clone)]
pub struct AuiMenu {
    pub choice: AuiSelect,
    pub saved_focus: i32,
    pub rect: AuiRect,
    pub first: i32,
    pub visible: i32,
}
const _: [(); 40] = [(); core::mem::size_of::<AuiMenu>()];

#[repr(C)]
#[derive(Copy, Clone)]
pub struct AuiMenuSpec {
    pub viewport: AuiRect,
    pub anchor: AuiRect,
    pub enabled: u64,
    pub count: i32,
    pub row_height: i32,
    pub width: i32,
    pub gap: i32,
    pub focus_id: i32,
}
const _: [(); 64] = [(); core::mem::size_of::<AuiMenuSpec>()];

#[repr(C)]
#[derive(Copy, Clone)]
pub struct AuiMenuEvent {
    pub kind: i32,
    pub x: i32,
    pub y: i32,
}
const _: [(); 12] = [(); core::mem::size_of::<AuiMenuEvent>()];

#[repr(C)]
#[derive(Copy, Clone)]
pub struct AuiVirtualList {
    pub anchor_id: u64,
    pub selected_id: u64,
    pub offset: i32,
    pub follow: i32,
    pub first: i32,
    pub last: i32,
    pub visible_first: i32,
    pub visible_last: i32,
    pub first_y: i32,
    pub selected_index: i32,
}
const _: [(); 48] = [(); core::mem::size_of::<AuiVirtualList>()];

#[repr(C)]
#[derive(Copy, Clone)]
pub struct AuiVirtualSource {
    pub ids: *const u64,
    pub first_id: u64,
    pub count: i32,
    pub row_height: i32,
    pub height: i32,
    pub delta: i32,
}
const _: [(); 32] = [(); core::mem::size_of::<AuiVirtualSource>()];

#[repr(C)]
#[derive(Copy, Clone)]
pub struct AuiSoftWrap {
    pub width: i32,
    pub line_height: i32,
}
const _: [(); 8] = [(); core::mem::size_of::<AuiSoftWrap>()];

#[repr(C)]
#[derive(Copy, Clone)]
pub struct AuiMultiEdit {
    pub edit: *mut AuiEdit,
    pub composition: *mut AuiComposition,
    pub history: *mut AuiHistory,
    pub cells: *mut AuiTextCell,
    pub breaks: *const i32,
    pub count: i32,
    pub wrap: AuiSoftWrap,
}
const _: [(); 56] = [(); core::mem::size_of::<AuiMultiEdit>()];

#[repr(C)]
#[derive(Copy, Clone)]
pub struct AuiMultiEvent {
    pub kind: i32,
    pub x: i32,
    pub y: i32,
    pub extend: i32,
    pub affinity: i32,
    pub capacity: i32,
    pub rects: *mut AuiRect,
    pub change: *const AuiChange,
}
const _: [(); 40] = [(); core::mem::size_of::<AuiMultiEvent>()];

#[repr(C)]
#[derive(Copy, Clone)]
pub struct AuiDamage {
    pub width: i32,
    pub height: i32,
    pub left0: i32,
    pub top0: i32,
    pub right0: i32,
    pub bottom0: i32,
    pub left1: i32,
    pub top1: i32,
    pub right1: i32,
    pub bottom1: i32,
}
const _: [(); 40] = [(); core::mem::size_of::<AuiDamage>()];

#[repr(C)]
#[derive(Copy, Clone)]
pub struct AuiWaitSource {
    pub window: *mut c_void,
    pub deadline_ms: u64,
    pub fd: i32,
    pub events: i32,
    pub revents: i32,
    pub reserved: i32,
}
const _: [(); 32] = [(); core::mem::size_of::<AuiWaitSource>()];

#[repr(C)]
#[derive(Copy, Clone)]
pub struct AuiAndroidContent {
    pub left: i32,
    pub top: i32,
    pub right: i32,
    pub bottom: i32,
}
const _: [(); 16] = [(); core::mem::size_of::<AuiAndroidContent>()];

#[repr(C)]
#[derive(Copy, Clone)]
pub struct AuiAndroidImeRange {
    pub anchor: i32,
    pub caret: i32,
    pub composing_start: i32,
    pub composing_end: i32,
}
const _: [(); 16] = [(); core::mem::size_of::<AuiAndroidImeRange>()];

#[repr(C)]
#[derive(Copy, Clone)]
pub struct AuiIosLayout {
    pub width: i32,
    pub height: i32,
    pub scale_milli: i32,
    pub top: i32,
    pub left: i32,
    pub bottom: i32,
    pub right: i32,
}
const _: [(); 28] = [(); core::mem::size_of::<AuiIosLayout>()];

#[repr(C)]
#[derive(Copy, Clone)]
pub struct AuiIosText {
    pub bytes: i32,
    pub selection_start: i32,
    pub selection_length: i32,
    pub marked_start: i32,
    pub marked_length: i32,
    pub caret: AuiRect,
}
const _: [(); 36] = [(); core::mem::size_of::<AuiIosText>()];

#[repr(C)]
#[derive(Copy, Clone)]
pub struct AuiPortalWait {
    pub deadline_us: u64,
    pub fd: i32,
    pub events: i32,
}
const _: [(); 16] = [(); core::mem::size_of::<AuiPortalWait>()];

#[repr(C)]
#[derive(Copy, Clone)]
pub struct AuiAndroidTree {
    pub uri: *mut c_char,
    pub capacity: i32,
    pub bytes: i32,
    pub flags: i32,
}
const _: [(); 24] = [(); core::mem::size_of::<AuiAndroidTree>()];

#[repr(C)]
#[derive(Copy, Clone)]
pub struct AuiAndroidAction {
    pub id: i32,
    pub action: i32,
    pub operation: i32,
    pub reserved: i32,
}
const _: [(); 16] = [(); core::mem::size_of::<AuiAndroidAction>()];

#[repr(C)]
#[derive(Copy, Clone)]
pub struct AuiIosAccessItem {
    pub semantic: AuiSemantic,
    pub field: *mut c_void,
}
const _: [(); 72] = [(); core::mem::size_of::<AuiIosAccessItem>()];

pub const AUI_LAYOUT_SYSTEM: i32 = 0;
pub const AUI_LAYOUT_FLOATING: i32 = 1;
pub const AUI_LAYOUT_TILED: i32 = 2;
pub const AUI_BUTTON: i32 = 1;
pub const AUI_SWITCH: i32 = 2;
pub const AUI_SLIDER: i32 = 3;
pub const AUI_CHECKBOX: i32 = 4;
pub const AUI_RADIO: i32 = 5;
pub const AUI_TAB: i32 = 9;
pub const AUI_BACKTAB: i32 = -9;
pub const AUI_ENTER: i32 = 13;
pub const AUI_SPACE: i32 = 32;
pub const AUI_LEFT: i32 = 37;
pub const AUI_RIGHT: i32 = 39;
pub const AUI_HOT: i32 = 1;
pub const AUI_PRESSED: i32 = 2;
pub const AUI_FOCUSED: i32 = 4;
pub const AUI_SWITCH_TWEEN: i32 = 8;
pub const AUI_EDIT_LEFT: i32 = 1;
pub const AUI_EDIT_RIGHT: i32 = 2;
pub const AUI_EDIT_HOME: i32 = 3;
pub const AUI_EDIT_END: i32 = 4;
pub const AUI_EDIT_BACKSPACE: i32 = 5;
pub const AUI_EDIT_DELETE: i32 = 6;
pub const AUI_EDIT_ALL: i32 = 7;
pub const AUI_LINE_HOME: i32 = 1;
pub const AUI_LINE_END: i32 = 2;
pub const AUI_LINE_UP: i32 = 3;
pub const AUI_LINE_DOWN: i32 = 4;
pub const AUI_CLIENT: i32 = 0;
pub const AUI_DRAG: i32 = 1;
pub const AUI_NW: i32 = 2;
pub const AUI_N: i32 = 3;
pub const AUI_NE: i32 = 4;
pub const AUI_E: i32 = 5;
pub const AUI_SE: i32 = 6;
pub const AUI_S: i32 = 7;
pub const AUI_SW: i32 = 8;
pub const AUI_W: i32 = 9;
pub const AUI_OPEN: i32 = -1;
pub const AUI_NEXT: i32 = -2;
pub const AUI_PREV: i32 = -3;
pub const AUI_COMMIT: i32 = -4;
pub const AUI_CANCEL: i32 = -5;
pub const AUI_MOVE: i32 = 1;
pub const AUI_DOWN: i32 = 2;
pub const AUI_UP: i32 = 3;
pub const AUI_WHEEL: i32 = 4;
pub const AUI_KEY: i32 = 5;
pub const AUI_TEXT: i32 = 6;
pub const AUI_LOST: i32 = 7;
pub const AUI_DISABLED: i32 = 1;
pub const AUI_HIDDEN: i32 = 2;
pub const AUI_FOCUSABLE: i32 = 4;
pub const AUI_PASS_THROUGH: i32 = 8;
pub const AUI_WIN_RESIZE: i32 = 1;
pub const AUI_WIN_CLOSE: i32 = 2;
pub const AUI_WIN_MOTION: i32 = 3;
pub const AUI_WIN_BUTTON: i32 = 4;
pub const AUI_WIN_WHEEL: i32 = 5;
pub const AUI_WIN_KEY: i32 = 6;
pub const AUI_WIN_BLUR: i32 = 7;
pub const AUI_WIN_LEAVE: i32 = 8;
pub const AUI_WIN_READY: i32 = 9;
pub const AUI_WIN_RESET: i32 = 10;
pub const AUI_WIN_IME: i32 = 11;
pub const AUI_WIN_SELECTION: i32 = 12;
pub const AUI_WIN_PASTE: i32 = 13;
pub const AUI_WIN_DRAG_ENTER: i32 = 14;
pub const AUI_WIN_DRAG_MOTION: i32 = 15;
pub const AUI_WIN_DRAG_LEAVE: i32 = 16;
pub const AUI_WIN_DROP: i32 = 17;
pub const AUI_WIN_DRAG_FINISHED: i32 = 18;
pub const AUI_WIN_DRAG_CANCELLED: i32 = 19;
pub const AUI_WIN_SENT: i32 = 20;
pub const AUI_KEY_RELEASE: i32 = 0;
pub const AUI_KEY_PRESS: i32 = 1;
pub const AUI_KEY_REPEAT: i32 = 2;
pub const AUI_DATA_INVALID: i32 = -1;
pub const AUI_DATA_IO: i32 = -2;
pub const AUI_DATA_TOO_LARGE: i32 = -3;
pub const AUI_DATA_TIMEOUT: i32 = -4;
pub const AUI_DATA_BUSY: i32 = -5;
pub const AUI_DATA_UNAVAILABLE: i32 = -6;
pub const AUI_WIN_MINIMIZE: i32 = 1;
pub const AUI_WIN_MAXIMIZE: i32 = 2;
pub const AUI_WIN_RESTORE: i32 = 3;
pub const AUI_WIN_MOVE: i32 = 4;
pub const AUI_WIN_RESIZE_EDGE: i32 = 5;
pub const AUI_WIN_GLASS: i32 = 6;
pub const AUI_IME_PASSWORD: i32 = 1;
pub const AUI_IME_EXTERNAL: i32 = 2;
pub const AUI_DRAG_TEXT: i32 = 1;
pub const AUI_DRAG_URI: i32 = 2;
pub const AUI_LABEL_CENTER: i32 = 1;
pub const AUI_LABEL_RIGHT: i32 = 2;
pub const AUI_LABEL_ELLIPSIS: i32 = 4;
pub const AUI_WL_NONE: i32 = 0;
pub const AUI_WL_EXT: i32 = 1;
pub const AUI_WL_KDE: i32 = 2;
pub const AUI_ACTION_KEY: i32 = 1;
pub const AUI_ACTION_BUTTON: i32 = 2;
pub const AUI_ACTION_MENU: i32 = 3;
pub const AUI_ACTION_FOCUS: i32 = 4;
pub const AUI_ACTION_CAPTURE_LOST: i32 = 5;
pub const AUI_ACTION_RESET: i32 = 6;
pub const AUI_ACTION_RELEASE: i32 = 0;
pub const AUI_ACTION_PRESS: i32 = 1;
pub const AUI_ACTION_REPEAT: i32 = 2;
pub const AUI_MOD_SHIFT: i32 = 1;
pub const AUI_MOD_CTRL: i32 = 2;
pub const AUI_MOD_ALT: i32 = 4;
pub const AUI_MOD_META: i32 = 8;
pub const AUI_BIND_REPEAT: i32 = 1;
pub const AUI_BIND_DISABLED: i32 = 2;
pub const AUI_TOUCH_INVALID: i32 = -1;
pub const AUI_TOUCH_NONE: i32 = 0;
pub const AUI_TOUCH_DOWN: i32 = 1;
pub const AUI_TOUCH_MOVE: i32 = 2;
pub const AUI_TOUCH_UP: i32 = 3;
pub const AUI_TOUCH_CANCEL: i32 = 4;
pub const AUI_TOUCH_CANCEL_ALL: i32 = 5;
pub const AUI_TOUCH_TIMER: i32 = 6;
pub const AUI_TOUCH_DRAG: i32 = 7;
pub const AUI_TOUCH_TAP: i32 = 8;
pub const AUI_TOUCH_END: i32 = 9;
pub const AUI_TOUCH_HELD: i32 = 10;
pub const AUI_INDEX_UTF8: i32 = 0;
pub const AUI_INDEX_UTF16: i32 = 1;
pub const AUI_INDEX_SCALAR: i32 = 2;
pub const AUI_INDEX_GRAPHEME: i32 = 3;
pub const AUI_TX_PREEDIT: i32 = 1;
pub const AUI_TX_COMMIT: i32 = 2;
pub const AUI_TX_SELECT: i32 = 3;
pub const AUI_TX_CANCEL: i32 = 4;
pub const AUI_TX_PASTE: i32 = 5;
pub const AUI_TX_STALE: i32 = -1;
pub const AUI_TX_REJECT: i32 = 0;
pub const AUI_TX_OK: i32 = 1;
pub const AUI_GEOM_MEASURE: i32 = 1;
pub const AUI_GEOM_HIT: i32 = 2;
pub const AUI_GEOM_CARET: i32 = 3;
pub const AUI_GEOM_SELECTION: i32 = 4;
pub const AUI_ROLE_BUTTON: i32 = 1;
pub const AUI_ROLE_FIELD: i32 = 2;
pub const AUI_ROLE_TOGGLE: i32 = 3;
pub const AUI_ROLE_PROGRESS: i32 = 4;
pub const AUI_ROLE_MENU: i32 = 5;
pub const AUI_ROLE_LIST: i32 = 6;
pub const AUI_ROLE_ITEM: i32 = 7;
pub const AUI_ROLE_LABEL: i32 = 8;
pub const AUI_SEM_PROTECTED: i32 = 1;
pub const AUI_SEM_DISABLED: i32 = 2;
pub const AUI_SEM_FOCUSED: i32 = 4;
pub const AUI_SEM_CHECKED: i32 = 8;
pub const AUI_SEM_HIDDEN: i32 = 16;
pub const AUI_FIELD_FOCUS: i32 = 1;
pub const AUI_FIELD_BLUR: i32 = 2;
pub const AUI_FIELD_DOWN: i32 = 3;
pub const AUI_FIELD_DRAG: i32 = 4;
pub const AUI_FIELD_UP: i32 = 5;
pub const AUI_FIELD_KEY: i32 = 6;
pub const AUI_FIELD_CHANGE: i32 = 7;
pub const AUI_FIELD_DISPLAY: i32 = 8;
pub const AUI_FIELD_LAYOUT: i32 = 9;
pub const AUI_FIELD_SHIFT: i32 = 1;
pub const AUI_FIELD_SHORTCUT: i32 = 2;
pub const AUI_FIELD_STALE: i32 = -1;
pub const AUI_FIELD_IGNORED: i32 = 0;
pub const AUI_FIELD_OK: i32 = 1;
pub const AUI_FIELD_CHANGED: i32 = 2;
pub const AUI_FIELD_COPY: i32 = 3;
pub const AUI_FIELD_CUT: i32 = 4;
pub const AUI_FIELD_PASTE: i32 = 5;
pub const AUI_FIELD_UNDO: i32 = 6;
pub const AUI_FIELD_REDO: i32 = 7;
pub const AUI_HISTORY_BEGIN: i32 = 1;
pub const AUI_HISTORY_END: i32 = 2;
pub const AUI_HISTORY_UNDO: i32 = 3;
pub const AUI_HISTORY_REDO: i32 = 4;
pub const AUI_MENU_HOVER: i32 = -6;
pub const AUI_MENU_TAP: i32 = -7;
pub const AUI_MENU_BLUR: i32 = -8;
pub const AUI_MENU_LAYOUT: i32 = -9;
pub const AUI_MENU_HANDLED: i32 = -1;
pub const AUI_MENU_CLOSED: i32 = -2;
pub const AUI_WRAP_AVOID: i32 = 0;
pub const AUI_WRAP_ALLOW: i32 = 1;
pub const AUI_WRAP_FORCE: i32 = 2;
pub const AUI_MULTI_WRAP: i32 = 1;
pub const AUI_MULTI_CHANGE: i32 = 2;
pub const AUI_MULTI_UNDO: i32 = 3;
pub const AUI_MULTI_REDO: i32 = 4;
pub const AUI_MULTI_SELECTION: i32 = 5;
pub const AUI_MULTI_CARET: i32 = 6;
pub const AUI_MULTI_HIT: i32 = 7;
pub const AUI_MULTI_UP: i32 = 8;
pub const AUI_MULTI_DOWN: i32 = 9;
pub const AUI_WIN_FRAME: i32 = 21;
pub const AUI_WAIT_READ: i32 = 1;
pub const AUI_WAIT_WRITE: i32 = 4;
pub const AUI_WAIT_ERROR: i32 = 8;
pub const AUI_WAIT_HANGUP: i32 = 16;
pub const AUI_WAIT_INVALID: i32 = 32;
pub const AUI_WAIT_TIMER: i32 = 65536;
pub const AUI_WAIT_WINDOW: i32 = 131072;
pub const AUI_WAIT_MAX: i32 = 16;
pub const AUI_DECOR_QUERY: i32 = -1;
pub const AUI_DECOR_AUTO: i32 = 0;
pub const AUI_DECOR_CLIENT: i32 = 1;
pub const AUI_DECOR_HANDOFF: i32 = 2;
pub const AUI_DECOR_DRAW: i32 = 1;
pub const AUI_DECOR_SERVER: i32 = 2;
pub const AUI_DECOR_MAXIMIZED: i32 = 4;
pub const AUI_DECOR_FULLSCREEN: i32 = 8;
pub const AUI_DECOR_ACTIVE: i32 = 16;
pub const AUI_DECOR_PROTOCOL: i32 = 32;
pub const AUI_DECOR_WAITING: i32 = 64;
pub const AUI_ANDROID_CREATE: i32 = 1;
pub const AUI_ANDROID_START: i32 = 2;
pub const AUI_ANDROID_RESUME: i32 = 3;
pub const AUI_ANDROID_SAVE: i32 = 4;
pub const AUI_ANDROID_PAUSE: i32 = 5;
pub const AUI_ANDROID_STOP: i32 = 6;
pub const AUI_ANDROID_DESTROY: i32 = 7;
pub const AUI_ANDROID_FOCUS: i32 = 8;
pub const AUI_ANDROID_BLUR: i32 = 9;
pub const AUI_ANDROID_WINDOW: i32 = 10;
pub const AUI_ANDROID_WINDOW_LOST: i32 = 11;
pub const AUI_ANDROID_DRAW: i32 = 12;
pub const AUI_ANDROID_CONTENT: i32 = 13;
pub const AUI_ANDROID_CONFIG: i32 = 14;
pub const AUI_ANDROID_LOW_MEMORY: i32 = 15;
pub const AUI_ANDROID_TOUCH: i32 = 16;
pub const AUI_ANDROID_BACK: i32 = 17;
pub const AUI_ANDROID_HANDLED: i32 = 1;
pub const AUI_ANDROID_REDRAW: i32 = 2;
pub const AUI_IOS_LAYOUT: i32 = 1;
pub const AUI_IOS_DRAW: i32 = 2;
pub const AUI_IOS_TOUCH: i32 = 3;
pub const AUI_IOS_ACTIVE: i32 = 4;
pub const AUI_IOS_INACTIVE: i32 = 5;
pub const AUI_IOS_BACKGROUND: i32 = 6;
pub const AUI_IOS_FOREGROUND: i32 = 7;
pub const AUI_IOS_LOW_MEMORY: i32 = 8;
pub const AUI_IOS_TEXT: i32 = 9;
pub const AUI_PORTAL_ERROR: i32 = -1;
pub const AUI_PORTAL_WAIT: i32 = 0;
pub const AUI_PORTAL_OK: i32 = 1;
pub const AUI_PORTAL_CANCELLED: i32 = 2;
pub const AUI_ATSPI_FOCUS: i32 = 101;
pub const AUI_ATSPI_ACTIVATE: i32 = 102;
pub const AUI_ATSPI_SET_TEXT: i32 = 103;
pub const AUI_ATSPI_SELECT: i32 = 104;
pub const AUI_ATSPI_INSERT: i32 = 105;
pub const AUI_ATSPI_DELETE: i32 = 106;
pub const AUI_TREE_READ: i32 = 1;
pub const AUI_TREE_WRITE: i32 = 2;
pub const AUI_TREE_PERSISTABLE: i32 = 64;
pub const AUI_TREE_ERROR: i32 = -1;
pub const AUI_TREE_IDLE: i32 = 0;
pub const AUI_TREE_PENDING: i32 = 1;
pub const AUI_TREE_READY: i32 = 2;
pub const AUI_TREE_CANCELLED: i32 = 3;
pub const AUI_ANDROID_ACCESS_ACTION: i32 = 18;
pub const AUI_ACCESS_FOCUS: i32 = 1;
pub const AUI_ACCESS_CLEAR_FOCUS: i32 = 2;
pub const AUI_ACCESS_CLICK: i32 = 16;
pub const AUI_IOS_PICK_FILE: i32 = 1;
pub const AUI_IOS_PICK_FOLDER: i32 = 2;
pub const AUI_IOS_PICK_RESULT: i32 = 100;
pub const AUI_IOS_PICK_INVALID: i32 = -2;
pub const AUI_IOS_PICK_DENIED: i32 = -1;
pub const AUI_IOS_PICK_CANCELLED: i32 = 0;
pub const AUI_IOS_PICK_GRANTED: i32 = 1;
pub const AUI_IOS_ACCESS_ACTIVATE: i32 = 101;
pub const AUI_IOS_ACCESS_FOCUS: i32 = 102;

#[link(name = "aui")]
unsafe extern "C" {
    pub fn aui_manifest() -> *const AuiManifest;
    pub fn aui_bitmap_text(p0: *const AuiSurface, p1: *const AuiRect, p2: *const c_char, p3: *const AuiBitmapFont) -> i32;
    pub fn aui_round(p0: *const AuiSurface, p1: *const AuiRect, p2: i32, p3: u32);
    pub fn aui_blur(p0: *mut u32, p1: *mut u32, p2: i32, p3: i32, p4: i32);
    pub fn aui_glass(p0: *const AuiSurface, p1: *const AuiRect, p2: i32, p3: i32, p4: u32, p5: *mut u32, p6: *mut u32) -> i32;
    pub fn aui_event(p0: *mut AuiInput, p1: *mut AuiControl, p2: i32, p3: *const AuiEvent) -> i32;
    pub fn aui_theme() -> *const AuiTheme;
    pub fn aui_paint(p0: *const AuiSurface, p1: *const AuiControl, p2: *const AuiTheme, p3: i32);
    pub fn aui_paint_dpi(p0: *const AuiSurface, p1: *const AuiControl, p2: *const AuiTheme, p3: i32, p4: i32);
    pub fn aui_event_dpi(p0: *mut AuiInput, p1: *mut AuiControl, p2: i32, p3: *const AuiEvent, p4: i32) -> i32;
    pub fn aui_animate(p0: *mut AuiMotion, p1: i32, p2: u32, p3: u32) -> i32;
    pub fn aui_crossfade(p0: *mut u32, p1: *const u32, p2: i32, p3: i32);
    pub fn aui_matte(p0: *mut u32, p1: *const u32, p2: i32);
    pub fn aui_edit_init(p0: *mut AuiEdit, p1: *mut c_char, p2: i32) -> i32;
    pub fn aui_edit_insert(p0: *mut AuiEdit, p1: *const c_char) -> i32;
    pub fn aui_edit_apply_ime(p0: *mut AuiEdit, p1: i32, p2: i32, p3: *const c_char) -> i32;
    pub fn aui_edit_insert_lines(p0: *mut AuiEdit, p1: *const c_char) -> i32;
    pub fn aui_edit_line_key(p0: *mut AuiEdit, p1: i32, p2: i32);
    pub fn aui_edit_move(p0: *mut AuiEdit, p1: i32, p2: i32);
    pub fn aui_edit_key(p0: *mut AuiEdit, p1: i32, p2: i32);
    pub fn aui_edit_reveal(p0: *mut AuiEdit, p1: i32, p2: i32);
    pub fn aui_edit_paint(p0: *const AuiSurface, p1: *const AuiRect, p2: *const AuiRect, p3: *const AuiEdit, p4: i32, p5: i32, p6: i32, p7: i32, p8: *const AuiTheme);
    pub fn aui_scroll_range(p0: *mut AuiScroll, p1: i32, p2: i32);
    pub fn aui_scroll_by(p0: *mut AuiScroll, p1: i32);
    pub fn aui_scroll_thumb(p0: *const AuiScroll, p1: *const AuiRect, p2: *mut AuiRect);
    pub fn aui_scroll_pointer(p0: *mut AuiScroll, p1: *const AuiRect, p2: i32, p3: i32, p4: i32) -> i32;
    pub fn aui_scroll_paint(p0: *const AuiSurface, p1: *const AuiScroll, p2: *const AuiRect, p3: *const AuiTheme);
    pub fn aui_hscroll_pointer(p0: *mut AuiScroll, p1: *const AuiRect, p2: i32, p3: i32, p4: i32) -> i32;
    pub fn aui_hscroll_paint(p0: *const AuiSurface, p1: *const AuiScroll, p2: *const AuiRect, p3: *const AuiTheme);
    pub fn aui_box(p0: *const AuiBox, p1: *mut AuiSlot, p2: i32) -> i32;
    pub fn aui_grid_cell(p0: *const AuiGrid, p1: i32, p2: *mut AuiRect) -> i32;
    pub fn aui_focus_next(p0: u64, p1: i32, p2: i32) -> i32;
    pub fn aui_hit(p0: *const AuiRect, p1: i32, p2: i32, p3: i32) -> i32;
    pub fn aui_frame_hit(p0: *const AuiFrame, p1: i32, p2: i32) -> i32;
    pub fn aui_caption_layout(p0: *const AuiCaption, p1: *mut AuiRect) -> i32;
    pub fn aui_caption_icon(p0: *const AuiSurface, p1: *const AuiRect, p2: i32, p3: u32);
    pub fn aui_viewport(p0: *mut AuiScroll, p1: i32, p2: i32, p3: i32) -> i32;
    pub fn aui_step(p0: *mut i32, p1: i32, p2: i32, p3: i32) -> i32;
    pub fn aui_select(p0: *mut AuiSelect, p1: u64, p2: i32) -> i32;
    pub fn aui_popup(p0: *const AuiRect, p1: *const AuiRect, p2: *mut AuiRect, p3: i32) -> i32;
    pub fn aui_align(p0: *const AuiRect, p1: *mut AuiRect, p2: i32, p3: i32) -> i32;
    pub fn aui_progress(p0: *const AuiSurface, p1: *const AuiRect, p2: i32, p3: *const AuiTheme);
    pub fn aui_dispatch(p0: *mut AuiRoute, p1: *const AuiNode, p2: i32, p3: *const AuiMessage) -> i32;
    pub fn aui_window_create(p0: *const c_char, p1: *const c_char, p2: i32, p3: i32) -> *mut c_void;
    pub fn aui_window_destroy(p0: *mut c_void);
    pub fn aui_window_poll(p0: *mut c_void, p1: *mut AuiWindowEvent, p2: i32) -> i32;
    pub fn aui_window_payload(p0: *mut c_void, p1: *mut i32) -> *mut c_void;
    pub fn aui_ime_focus(p0: *mut c_void, p1: *const AuiImeState) -> i32;
    pub fn aui_clipboard_set(p0: *mut c_void, p1: *const c_char, p2: u32) -> i32;
    pub fn aui_clipboard_request(p0: *mut c_void) -> i32;
    pub fn aui_drag_target(p0: *mut c_void, p1: i32) -> i32;
    pub fn aui_drag_start(p0: *mut c_void, p1: i32, p2: *const c_char, p3: u32) -> i32;
    pub fn aui_window_begin(p0: *mut c_void, p1: *mut AuiSurface) -> i32;
    pub fn aui_window_present(p0: *mut c_void) -> i32;
    pub fn aui_window_action(p0: *mut c_void, p1: i32, p2: i32) -> i32;
    pub fn aui_window_scale(p0: *mut c_void) -> i32;
    pub fn aui_text_measure(p0: *const c_char, p1: *const AuiFont, p2: *mut AuiRect) -> i32;
    pub fn aui_label(p0: *const AuiSurface, p1: *const AuiRect, p2: *const c_char, p3: *const AuiFont) -> i32;
    pub fn aui_wl_clear(p0: *mut AuiWaylandBlur);
    pub fn aui_wl_capabilities(p0: *mut c_void, p1: *mut c_void, p2: u32);
    pub fn aui_wl_global(p0: *mut AuiWaylandBlur, p1: *mut c_void, p2: u32, p3: *const c_char, p4: u32);
    pub fn aui_wl_remove(p0: *mut AuiWaylandBlur, p1: u32);
    pub fn aui_wl_available(p0: *const AuiWaylandBlur) -> i32;
    pub fn aui_wl_apply(p0: *mut AuiWaylandBlur, p1: *mut c_void, p2: *mut c_void, p3: i32, p4: i32, p5: i32) -> i32;
    pub fn aui_wl_dispose(p0: *mut AuiWaylandBlur);
    pub fn aui_x11_argb_visual(p0: *mut c_void, p1: i32) -> *mut c_void;
    pub fn aui_x11_composited(p0: *mut c_void, p1: i32) -> i32;
    pub fn aui_x11_blur_available(p0: *mut c_void, p1: i32) -> i32;
    pub fn aui_x11_set_blur(p0: *mut c_void, p1: u64, p2: i32, p3: i32, p4: u32, p5: u32);
    pub fn aui_win32_can_blur() -> i32;
    pub fn aui_win32_backdrop(p0: *mut c_void, p1: i32) -> i32;
    pub fn aui_action_match(p0: *mut AuiActionEvent, p1: *const AuiActionBinding, p2: i32) -> i32;
    pub fn aui_focus_route(p0: *mut AuiRoute, p1: *const AuiNode, p2: i32, p3: *const AuiActionEvent) -> i32;
    pub fn aui_touch(p0: *mut AuiContact, p1: i32, p2: *const AuiTouchEvent, p3: *mut AuiTouchResult) -> i32;
    pub fn aui_gesture_scroll(p0: *mut AuiScroll, p1: *const AuiTouchResult, p2: i32) -> i32;
    pub fn aui_long_press(p0: *mut AuiContact, p1: i32, p2: *const AuiTouchEvent, p3: u32) -> i32;
    pub fn aui_inertia(p0: *mut AuiKinetic, p1: *const AuiTouchResult, p2: u32, p3: i32) -> i32;
    pub fn aui_text_index(p0: *const AuiTextMap, p1: i32, p2: i32, p3: i32) -> i32;
    pub fn aui_transaction(p0: *mut AuiEdit, p1: *mut AuiComposition, p2: *const AuiChange) -> i32;
    pub fn aui_text_geometry(p0: *const AuiTextCell, p1: i32, p2: *const AuiGeometry) -> i32;
    pub fn aui_semantic_snapshot(p0: *const AuiSemantic, p1: *mut AuiSemantic) -> i32;
    pub fn aui_field(p0: *mut AuiField, p1: *const AuiFieldEvent, p2: *mut AuiFieldView) -> i32;
    pub fn aui_history(p0: *mut AuiHistory, p1: *mut AuiEdit, p2: *mut AuiComposition, p3: i32) -> i32;
    pub fn aui_flex(p0: *const AuiFlex, p1: *mut AuiFlexItem, p2: i32) -> i32;
    pub fn aui_menu(p0: *mut AuiMenu, p1: *const AuiMenuSpec, p2: *const AuiMenuEvent, p3: *mut i32) -> i32;
    pub fn aui_virtual_list(p0: *mut AuiVirtualList, p1: *const AuiVirtualSource) -> i32;
    pub fn aui_soft_wrap(p0: *mut AuiTextCell, p1: i32, p2: *const i32, p3: *const AuiSoftWrap) -> i32;
    pub fn aui_multi_edit(p0: *mut AuiMultiEdit, p1: *const AuiMultiEvent) -> i32;
    pub fn aui_pango_geometry(p0: *mut c_void, p1: *mut AuiTextCell, p2: i32, p3: i32) -> i32;
    pub fn aui_damage(p0: *mut AuiDamage, p1: i32, p2: i32, p3: i32, p4: *const AuiRect, p5: *mut AuiRect) -> i32;
    pub fn aui_window_slot(p0: *mut c_void) -> i32;
    pub fn aui_window_frame(p0: *mut c_void, p1: *const AuiRect) -> i32;
    pub fn aui_wait_now() -> u64;
    pub fn aui_wait(p0: *mut AuiWaitSource, p1: i32, p2: i32) -> i32;
    pub fn aui_wake_open() -> i32;
    pub fn aui_wake_signal(p0: i32) -> i32;
    pub fn aui_wake_take(p0: i32) -> i32;
    pub fn aui_wake_close(p0: i32) -> i32;
    pub fn aui_window_child(p0: *mut c_void, p1: *const c_char, p2: *const c_char, p3: i32, p4: i32) -> *mut c_void;
    pub fn aui_window_parent(p0: *mut c_void) -> *mut c_void;
    pub fn aui_window_popup(p0: *mut c_void, p1: *const AuiRect, p2: i32, p3: i32) -> *mut c_void;
    pub fn aui_window_decoration(p0: *mut c_void, p1: i32) -> i32;
    pub fn aui_android_data(p0: *mut c_void) -> *mut c_void;
    pub fn aui_android_set_data(p0: *mut c_void, p1: *mut c_void);
    pub fn aui_android_draw(p0: *mut c_void) -> i32;
    pub fn aui_android_ime_open(p0: *mut c_void, p1: *const AuiRect, p2: *const c_char) -> *mut c_void;
    pub fn aui_android_ime_layout(p0: *mut c_void, p1: *mut c_void, p2: *const AuiRect) -> i32;
    pub fn aui_android_ime_focus(p0: *mut c_void, p1: *mut c_void, p2: i32) -> i32;
    pub fn aui_android_ime_read(p0: *mut c_void, p1: *mut c_void, p2: *mut c_char, p3: i32, p4: *mut AuiAndroidImeRange) -> i32;
    pub fn aui_android_ime_close(p0: *mut c_void, p1: *mut c_void) -> i32;
    pub fn aui_android_label(p0: *mut c_void, p1: *const AuiSurface, p2: *const AuiRect, p3: *const c_char, p4: *const AuiFont) -> i32;
    pub fn aui_ios_create(p0: *mut c_void, p1: *mut c_void) -> *mut c_void;
    pub fn aui_ios_destroy(p0: *mut c_void);
    pub fn aui_ios_redraw(p0: *mut c_void) -> i32;
    pub fn aui_ios_text_create(p0: *mut c_void, p1: *const AuiRect) -> *mut c_void;
    pub fn aui_ios_text_frame(p0: *mut c_void, p1: *const AuiRect) -> i32;
    pub fn aui_ios_text_set(p0: *mut c_void, p1: *const c_char, p2: i32, p3: i32) -> i32;
    pub fn aui_ios_text_read(p0: *mut c_void, p1: *mut c_char, p2: i32, p3: *mut AuiIosText) -> i32;
    pub fn aui_ios_text_focus(p0: *mut c_void, p1: i32) -> i32;
    pub fn aui_ios_text_destroy(p0: *mut c_void);
    pub fn aui_portal_choose(p0: *const c_char, p1: *const c_char, p2: i32) -> *mut c_void;
    pub fn aui_portal_uri(p0: *mut c_void) -> *const c_char;
    pub fn aui_portal_open_uri(p0: *const c_char, p1: *const c_char) -> *mut c_void;
    pub fn aui_portal_poll(p0: *mut c_void, p1: *mut AuiPortalWait) -> i32;
    pub fn aui_portal_free(p0: *mut c_void);
    pub fn aui_window_export(p0: *mut c_void) -> *const c_char;
    pub fn aui_window_unexport(p0: *mut c_void);
    pub fn aui_atspi_open(p0: *const c_char, p1: *const c_char, p2: *const AuiSemantic, p3: i32, p4: AuiHandler, p5: *mut c_void) -> *mut c_void;
    pub fn aui_atspi_name(p0: *mut c_void) -> *const c_char;
    pub fn aui_atspi_update(p0: *mut c_void, p1: *const AuiSemantic) -> i32;
    pub fn aui_atspi_dispatch(p0: *mut c_void, p1: i32) -> i32;
    pub fn aui_atspi_close(p0: *mut c_void);
    pub fn aui_atspi_context(p0: *mut c_void) -> *mut c_void;
    pub fn aui_android_tree_open(p0: *mut c_void, p1: i32) -> i32;
    pub fn aui_android_tree_result(p0: *mut c_void, p1: *mut AuiAndroidTree) -> i32;
    pub fn aui_android_tree_cancel(p0: *mut c_void) -> i32;
    pub fn aui_android_tree_grant(p0: *mut c_void, p1: *const c_char, p2: i32, p3: i32) -> i32;
    pub fn aui_android_access_open(p0: *mut c_void) -> *mut c_void;
    pub fn aui_android_access_update(p0: *mut c_void, p1: *mut c_void, p2: *const AuiSemantic, p3: i32) -> i32;
    pub fn aui_android_access_close(p0: *mut c_void, p1: *mut c_void) -> i32;
    pub fn aui_ios_picker_open(p0: *mut c_void, p1: i32, p2: i32, p3: AuiHandler, p4: *mut c_void) -> *mut c_void;
    pub fn aui_ios_picker_url(p0: *mut c_void) -> *mut c_void;
    pub fn aui_ios_picker_cancel(p0: *mut c_void) -> i32;
    pub fn aui_ios_picker_close(p0: *mut c_void);
    pub fn aui_ios_access_create(p0: *mut c_void, p1: AuiHandler, p2: *mut c_void) -> *mut c_void;
    pub fn aui_ios_access_update(p0: *mut c_void, p1: *const AuiIosAccessItem, p2: i32) -> i32;
    pub fn aui_ios_access_destroy(p0: *mut c_void);
}
