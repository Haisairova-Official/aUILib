/* QEMU/Linux harness. The JNI ABI comes from the NDK. The real Android
 * counterpart in ime_probe.c exercises system services and InputConnection. */
#include "aui_android_ime.h"
#include <jni.h>
#include <assert.h>
#include <stdio.h>
#include <string.h>

typedef struct { void *callbacks, *vm; JNIEnv *env; jobject clazz; } Activity;
static Activity act;
static const AuiRect rect = {11, 31, 510, 96};
static const char initial[] = "中🙂";
static const jchar mixed[] = {'A',0x7ff,0x800,0x4e2d,0xd83d,0xde42,0xd800,0,0xdc00,'B'};
static const char expected[] = "A\xDF\xBF\xE0\xA0\x80中🙂���B";
static jint indices[] = {6, 5, 1, 10};
static const jchar *current = mixed;
static jsize units = sizeof(mixed) / sizeof(*mixed);
static int active, attached, globals, exceptions, calls, fail_at, strings, reads;
static int reject_focus;
static int nonmodal, gravity, mode, width, height, left, top;
static char refs[16];
#define REF(n) ((jobject)&refs[n])
#define LOCAL REF(1)
#define EDITOR REF(2)
#define PARAMS REF(3)
#define TEXT REF(4)
#define BYTES REF(5)
#define TOKEN REF(6)
#define DIALOG REF(10)
#define WINDOW REF(11)
#define VISIBLE REF(12)
#define SCREEN REF(13)
#define NAME(uid, match) (!strcmp((const char *)(uid), (match)))

/* Inject before each side effect, including frame creation, lookup,
 * allocation, panel attachment and each call in the read/close paths. */
