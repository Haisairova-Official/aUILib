/* ARM64 Linux user-mode mock of NDK calls. The assembly host is unmodified.
 * Validate real NDK struct layouts separately with abi.c. */
#include "aui_android_host.h"
#include "aui_android_ime.h"
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

typedef struct Activity Activity;
typedef struct Buffer {
    int width, height, stride, format;
    void *bits;
    uint32_t reserved[6];
} Buffer;
typedef struct {
    Buffer buf;
    int refs, locks, posts, locked, fail_lock, fail_post;
} Window;
typedef struct {
    int type, action, count, id[2], key, flags, pre, finished, handled;
    float x[2], y[2];
    int64_t nanos;
} Event;
typedef struct {
    int (*ready)(int, int, void *);
    void *target;
    Event *events;
    int available, attached;
} Queue;
typedef struct {
    void (*start)(Activity *), (*resume)(Activity *);
    void *(*save)(Activity *, size_t *);
    void (*pause)(Activity *), (*stop)(Activity *), (*destroy)(Activity *);
    void (*focus)(Activity *, int);
    void (*create_window)(Activity *, Window *), (*resize)(Activity *, Window *);
    void (*redraw)(Activity *, Window *), (*lose_window)(Activity *, Window *);
    void (*create_queue)(Activity *, Queue *), (*lose_queue)(Activity *, Queue *);
    void (*content)(Activity *, const AuiAndroidContent *);
    void (*config)(Activity *), (*low_memory)(Activity *);
} Callbacks;
struct Activity {
    Callbacks *cb;
    char padding[48];
    void *instance;
    int finish;
};
extern void ANativeActivity_onCreate(Activity *, void *, size_t);
void ANativeActivity_finish(Activity *a) { ++a->finish; }
void ANativeWindow_acquire(Window *w) { assert(!w->refs); ++w->refs; }
void ANativeWindow_release(Window *w) { assert(w->refs == 1 && !w->locked); --w->refs; }
int ANativeWindow_setBuffersGeometry(Window *w, int width, int height, int format) {
    assert(w->refs == 1 && !width && !height && format == 1);
    return 0;
}
int ANativeWindow_lock(Window *w, Buffer *b, void *damage) {
    assert(w->refs == 1 && !w->locked && !damage);
    if (w->fail_lock) return -1;
    w->locked = 1;
    ++w->locks;
    *b = w->buf;
    return 0;
}
int ANativeWindow_unlockAndPost(Window *w) {
    assert(w->locked);
    ++w->posts;
    w->locked = 0;
    return w->fail_post ? -1 : 0;
}
static int looper;
void *ALooper_forThread(void) { return &looper; }
void AInputQueue_attachLooper(Queue *q, void *l, int id, int (*ready)(int,int,void*), void *data) {
    assert(l == &looper && id == -1 && !q->attached && ready && data);
    q->ready = ready;
    q->target = data;
    q->attached = 1;
}
void AInputQueue_detachLooper(Queue *q) {
    assert(q->attached);
    q->attached = 0;
    q->target = NULL;
    q->ready = NULL;
}
int AInputQueue_getEvent(Queue *q, Event **out) {
    assert(q->attached);
    if (!q->available) return -1;
    *out = q->events++;
    --q->available;
    return 0;
}
int AInputQueue_preDispatchEvent(Queue *q, Event *e) { assert(q->attached); return e->pre; }
void AInputQueue_finishEvent(Queue *q, Event *e, int handled) {
    assert(q->attached && !e->pre && !e->finished);
    e->finished++;
    e->handled = handled;
}
int AInputEvent_getType(Event *e) { return e->type; }
int AKeyEvent_getKeyCode(Event *e) { return e->key; }
int AKeyEvent_getAction(Event *e) { return e->action; }
int AKeyEvent_getFlags(Event *e) { return e->flags; }
int AMotionEvent_getAction(Event *e) { return e->action; }
size_t AMotionEvent_getPointerCount(Event *e) { return e->count; }
int64_t AMotionEvent_getEventTime(Event *e) { return e->nanos; }
int AMotionEvent_getPointerId(Event *e, size_t i) { assert(i < 2); return e->id[i]; }
float AMotionEvent_getX(Event *e, size_t i) { assert(i < 2); return e->x[i]; }
float AMotionEvent_getY(Event *e, size_t i) { assert(i < 2); return e->y[i]; }
static void pump(Queue *q, Event *events, int n) {
    q->events = events;
    q->available = n;
    assert(q->ready(7, 1, q->target) == 1 && !q->available);
    for (int i = 0; i < n; i++) assert(events[i].finished == !events[i].pre);
}
#ifndef TEST_DEMO
static int seen[18], answer, cookie, ntouch, restored;
static AuiTouchEvent touches[32];

