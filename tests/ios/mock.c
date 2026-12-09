/* Execute the actual linked Mach-O code under qemu-aarch64 on Linux.
 * Only imports are simulated. This is an ABI test, not a UIKit emulator.
 * The runner consumes the local fixture built by check.py in its temp dir. */
#include "aui_ios_host.h"
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/mman.h>
#include <sys/resource.h>

typedef uintptr_t Word;
typedef struct { double x, y, w, h; } Rect;
typedef struct { Word self; const char *sel; Word a, b, c, d; Rect r; } Call;
typedef void (*Method)(void *, const char *, ...);
typedef struct { const char *name; Method imp; } Entry;
static Entry methods[32];
static int nmethods;
static int is_main = 1, observers, dirty, released, presented, scheduled, reports;
static int ncontacts, ntouches, focused, drawn, inactive, changed;
static int host, parent, field, mark, range, caret, touch[2], enumerator;
static Word delegate, superview, begin, length;
static int marked;
static AuiTouchEvent events[16];
static AuiIosLayout layout;
static Word canvas[32], pixels[672*360/2];
static const char input[] = "中文🙂";
static const char *doc;
static Rect frame;
static double width = 320;
static Word token = 99;
extern void mock_dispatch(void);

static Method lookup(const char *name) {
    for (int i = 0; i < nmethods; ++i)
        if (!strcmp(methods[i].name, name)) return methods[i].imp;
    fprintf(stderr, "missing selector %s\n", name);
    abort();
}

static Word method(Word cls, const char *sel, Method imp, const char *types) {
    assert(cls && sel && imp && types && nmethods < 32);
    methods[nmethods++] = (Entry){sel, imp};
    return 1;
}
static Word ivar(Word cls, const char *name, size_t bytes, int align, const char *types) {
    assert(cls && name && bytes == 176 && align == 3 && !strcmp(types, "[176C]"));
    return 1;
}
static Word offset(void) { return 32; }
static Word yes(void) { return 1; }
static Word main_thread(void) { return is_main; }
static Word identity(Word v) { return v; }
static Word class_pair(Word cls, Word name, Word bytes) { assert(cls && !bytes); return name; }
static void release(void *object) { assert(object == canvas || object == &field); ++released; }
static void noop(void) {}
static Word bitmap(void *p, Word w, Word h, Word bpc, Word row, Word space, Word mode) {
    assert(!p && w == 640 && h == 360 && bpc == 8 && row == 2560 && space && mode == 0x2002);
    return 1;
}
static void *data(void) { return pixels; }
static Word stride(void) { return 672*4; }
static void present(Word ctx, Rect rect, Word image) {
    assert(ctx && image && rect.x == 0 && rect.y == 0 && rect.w == 320 && rect.h == 180);
    assert(*(uint32_t *)pixels == 0xff112233);
    ++presented;
}
static void event(void *view, void *context, int kind, void *p) {
    assert(view == canvas && context == &host);
    switch (kind) {
    case AUI_IOS_LAYOUT: layout = *(AuiIosLayout *)p; break;
    case AUI_IOS_DRAW: {
        AuiSurface *s = p;
        assert(s->width == 640 && s->height == 360 && s->stride == 672);
        s->pixels[0] = 0xff112233;
        ++drawn;
        break;
    }
    case AUI_IOS_TOUCH:
        assert(ntouches < 16);
        events[ntouches++] = *(AuiTouchEvent *)p;
        break;
    case AUI_IOS_TEXT: assert(p == &field); ++reports; break;
    case AUI_IOS_INACTIVE: assert(!p); ++inactive; break;
    default: abort();
    }
}