static int inject(void) {
    assert(!exceptions);
    if (++calls != fail_at) return 0;
    exceptions = 1;
    return 1;
}
static jint push(JNIEnv *env, jint n) {
    assert(env == act.env && n >= 16 && !active);
    if (inject()) return -1;
    active = 1;
    return 0;
}
static jobject pop(JNIEnv *env, jobject obj) {
    assert(env == act.env && !obj && active && !strings && !exceptions);
    active = 0;
    return NULL;
}
extern jboolean dirty_pending(JNIEnv *env);
extern jboolean dirty_boolean(JNIEnv *env, jobject obj, jmethodID id, const jvalue *args);
jboolean mock_pending(JNIEnv *env) {
    assert(env == act.env);
    return exceptions;
}
static void clear(JNIEnv *env) {
    assert(env == act.env);
    exceptions = 0;
}
static jclass find(JNIEnv *env, const char *name) {
    assert(env == act.env && active && (strstr(name, "android/") || strstr(name, "java/lang/")));
    return inject() ? NULL : (jclass)name;
}
static jmethodID method(JNIEnv *env, jclass clazz, const char *name, const char *sig) {
    assert(env == act.env && clazz && *sig == '(' && active);
    return inject() ? NULL : (jmethodID)name;
}
static jfieldID field(JNIEnv *env, jclass clazz, const char *name, const char *sig) {
    assert(env == act.env && (NAME(clazz, "android/view/WindowManager$LayoutParams") ||
                              NAME(clazz, "android/graphics/Rect")));
    assert(NAME(sig, "I"));
    return inject() ? NULL : (jfieldID)name;
}
static jintArray coordinates(JNIEnv *env, jsize n) {
    assert(env == act.env && n == 2);
    return inject() ? NULL : SCREEN;
}
static void location(JNIEnv *env, jintArray array, jsize first, jsize n, jint *out) {
    assert(env == act.env && array == SCREEN && first == 0 && n == 2);
    if (inject()) return;
    out[0] = 8;
    out[1] = 0;
}
static jint edge(JNIEnv *env, jobject obj, jfieldID id) {
    assert(env == act.env && obj == VISIBLE);
    if (inject()) return 0;
    if (NAME(id, "left")) return 8;
    if (NAME(id, "top")) return 16;
    if (NAME(id, "right")) return 728;
    assert(NAME(id, "bottom"));
    return 736;
}
static void number(JNIEnv *env, jobject obj, jfieldID name, jint value) {
    assert(env == act.env && obj == PARAMS);
    if (inject()) return;
    if (NAME(name,"x")) left = value;
    else if (NAME(name,"y")) top = value;
    else if (NAME(name,"width")) width = value;
    else if (NAME(name,"height")) height = value;
    else if (NAME(name,"gravity")) gravity = value;
    else if (NAME(name,"softInputMode")) mode = value;
    else if (NAME(name,"windowAnimations")) assert(!value);
    else assert(0);
}
static jobject make_global(JNIEnv *env, jobject obj) {
    assert(env == act.env && obj == LOCAL && !globals);
    if (inject()) return NULL;
    ++globals;
    return EDITOR;
}
static void release_global(JNIEnv *env, jobject obj) {
    assert(env == act.env && obj == EDITOR && globals == 1 && !exceptions);
    --globals;
}
static jobject construct(JNIEnv *env, jclass clazz, jmethodID id, const jvalue *args) {
    assert(env == act.env && NAME(id,"<init>"));
    if (inject()) return NULL;
    if (NAME(clazz, "android/widget/EditText")) {
        assert(args[0].l == act.clazz);
        return LOCAL;
    }
    if (NAME(clazz, "java/lang/String")) {
        assert(args[0].l == BYTES && NAME(args[1].l,"UTF-8"));
        return TEXT;
    }
    if (NAME(clazz, "android/graphics/Rect")) return VISIBLE;
    assert(NAME(clazz, "android/app/Dialog"));
    assert(args[0].l == act.clazz && args[1].i == 0x0103023c);
    return DIALOG;
}
static jobject object(JNIEnv *env, jobject obj, jmethodID id, const jvalue *args) {
    assert(env == act.env && obj && active);
    if (inject()) return NULL;
    if (NAME(id,"getAttributes")) { assert(obj == WINDOW); return PARAMS; }
    if (NAME(id,"getWindow")) { assert(obj == DIALOG || obj == act.clazz); return WINDOW; }
    if (NAME(id,"getTag")) { assert(obj == EDITOR); return DIALOG; }
    if (NAME(id,"getWindowToken")) return TOKEN;
    if (NAME(id,"getSystemService")) assert(NAME(args[0].l, "input_method"));
    if (NAME(id,"toString")) return TEXT;
    if (NAME(id,"getText")) return REF(7);
    return REF(8);
}
static void action(JNIEnv *env, jobject obj, jmethodID id, const jvalue *args) {
    assert(env == act.env && obj && active);
    if (inject()) return;
    if (NAME(id,"setContentView")) {
        assert(obj == DIALOG && args[0].l == LOCAL);
    } else if (NAME(id,"setTag")) {
        assert(obj == LOCAL && args[0].l == DIALOG);
    } else if (NAME(id,"setFlags")) {
        assert(obj == WINDOW && args[0].i == 32 && args[1].i == 0x2002a);
        nonmodal = 1;
    } else if (NAME(id,"show")) {
        assert(obj == DIALOG && globals == 1 && nonmodal && gravity == 0x33 && mode == 0x15);
        if (!attached) assert(left == rect.x && top == rect.y - 16 && width == rect.w && height == rect.h);
        attached = 1;
    } else if (NAME(id,"setAttributes")) {
        assert(obj == WINDOW && args[0].l == PARAMS);
    } else if (NAME(id,"dismiss")) {
        assert(attached && obj == DIALOG);
        attached = 0;
    } else if (NAME(id,"setText")) assert(args[0].l == TEXT);
    else if (NAME(id,"setSelection")) assert(args[0].i == 3);
}
jboolean mock_boolean(JNIEnv *env, jobject obj, jmethodID id, const jvalue *args) {
    assert(env == act.env && obj && active);
    if (NAME(id, "showSoftInput")) assert(args[0].l == EDITOR && args[1].i == 0);
    else if (NAME(id, "hideSoftInputFromWindow")) assert(args[0].l == TOKEN && args[1].i == 0);
    else assert(NAME(id,"requestFocus"));
    return !inject() && !reject_focus;
}
static jint selection(JNIEnv *env, jobject obj, jmethodID id, const jvalue *args) {
    (void)args;
    assert(env == act.env && obj == EDITOR);
    if (inject()) return 0;
    return indices[NAME(id, "getSelectionStart") ? 0 : 1];
}
static jint composition(JNIEnv *env, jclass clazz, jmethodID id, const jvalue *args) {
    assert(env == act.env && NAME(clazz, "android/view/inputmethod/BaseInputConnection"));
    assert(args[0].l == REF(7));
    if (inject()) return 0;
    return indices[NAME(id, "getComposingSpanStart") ? 2 : 3];
}
static jstring ascii(JNIEnv *env, const char *s) {
    assert(env == act.env && (NAME(s, "UTF-8") || NAME(s, "input_method")));
    return inject() ? NULL : (jstring)s;
}
static jbyteArray bytes(JNIEnv *env, jsize n) {
    assert(env == act.env && n == sizeof(initial) - 1);
    return inject() ? NULL : BYTES;
}
static void fill(JNIEnv *env, jbyteArray a, jsize offset, jsize n, const jbyte *in) {
    assert(env == act.env && a == BYTES && !offset && n == sizeof(initial)-1);
    assert(!memcmp(in, initial, n));
    inject();
}
static jsize length(JNIEnv *env, jstring str) {
    assert(env == act.env && str == TEXT);
    if (inject()) return 0;
    return attached ? units : 3;
}
static const jchar *acquire(JNIEnv *env, jstring str, jboolean *copy) {
    assert(env == act.env && str == TEXT && !copy && !strings);
    if (inject()) return NULL;
    ++strings;
    return current;
}
static void release(JNIEnv *env, jstring str, const jchar *ptr) {
    assert(env == act.env && str == TEXT && ptr == current && strings == 1 && !exceptions);
    --strings;
    ++reads;
}
static const struct JNINativeInterface api = {
    .PushLocalFrame=push, .PopLocalFrame=pop, .ExceptionCheck=dirty_pending, .ExceptionClear=clear,
    .FindClass=find, .GetMethodID=method, .GetStaticMethodID=method, .GetFieldID=field,
    .SetIntField=number, .NewObjectA=construct,
    .NewIntArray=coordinates, .GetIntArrayRegion=location, .GetIntField=edge,
    .NewGlobalRef=make_global, .DeleteGlobalRef=release_global,
    .CallObjectMethodA=object, .CallVoidMethodA=action, .CallBooleanMethodA=dirty_boolean,
    .CallIntMethodA=selection, .CallStaticIntMethodA=composition, .NewStringUTF=ascii,
    .NewByteArray=bytes, .SetByteArrayRegion=fill, .GetStringLength=length,
    .GetStringChars=acquire, .ReleaseStringChars=release
};
static void clean(void) {
    assert(!active && !globals && !strings && !exceptions);
}
static void boundaries(void *editor) {
    /* U+007F, U+0080, either side of the surrogate range, U+FFFF,
     * U+10000 and U+10FFFF. Check every boundary and both split pairs. */
    static const jchar limits[] = {0x7f, 0x80, 0xd7ff, 0xe000, 0xffff,
                                    0xd800, 0xdc00, 0xdbff, 0xdfff};
    static const char want[] = "\x7f\xc2\x80\xed\x9f\xbf\xee\x80\x80\xef\xbf\xbf"
                               "\xf0\x90\x80\x80\xf4\x8f\xbf\xbf";
    static const int starts[] = {0, 1, 3, 6, 9, 12, 12, 16, 16, 20};
    current = limits;
    units = sizeof(limits) / sizeof(*limits);
    AuiAndroidImeRange r;
    char data[sizeof(want)];
    for (int i = 0; i <= units; ++i) {
        indices[0] = i;
        indices[1] = units - i;
        indices[2] = -1;
        indices[3] = units + 1;
        assert(aui_android_ime_read(&act, editor, data, sizeof(data), &r) == sizeof(want)-1);
        assert(!memcmp(data, want, sizeof(want)));
        assert(r.anchor == starts[i] && r.caret == starts[units - i]);
        assert(r.composing_start == -1 && r.composing_end == -1);
    }
    units = 0;
    indices[0] = indices[1] = 0;
    assert(aui_android_ime_read(&act, editor, data, 1, &r) == 0 && !data[0]);
    assert(!r.anchor && !r.caret && r.composing_start == -1 && r.composing_end == -1);
}
static void cycle(void) {
    calls = 0;
    void *e = aui_android_ime_open(&act, &rect, initial);
    if (!e) {
        assert(exceptions == 0 && calls == fail_at && !attached);
        clean();
        return;
    }
    assert(e == EDITOR && globals == 1 && attached);
    AuiRect moved = {3, 4, 600, 129};
    if (!aui_android_ime_layout(&act, e, &moved)) goto failed;
    assert(left == 3 && top == 0 && width == 600 && height == 129);
    if (!aui_android_ime_focus(&act, e, 0)) goto failed;
    if (!aui_android_ime_focus(&act, e, 1)) goto failed;
    AuiAndroidImeRange r;
    char output[sizeof(expected) + 2];
    memset(output, 0x3f, sizeof(output));
    int n = aui_android_ime_read(&act, e, output, sizeof(expected), &r);
    if (n < 0) goto failed;
    assert(n == sizeof(expected)-1 && !strcmp(expected, output));
    assert(r.anchor == 13 && r.caret == 9 && r.composing_start == 1 && r.composing_end == n);
    assert(output[sizeof(expected)] == 0x3f);
    if (!aui_android_ime_close(&act, e)) {
        assert(calls == fail_at);
        attached = 0; /* the simulated window manager refused removal */
    }
    clean();
    return;
failed:
    assert(calls == fail_at && !exceptions && !strings && !active);
    assert(aui_android_ime_close(&act, e));
    clean();
}
int main(void) {
    JNIEnv env = &api;
    act.env = &env;
    act.clazz = REF(9);
    assert(!aui_android_ime_open(NULL, &rect, initial));
    assert(!aui_android_ime_open(&act, NULL, initial));
    AuiRect bad = rect;
    bad.w = 0;
    assert(!aui_android_ime_open(&act, &bad, initial));
    reject_focus = 1;
    assert(!aui_android_ime_open(&act, &rect, initial));
    reject_focus = 0;
    assert(!aui_android_ime_close(&act, NULL));
    clean();
    for (int i = 0; i < 50; ++i) cycle();
    assert(reads == 50);
    int count = calls;
    for (fail_at = 1; fail_at <= count; ++fail_at) cycle();
    fail_at = 0;
    void *e = aui_android_ime_open(&act, &rect, NULL);
    assert(e == EDITOR);
    AuiRect bottom = {700, 900, 430, 135};
    assert(aui_android_ime_layout(&act, e, &bottom));
    assert(left == 290 && top == 585 && width == 430 && height == 135);
    for (size_t i = 0; i < sizeof(expected); ++i) {
        char out[sizeof(expected)];
        memset(out, '?', sizeof(out));
        assert(aui_android_ime_read(&act, e, i ? out : NULL, (int)i, NULL) == sizeof(expected)-1);
        assert((!i || out[0] == 0) && out[i] == '?');
    }
    assert(aui_android_ime_read(&act, e, NULL, 1, NULL) == -1);
    assert(aui_android_ime_read(&act, e, NULL, -1, NULL) == -1);
    boundaries(e);
    assert(aui_android_ime_close(&act, e));
    clean();
    printf("androidime: 50 cycles, %d injected JNI failures, UTF-8 boundaries and refs OK\n", count);
    return 0;
}