static uint32_t rgb(int x, int y) {
    return 0xff124580u + (unsigned)x * 0x10203u + (unsigned)y * 0x50201u;
}
intptr_t aui_android_event(void *a, int kind, void *p, size_t bytes) {
    ++seen[kind];
    if (kind == AUI_ANDROID_CREATE) {
        assert(!aui_android_data(a));
        if (p) {
            assert(bytes == sizeof(int) && *(int *)p == 123);
            restored++;
        }
        aui_android_set_data(a, &cookie);
    } else assert(aui_android_data(a) == &cookie);
    if (kind == AUI_ANDROID_DRAW) {
        AuiSurface *s = p;
        assert(bytes == sizeof(*s) && s->stride >= s->width && s->pixels);
        assert(!aui_android_draw(a)); /* reentrant draw is suppressed */
        for (int y = 0; y < s->height; y++)
            for (int x = 0; x < s->width; x++)
                s->pixels[y * s->stride + x] = rgb(x, y);
    } else if (kind == AUI_ANDROID_SAVE) {
        int *value = malloc(sizeof(*value));
        assert(value && bytes == sizeof(size_t) && !*(size_t *)p);
        *value = 123;
        *(size_t *)p = sizeof(*value);
        return (intptr_t)value;
    } else if (kind == AUI_ANDROID_CONTENT) {
        assert(bytes == sizeof(AuiAndroidContent) && ((AuiAndroidContent *)p)->top == 5);
    } else if (kind == AUI_ANDROID_BACK) return answer;
    else if (kind == AUI_ANDROID_TOUCH) {
        assert(bytes == sizeof(AuiTouchEvent) && ntouch < 32);
        touches[ntouch++] = *(AuiTouchEvent *)p;
        return AUI_ANDROID_REDRAW;
    }
    return 0;
}
static void formats(Activity *a, Window *w) {
    uint32_t pixels[5 * 44 + 1];
    for (int f = 1; f <= 4; f *= 2) {
        for (int width = 1; width <= 37; width++) {
            memset(pixels, 0xa5, sizeof(pixels));
            w->buf = (Buffer){width, 5, 44, f, pixels, {0}};
            assert(aui_android_draw(a) == 1);
            for (int y = 0; y < 5; y++) {
                for (int x = 0; x < 44; x++) {
                    uint32_t v = rgb(x, y);
                    int i = y * 44 + x;
                    if (f == 4) {
                        uint16_t actual;
                        memcpy(&actual, (char *)pixels + 2 * i, 2);
                        unsigned packed = ((v >> 8) & 0xf800) | ((v >> 5) & 0x7e0) | ((v >> 3) & 31);
                        assert(actual == (x < width ? packed : 0xa5a5));
                    } else {
                        uint32_t rgba = (v & 0xff00ff00u) | ((v & 255) << 16) | ((v >> 16) & 255);
                        assert(pixels[i] == (x < width ? rgba : 0xa5a5a5a5u));
                    }
                }
            }
            assert(pixels[5 * 44] == 0xa5a5a5a5u);
        }
    }
    int frames = seen[AUI_ANDROID_DRAW];
    w->buf.format = 3;
    assert(aui_android_draw(a) == -1);
    w->buf.format = 1;
    w->buf.stride = 2;
    assert(aui_android_draw(a) == -1);
    w->buf.stride = 44;
    w->buf.width = 0;
    assert(aui_android_draw(a) == -1);
    w->buf.width = 16385;
    assert(aui_android_draw(a) == -1);
    w->buf.width = 20;
    w->buf.bits = NULL;
    assert(aui_android_draw(a) == -1);
    w->fail_lock = 1;
    assert(aui_android_draw(a) == -1 && w->posts == w->locks);
    w->fail_lock = 0;
    assert(seen[AUI_ANDROID_DRAW] == frames);
    w->buf.bits = pixels;
    w->fail_post = 1;
    assert(aui_android_draw(a) == -1 && w->posts == w->locks);
    w->fail_post = 0;
}
static void inputs(Activity *a, Queue *q) {
    Event motion[] = {
        {.type=2, .count=1, .id={42}, .x={3.75f}, .y={4.5f}, .nanos=1234567890},
        {.type=2, .count=2, .id={42,5}, .action=0x105},
        {.type=2, .count=2, .id={5,42}, .action=2, .x={20,-17.2f}, .y={11,9}},
        {.type=2, .count=2, .id={5,42}, .action=6},
        {.type=2, .count=1, .id={42}, .action=1},
        {.type=2, .count=2, .action=0x205},
        {.type=2, .count=33, .action=2},
        {.type=2, .count=1, .action=0, .pre=1},
    };
    ntouch = 0;
    int frames = seen[AUI_ANDROID_DRAW];
    pump(q, motion, 8);
    assert(ntouch == 6 && seen[AUI_ANDROID_DRAW] == frames + 1);
    assert(touches[0].kind == AUI_TOUCH_DOWN && touches[0].id == 42);
    assert(touches[0].x == 3 && touches[0].y == 4 && touches[0].time_ms == 1234);
    assert(touches[1].id == 5 && touches[1].kind == AUI_TOUCH_DOWN);
    assert(touches[2].id == 5 && touches[2].x == 20 && touches[2].kind == AUI_TOUCH_MOVE);
    assert(touches[3].id == 42 && touches[3].x == -17);
    assert(touches[4].id == 5 && touches[4].kind == AUI_TOUCH_UP);
    assert(touches[5].id == 42 && touches[5].kind == AUI_TOUCH_UP);
    assert(!motion[6].handled && !motion[7].handled);
    Event keys[] = {
        {.type=1, .key=4}, {.type=1, .key=4, .action=1, .flags=32},
        {.type=1, .key=4, .action=1}, {.type=1, .key=33, .action=1}
    };
    int backs = seen[AUI_ANDROID_BACK];
    answer = AUI_ANDROID_HANDLED;
    pump(q, keys, 4);
    assert(seen[AUI_ANDROID_BACK] == backs + 1 && !a->finish);
    assert(keys[0].handled && keys[1].handled && keys[2].handled && !keys[3].handled);
    answer = 0;
    Event back = {.type=1, .key=4, .action=1};
    pump(q, &back, 1);
    assert(a->finish == 1 && back.handled);
    Event cancel[] = {{.type=2, .count=1}, {.type=2, .action=3}};
    pump(q, cancel, 2);
    assert(touches[7].kind == AUI_TOUCH_CANCEL_ALL);
}
int main(void) {
    void *saved = NULL;
    size_t length = 0;
    assert(!aui_android_data(NULL) && !aui_android_draw(NULL));
    aui_android_set_data(NULL, NULL);
    for (int i = 0; i < 100; i++) {
        Callbacks cb = {0};
        Activity a = {.cb=&cb};
        ANativeActivity_onCreate(&a, saved, length);
        free(saved);
        assert(a.instance && aui_android_data(&a) == &cookie);
        cb.start(&a);
        Queue q = {0}, r = {0};
        cb.create_queue(&a, &q);
        cb.create_queue(&a, &q);
        cb.create_queue(&a, &r);
        cb.lose_queue(&a, &q);
        assert(!q.attached && r.attached);
        uint32_t pixels[200] = {0};
        Window first = {.buf={17, 8, 20, 1, pixels, {0}}}, second = first;
        cb.create_window(&a, &first);
        assert(first.refs == 1 && !first.posts && !aui_android_draw(&a));
        cb.resume(&a);
        assert(first.posts == 1);
        cb.create_window(&a, &second);
        cb.lose_window(&a, &first);
        cb.redraw(&a, &first);
        assert(!first.refs && second.refs && second.posts == 1);
        cb.content(&a, &(AuiAndroidContent){1,5,16,8});
        cb.config(&a);
        cb.low_memory(&a);
        cb.focus(&a, 1);
        inputs(&a, &r);
        for (int k = 0; k < 4; k++) {
            Event down = {.type=2, .count=1};
            pump(&r, &down, 1);
            int was = ntouch;
            if (k == 0) cb.focus(&a, 0);
            if (k == 1) cb.resize(&a, &second);
            if (k == 2) cb.config(&a);
            if (k == 3) cb.pause(&a);
            assert(ntouch == was + 1 && touches[was].kind == AUI_TOUCH_CANCEL_ALL);
        }
        assert(!aui_android_draw(&a));
        Event ignored = {.type=2, .count=1};
        pump(&r, &ignored, 1);
        assert(!ignored.handled);
        cb.resume(&a);
        cb.redraw(&a, &second);
        formats(&a, &second);
        cb.pause(&a);
        saved = cb.save(&a, &length);
        cb.stop(&a);
        if (i % 2) {
            cb.lose_window(&a, &second);
            cb.lose_queue(&a, &r);
        }
        cb.destroy(&a);
        cb.destroy(&a);
        cb.redraw(&a, &second);
        assert(!a.instance && !second.refs && !r.attached && !aui_android_draw(&a));
        assert(first.locks == first.posts && second.locks == second.posts);
    }
    free(saved);
    assert(restored == 99 && seen[AUI_ANDROID_DESTROY] == 100);
    assert(seen[AUI_ANDROID_WINDOW] == 200 && seen[AUI_ANDROID_WINDOW_LOST] == 200);
    puts("ARM64 NDK mock PASS: 100 activities, 200 surfaces, 99 saved states, RGBA/RGBX/RGB565, multi-touch, back");
}
#endif

