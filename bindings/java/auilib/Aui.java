// Generated from include/ by tools/bindings.py. Edit headers, then regenerate.
package auilib;
import java.lang.foreign.*;
import java.lang.invoke.MethodHandle;
import java.nio.file.Path;
import java.util.concurrent.ConcurrentHashMap;
import static java.lang.foreign.ValueLayout.*;
public final class Aui {
    static { if (ADDRESS.byteSize() != 8 || java.nio.ByteOrder.nativeOrder() != java.nio.ByteOrder.LITTLE_ENDIAN)
        throw new UnsupportedOperationException("aUILib requires a little-endian 64-bit process"); }
    private final SymbolLookup lib;
    private final ConcurrentHashMap<String,MethodHandle> handles = new ConcurrentHashMap<>();
    public Aui(Path file, Arena arena) { lib = SymbolLookup.libraryLookup(file.toAbsolutePath(), arena); }
    public boolean has(String name) { return lib.find(name).isPresent(); }
    private MethodHandle bind(String name, FunctionDescriptor fd) {
        return handles.computeIfAbsent(name, n -> Linker.nativeLinker().downcallHandle(
            lib.find(n).orElseThrow(() -> new UnsatisfiedLinkError(n)), fd));
    }
    public static final FunctionDescriptor HANDLER = FunctionDescriptor.of(JAVA_INT,ADDRESS,JAVA_INT,ADDRESS);
    public static final class AuiManifest {
        public static final int SIZE=16, ALIGN=4;
        public static MemorySegment alloc(Arena a) { return a.allocate(SIZE, ALIGN); }
        public static final long handoff_window_controls = 0L;
        public static final long open_window = 4L;
        public static final long initial_layout = 8L;
        public static final long transparent = 12L;
    }
    public static final class AuiSurface {
        public static final int SIZE=24, ALIGN=8;
        public static MemorySegment alloc(Arena a) { return a.allocate(SIZE, ALIGN); }
        public static final long pixels = 0L;
        public static final long width = 8L;
        public static final long height = 12L;
        public static final long stride = 16L;
    }
    public static final class AuiRect {
        public static final int SIZE=16, ALIGN=4;
        public static MemorySegment alloc(Arena a) { return a.allocate(SIZE, ALIGN); }
        public static final long x = 0L;
        public static final long y = 4L;
        public static final long w = 8L;
        public static final long h = 12L;
    }
    public static final class AuiBitmapFont {
        public static final int SIZE=32, ALIGN=8;
        public static MemorySegment alloc(Arena a) { return a.allocate(SIZE, ALIGN); }
        public static final long rows = 0L;
        public static final long width = 8L;
        public static final long height = 12L;
        public static final long first = 16L;
        public static final long count = 20L;
        public static final long advance = 24L;
        public static final long argb = 28L;
    }
    public static final class AuiControl {
        public static final int SIZE=24, ALIGN=4;
        public static MemorySegment alloc(Arena a) { return a.allocate(SIZE, ALIGN); }
        public static final long bounds = 0L;
        public static final long kind = 16L;
        public static final long value = 20L;
    }
    public static final class AuiInput {
        public static final int SIZE=16, ALIGN=4;
        public static MemorySegment alloc(Arena a) { return a.allocate(SIZE, ALIGN); }
        public static final long hot = 0L;
        public static final long active = 4L;
        public static final long focus = 8L;
        public static final long down = 12L;
    }
    public static final class AuiEvent {
        public static final int SIZE=16, ALIGN=4;
        public static MemorySegment alloc(Arena a) { return a.allocate(SIZE, ALIGN); }
        public static final long x = 0L;
        public static final long y = 4L;
        public static final long down = 8L;
        public static final long key = 12L;
    }
    public static final class AuiTheme {
        public static final int SIZE=24, ALIGN=4;
        public static MemorySegment alloc(Arena a) { return a.allocate(SIZE, ALIGN); }
        public static final long accent = 0L;
        public static final long hover = 4L;
        public static final long pressed = 8L;
        public static final long track = 12L;
        public static final long thumb = 16L;
        public static final long focus = 20L;
    }
    public static final class AuiMotion {
        public static final int SIZE=16, ALIGN=4;
        public static MemorySegment alloc(Arena a) { return a.allocate(SIZE, ALIGN); }
        public static final long value = 0L;
        public static final long start = 4L;
        public static final long target = 8L;
        public static final long elapsed = 12L;
    }
    public static final class AuiEdit {
        public static final int SIZE=32, ALIGN=8;
        public static MemorySegment alloc(Arena a) { return a.allocate(SIZE, ALIGN); }
        public static final long text = 0L;
        public static final long capacity = 8L;
        public static final long length = 12L;
        public static final long caret = 16L;
        public static final long anchor = 20L;
        public static final long offset = 24L;
    }
    public static final class AuiScroll {
        public static final int SIZE=20, ALIGN=4;
        public static MemorySegment alloc(Arena a) { return a.allocate(SIZE, ALIGN); }
        public static final long content = 0L;
        public static final long page = 4L;
        public static final long pos = 8L;
        public static final long drag = 12L;
        public static final long grab = 16L;
    }
    public static final class AuiBox {
        public static final int SIZE=24, ALIGN=4;
        public static MemorySegment alloc(Arena a) { return a.allocate(SIZE, ALIGN); }
        public static final long bounds = 0L;
        public static final long gap = 16L;
        public static final long vertical = 20L;
    }
    public static final class AuiSlot {
        public static final int SIZE=24, ALIGN=4;
        public static MemorySegment alloc(Arena a) { return a.allocate(SIZE, ALIGN); }
        public static final long minimum = 0L;
        public static final long weight = 4L;
        public static final long rect = 8L;
    }
    public static final class AuiGrid {
        public static final int SIZE=28, ALIGN=4;
        public static MemorySegment alloc(Arena a) { return a.allocate(SIZE, ALIGN); }
        public static final long bounds = 0L;
        public static final long columns = 16L;
        public static final long rows = 20L;
        public static final long gap = 24L;
    }
    public static final class AuiFrame {
        public static final int SIZE=20, ALIGN=4;
        public static MemorySegment alloc(Arena a) { return a.allocate(SIZE, ALIGN); }
        public static final long width = 0L;
        public static final long height = 4L;
        public static final long border = 8L;
        public static final long dragWidth = 12L;
        public static final long dragHeight = 16L;
    }
    public static final class AuiCaption {
        public static final int SIZE=24, ALIGN=4;
        public static MemorySegment alloc(Arena a) { return a.allocate(SIZE, ALIGN); }
        public static final long right = 0L;
        public static final long top = 4L;
        public static final long width = 8L;
        public static final long height = 12L;
        public static final long toggleWidth = 16L;
        public static final long gap = 20L;
    }
    public static final class AuiSelect {
        public static final int SIZE=12, ALIGN=4;
        public static MemorySegment alloc(Arena a) { return a.allocate(SIZE, ALIGN); }
        public static final long selected = 0L;
        public static final long highlight = 4L;
        public static final long open = 8L;
    }
    public static final class AuiMessage {
        public static final int SIZE=24, ALIGN=8;
        public static MemorySegment alloc(Arena a) { return a.allocate(SIZE, ALIGN); }
        public static final long type = 0L;
        public static final long x = 4L;
        public static final long y = 8L;
        public static final long value = 12L;
        public static final long text = 16L;
    }
    public static final class AuiNode {
        public static final int SIZE=40, ALIGN=8;
        public static MemorySegment alloc(Arena a) { return a.allocate(SIZE, ALIGN); }
        public static final long rect = 0L;
        public static final long parent = 16L;
        public static final long flags = 20L;
        public static final long handler = 24L;
        public static final long data = 32L;
    }
    public static final class AuiRoute {
        public static final int SIZE=12, ALIGN=4;
        public static MemorySegment alloc(Arena a) { return a.allocate(SIZE, ALIGN); }
        public static final long hot = 0L;
        public static final long capture = 4L;
        public static final long focus = 8L;
    }
    public static final class AuiWindowEvent {
        public static final int SIZE=32, ALIGN=4;
        public static MemorySegment alloc(Arena a) { return a.allocate(SIZE, ALIGN); }
        public static final long kind = 0L;
        public static final long x = 4L;
        public static final long y = 8L;
        public static final long value = 12L;
        public static final long code = 16L;
        public static final long modifiers = 20L;
        public static final long unicode = 24L;
        public static final long serial = 28L;
    }
    public static final class AuiImeState {
        public static final int SIZE=40, ALIGN=8;
        public static MemorySegment alloc(Arena a) { return a.allocate(SIZE, ALIGN); }
        public static final long text = 0L;
        public static final long caret = 8L;
        public static final long anchor = 12L;
        public static final long x = 16L;
        public static final long y = 20L;
        public static final long w = 24L;
        public static final long h = 28L;
        public static final long id = 32L;
        public static final long flags = 36L;
    }
    public static final class AuiImeBatch {
        public static final int SIZE=32, ALIGN=4;
        public static MemorySegment alloc(Arena a) { return a.allocate(SIZE, ALIGN); }
        public static final long id = 0L;
        public static final long before = 4L;
        public static final long after = 8L;
        public static final long begin = 12L;
        public static final long end = 16L;
        public static final long commit_bytes = 20L;
        public static final long preedit_bytes = 24L;
        public static final long serial = 28L;
    }
    public static final class AuiFont {
        public static final int SIZE=24, ALIGN=8;
        public static MemorySegment alloc(Arena a) { return a.allocate(SIZE, ALIGN); }
        public static final long family = 0L;
        public static final long size = 8L;
        public static final long weight = 12L;
        public static final long argb = 16L;
        public static final long flags = 20L;
    }
    public static final class AuiWaylandBlur {
        public static final int SIZE=56, ALIGN=8;
        public static MemorySegment alloc(Arena a) { return a.allocate(SIZE, ALIGN); }
        public static final long ext = 0L;
        public static final long kde = 8L;
        public static final long effect = 16L;
        public static final long surface = 24L;
        public static final long ext_id = 32L;
        public static final long kde_id = 36L;
        public static final long capabilities = 40L;
        public static final long provider = 44L;
        public static final long width = 48L;
        public static final long height = 52L;
    }
    public static final class AuiActionEvent {
        public static final int SIZE=28, ALIGN=4;
        public static MemorySegment alloc(Arena a) { return a.allocate(SIZE, ALIGN); }
        public static final long source = 0L;
        public static final long code = 4L;
        public static final long state = 8L;
        public static final long modifiers = 12L;
        public static final long serial = 16L;
        public static final long action = 20L;
        public static final long scope = 24L;
    }
    public static final class AuiActionBinding {
        public static final int SIZE=20, ALIGN=4;
        public static MemorySegment alloc(Arena a) { return a.allocate(SIZE, ALIGN); }
        public static final long source = 0L;
        public static final long code = 4L;
        public static final long modifiers = 8L;
        public static final long action = 12L;
        public static final long flags = 16L;
    }
    public static final class AuiContact {
        public static final int SIZE=32, ALIGN=4;
        public static MemorySegment alloc(Arena a) { return a.allocate(SIZE, ALIGN); }
        public static final long state = 0L;
        public static final long id = 4L;
        public static final long start_x = 8L;
        public static final long start_y = 12L;
        public static final long x = 16L;
        public static final long y = 20L;
        public static final long start_ms = 24L;
        public static final long last_ms = 28L;
    }
    public static final class AuiTouchEvent {
        public static final int SIZE=24, ALIGN=4;
        public static MemorySegment alloc(Arena a) { return a.allocate(SIZE, ALIGN); }
        public static final long kind = 0L;
        public static final long id = 4L;
        public static final long x = 8L;
        public static final long y = 12L;
        public static final long time_ms = 16L;
        public static final long slop = 20L;
    }
    public static final class AuiTouchResult {
        public static final int SIZE=32, ALIGN=4;
        public static MemorySegment alloc(Arena a) { return a.allocate(SIZE, ALIGN); }
        public static final long kind = 0L;
        public static final long id = 4L;
        public static final long x = 8L;
        public static final long y = 12L;
        public static final long dx = 16L;
        public static final long dy = 20L;
        public static final long time_ms = 24L;
        public static final long elapsed_ms = 28L;
    }
    public static final class AuiKinetic {
        public static final int SIZE=20, ALIGN=4;
        public static MemorySegment alloc(Arena a) { return a.allocate(SIZE, ALIGN); }
        public static final long mode = 0L;
        public static final long id = 4L;
        public static final long speed = 8L;
        public static final long carry = 12L;
        public static final long stamp_ms = 16L;
    }
    public static final class AuiTextMap {
        public static final int SIZE=24, ALIGN=8;
        public static MemorySegment alloc(Arena a) { return a.allocate(SIZE, ALIGN); }
        public static final long text = 0L;
        public static final long breaks = 8L;
        public static final long count = 16L;
        public static final long bytes = 20L;
    }
    public static final class AuiComposition {
        public static final int SIZE=40, ALIGN=8;
        public static MemorySegment alloc(Arena a) { return a.allocate(SIZE, ALIGN); }
        public static final long preedit = 0L;
        public static final long revision = 8L;
        public static final long id = 16L;
        public static final long capacity = 20L;
        public static final long length = 24L;
        public static final long caret = 28L;
        public static final long anchor = 32L;
    }
    public static final class AuiChange {
        public static final int SIZE=40, ALIGN=8;
        public static MemorySegment alloc(Arena a) { return a.allocate(SIZE, ALIGN); }
        public static final long text = 0L;
        public static final long revision = 8L;
        public static final long id = 16L;
        public static final long kind = 20L;
        public static final long before = 24L;
        public static final long after = 28L;
        public static final long caret = 32L;
        public static final long anchor = 36L;
    }
    public static final class AuiTextCell {
        public static final int SIZE=24, ALIGN=4;
        public static MemorySegment alloc(Arena a) { return a.allocate(SIZE, ALIGN); }
        public static final long left = 0L;
        public static final long right = 4L;
        public static final long bounds = 8L;
    }
    public static final class AuiGeometry {
        public static final int SIZE=24, ALIGN=8;
        public static MemorySegment alloc(Arena a) { return a.allocate(SIZE, ALIGN); }
        public static final long kind = 0L;
        public static final long first = 4L;
        public static final long last = 8L;
        public static final long capacity = 12L;
        public static final long rects = 16L;
    }
    public static final class AuiSemantic {
        public static final int SIZE=64, ALIGN=8;
        public static MemorySegment alloc(Arena a) { return a.allocate(SIZE, ALIGN); }
        public static final long id = 0L;
        public static final long parent = 4L;
        public static final long role = 8L;
        public static final long flags = 12L;
        public static final long bounds = 16L;
        public static final long name = 32L;
        public static final long value = 40L;
        public static final long action = 48L;
        public static final long caret = 52L;
        public static final long anchor = 56L;
        public static final long level = 60L;
    }
    public static final class AuiField {
        public static final int SIZE=40, ALIGN=8;
        public static MemorySegment alloc(Arena a) { return a.allocate(SIZE, ALIGN); }
        public static final long edit = 0L;
        public static final long composition = 8L;
        public static final long inner = 16L;
        public static final long focused = 32L;
        public static final long dragging = 36L;
    }
    public static final class AuiFieldEvent {
        public static final int SIZE=32, ALIGN=8;
        public static MemorySegment alloc(Arena a) { return a.allocate(SIZE, ALIGN); }
        public static final long kind = 0L;
        public static final long x = 4L;
        public static final long y = 8L;
        public static final long key = 12L;
        public static final long modifiers = 16L;
        public static final long affinity = 20L;
        public static final long change = 24L;
    }
    public static final class AuiFieldView {
        public static final int SIZE=80, ALIGN=8;
        public static MemorySegment alloc(Arena a) { return a.allocate(SIZE, ALIGN); }
        public static final long cells = 0L;
        public static final long rects = 8L;
        public static final long text = 16L;
        public static final long count = 24L;
        public static final long capacity = 28L;
        public static final long size = 32L;
        public static final long bytes = 36L;
        public static final long caret = 40L;
        public static final long required = 56L;
        public static final long first = 60L;
        public static final long last = 64L;
        public static final long marked_first = 68L;
        public static final long marked_last = 72L;
        public static final long visible = 76L;
    }
    public static final class AuiHistory {
        public static final int SIZE=32, ALIGN=8;
        public static MemorySegment alloc(Arena a) { return a.allocate(SIZE, ALIGN); }
        public static final long slots = 0L;
        public static final long capacity = 8L;
        public static final long next = 12L;
        public static final long undo = 16L;
        public static final long redo = 20L;
        public static final long pending = 24L;
        public static final long id = 28L;
    }
    public static final class AuiFlex {
        public static final int SIZE=32, ALIGN=4;
        public static MemorySegment alloc(Arena a) { return a.allocate(SIZE, ALIGN); }
        public static final long bounds = 0L;
        public static final long gap = 16L;
        public static final long line_gap = 20L;
        public static final long vertical = 24L;
        public static final long wrap = 28L;
    }
    public static final class AuiFlexItem {
        public static final int SIZE=48, ALIGN=4;
        public static MemorySegment alloc(Arena a) { return a.allocate(SIZE, ALIGN); }
        public static final long minimum = 0L;
        public static final long natural = 4L;
        public static final long grow = 8L;
        public static final long cross = 12L;
        public static final long margin_start = 16L;
        public static final long margin_end = 20L;
        public static final long margin_before = 24L;
        public static final long margin_after = 28L;
        public static final long rect = 32L;
    }
    public static final class AuiMenu {
        public static final int SIZE=40, ALIGN=4;
        public static MemorySegment alloc(Arena a) { return a.allocate(SIZE, ALIGN); }
        public static final long choice = 0L;
        public static final long saved_focus = 12L;
        public static final long rect = 16L;
        public static final long first = 32L;
        public static final long visible = 36L;
    }
    public static final class AuiMenuSpec {
        public static final int SIZE=64, ALIGN=8;
        public static MemorySegment alloc(Arena a) { return a.allocate(SIZE, ALIGN); }
        public static final long viewport = 0L;
        public static final long anchor = 16L;
        public static final long enabled = 32L;
        public static final long count = 40L;
        public static final long row_height = 44L;
        public static final long width = 48L;
        public static final long gap = 52L;
        public static final long focus_id = 56L;
    }
    public static final class AuiMenuEvent {
        public static final int SIZE=12, ALIGN=4;
        public static MemorySegment alloc(Arena a) { return a.allocate(SIZE, ALIGN); }
        public static final long kind = 0L;
        public static final long x = 4L;
        public static final long y = 8L;
    }
    public static final class AuiVirtualList {
        public static final int SIZE=48, ALIGN=8;
        public static MemorySegment alloc(Arena a) { return a.allocate(SIZE, ALIGN); }
        public static final long anchor_id = 0L;
        public static final long selected_id = 8L;
        public static final long offset = 16L;
        public static final long follow = 20L;
        public static final long first = 24L;
        public static final long last = 28L;
        public static final long visible_first = 32L;
        public static final long visible_last = 36L;
        public static final long first_y = 40L;
        public static final long selected_index = 44L;
    }
    public static final class AuiVirtualSource {
        public static final int SIZE=32, ALIGN=8;
        public static MemorySegment alloc(Arena a) { return a.allocate(SIZE, ALIGN); }
        public static final long ids = 0L;
        public static final long first_id = 8L;
        public static final long count = 16L;
        public static final long row_height = 20L;
        public static final long height = 24L;
        public static final long delta = 28L;
    }
    public static final class AuiSoftWrap {
        public static final int SIZE=8, ALIGN=4;
        public static MemorySegment alloc(Arena a) { return a.allocate(SIZE, ALIGN); }
        public static final long width = 0L;
        public static final long line_height = 4L;
    }
    public static final class AuiMultiEdit {
        public static final int SIZE=56, ALIGN=8;
        public static MemorySegment alloc(Arena a) { return a.allocate(SIZE, ALIGN); }
        public static final long edit = 0L;
        public static final long composition = 8L;
        public static final long history = 16L;
        public static final long cells = 24L;
        public static final long breaks = 32L;
        public static final long count = 40L;
        public static final long wrap = 44L;
    }
    public static final class AuiMultiEvent {
        public static final int SIZE=40, ALIGN=8;
        public static MemorySegment alloc(Arena a) { return a.allocate(SIZE, ALIGN); }
        public static final long kind = 0L;
        public static final long x = 4L;
        public static final long y = 8L;
        public static final long extend = 12L;
        public static final long affinity = 16L;
        public static final long capacity = 20L;
        public static final long rects = 24L;
        public static final long change = 32L;
    }
    public static final class AuiDamage {
        public static final int SIZE=40, ALIGN=4;
        public static MemorySegment alloc(Arena a) { return a.allocate(SIZE, ALIGN); }
        public static final long width = 0L;
        public static final long height = 4L;
        public static final long left0 = 8L;
        public static final long top0 = 12L;
        public static final long right0 = 16L;
        public static final long bottom0 = 20L;
        public static final long left1 = 24L;
        public static final long top1 = 28L;
        public static final long right1 = 32L;
        public static final long bottom1 = 36L;
    }
    public static final class AuiWaitSource {
        public static final int SIZE=32, ALIGN=8;
        public static MemorySegment alloc(Arena a) { return a.allocate(SIZE, ALIGN); }
        public static final long window = 0L;
        public static final long deadline_ms = 8L;
        public static final long fd = 16L;
        public static final long events = 20L;
        public static final long revents = 24L;
        public static final long reserved = 28L;
    }
    public static final class AuiAndroidContent {
        public static final int SIZE=16, ALIGN=4;
        public static MemorySegment alloc(Arena a) { return a.allocate(SIZE, ALIGN); }
        public static final long left = 0L;
        public static final long top = 4L;
        public static final long right = 8L;
        public static final long bottom = 12L;
    }
    public static final class AuiAndroidImeRange {
        public static final int SIZE=16, ALIGN=4;
        public static MemorySegment alloc(Arena a) { return a.allocate(SIZE, ALIGN); }
        public static final long anchor = 0L;
        public static final long caret = 4L;
        public static final long composing_start = 8L;
        public static final long composing_end = 12L;
    }
    public static final class AuiIosLayout {
        public static final int SIZE=28, ALIGN=4;
        public static MemorySegment alloc(Arena a) { return a.allocate(SIZE, ALIGN); }
        public static final long width = 0L;
        public static final long height = 4L;
        public static final long scale_milli = 8L;
        public static final long top = 12L;
        public static final long left = 16L;
        public static final long bottom = 20L;
        public static final long right = 24L;
    }
    public static final class AuiIosText {
        public static final int SIZE=36, ALIGN=4;
        public static MemorySegment alloc(Arena a) { return a.allocate(SIZE, ALIGN); }
        public static final long bytes = 0L;
        public static final long selection_start = 4L;
        public static final long selection_length = 8L;
        public static final long marked_start = 12L;
        public static final long marked_length = 16L;
        public static final long caret = 20L;
    }
    public static final class AuiPortalWait {
        public static final int SIZE=16, ALIGN=8;
        public static MemorySegment alloc(Arena a) { return a.allocate(SIZE, ALIGN); }
        public static final long deadline_us = 0L;
        public static final long fd = 8L;
        public static final long events = 12L;
    }
    public static final class AuiAndroidTree {
        public static final int SIZE=24, ALIGN=8;
        public static MemorySegment alloc(Arena a) { return a.allocate(SIZE, ALIGN); }
        public static final long uri = 0L;
        public static final long capacity = 8L;
        public static final long bytes = 12L;
        public static final long flags = 16L;
    }
    public static final class AuiAndroidAction {
        public static final int SIZE=16, ALIGN=4;
        public static MemorySegment alloc(Arena a) { return a.allocate(SIZE, ALIGN); }
        public static final long id = 0L;
        public static final long action = 4L;
        public static final long operation = 8L;
        public static final long reserved = 12L;
    }
    public static final class AuiIosAccessItem {
        public static final int SIZE=72, ALIGN=8;
        public static MemorySegment alloc(Arena a) { return a.allocate(SIZE, ALIGN); }
        public static final long semantic = 0L;
        public static final long field = 64L;
    }
    public static final int AUI_LAYOUT_SYSTEM = 0;
    public static final int AUI_LAYOUT_FLOATING = 1;
    public static final int AUI_LAYOUT_TILED = 2;
    public static final int AUI_BUTTON = 1;
    public static final int AUI_SWITCH = 2;
    public static final int AUI_SLIDER = 3;
    public static final int AUI_CHECKBOX = 4;
    public static final int AUI_RADIO = 5;
    public static final int AUI_TAB = 9;
    public static final int AUI_BACKTAB = -9;
    public static final int AUI_ENTER = 13;
    public static final int AUI_SPACE = 32;
    public static final int AUI_LEFT = 37;
    public static final int AUI_RIGHT = 39;
    public static final int AUI_HOT = 1;
    public static final int AUI_PRESSED = 2;
    public static final int AUI_FOCUSED = 4;
    public static final int AUI_SWITCH_TWEEN = 8;
    public static final int AUI_EDIT_LEFT = 1;
    public static final int AUI_EDIT_RIGHT = 2;
    public static final int AUI_EDIT_HOME = 3;
    public static final int AUI_EDIT_END = 4;
    public static final int AUI_EDIT_BACKSPACE = 5;
    public static final int AUI_EDIT_DELETE = 6;
    public static final int AUI_EDIT_ALL = 7;
    public static final int AUI_LINE_HOME = 1;
    public static final int AUI_LINE_END = 2;
    public static final int AUI_LINE_UP = 3;
    public static final int AUI_LINE_DOWN = 4;
    public static final int AUI_CLIENT = 0;
    public static final int AUI_DRAG = 1;
    public static final int AUI_NW = 2;
    public static final int AUI_N = 3;
    public static final int AUI_NE = 4;
    public static final int AUI_E = 5;
    public static final int AUI_SE = 6;
    public static final int AUI_S = 7;
    public static final int AUI_SW = 8;
    public static final int AUI_W = 9;
    public static final int AUI_OPEN = -1;
    public static final int AUI_NEXT = -2;
    public static final int AUI_PREV = -3;
    public static final int AUI_COMMIT = -4;
    public static final int AUI_CANCEL = -5;
    public static final int AUI_MOVE = 1;
    public static final int AUI_DOWN = 2;
    public static final int AUI_UP = 3;
    public static final int AUI_WHEEL = 4;
    public static final int AUI_KEY = 5;
    public static final int AUI_TEXT = 6;
    public static final int AUI_LOST = 7;
    public static final int AUI_DISABLED = 1;
    public static final int AUI_HIDDEN = 2;
    public static final int AUI_FOCUSABLE = 4;
    public static final int AUI_PASS_THROUGH = 8;
    public static final int AUI_WIN_RESIZE = 1;
    public static final int AUI_WIN_CLOSE = 2;
    public static final int AUI_WIN_MOTION = 3;
    public static final int AUI_WIN_BUTTON = 4;
    public static final int AUI_WIN_WHEEL = 5;
    public static final int AUI_WIN_KEY = 6;
    public static final int AUI_WIN_BLUR = 7;
    public static final int AUI_WIN_LEAVE = 8;
    public static final int AUI_WIN_READY = 9;
    public static final int AUI_WIN_RESET = 10;
    public static final int AUI_WIN_IME = 11;
    public static final int AUI_WIN_SELECTION = 12;
    public static final int AUI_WIN_PASTE = 13;
    public static final int AUI_WIN_DRAG_ENTER = 14;
    public static final int AUI_WIN_DRAG_MOTION = 15;
    public static final int AUI_WIN_DRAG_LEAVE = 16;
    public static final int AUI_WIN_DROP = 17;
    public static final int AUI_WIN_DRAG_FINISHED = 18;
    public static final int AUI_WIN_DRAG_CANCELLED = 19;
    public static final int AUI_WIN_SENT = 20;
    public static final int AUI_KEY_RELEASE = 0;
    public static final int AUI_KEY_PRESS = 1;
    public static final int AUI_KEY_REPEAT = 2;
    public static final int AUI_DATA_INVALID = -1;
    public static final int AUI_DATA_IO = -2;
    public static final int AUI_DATA_TOO_LARGE = -3;
    public static final int AUI_DATA_TIMEOUT = -4;
    public static final int AUI_DATA_BUSY = -5;
    public static final int AUI_DATA_UNAVAILABLE = -6;
    public static final int AUI_WIN_MINIMIZE = 1;
    public static final int AUI_WIN_MAXIMIZE = 2;
    public static final int AUI_WIN_RESTORE = 3;
    public static final int AUI_WIN_MOVE = 4;
    public static final int AUI_WIN_RESIZE_EDGE = 5;
    public static final int AUI_WIN_GLASS = 6;
    public static final int AUI_IME_PASSWORD = 1;
    public static final int AUI_IME_EXTERNAL = 2;
    public static final int AUI_DRAG_TEXT = 1;
    public static final int AUI_DRAG_URI = 2;
    public static final int AUI_LABEL_CENTER = 1;
    public static final int AUI_LABEL_RIGHT = 2;
    public static final int AUI_LABEL_ELLIPSIS = 4;
    public static final int AUI_WL_NONE = 0;
    public static final int AUI_WL_EXT = 1;
    public static final int AUI_WL_KDE = 2;
    public static final int AUI_ACTION_KEY = 1;
    public static final int AUI_ACTION_BUTTON = 2;
    public static final int AUI_ACTION_MENU = 3;
    public static final int AUI_ACTION_FOCUS = 4;
    public static final int AUI_ACTION_CAPTURE_LOST = 5;
    public static final int AUI_ACTION_RESET = 6;
    public static final int AUI_ACTION_RELEASE = 0;
    public static final int AUI_ACTION_PRESS = 1;
    public static final int AUI_ACTION_REPEAT = 2;
    public static final int AUI_MOD_SHIFT = 1;
    public static final int AUI_MOD_CTRL = 2;
    public static final int AUI_MOD_ALT = 4;
    public static final int AUI_MOD_META = 8;
    public static final int AUI_BIND_REPEAT = 1;
    public static final int AUI_BIND_DISABLED = 2;
    public static final int AUI_TOUCH_INVALID = -1;
    public static final int AUI_TOUCH_NONE = 0;
    public static final int AUI_TOUCH_DOWN = 1;
    public static final int AUI_TOUCH_MOVE = 2;
    public static final int AUI_TOUCH_UP = 3;
    public static final int AUI_TOUCH_CANCEL = 4;
    public static final int AUI_TOUCH_CANCEL_ALL = 5;
    public static final int AUI_TOUCH_TIMER = 6;
    public static final int AUI_TOUCH_DRAG = 7;
    public static final int AUI_TOUCH_TAP = 8;
    public static final int AUI_TOUCH_END = 9;
    public static final int AUI_TOUCH_HELD = 10;
    public static final int AUI_INDEX_UTF8 = 0;
    public static final int AUI_INDEX_UTF16 = 1;
    public static final int AUI_INDEX_SCALAR = 2;
    public static final int AUI_INDEX_GRAPHEME = 3;
    public static final int AUI_TX_PREEDIT = 1;
    public static final int AUI_TX_COMMIT = 2;
    public static final int AUI_TX_SELECT = 3;
    public static final int AUI_TX_CANCEL = 4;
    public static final int AUI_TX_PASTE = 5;
    public static final int AUI_TX_STALE = -1;
    public static final int AUI_TX_REJECT = 0;
    public static final int AUI_TX_OK = 1;
    public static final int AUI_GEOM_MEASURE = 1;
    public static final int AUI_GEOM_HIT = 2;
    public static final int AUI_GEOM_CARET = 3;
    public static final int AUI_GEOM_SELECTION = 4;
    public static final int AUI_ROLE_BUTTON = 1;
    public static final int AUI_ROLE_FIELD = 2;
    public static final int AUI_ROLE_TOGGLE = 3;
    public static final int AUI_ROLE_PROGRESS = 4;
    public static final int AUI_ROLE_MENU = 5;
    public static final int AUI_ROLE_LIST = 6;
    public static final int AUI_ROLE_ITEM = 7;
    public static final int AUI_ROLE_LABEL = 8;
    public static final int AUI_SEM_PROTECTED = 1;
    public static final int AUI_SEM_DISABLED = 2;
    public static final int AUI_SEM_FOCUSED = 4;
    public static final int AUI_SEM_CHECKED = 8;
    public static final int AUI_SEM_HIDDEN = 16;
    public static final int AUI_FIELD_FOCUS = 1;
    public static final int AUI_FIELD_BLUR = 2;
    public static final int AUI_FIELD_DOWN = 3;
    public static final int AUI_FIELD_DRAG = 4;
    public static final int AUI_FIELD_UP = 5;
    public static final int AUI_FIELD_KEY = 6;
    public static final int AUI_FIELD_CHANGE = 7;
    public static final int AUI_FIELD_DISPLAY = 8;
    public static final int AUI_FIELD_LAYOUT = 9;
    public static final int AUI_FIELD_SHIFT = 1;
    public static final int AUI_FIELD_SHORTCUT = 2;
    public static final int AUI_FIELD_STALE = -1;
    public static final int AUI_FIELD_IGNORED = 0;
    public static final int AUI_FIELD_OK = 1;
    public static final int AUI_FIELD_CHANGED = 2;
    public static final int AUI_FIELD_COPY = 3;
    public static final int AUI_FIELD_CUT = 4;
    public static final int AUI_FIELD_PASTE = 5;
    public static final int AUI_FIELD_UNDO = 6;
    public static final int AUI_FIELD_REDO = 7;
    public static final int AUI_HISTORY_BEGIN = 1;
    public static final int AUI_HISTORY_END = 2;
    public static final int AUI_HISTORY_UNDO = 3;
    public static final int AUI_HISTORY_REDO = 4;
    public static final int AUI_MENU_HOVER = -6;
    public static final int AUI_MENU_TAP = -7;
    public static final int AUI_MENU_BLUR = -8;
    public static final int AUI_MENU_LAYOUT = -9;
    public static final int AUI_MENU_HANDLED = -1;
    public static final int AUI_MENU_CLOSED = -2;
    public static final int AUI_WRAP_AVOID = 0;
    public static final int AUI_WRAP_ALLOW = 1;
    public static final int AUI_WRAP_FORCE = 2;
    public static final int AUI_MULTI_WRAP = 1;
    public static final int AUI_MULTI_CHANGE = 2;
    public static final int AUI_MULTI_UNDO = 3;
    public static final int AUI_MULTI_REDO = 4;
    public static final int AUI_MULTI_SELECTION = 5;
    public static final int AUI_MULTI_CARET = 6;
    public static final int AUI_MULTI_HIT = 7;
    public static final int AUI_MULTI_UP = 8;
    public static final int AUI_MULTI_DOWN = 9;
    public static final int AUI_WIN_FRAME = 21;
    public static final int AUI_WAIT_READ = 1;
    public static final int AUI_WAIT_WRITE = 4;
    public static final int AUI_WAIT_ERROR = 8;
    public static final int AUI_WAIT_HANGUP = 16;
    public static final int AUI_WAIT_INVALID = 32;
    public static final int AUI_WAIT_TIMER = 65536;
    public static final int AUI_WAIT_WINDOW = 131072;
    public static final int AUI_WAIT_MAX = 16;
    public static final int AUI_DECOR_QUERY = -1;
    public static final int AUI_DECOR_AUTO = 0;
    public static final int AUI_DECOR_CLIENT = 1;
    public static final int AUI_DECOR_HANDOFF = 2;
    public static final int AUI_DECOR_DRAW = 1;
    public static final int AUI_DECOR_SERVER = 2;
    public static final int AUI_DECOR_MAXIMIZED = 4;
    public static final int AUI_DECOR_FULLSCREEN = 8;
    public static final int AUI_DECOR_ACTIVE = 16;
    public static final int AUI_DECOR_PROTOCOL = 32;
    public static final int AUI_DECOR_WAITING = 64;
    public static final int AUI_ANDROID_CREATE = 1;
    public static final int AUI_ANDROID_START = 2;
    public static final int AUI_ANDROID_RESUME = 3;
    public static final int AUI_ANDROID_SAVE = 4;
    public static final int AUI_ANDROID_PAUSE = 5;
    public static final int AUI_ANDROID_STOP = 6;
    public static final int AUI_ANDROID_DESTROY = 7;
    public static final int AUI_ANDROID_FOCUS = 8;
    public static final int AUI_ANDROID_BLUR = 9;
    public static final int AUI_ANDROID_WINDOW = 10;
    public static final int AUI_ANDROID_WINDOW_LOST = 11;
    public static final int AUI_ANDROID_DRAW = 12;
    public static final int AUI_ANDROID_CONTENT = 13;
    public static final int AUI_ANDROID_CONFIG = 14;
    public static final int AUI_ANDROID_LOW_MEMORY = 15;
    public static final int AUI_ANDROID_TOUCH = 16;
    public static final int AUI_ANDROID_BACK = 17;
    public static final int AUI_ANDROID_HANDLED = 1;
    public static final int AUI_ANDROID_REDRAW = 2;
    public static final int AUI_IOS_LAYOUT = 1;
    public static final int AUI_IOS_DRAW = 2;
    public static final int AUI_IOS_TOUCH = 3;
    public static final int AUI_IOS_ACTIVE = 4;
    public static final int AUI_IOS_INACTIVE = 5;
    public static final int AUI_IOS_BACKGROUND = 6;
    public static final int AUI_IOS_FOREGROUND = 7;
    public static final int AUI_IOS_LOW_MEMORY = 8;
    public static final int AUI_IOS_TEXT = 9;
    public static final int AUI_PORTAL_ERROR = -1;
    public static final int AUI_PORTAL_WAIT = 0;
    public static final int AUI_PORTAL_OK = 1;
    public static final int AUI_PORTAL_CANCELLED = 2;
    public static final int AUI_ATSPI_FOCUS = 101;
    public static final int AUI_ATSPI_ACTIVATE = 102;
    public static final int AUI_ATSPI_SET_TEXT = 103;
    public static final int AUI_ATSPI_SELECT = 104;
    public static final int AUI_ATSPI_INSERT = 105;
    public static final int AUI_ATSPI_DELETE = 106;
    public static final int AUI_TREE_READ = 1;
    public static final int AUI_TREE_WRITE = 2;
    public static final int AUI_TREE_PERSISTABLE = 64;
    public static final int AUI_TREE_ERROR = -1;
    public static final int AUI_TREE_IDLE = 0;
    public static final int AUI_TREE_PENDING = 1;
    public static final int AUI_TREE_READY = 2;
    public static final int AUI_TREE_CANCELLED = 3;
    public static final int AUI_ANDROID_ACCESS_ACTION = 18;
    public static final int AUI_ACCESS_FOCUS = 1;
    public static final int AUI_ACCESS_CLEAR_FOCUS = 2;
    public static final int AUI_ACCESS_CLICK = 16;
    public static final int AUI_IOS_PICK_FILE = 1;
    public static final int AUI_IOS_PICK_FOLDER = 2;
    public static final int AUI_IOS_PICK_RESULT = 100;
    public static final int AUI_IOS_PICK_INVALID = -2;
    public static final int AUI_IOS_PICK_DENIED = -1;
    public static final int AUI_IOS_PICK_CANCELLED = 0;
    public static final int AUI_IOS_PICK_GRANTED = 1;
    public static final int AUI_IOS_ACCESS_ACTIVATE = 101;
    public static final int AUI_IOS_ACCESS_FOCUS = 102;
    public MemorySegment aui_manifest() throws Throwable {
        return (MemorySegment) bind("aui_manifest", FunctionDescriptor.of(ADDRESS)).invokeExact();
    }
    public int aui_bitmap_text(MemorySegment p0, MemorySegment p1, MemorySegment p2, MemorySegment p3) throws Throwable {
        return (int) bind("aui_bitmap_text", FunctionDescriptor.of(JAVA_INT, ADDRESS, ADDRESS, ADDRESS, ADDRESS)).invokeExact(p0, p1, p2, p3);
    }
    public void aui_round(MemorySegment p0, MemorySegment p1, int p2, int p3) throws Throwable {
        bind("aui_round", FunctionDescriptor.ofVoid(ADDRESS, ADDRESS, JAVA_INT, JAVA_INT)).invokeExact(p0, p1, p2, p3);
    }
    public void aui_blur(MemorySegment p0, MemorySegment p1, int p2, int p3, int p4) throws Throwable {
        bind("aui_blur", FunctionDescriptor.ofVoid(ADDRESS, ADDRESS, JAVA_INT, JAVA_INT, JAVA_INT)).invokeExact(p0, p1, p2, p3, p4);
    }
    public int aui_glass(MemorySegment p0, MemorySegment p1, int p2, int p3, int p4, MemorySegment p5, MemorySegment p6) throws Throwable {
        return (int) bind("aui_glass", FunctionDescriptor.of(JAVA_INT, ADDRESS, ADDRESS, JAVA_INT, JAVA_INT, JAVA_INT, ADDRESS, ADDRESS)).invokeExact(p0, p1, p2, p3, p4, p5, p6);
    }
    public int aui_event(MemorySegment p0, MemorySegment p1, int p2, MemorySegment p3) throws Throwable {
        return (int) bind("aui_event", FunctionDescriptor.of(JAVA_INT, ADDRESS, ADDRESS, JAVA_INT, ADDRESS)).invokeExact(p0, p1, p2, p3);
    }
    public MemorySegment aui_theme() throws Throwable {
        return (MemorySegment) bind("aui_theme", FunctionDescriptor.of(ADDRESS)).invokeExact();
    }
    public void aui_paint(MemorySegment p0, MemorySegment p1, MemorySegment p2, int p3) throws Throwable {
        bind("aui_paint", FunctionDescriptor.ofVoid(ADDRESS, ADDRESS, ADDRESS, JAVA_INT)).invokeExact(p0, p1, p2, p3);
    }
    public void aui_paint_dpi(MemorySegment p0, MemorySegment p1, MemorySegment p2, int p3, int p4) throws Throwable {
        bind("aui_paint_dpi", FunctionDescriptor.ofVoid(ADDRESS, ADDRESS, ADDRESS, JAVA_INT, JAVA_INT)).invokeExact(p0, p1, p2, p3, p4);
    }
    public int aui_event_dpi(MemorySegment p0, MemorySegment p1, int p2, MemorySegment p3, int p4) throws Throwable {
        return (int) bind("aui_event_dpi", FunctionDescriptor.of(JAVA_INT, ADDRESS, ADDRESS, JAVA_INT, ADDRESS, JAVA_INT)).invokeExact(p0, p1, p2, p3, p4);
    }
    public int aui_animate(MemorySegment p0, int p1, int p2, int p3) throws Throwable {
        return (int) bind("aui_animate", FunctionDescriptor.of(JAVA_INT, ADDRESS, JAVA_INT, JAVA_INT, JAVA_INT)).invokeExact(p0, p1, p2, p3);
    }
    public void aui_crossfade(MemorySegment p0, MemorySegment p1, int p2, int p3) throws Throwable {
        bind("aui_crossfade", FunctionDescriptor.ofVoid(ADDRESS, ADDRESS, JAVA_INT, JAVA_INT)).invokeExact(p0, p1, p2, p3);
    }
    public void aui_matte(MemorySegment p0, MemorySegment p1, int p2) throws Throwable {
        bind("aui_matte", FunctionDescriptor.ofVoid(ADDRESS, ADDRESS, JAVA_INT)).invokeExact(p0, p1, p2);
    }
    public int aui_edit_init(MemorySegment p0, MemorySegment p1, int p2) throws Throwable {
        return (int) bind("aui_edit_init", FunctionDescriptor.of(JAVA_INT, ADDRESS, ADDRESS, JAVA_INT)).invokeExact(p0, p1, p2);
    }
    public int aui_edit_insert(MemorySegment p0, MemorySegment p1) throws Throwable {
        return (int) bind("aui_edit_insert", FunctionDescriptor.of(JAVA_INT, ADDRESS, ADDRESS)).invokeExact(p0, p1);
    }
    public int aui_edit_apply_ime(MemorySegment p0, int p1, int p2, MemorySegment p3) throws Throwable {
        return (int) bind("aui_edit_apply_ime", FunctionDescriptor.of(JAVA_INT, ADDRESS, JAVA_INT, JAVA_INT, ADDRESS)).invokeExact(p0, p1, p2, p3);
    }
    public int aui_edit_insert_lines(MemorySegment p0, MemorySegment p1) throws Throwable {
        return (int) bind("aui_edit_insert_lines", FunctionDescriptor.of(JAVA_INT, ADDRESS, ADDRESS)).invokeExact(p0, p1);
    }
    public void aui_edit_line_key(MemorySegment p0, int p1, int p2) throws Throwable {
        bind("aui_edit_line_key", FunctionDescriptor.ofVoid(ADDRESS, JAVA_INT, JAVA_INT)).invokeExact(p0, p1, p2);
    }
    public void aui_edit_move(MemorySegment p0, int p1, int p2) throws Throwable {
        bind("aui_edit_move", FunctionDescriptor.ofVoid(ADDRESS, JAVA_INT, JAVA_INT)).invokeExact(p0, p1, p2);
    }
    public void aui_edit_key(MemorySegment p0, int p1, int p2) throws Throwable {
        bind("aui_edit_key", FunctionDescriptor.ofVoid(ADDRESS, JAVA_INT, JAVA_INT)).invokeExact(p0, p1, p2);
    }
    public void aui_edit_reveal(MemorySegment p0, int p1, int p2) throws Throwable {
        bind("aui_edit_reveal", FunctionDescriptor.ofVoid(ADDRESS, JAVA_INT, JAVA_INT)).invokeExact(p0, p1, p2);
    }
    public void aui_edit_paint(MemorySegment p0, MemorySegment p1, MemorySegment p2, MemorySegment p3, int p4, int p5, int p6, int p7, MemorySegment p8) throws Throwable {
        bind("aui_edit_paint", FunctionDescriptor.ofVoid(ADDRESS, ADDRESS, ADDRESS, ADDRESS, JAVA_INT, JAVA_INT, JAVA_INT, JAVA_INT, ADDRESS)).invokeExact(p0, p1, p2, p3, p4, p5, p6, p7, p8);
    }
    public void aui_scroll_range(MemorySegment p0, int p1, int p2) throws Throwable {
        bind("aui_scroll_range", FunctionDescriptor.ofVoid(ADDRESS, JAVA_INT, JAVA_INT)).invokeExact(p0, p1, p2);
    }
    public void aui_scroll_by(MemorySegment p0, int p1) throws Throwable {
        bind("aui_scroll_by", FunctionDescriptor.ofVoid(ADDRESS, JAVA_INT)).invokeExact(p0, p1);
    }
    public void aui_scroll_thumb(MemorySegment p0, MemorySegment p1, MemorySegment p2) throws Throwable {
        bind("aui_scroll_thumb", FunctionDescriptor.ofVoid(ADDRESS, ADDRESS, ADDRESS)).invokeExact(p0, p1, p2);
    }
    public int aui_scroll_pointer(MemorySegment p0, MemorySegment p1, int p2, int p3, int p4) throws Throwable {
        return (int) bind("aui_scroll_pointer", FunctionDescriptor.of(JAVA_INT, ADDRESS, ADDRESS, JAVA_INT, JAVA_INT, JAVA_INT)).invokeExact(p0, p1, p2, p3, p4);
    }
    public void aui_scroll_paint(MemorySegment p0, MemorySegment p1, MemorySegment p2, MemorySegment p3) throws Throwable {
        bind("aui_scroll_paint", FunctionDescriptor.ofVoid(ADDRESS, ADDRESS, ADDRESS, ADDRESS)).invokeExact(p0, p1, p2, p3);
    }
    public int aui_hscroll_pointer(MemorySegment p0, MemorySegment p1, int p2, int p3, int p4) throws Throwable {
        return (int) bind("aui_hscroll_pointer", FunctionDescriptor.of(JAVA_INT, ADDRESS, ADDRESS, JAVA_INT, JAVA_INT, JAVA_INT)).invokeExact(p0, p1, p2, p3, p4);
    }
    public void aui_hscroll_paint(MemorySegment p0, MemorySegment p1, MemorySegment p2, MemorySegment p3) throws Throwable {
        bind("aui_hscroll_paint", FunctionDescriptor.ofVoid(ADDRESS, ADDRESS, ADDRESS, ADDRESS)).invokeExact(p0, p1, p2, p3);
    }
    public int aui_box(MemorySegment p0, MemorySegment p1, int p2) throws Throwable {
        return (int) bind("aui_box", FunctionDescriptor.of(JAVA_INT, ADDRESS, ADDRESS, JAVA_INT)).invokeExact(p0, p1, p2);
    }
    public int aui_grid_cell(MemorySegment p0, int p1, MemorySegment p2) throws Throwable {
        return (int) bind("aui_grid_cell", FunctionDescriptor.of(JAVA_INT, ADDRESS, JAVA_INT, ADDRESS)).invokeExact(p0, p1, p2);
    }
    public int aui_focus_next(long p0, int p1, int p2) throws Throwable {
        return (int) bind("aui_focus_next", FunctionDescriptor.of(JAVA_INT, JAVA_LONG, JAVA_INT, JAVA_INT)).invokeExact(p0, p1, p2);
    }
    public int aui_hit(MemorySegment p0, int p1, int p2, int p3) throws Throwable {
        return (int) bind("aui_hit", FunctionDescriptor.of(JAVA_INT, ADDRESS, JAVA_INT, JAVA_INT, JAVA_INT)).invokeExact(p0, p1, p2, p3);
    }
    public int aui_frame_hit(MemorySegment p0, int p1, int p2) throws Throwable {
        return (int) bind("aui_frame_hit", FunctionDescriptor.of(JAVA_INT, ADDRESS, JAVA_INT, JAVA_INT)).invokeExact(p0, p1, p2);
    }
    public int aui_caption_layout(MemorySegment p0, MemorySegment p1) throws Throwable {
        return (int) bind("aui_caption_layout", FunctionDescriptor.of(JAVA_INT, ADDRESS, ADDRESS)).invokeExact(p0, p1);
    }
    public void aui_caption_icon(MemorySegment p0, MemorySegment p1, int p2, int p3) throws Throwable {
        bind("aui_caption_icon", FunctionDescriptor.ofVoid(ADDRESS, ADDRESS, JAVA_INT, JAVA_INT)).invokeExact(p0, p1, p2, p3);
    }
    public int aui_viewport(MemorySegment p0, int p1, int p2, int p3) throws Throwable {
        return (int) bind("aui_viewport", FunctionDescriptor.of(JAVA_INT, ADDRESS, JAVA_INT, JAVA_INT, JAVA_INT)).invokeExact(p0, p1, p2, p3);
    }
    public int aui_step(MemorySegment p0, int p1, int p2, int p3) throws Throwable {
        return (int) bind("aui_step", FunctionDescriptor.of(JAVA_INT, ADDRESS, JAVA_INT, JAVA_INT, JAVA_INT)).invokeExact(p0, p1, p2, p3);
    }
    public int aui_select(MemorySegment p0, long p1, int p2) throws Throwable {
        return (int) bind("aui_select", FunctionDescriptor.of(JAVA_INT, ADDRESS, JAVA_LONG, JAVA_INT)).invokeExact(p0, p1, p2);
    }
    public int aui_popup(MemorySegment p0, MemorySegment p1, MemorySegment p2, int p3) throws Throwable {
        return (int) bind("aui_popup", FunctionDescriptor.of(JAVA_INT, ADDRESS, ADDRESS, ADDRESS, JAVA_INT)).invokeExact(p0, p1, p2, p3);
    }
    public int aui_align(MemorySegment p0, MemorySegment p1, int p2, int p3) throws Throwable {
        return (int) bind("aui_align", FunctionDescriptor.of(JAVA_INT, ADDRESS, ADDRESS, JAVA_INT, JAVA_INT)).invokeExact(p0, p1, p2, p3);
    }
    public void aui_progress(MemorySegment p0, MemorySegment p1, int p2, MemorySegment p3) throws Throwable {
        bind("aui_progress", FunctionDescriptor.ofVoid(ADDRESS, ADDRESS, JAVA_INT, ADDRESS)).invokeExact(p0, p1, p2, p3);
    }
    public int aui_dispatch(MemorySegment p0, MemorySegment p1, int p2, MemorySegment p3) throws Throwable {
        return (int) bind("aui_dispatch", FunctionDescriptor.of(JAVA_INT, ADDRESS, ADDRESS, JAVA_INT, ADDRESS)).invokeExact(p0, p1, p2, p3);
    }
    public MemorySegment aui_window_create(MemorySegment p0, MemorySegment p1, int p2, int p3) throws Throwable {
        return (MemorySegment) bind("aui_window_create", FunctionDescriptor.of(ADDRESS, ADDRESS, ADDRESS, JAVA_INT, JAVA_INT)).invokeExact(p0, p1, p2, p3);
    }
    public void aui_window_destroy(MemorySegment p0) throws Throwable {
        bind("aui_window_destroy", FunctionDescriptor.ofVoid(ADDRESS)).invokeExact(p0);
    }
    public int aui_window_poll(MemorySegment p0, MemorySegment p1, int p2) throws Throwable {
        return (int) bind("aui_window_poll", FunctionDescriptor.of(JAVA_INT, ADDRESS, ADDRESS, JAVA_INT)).invokeExact(p0, p1, p2);
    }
    public MemorySegment aui_window_payload(MemorySegment p0, MemorySegment p1) throws Throwable {
        return (MemorySegment) bind("aui_window_payload", FunctionDescriptor.of(ADDRESS, ADDRESS, ADDRESS)).invokeExact(p0, p1);
    }
    public int aui_ime_focus(MemorySegment p0, MemorySegment p1) throws Throwable {
        return (int) bind("aui_ime_focus", FunctionDescriptor.of(JAVA_INT, ADDRESS, ADDRESS)).invokeExact(p0, p1);
    }
    public int aui_clipboard_set(MemorySegment p0, MemorySegment p1, int p2) throws Throwable {
        return (int) bind("aui_clipboard_set", FunctionDescriptor.of(JAVA_INT, ADDRESS, ADDRESS, JAVA_INT)).invokeExact(p0, p1, p2);
    }
    public int aui_clipboard_request(MemorySegment p0) throws Throwable {
        return (int) bind("aui_clipboard_request", FunctionDescriptor.of(JAVA_INT, ADDRESS)).invokeExact(p0);
    }
    public int aui_drag_target(MemorySegment p0, int p1) throws Throwable {
        return (int) bind("aui_drag_target", FunctionDescriptor.of(JAVA_INT, ADDRESS, JAVA_INT)).invokeExact(p0, p1);
    }
    public int aui_drag_start(MemorySegment p0, int p1, MemorySegment p2, int p3) throws Throwable {
        return (int) bind("aui_drag_start", FunctionDescriptor.of(JAVA_INT, ADDRESS, JAVA_INT, ADDRESS, JAVA_INT)).invokeExact(p0, p1, p2, p3);
    }
    public int aui_window_begin(MemorySegment p0, MemorySegment p1) throws Throwable {
        return (int) bind("aui_window_begin", FunctionDescriptor.of(JAVA_INT, ADDRESS, ADDRESS)).invokeExact(p0, p1);
    }
    public int aui_window_present(MemorySegment p0) throws Throwable {
        return (int) bind("aui_window_present", FunctionDescriptor.of(JAVA_INT, ADDRESS)).invokeExact(p0);
    }
    public int aui_window_action(MemorySegment p0, int p1, int p2) throws Throwable {
        return (int) bind("aui_window_action", FunctionDescriptor.of(JAVA_INT, ADDRESS, JAVA_INT, JAVA_INT)).invokeExact(p0, p1, p2);
    }
    public int aui_window_scale(MemorySegment p0) throws Throwable {
        return (int) bind("aui_window_scale", FunctionDescriptor.of(JAVA_INT, ADDRESS)).invokeExact(p0);
    }
    public int aui_text_measure(MemorySegment p0, MemorySegment p1, MemorySegment p2) throws Throwable {
        return (int) bind("aui_text_measure", FunctionDescriptor.of(JAVA_INT, ADDRESS, ADDRESS, ADDRESS)).invokeExact(p0, p1, p2);
    }
    public int aui_label(MemorySegment p0, MemorySegment p1, MemorySegment p2, MemorySegment p3) throws Throwable {
        return (int) bind("aui_label", FunctionDescriptor.of(JAVA_INT, ADDRESS, ADDRESS, ADDRESS, ADDRESS)).invokeExact(p0, p1, p2, p3);
    }
    public void aui_wl_clear(MemorySegment p0) throws Throwable {
        bind("aui_wl_clear", FunctionDescriptor.ofVoid(ADDRESS)).invokeExact(p0);
    }
    public void aui_wl_capabilities(MemorySegment p0, MemorySegment p1, int p2) throws Throwable {
        bind("aui_wl_capabilities", FunctionDescriptor.ofVoid(ADDRESS, ADDRESS, JAVA_INT)).invokeExact(p0, p1, p2);
    }
    public void aui_wl_global(MemorySegment p0, MemorySegment p1, int p2, MemorySegment p3, int p4) throws Throwable {
        bind("aui_wl_global", FunctionDescriptor.ofVoid(ADDRESS, ADDRESS, JAVA_INT, ADDRESS, JAVA_INT)).invokeExact(p0, p1, p2, p3, p4);
    }
    public void aui_wl_remove(MemorySegment p0, int p1) throws Throwable {
        bind("aui_wl_remove", FunctionDescriptor.ofVoid(ADDRESS, JAVA_INT)).invokeExact(p0, p1);
    }
    public int aui_wl_available(MemorySegment p0) throws Throwable {
        return (int) bind("aui_wl_available", FunctionDescriptor.of(JAVA_INT, ADDRESS)).invokeExact(p0);
    }
    public int aui_wl_apply(MemorySegment p0, MemorySegment p1, MemorySegment p2, int p3, int p4, int p5) throws Throwable {
        return (int) bind("aui_wl_apply", FunctionDescriptor.of(JAVA_INT, ADDRESS, ADDRESS, ADDRESS, JAVA_INT, JAVA_INT, JAVA_INT)).invokeExact(p0, p1, p2, p3, p4, p5);
    }
    public void aui_wl_dispose(MemorySegment p0) throws Throwable {
        bind("aui_wl_dispose", FunctionDescriptor.ofVoid(ADDRESS)).invokeExact(p0);
    }
    public MemorySegment aui_x11_argb_visual(MemorySegment p0, int p1) throws Throwable {
        return (MemorySegment) bind("aui_x11_argb_visual", FunctionDescriptor.of(ADDRESS, ADDRESS, JAVA_INT)).invokeExact(p0, p1);
    }
    public int aui_x11_composited(MemorySegment p0, int p1) throws Throwable {
        return (int) bind("aui_x11_composited", FunctionDescriptor.of(JAVA_INT, ADDRESS, JAVA_INT)).invokeExact(p0, p1);
    }
    public int aui_x11_blur_available(MemorySegment p0, int p1) throws Throwable {
        return (int) bind("aui_x11_blur_available", FunctionDescriptor.of(JAVA_INT, ADDRESS, JAVA_INT)).invokeExact(p0, p1);
    }
    public void aui_x11_set_blur(MemorySegment p0, long p1, int p2, int p3, int p4, int p5) throws Throwable {
        bind("aui_x11_set_blur", FunctionDescriptor.ofVoid(ADDRESS, JAVA_LONG, JAVA_INT, JAVA_INT, JAVA_INT, JAVA_INT)).invokeExact(p0, p1, p2, p3, p4, p5);
    }
    public int aui_win32_can_blur() throws Throwable {
        return (int) bind("aui_win32_can_blur", FunctionDescriptor.of(JAVA_INT)).invokeExact();
    }
    public int aui_win32_backdrop(MemorySegment p0, int p1) throws Throwable {
        return (int) bind("aui_win32_backdrop", FunctionDescriptor.of(JAVA_INT, ADDRESS, JAVA_INT)).invokeExact(p0, p1);
    }
    public int aui_action_match(MemorySegment p0, MemorySegment p1, int p2) throws Throwable {
        return (int) bind("aui_action_match", FunctionDescriptor.of(JAVA_INT, ADDRESS, ADDRESS, JAVA_INT)).invokeExact(p0, p1, p2);
    }
    public int aui_focus_route(MemorySegment p0, MemorySegment p1, int p2, MemorySegment p3) throws Throwable {
        return (int) bind("aui_focus_route", FunctionDescriptor.of(JAVA_INT, ADDRESS, ADDRESS, JAVA_INT, ADDRESS)).invokeExact(p0, p1, p2, p3);
    }
    public int aui_touch(MemorySegment p0, int p1, MemorySegment p2, MemorySegment p3) throws Throwable {
        return (int) bind("aui_touch", FunctionDescriptor.of(JAVA_INT, ADDRESS, JAVA_INT, ADDRESS, ADDRESS)).invokeExact(p0, p1, p2, p3);
    }
    public int aui_gesture_scroll(MemorySegment p0, MemorySegment p1, int p2) throws Throwable {
        return (int) bind("aui_gesture_scroll", FunctionDescriptor.of(JAVA_INT, ADDRESS, ADDRESS, JAVA_INT)).invokeExact(p0, p1, p2);
    }
    public int aui_long_press(MemorySegment p0, int p1, MemorySegment p2, int p3) throws Throwable {
        return (int) bind("aui_long_press", FunctionDescriptor.of(JAVA_INT, ADDRESS, JAVA_INT, ADDRESS, JAVA_INT)).invokeExact(p0, p1, p2, p3);
    }
    public int aui_inertia(MemorySegment p0, MemorySegment p1, int p2, int p3) throws Throwable {
        return (int) bind("aui_inertia", FunctionDescriptor.of(JAVA_INT, ADDRESS, ADDRESS, JAVA_INT, JAVA_INT)).invokeExact(p0, p1, p2, p3);
    }
    public int aui_text_index(MemorySegment p0, int p1, int p2, int p3) throws Throwable {
        return (int) bind("aui_text_index", FunctionDescriptor.of(JAVA_INT, ADDRESS, JAVA_INT, JAVA_INT, JAVA_INT)).invokeExact(p0, p1, p2, p3);
    }
    public int aui_transaction(MemorySegment p0, MemorySegment p1, MemorySegment p2) throws Throwable {
        return (int) bind("aui_transaction", FunctionDescriptor.of(JAVA_INT, ADDRESS, ADDRESS, ADDRESS)).invokeExact(p0, p1, p2);
    }
    public int aui_text_geometry(MemorySegment p0, int p1, MemorySegment p2) throws Throwable {
        return (int) bind("aui_text_geometry", FunctionDescriptor.of(JAVA_INT, ADDRESS, JAVA_INT, ADDRESS)).invokeExact(p0, p1, p2);
    }
    public int aui_semantic_snapshot(MemorySegment p0, MemorySegment p1) throws Throwable {
        return (int) bind("aui_semantic_snapshot", FunctionDescriptor.of(JAVA_INT, ADDRESS, ADDRESS)).invokeExact(p0, p1);
    }
    public int aui_field(MemorySegment p0, MemorySegment p1, MemorySegment p2) throws Throwable {
        return (int) bind("aui_field", FunctionDescriptor.of(JAVA_INT, ADDRESS, ADDRESS, ADDRESS)).invokeExact(p0, p1, p2);
    }
    public int aui_history(MemorySegment p0, MemorySegment p1, MemorySegment p2, int p3) throws Throwable {
        return (int) bind("aui_history", FunctionDescriptor.of(JAVA_INT, ADDRESS, ADDRESS, ADDRESS, JAVA_INT)).invokeExact(p0, p1, p2, p3);
    }
    public int aui_flex(MemorySegment p0, MemorySegment p1, int p2) throws Throwable {
        return (int) bind("aui_flex", FunctionDescriptor.of(JAVA_INT, ADDRESS, ADDRESS, JAVA_INT)).invokeExact(p0, p1, p2);
    }
    public int aui_menu(MemorySegment p0, MemorySegment p1, MemorySegment p2, MemorySegment p3) throws Throwable {
        return (int) bind("aui_menu", FunctionDescriptor.of(JAVA_INT, ADDRESS, ADDRESS, ADDRESS, ADDRESS)).invokeExact(p0, p1, p2, p3);
    }
    public int aui_virtual_list(MemorySegment p0, MemorySegment p1) throws Throwable {
        return (int) bind("aui_virtual_list", FunctionDescriptor.of(JAVA_INT, ADDRESS, ADDRESS)).invokeExact(p0, p1);
    }
    public int aui_soft_wrap(MemorySegment p0, int p1, MemorySegment p2, MemorySegment p3) throws Throwable {
        return (int) bind("aui_soft_wrap", FunctionDescriptor.of(JAVA_INT, ADDRESS, JAVA_INT, ADDRESS, ADDRESS)).invokeExact(p0, p1, p2, p3);
    }
    public int aui_multi_edit(MemorySegment p0, MemorySegment p1) throws Throwable {
        return (int) bind("aui_multi_edit", FunctionDescriptor.of(JAVA_INT, ADDRESS, ADDRESS)).invokeExact(p0, p1);
    }
    public int aui_pango_geometry(MemorySegment p0, MemorySegment p1, int p2, int p3) throws Throwable {
        return (int) bind("aui_pango_geometry", FunctionDescriptor.of(JAVA_INT, ADDRESS, ADDRESS, JAVA_INT, JAVA_INT)).invokeExact(p0, p1, p2, p3);
    }
    public int aui_damage(MemorySegment p0, int p1, int p2, int p3, MemorySegment p4, MemorySegment p5) throws Throwable {
        return (int) bind("aui_damage", FunctionDescriptor.of(JAVA_INT, ADDRESS, JAVA_INT, JAVA_INT, JAVA_INT, ADDRESS, ADDRESS)).invokeExact(p0, p1, p2, p3, p4, p5);
    }
    public int aui_window_slot(MemorySegment p0) throws Throwable {
        return (int) bind("aui_window_slot", FunctionDescriptor.of(JAVA_INT, ADDRESS)).invokeExact(p0);
    }
    public int aui_window_frame(MemorySegment p0, MemorySegment p1) throws Throwable {
        return (int) bind("aui_window_frame", FunctionDescriptor.of(JAVA_INT, ADDRESS, ADDRESS)).invokeExact(p0, p1);
    }
    public long aui_wait_now() throws Throwable {
        return (long) bind("aui_wait_now", FunctionDescriptor.of(JAVA_LONG)).invokeExact();
    }
    public int aui_wait(MemorySegment p0, int p1, int p2) throws Throwable {
        return (int) bind("aui_wait", FunctionDescriptor.of(JAVA_INT, ADDRESS, JAVA_INT, JAVA_INT)).invokeExact(p0, p1, p2);
    }
    public int aui_wake_open() throws Throwable {
        return (int) bind("aui_wake_open", FunctionDescriptor.of(JAVA_INT)).invokeExact();
    }
    public int aui_wake_signal(int p0) throws Throwable {
        return (int) bind("aui_wake_signal", FunctionDescriptor.of(JAVA_INT, JAVA_INT)).invokeExact(p0);
    }
    public int aui_wake_take(int p0) throws Throwable {
        return (int) bind("aui_wake_take", FunctionDescriptor.of(JAVA_INT, JAVA_INT)).invokeExact(p0);
    }
    public int aui_wake_close(int p0) throws Throwable {
        return (int) bind("aui_wake_close", FunctionDescriptor.of(JAVA_INT, JAVA_INT)).invokeExact(p0);
    }
    public MemorySegment aui_window_child(MemorySegment p0, MemorySegment p1, MemorySegment p2, int p3, int p4) throws Throwable {
        return (MemorySegment) bind("aui_window_child", FunctionDescriptor.of(ADDRESS, ADDRESS, ADDRESS, ADDRESS, JAVA_INT, JAVA_INT)).invokeExact(p0, p1, p2, p3, p4);
    }
    public MemorySegment aui_window_parent(MemorySegment p0) throws Throwable {
        return (MemorySegment) bind("aui_window_parent", FunctionDescriptor.of(ADDRESS, ADDRESS)).invokeExact(p0);
    }
    public MemorySegment aui_window_popup(MemorySegment p0, MemorySegment p1, int p2, int p3) throws Throwable {
        return (MemorySegment) bind("aui_window_popup", FunctionDescriptor.of(ADDRESS, ADDRESS, ADDRESS, JAVA_INT, JAVA_INT)).invokeExact(p0, p1, p2, p3);
    }
    public int aui_window_decoration(MemorySegment p0, int p1) throws Throwable {
        return (int) bind("aui_window_decoration", FunctionDescriptor.of(JAVA_INT, ADDRESS, JAVA_INT)).invokeExact(p0, p1);
    }
    public MemorySegment aui_android_data(MemorySegment p0) throws Throwable {
        return (MemorySegment) bind("aui_android_data", FunctionDescriptor.of(ADDRESS, ADDRESS)).invokeExact(p0);
    }
    public void aui_android_set_data(MemorySegment p0, MemorySegment p1) throws Throwable {
        bind("aui_android_set_data", FunctionDescriptor.ofVoid(ADDRESS, ADDRESS)).invokeExact(p0, p1);
    }
    public int aui_android_draw(MemorySegment p0) throws Throwable {
        return (int) bind("aui_android_draw", FunctionDescriptor.of(JAVA_INT, ADDRESS)).invokeExact(p0);
    }
    public MemorySegment aui_android_ime_open(MemorySegment p0, MemorySegment p1, MemorySegment p2) throws Throwable {
        return (MemorySegment) bind("aui_android_ime_open", FunctionDescriptor.of(ADDRESS, ADDRESS, ADDRESS, ADDRESS)).invokeExact(p0, p1, p2);
    }
    public int aui_android_ime_layout(MemorySegment p0, MemorySegment p1, MemorySegment p2) throws Throwable {
        return (int) bind("aui_android_ime_layout", FunctionDescriptor.of(JAVA_INT, ADDRESS, ADDRESS, ADDRESS)).invokeExact(p0, p1, p2);
    }
    public int aui_android_ime_focus(MemorySegment p0, MemorySegment p1, int p2) throws Throwable {
        return (int) bind("aui_android_ime_focus", FunctionDescriptor.of(JAVA_INT, ADDRESS, ADDRESS, JAVA_INT)).invokeExact(p0, p1, p2);
    }
    public int aui_android_ime_read(MemorySegment p0, MemorySegment p1, MemorySegment p2, int p3, MemorySegment p4) throws Throwable {
        return (int) bind("aui_android_ime_read", FunctionDescriptor.of(JAVA_INT, ADDRESS, ADDRESS, ADDRESS, JAVA_INT, ADDRESS)).invokeExact(p0, p1, p2, p3, p4);
    }
    public int aui_android_ime_close(MemorySegment p0, MemorySegment p1) throws Throwable {
        return (int) bind("aui_android_ime_close", FunctionDescriptor.of(JAVA_INT, ADDRESS, ADDRESS)).invokeExact(p0, p1);
    }
    public int aui_android_label(MemorySegment p0, MemorySegment p1, MemorySegment p2, MemorySegment p3, MemorySegment p4) throws Throwable {
        return (int) bind("aui_android_label", FunctionDescriptor.of(JAVA_INT, ADDRESS, ADDRESS, ADDRESS, ADDRESS, ADDRESS)).invokeExact(p0, p1, p2, p3, p4);
    }
    public MemorySegment aui_ios_create(MemorySegment p0, MemorySegment p1) throws Throwable {
        return (MemorySegment) bind("aui_ios_create", FunctionDescriptor.of(ADDRESS, ADDRESS, ADDRESS)).invokeExact(p0, p1);
    }
    public void aui_ios_destroy(MemorySegment p0) throws Throwable {
        bind("aui_ios_destroy", FunctionDescriptor.ofVoid(ADDRESS)).invokeExact(p0);
    }
    public int aui_ios_redraw(MemorySegment p0) throws Throwable {
        return (int) bind("aui_ios_redraw", FunctionDescriptor.of(JAVA_INT, ADDRESS)).invokeExact(p0);
    }
    public MemorySegment aui_ios_text_create(MemorySegment p0, MemorySegment p1) throws Throwable {
        return (MemorySegment) bind("aui_ios_text_create", FunctionDescriptor.of(ADDRESS, ADDRESS, ADDRESS)).invokeExact(p0, p1);
    }
    public int aui_ios_text_frame(MemorySegment p0, MemorySegment p1) throws Throwable {
        return (int) bind("aui_ios_text_frame", FunctionDescriptor.of(JAVA_INT, ADDRESS, ADDRESS)).invokeExact(p0, p1);
    }
    public int aui_ios_text_set(MemorySegment p0, MemorySegment p1, int p2, int p3) throws Throwable {
        return (int) bind("aui_ios_text_set", FunctionDescriptor.of(JAVA_INT, ADDRESS, ADDRESS, JAVA_INT, JAVA_INT)).invokeExact(p0, p1, p2, p3);
    }
    public int aui_ios_text_read(MemorySegment p0, MemorySegment p1, int p2, MemorySegment p3) throws Throwable {
        return (int) bind("aui_ios_text_read", FunctionDescriptor.of(JAVA_INT, ADDRESS, ADDRESS, JAVA_INT, ADDRESS)).invokeExact(p0, p1, p2, p3);
    }
    public int aui_ios_text_focus(MemorySegment p0, int p1) throws Throwable {
        return (int) bind("aui_ios_text_focus", FunctionDescriptor.of(JAVA_INT, ADDRESS, JAVA_INT)).invokeExact(p0, p1);
    }
    public void aui_ios_text_destroy(MemorySegment p0) throws Throwable {
        bind("aui_ios_text_destroy", FunctionDescriptor.ofVoid(ADDRESS)).invokeExact(p0);
    }
    public MemorySegment aui_portal_choose(MemorySegment p0, MemorySegment p1, int p2) throws Throwable {
        return (MemorySegment) bind("aui_portal_choose", FunctionDescriptor.of(ADDRESS, ADDRESS, ADDRESS, JAVA_INT)).invokeExact(p0, p1, p2);
    }
    public MemorySegment aui_portal_uri(MemorySegment p0) throws Throwable {
        return (MemorySegment) bind("aui_portal_uri", FunctionDescriptor.of(ADDRESS, ADDRESS)).invokeExact(p0);
    }
    public MemorySegment aui_portal_open_uri(MemorySegment p0, MemorySegment p1) throws Throwable {
        return (MemorySegment) bind("aui_portal_open_uri", FunctionDescriptor.of(ADDRESS, ADDRESS, ADDRESS)).invokeExact(p0, p1);
    }
    public int aui_portal_poll(MemorySegment p0, MemorySegment p1) throws Throwable {
        return (int) bind("aui_portal_poll", FunctionDescriptor.of(JAVA_INT, ADDRESS, ADDRESS)).invokeExact(p0, p1);
    }
    public void aui_portal_free(MemorySegment p0) throws Throwable {
        bind("aui_portal_free", FunctionDescriptor.ofVoid(ADDRESS)).invokeExact(p0);
    }
    public MemorySegment aui_window_export(MemorySegment p0) throws Throwable {
        return (MemorySegment) bind("aui_window_export", FunctionDescriptor.of(ADDRESS, ADDRESS)).invokeExact(p0);
    }
    public void aui_window_unexport(MemorySegment p0) throws Throwable {
        bind("aui_window_unexport", FunctionDescriptor.ofVoid(ADDRESS)).invokeExact(p0);
    }
    public MemorySegment aui_atspi_open(MemorySegment p0, MemorySegment p1, MemorySegment p2, int p3, MemorySegment p4, MemorySegment p5) throws Throwable {
        return (MemorySegment) bind("aui_atspi_open", FunctionDescriptor.of(ADDRESS, ADDRESS, ADDRESS, ADDRESS, JAVA_INT, ADDRESS, ADDRESS)).invokeExact(p0, p1, p2, p3, p4, p5);
    }
    public MemorySegment aui_atspi_name(MemorySegment p0) throws Throwable {
        return (MemorySegment) bind("aui_atspi_name", FunctionDescriptor.of(ADDRESS, ADDRESS)).invokeExact(p0);
    }
    public int aui_atspi_update(MemorySegment p0, MemorySegment p1) throws Throwable {
        return (int) bind("aui_atspi_update", FunctionDescriptor.of(JAVA_INT, ADDRESS, ADDRESS)).invokeExact(p0, p1);
    }
    public int aui_atspi_dispatch(MemorySegment p0, int p1) throws Throwable {
        return (int) bind("aui_atspi_dispatch", FunctionDescriptor.of(JAVA_INT, ADDRESS, JAVA_INT)).invokeExact(p0, p1);
    }
    public void aui_atspi_close(MemorySegment p0) throws Throwable {
        bind("aui_atspi_close", FunctionDescriptor.ofVoid(ADDRESS)).invokeExact(p0);
    }
    public MemorySegment aui_atspi_context(MemorySegment p0) throws Throwable {
        return (MemorySegment) bind("aui_atspi_context", FunctionDescriptor.of(ADDRESS, ADDRESS)).invokeExact(p0);
    }
    public int aui_android_tree_open(MemorySegment p0, int p1) throws Throwable {
        return (int) bind("aui_android_tree_open", FunctionDescriptor.of(JAVA_INT, ADDRESS, JAVA_INT)).invokeExact(p0, p1);
    }
    public int aui_android_tree_result(MemorySegment p0, MemorySegment p1) throws Throwable {
        return (int) bind("aui_android_tree_result", FunctionDescriptor.of(JAVA_INT, ADDRESS, ADDRESS)).invokeExact(p0, p1);
    }
    public int aui_android_tree_cancel(MemorySegment p0) throws Throwable {
        return (int) bind("aui_android_tree_cancel", FunctionDescriptor.of(JAVA_INT, ADDRESS)).invokeExact(p0);
    }
    public int aui_android_tree_grant(MemorySegment p0, MemorySegment p1, int p2, int p3) throws Throwable {
        return (int) bind("aui_android_tree_grant", FunctionDescriptor.of(JAVA_INT, ADDRESS, ADDRESS, JAVA_INT, JAVA_INT)).invokeExact(p0, p1, p2, p3);
    }
    public MemorySegment aui_android_access_open(MemorySegment p0) throws Throwable {
        return (MemorySegment) bind("aui_android_access_open", FunctionDescriptor.of(ADDRESS, ADDRESS)).invokeExact(p0);
    }
    public int aui_android_access_update(MemorySegment p0, MemorySegment p1, MemorySegment p2, int p3) throws Throwable {
        return (int) bind("aui_android_access_update", FunctionDescriptor.of(JAVA_INT, ADDRESS, ADDRESS, ADDRESS, JAVA_INT)).invokeExact(p0, p1, p2, p3);
    }
    public int aui_android_access_close(MemorySegment p0, MemorySegment p1) throws Throwable {
        return (int) bind("aui_android_access_close", FunctionDescriptor.of(JAVA_INT, ADDRESS, ADDRESS)).invokeExact(p0, p1);
    }
    public MemorySegment aui_ios_picker_open(MemorySegment p0, int p1, int p2, MemorySegment p3, MemorySegment p4) throws Throwable {
        return (MemorySegment) bind("aui_ios_picker_open", FunctionDescriptor.of(ADDRESS, ADDRESS, JAVA_INT, JAVA_INT, ADDRESS, ADDRESS)).invokeExact(p0, p1, p2, p3, p4);
    }
    public MemorySegment aui_ios_picker_url(MemorySegment p0) throws Throwable {
        return (MemorySegment) bind("aui_ios_picker_url", FunctionDescriptor.of(ADDRESS, ADDRESS)).invokeExact(p0);
    }
    public int aui_ios_picker_cancel(MemorySegment p0) throws Throwable {
        return (int) bind("aui_ios_picker_cancel", FunctionDescriptor.of(JAVA_INT, ADDRESS)).invokeExact(p0);
    }
    public void aui_ios_picker_close(MemorySegment p0) throws Throwable {
        bind("aui_ios_picker_close", FunctionDescriptor.ofVoid(ADDRESS)).invokeExact(p0);
    }
    public MemorySegment aui_ios_access_create(MemorySegment p0, MemorySegment p1, MemorySegment p2) throws Throwable {
        return (MemorySegment) bind("aui_ios_access_create", FunctionDescriptor.of(ADDRESS, ADDRESS, ADDRESS, ADDRESS)).invokeExact(p0, p1, p2);
    }
    public int aui_ios_access_update(MemorySegment p0, MemorySegment p1, int p2) throws Throwable {
        return (int) bind("aui_ios_access_update", FunctionDescriptor.of(JAVA_INT, ADDRESS, ADDRESS, JAVA_INT)).invokeExact(p0, p1, p2);
    }
    public void aui_ios_access_destroy(MemorySegment p0) throws Throwable {
        bind("aui_ios_access_destroy", FunctionDescriptor.ofVoid(ADDRESS)).invokeExact(p0);
    }
}