void mock_send(Call *c) {
    Word self = c->self;
    const char *s = c->sel;
    c->self = 0;
    c->sel = NULL;
#define IS(name) (!strcmp(s, name))
    if (IS("alloc")) {
        if (!strcmp((char *)self, "AuiAsmCanvasV1")) c->self = (Word)canvas;
        else { assert(!strcmp((char *)self, "AuiAsmTextViewV1")); c->self = (Word)&field; }
    } else if (IS("bounds")) c->r = (Rect){0, 0, width, 180};
    else if (IS("initWithFrame:")) {
        assert(c->r.w == width && c->r.h == 180);
        c->self = self;
    } else if (IS("initWithFrame:textContainer:")) {
        assert(!c->a && !c->r.w);
        c->self = self;
    } else if (IS("layoutSubviews")) assert(*(Word *)self == (Word)canvas);
    else if (IS("contentScaleFactor")) c->r.x = 2;
    else if (IS("safeAreaInsets")) c->r = (Rect){3, 5, 7, 11};
    else if (IS("defaultCenter")) c->self = 1;
    else if (IS("addObserver:selector:name:object:")) {
        assert(c->a == (Word)canvas && lookup((char *)c->b) && c->c == token && !c->d);
        ++observers;
    } else if (IS("removeObserver:")) { assert(c->a == (Word)canvas); observers = 0; }
    else if (IS("setAutoresizingMask:")) assert(c->a == 18);
    else if (IS("setMultipleTouchEnabled:")) assert(c->a == 1);
    else if (IS("addSubview:")) {
        if (self == (Word)canvas) { assert(c->a == (Word)&field); superview = self; }
        else assert(self == (Word)&parent && c->a == (Word)canvas);
    } else if (IS("setNeedsDisplay")) ++dirty;
    else if (IS("setNeedsLayout")) {}
    else if (IS("removeFromSuperview")) { if (self == (Word)&field) superview = 0; }
    else if (IS("objectEnumerator")) { enumerator = 0; c->self = 1; }
    else if (IS("nextObject")) {
        if (enumerator < ncontacts) c->self = (Word)&touch[enumerator++];
    } else if (IS("locationInView:")) {
        assert(c->a == (Word)canvas);
        c->r.x = self == (Word)&touch[0] ? 2 : 8;
        c->r.y = 3;
    } else if (IS("timestamp")) c->r.x = 12.5;
    else if (IS("setDelegate:")) delegate = c->a;
    else if (IS("superview")) c->self = superview;
    else if (IS("delegate")) c->self = delegate;
    else if (IS("setFrame:")) frame = c->r;
    else if (IS("becomeFirstResponder") || IS("resignFirstResponder")) {
        focused = IS("becomeFirstResponder");
        c->self = 1;
    } else if (IS("stringWithUTF8String:")) {
        assert(!strcmp((char *)c->a, input));
        c->self = c->a;
    } else if (IS("length")) c->self = 4;
    else if (IS("characterAtIndex:")) { assert(c->a < 4); c->self = c->a == 3 ? 0xde42 : 0x4e2d; }
    else if (IS("setText:")) { doc = (char *)c->a; ++changed; }
    else if (IS("text")) c->self = (Word)doc;
    else if (IS("setSelectedRange:")) { begin = c->a; length = c->b; }
    else if (IS("selectedRange")) { c->self = begin; c->sel = (char *)length; }
    else if (IS("lengthOfBytesUsingEncoding:")) { assert(c->a == 4); c->self = strlen(doc); }
    else if (IS("getCString:maxLength:encoding:")) {
        assert(c->b > strlen(doc) && c->c == 4);
        strcpy((char *)c->a, doc);
        c->self = 1;
    } else if (IS("setMarkedText:selectedRange:")) {
        assert(*(Word *)self == (Word)&field && c->a == (Word)doc && c->b == 1 && c->c == 2);
        marked = 1;
    } else if (IS("unmarkText")) { assert(*(Word *)self == (Word)&field); marked = 0; }
    else if (IS("markedTextRange")) c->self = marked ? (Word)&mark : 0;
    else if (IS("beginningOfDocument")) c->self = 10;
    else if (IS("start")) c->self = 11;
    else if (IS("end")) c->self = self == (Word)&mark ? 12 : (Word)&caret;
    else if (IS("offsetFromPosition:toPosition:")) c->self = c->b - c->a;
    else if (IS("selectedTextRange")) c->self = (Word)&range;
    else if (IS("caretRectForPosition:")) {
        assert(c->a == (Word)&caret);
        c->r = (Rect){3, 5, 1, 12};
    } else if (IS("convertRect:toView:")) {
        assert(c->a == (Word)canvas);
        c->r.x += frame.x;
        c->r.y += frame.y;
    } else if (IS("cancelPreviousPerformRequestsWithTarget:selector:object:")) {
        assert(c->a == (Word)&field && !c->c);
        scheduled = 0;
    } else if (IS("performSelector:withObject:afterDelay:")) {
        assert(!strcmp((char *)c->a, "auiReport:") && !c->b && !c->r.x);
        ++scheduled;
    } else {
        fprintf(stderr, "unexpected selector %s\n", s);
        abort();
    }
#undef IS
}

static void *resolve(const char *name) {
#define BIND(n, f) if (!strcmp(name, #n)) return (void *)(f)
    BIND(aui_ios_event, event);
    BIND(pthread_main_np, main_thread);
    BIND(objc_allocateClassPair, class_pair);
    BIND(objc_registerClassPair, noop);
    BIND(objc_disposeClassPair, abort);
    BIND(objc_getClass, identity);
    BIND(object_getClass, identity);
    BIND(sel_registerName, identity);
    BIND(class_getInstanceVariable, yes);
    BIND(ivar_getOffset, offset);
    BIND(class_addIvar, ivar);
    BIND(class_addMethod, method);
    BIND(objc_msgSend, mock_dispatch);
    BIND(objc_msgSendSuper, mock_dispatch);
    BIND(objc_release, release);
    BIND(UIGraphicsGetCurrentContext, yes);
    BIND(CGColorSpaceCreateDeviceRGB, yes);
    BIND(CGBitmapContextCreate, bitmap);
    BIND(CGBitmapContextGetData, data);
    BIND(CGBitmapContextGetBytesPerRow, stride);
    BIND(CGBitmapContextCreateImage, yes);
    BIND(CGContextDrawImage, present);
    BIND(CGContextRelease, noop);
    BIND(CGColorSpaceRelease, noop);
    BIND(CGImageRelease, noop);
    BIND(CGContextSaveGState, noop);
    BIND(CGContextRestoreGState, noop);
    BIND(CGContextTranslateCTM, noop);
    BIND(CGContextScaleCTM, noop);
#undef BIND
    if (strstr(name, "Notification")) return &token;
    fprintf(stderr, "unmocked import %s\n", name);
    abort();
}