#ifdef TEST_DEMO
#ifdef AUI_PLATFORM_ANDROIDIME
/* Only the assembly example is being tested here. JNI is verified separately. */
static int editor, opened, closed, layouts;
static const char *text;
void *aui_android_ime_open(void *a, const AuiRect *r, const char *s) {
    assert(a && !editor && r->x == 70 && r->y == 110 && r->w == 500 && r->h == 110);
    assert(!strcmp(s, opened ? "你好" : ""));
    opened++;
    editor = 1;
    text = "你好";
    return &editor;
}
int aui_android_ime_read(void *a, void *e, char *dst, int n, AuiAndroidImeRange *range) {
    assert(a && e == &editor && editor && !range && n > (int)strlen(text));
    strcpy(dst, text);
    return strlen(text);
}
int aui_android_ime_layout(void *a, void *e, const AuiRect *r) {
    assert(a && e == &editor && editor && r->w > 0 && r->h > 0);
    ++layouts;
    return 1;
}
int aui_android_ime_focus(void *a, void *e, int focus) {
    assert(a && e == &editor && editor && focus == 1);
    return 1;
}
int aui_android_ime_close(void *a, void *e) {
    assert(a && e == &editor && editor);
    editor = 0;
    ++closed;
    return 1;
}
#endif

