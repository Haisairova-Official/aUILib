/* Test-only NativeActivity. Link with androidime.S, -landroid and -llog.
 * Exercise Android's actual EditText / InputConnection, not the OS clipboard.
 * Never link this driver into an application or aUILib release library. */
#include "aui_android_ime.h"
#include <android/log.h>
#include <android/looper.h>
#include <android/native_activity.h>
#include <android/native_window.h>
#include <stddef.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>
#include <sys/timerfd.h>
#include <unistd.h>

_Static_assert(offsetof(ANativeActivity, env) == 16 &&
               offsetof(ANativeActivity, clazz) == 24, "NativeActivity ARM64 ABI");
_Static_assert(sizeof(jvalue) == 8 && sizeof(jboolean) == 1, "JNI ARM64 ABI");

#define LOG(...) __android_log_print(ANDROID_LOG_INFO, "AUI-IME", __VA_ARGS__)
#define CHECK(test) do { if (!(test) || (*j)->ExceptionCheck(j)) { \
    LOG("FAIL at line %d: %s", __LINE__, #test); goto fail; } } while (0)

typedef struct {
    int timer, cycles, started, focused, waits, panel_waits;
    ALooper *loop;
    void *edit;
} Probe;

#ifdef AUI_ANDROID_IME_PROBE
void aui_android_ime_test_failure(int op, int stage) {
    static const char *const names[] = {
        "entry", "EditText creation/style", "initial UTF-8", "requestFocus",
        "display frame/dialog", "dialog window", "layout creation",
        "layout fields", "NewGlobalRef", "show", "input method service",
        "focus request", "panel window token", "hideSoftInput", "clearFocus"
    };
    LOG("JNI failure op=%d stage=%d (%s)", op, stage,
        stage >= 0 && stage < 15 ? names[stage] : "unknown");
}
#endif

static void window_focus(ANativeActivity *a, int focused) {
    Probe *p = a->instance;
    p->focused = focused;
}

/* Adding the panel returns before ViewRoot attaches its token or receives
 * window focus. Poll from the UI looper, never block the traversal. */
static int panel_ready(ANativeActivity *a, Probe *p) {
    JNIEnv *j = a->env;
    if ((*j)->PushLocalFrame(j, 8) < 0) return -1;
    jclass view = (*j)->FindClass(j, "android/view/View");
    CHECK(view);
    jmethodID attached = (*j)->GetMethodID(j, view, "isAttachedToWindow", "()Z");
    CHECK(attached);
    jmethodID focus = (*j)->GetMethodID(j, view, "hasWindowFocus", "()Z");
    CHECK(focus);
    jmethodID token = (*j)->GetMethodID(j, view, "getWindowToken", "()Landroid/os/IBinder;");
    CHECK(token);
    int bound = (*j)->CallBooleanMethod(j, p->edit, attached);
    CHECK(!(*j)->ExceptionCheck(j));
    int focused = (*j)->CallBooleanMethod(j, p->edit, focus);
    CHECK(!(*j)->ExceptionCheck(j));
    jobject binder = (*j)->CallObjectMethod(j, p->edit, token);
    CHECK(!(*j)->ExceptionCheck(j));
    int ready = bound && binder && (focused || p->cycles);
    if ((!p->cycles && (!p->panel_waits || ready)) || p->panel_waits == 124)
        LOG("panel attached=%d token=%d focus=%d waits=%d", bound, binder != NULL,
            focused, p->panel_waits);
    (*j)->PopLocalFrame(j, NULL);
    return ready;
fail:
    if ((*j)->ExceptionCheck(j)) (*j)->ExceptionClear(j);
    (*j)->PopLocalFrame(j, NULL);
    return -1;
}

static int snapshot(ANativeActivity *a, void *editor, const char *want,
                    int anchor, int caret, int first, int last) {
    char data[64], tiny[2] = {'X', 'X'};
    AuiAndroidImeRange r;
    int n = aui_android_ime_read(a, editor, data, sizeof(data), &r);
    if (n != (int)strlen(want) || strcmp(want, data) || r.anchor != anchor ||
        r.caret != caret || r.composing_start != first || r.composing_end != last) {
        if (n >= 0) LOG("unexpected bytes=%d range=%d,%d,%d,%d", n, r.anchor, r.caret,
                        r.composing_start, r.composing_end);
        return 0;
    }
    return aui_android_ime_read(a, editor, NULL, 0, NULL) == n &&
           aui_android_ime_read(a, editor, tiny, sizeof(tiny), NULL) == n && !tiny[0];
}

static int transaction(ANativeActivity *a, jobject editor) {
    JNIEnv *j = a->env;
    if ((*j)->PushLocalFrame(j, 32) < 0) return 0;
    jclass view = (*j)->FindClass(j, "android/widget/EditText");
    CHECK(view);
    jclass info = (*j)->FindClass(j, "android/view/inputmethod/EditorInfo");
    CHECK(info);
    jmethodID init = (*j)->GetMethodID(j, info, "<init>", "()V");
    CHECK(init);
    jobject meta = (*j)->NewObject(j, info, init);
    CHECK(meta);
    jmethodID create = (*j)->GetMethodID(j, view, "onCreateInputConnection",
        "(Landroid/view/inputmethod/EditorInfo;)Landroid/view/inputmethod/InputConnection;");
    CHECK(create);
    jobject conn = (*j)->CallObjectMethod(j, editor, create, meta);
    CHECK(conn);
    jclass ic = (*j)->FindClass(j, "android/view/inputmethod/InputConnection");
    CHECK(ic);
#define LOOKUP(name, sig) jmethodID name = (*j)->GetMethodID(j, ic, #name, sig); CHECK(name)
    LOOKUP(setComposingText, "(Ljava/lang/CharSequence;I)Z");
    LOOKUP(commitText, "(Ljava/lang/CharSequence;I)Z");
    LOOKUP(setSelection, "(II)Z");
    LOOKUP(deleteSurroundingText, "(II)Z");
    LOOKUP(setComposingRegion, "(II)Z");
    LOOKUP(finishComposingText, "()Z");
    jstring ni = (*j)->NewStringUTF(j, "ni");
    CHECK(ni);
    jstring nihao = (*j)->NewStringUTF(j, "nihao");
    CHECK(nihao);
    const jchar phrase[] = {0x4f60, 0x597d}, country[] = {0x56fd};
    jstring hello = (*j)->NewString(j, phrase, 2);
    CHECK(hello);
    jstring guo = (*j)->NewString(j, country, 1);
    CHECK(guo);
    CHECK((*j)->CallBooleanMethod(j, conn, setComposingText, ni, 1));
    CHECK(snapshot(a, editor, "中🙂ni", 9, 9, 7, 9));
    CHECK((*j)->CallBooleanMethod(j, conn, setComposingText, nihao, 1));
    CHECK(snapshot(a, editor, "中🙂nihao", 12, 12, 7, 12));
    CHECK((*j)->CallBooleanMethod(j, conn, commitText, hello, 1));
    CHECK(snapshot(a, editor, "中🙂你好", 13, 13, -1, -1));
    CHECK((*j)->CallBooleanMethod(j, conn, setSelection, 1, 3));
    CHECK(snapshot(a, editor, "中🙂你好", 3, 7, -1, -1));
    CHECK((*j)->CallBooleanMethod(j, conn, commitText, guo, 1));
    CHECK(snapshot(a, editor, "中国你好", 6, 6, -1, -1));
    CHECK((*j)->CallBooleanMethod(j, conn, deleteSurroundingText, 1, 0));
    CHECK(snapshot(a, editor, "中你好", 3, 3, -1, -1));
    CHECK((*j)->CallBooleanMethod(j, conn, setComposingRegion, 1, 3));
    CHECK(snapshot(a, editor, "中你好", 3, 3, 3, 9));
    CHECK((*j)->CallBooleanMethod(j, conn, finishComposingText));
    CHECK((*j)->CallBooleanMethod(j, conn, setSelection, 3, 0));
    CHECK(snapshot(a, editor, "中你好", 9, 0, -1, -1));
    (*j)->PopLocalFrame(j, NULL);
    return 1;
fail:
    if ((*j)->ExceptionCheck(j)) (*j)->ExceptionClear(j);
    (*j)->PopLocalFrame(j, NULL);
    return 0;
}

static int tick(int fd, int events, void *opaque) {
    ANativeActivity *a = opaque;
    Probe *p = a->instance;
    JNIEnv *j = a->env;
    uint64_t count;
    CHECK((events & ALOOPER_EVENT_INPUT) && read(fd, &count, sizeof(count)) == sizeof(count));
    if (!p->edit) {
        if (!p->cycles) {
            if (!p->focused && ++p->waits < 125) return 1;
            LOG("opening after window focus=%d waits=%d", p->focused, p->waits);
        }
        AuiRect r = {24, 64, 440, 120};
        p->edit = aui_android_ime_open(a, &r, "中🙂");
        CHECK(p->edit);
        r.y += 8;
        CHECK(aui_android_ime_layout(a, p->edit, &r));
        p->panel_waits = 0;
        return 1; /* Let ViewRoot finish attachment before creating the connection. */
    }
    int ready = panel_ready(a, p);
    if (!ready && ++p->panel_waits < 125) return 1;
    CHECK(ready == 1);
    CHECK(snapshot(a, p->edit, "中🙂", 7, 7, -1, -1));
    if (!p->cycles) {
        CHECK(aui_android_ime_focus(a, p->edit, 0));
        CHECK(aui_android_ime_focus(a, p->edit, 1));
        CHECK(transaction(a, (jobject)p->edit));
        LOG("InputConnection PASS composition, commit, selection, UTF-8, delete and focus requests");
    }
    void *editor = p->edit;
    p->edit = NULL;
    CHECK(aui_android_ime_close(a, editor));
    if (++p->cycles < 50) return 1;
    LOG("PASS 50 panel open/layout/read/close cycles");
    ANativeActivity_finish(a);
    return 0;
fail:
    if ((*j)->ExceptionCheck(j)) (*j)->ExceptionClear(j);
    ANativeActivity_finish(a);
    return 0;
}

static void created(ANativeActivity *a, ANativeWindow *w) {
    Probe *p = a->instance;
    ANativeWindow_Buffer b;
    if (!ANativeWindow_setBuffersGeometry(w, 0, 0, WINDOW_FORMAT_RGBA_8888) &&
        !ANativeWindow_lock(w, &b, NULL)) {
        memset(b.bits, 0xff, (size_t)b.height * b.stride * 4);
        ANativeWindow_unlockAndPost(w);
    }
    if (p->started) return;
    p->started = 1;
    p->loop = ALooper_forThread();
    p->timer = timerfd_create(CLOCK_MONOTONIC, TFD_CLOEXEC | TFD_NONBLOCK);
    const struct itimerspec timer = {{0, 80000000}, {0, 250000000}};
    if (!p->loop || p->timer < 0 || timerfd_settime(p->timer, 0, &timer, NULL) ||
        ALooper_addFd(p->loop, p->timer, ALOOPER_POLL_CALLBACK, ALOOPER_EVENT_INPUT, tick, a) != 1) {
        LOG("FAIL scheduling UI test");
        ANativeActivity_finish(a);
    }
}
static void destroyed(ANativeActivity *a) {
    Probe *p = a->instance;
    if (p->timer >= 0) {
        if (p->loop) ALooper_removeFd(p->loop, p->timer);
        close(p->timer);
    }
    if (p->edit) aui_android_ime_close(a, p->edit);
    free(p);
    a->instance = NULL;
}

__attribute__((visibility("default")))
void ANativeActivity_onCreate(ANativeActivity *a, void *saved, size_t size) {
    (void)saved;
    (void)size;
    Probe *p = calloc(1, sizeof(*p));
    if (!p) {
        LOG("FAIL allocating probe");
        ANativeActivity_finish(a);
        return;
    }
    p->timer = -1;
    a->instance = p;
    a->callbacks->onWindowFocusChanged = window_focus;
    a->callbacks->onNativeWindowCreated = created;
    a->callbacks->onDestroy = destroyed;
    LOG("NativeActivity ready");
}