#define API(X) X(ios_create) X(ios_destroy) X(ios_redraw) X(ios_text_create) X(ios_text_destroy) \
               X(ios_text_frame) X(ios_text_focus) X(ios_text_set) X(ios_text_read)
#include "fixture.h"

int main(int argc, char **argv) {
    setrlimit(RLIMIT_CORE, &(struct rlimit){0, 0});
    assert(argc == 3);
    FILE *image = fopen(argv[1], "rb"), *meta = fopen(argv[2], "r");
    assert(image && meta);
    load(image, meta);
    fclose(image);
    fclose(meta);
    is_main = 0;
    assert(!ios_create(&parent, &host));
    is_main = 1;
    assert(!ios_create(NULL, NULL));
    void *v = ios_create(&parent, &host);
    assert(v == canvas && observers == 5 && dirty == 1);
    assert(ios_redraw(v) && dirty == 2);
#define CALL(sel, ...) lookup(sel)(v, sel, ##__VA_ARGS__)
    CALL("layoutSubviews");
    assert(layout.width == 640 && layout.height == 360 && layout.scale_milli == 2000);
    assert(layout.top == 6 && layout.left == 10 && layout.bottom == 14 && layout.right == 22);
    CALL("drawRect:", ((Rect){0,0,320,180}));
    assert(drawn == 1 && presented == 1);
    ncontacts = 2;
    CALL("touchesBegan:withEvent:", &touch, NULL);
    assert(ntouches == 2 && events[0].id != events[1].id);
    assert(events[0].x == 4 && events[1].x == 16 && events[0].y == 6);
    assert(events[0].time_ms == 12500 && events[0].slop == 16);
    ncontacts = 1;
    CALL("touchesMoved:withEvent:", &touch, NULL);
    assert(events[2].id == events[0].id && events[2].kind == AUI_TOUCH_MOVE);
    CALL("touchesEnded:withEvent:", &touch, NULL);
    assert(events[3].kind == AUI_TOUCH_UP);
    width = 240;
    CALL("layoutSubviews");
    assert(events[4].kind == AUI_TOUCH_CANCEL_ALL && layout.width == 480);
    CALL("touchesBegan:withEvent:", &touch, NULL);
    CALL("auiInactive:", NULL);
    assert(inactive && ntouches == 7 && events[6].kind == AUI_TOUCH_CANCEL_ALL);
    AuiRect bounds = {20, 40, 200, 60};
    void *f = ios_text_create(v, &bounds);
    assert(f == &field && delegate == (Word)v && superview == (Word)v);
    assert(frame.x == 10 && frame.y == 20 && frame.w == 100 && frame.h == 30);
    assert(ios_text_focus(f, 1) && focused);
    assert(!ios_text_frame(f, NULL) && ios_text_frame(f, &bounds));
    assert(!ios_text_set(f, input, 3, 0) && !ios_text_set(f, input, 0, 3));
    assert(!ios_text_set(f, input, 4, 1) && !ios_text_set(f, input, -1, 1));
    assert(ios_text_set(f, input, 1, 1) && changed == 1);
    lookup("setMarkedText:selectedRange:")(f, "setMarkedText:selectedRange:", doc, (Word)1, (Word)2);
    assert(marked && !ios_text_set(f, input, 0, 0) && changed == 1);
    CALL("textViewDidChange:", f);
    CALL("textViewDidChangeSelection:", f);
    assert(scheduled == 1);
    lookup("auiReport:")(f, "auiReport:", NULL);
    assert(reports == 1);
    char buffer[sizeof(input)] = {0};
    AuiIosText state;
    assert(ios_text_read(f, NULL, 0, &state) == (int)strlen(input));
    assert(ios_text_read(f, buffer, sizeof(buffer)-1, &state) == -1 && !buffer[0]);
    assert(ios_text_read(f, buffer, sizeof(buffer), &state) == (int)strlen(input));
    assert(!strcmp(buffer, input) && state.bytes == (int)strlen(input));
    assert(state.selection_start == 1 && state.selection_length == 1);
    assert(state.marked_start == 1 && state.marked_length == 1);
    assert(state.caret.x == 26 && state.caret.y == 50 && state.caret.w == 2 && state.caret.h == 24);
    lookup("unmarkText")(f, "unmarkText");
    assert(ios_text_read(f, NULL, 0, &state) >= 0 && state.marked_start == -1);
    ios_text_destroy(f);
    assert(!focused && !superview && !delegate);
    lookup("auiReport:")(f, "auiReport:", NULL);
    assert(reports == 1);
    ios_destroy(v);
    assert(!observers && released == 2);
    puts("QEMU Mach-O instruction checks passed with mock imports (no UIKit).");
    return 0;
}