static void tap(Queue *q, int y, int cancel) {
    Event events[] = {
        {.type=2, .count=1, .id={11}, .x={320}, .y={y}},
        {.type=2, .count=1, .id={11}, .x={320}, .y={y}, .action=cancel ? 3 : 1}
    };
    pump(q, events, 2);
}
int main(void) {
    Callbacks cb = {0};
    Activity a = {.cb=&cb};
    Queue q = {0};
    /* 640x800 gives 10 pixels per grid unit and origin (60,100). */
    uint32_t *pixels = calloc(656 * 800, sizeof(*pixels));
    assert(pixels);
    Window w = {.buf={640,800,656,1,pixels,{0}}};
    ANativeActivity_onCreate(&a, NULL, 0);
    cb.resume(&a);
    cb.create_window(&a, &w);
    cb.create_queue(&a, &q);
    assert(pixels[0] == 0xfff8f2ed && pixels[640] == 0);
    assert(pixels[630 * 656 + 320] == 0xffffffff);
    assert(pixels[630 * 656 + 200] == 0xffca5a16);
    tap(&q, 630, 1);
    size_t n = 0;
    int *saved = cb.save(&a, &n);
    assert(saved && *saved == 0);
    free(saved);
    tap(&q, 630, 0);
#ifdef AUI_PLATFORM_ANDROIDIME
    tap(&q, 165, 0);
    assert(editor && opened == 1);
    cb.content(&a, &(AuiAndroidContent){0, 10, 640, 760});
    assert(layouts == 1);
#endif
    cb.pause(&a);
    saved = cb.save(&a, &n);
    assert(saved && *saved == 1);
    cb.destroy(&a);
    assert(!q.attached && !w.refs && !a.instance);
#ifdef AUI_PLATFORM_ANDROIDIME
    assert(closed == 1 && !editor && !strcmp((char *)(saved+1), "你好"));
#endif
    ANativeActivity_onCreate(&a, saved, n);
    free(saved);
    cb.create_queue(&a, &q);
    cb.resume(&a);
    cb.create_window(&a, &w);
    tap(&q, 630, 0);
#ifdef AUI_PLATFORM_ANDROIDIME
    tap(&q, 165, 0);
    assert(editor && opened == 2);
    Event back = {.type=1, .key=4, .action=1};
    pump(&q, &back, 1);
    assert(!editor && closed == 2 && !a.finish && back.handled);
#endif
    saved = cb.save(&a, &n);
    assert(saved && *saved == 2);
    free(saved);
    cb.destroy(&a);
    assert(!q.attached && !w.refs && !a.instance);
    free(pixels);
    puts("ARM64 application mock PASS: button, cancel, surface, saved state");
}
#endif
