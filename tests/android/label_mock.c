/* Linux/QEMU test only. Simulate Canvas drawing by recoloring the bitmap
 * intersection. Validate byte order, padding and JNI resource ownership.
 * Actual fallback fonts and shaping are tested separately on Android. */
#include "aui_android_label.h"
#include <assert.h>
#include <jni.h>
#include <limits.h>
#include <stdio.h>
#include <string.h>

enum { W = 19, H = 13, STRIDE = W+4 };
static const char text[] = "标签🙂";
static uint32_t data[H*STRIDE], saved[H*STRIDE], array[W*H], bitmap[W*H];
static AuiSurface surface = {data, W, H, STRIDE};
static AuiRect bounds;
static AuiFont font;
static struct { void *callbacks, *vm; JNIEnv *env; } app;
static int x0, y0, w, h, frame, pinned, owned, pending, calls, fault, ellipsis;
static int bytes_n;
static const char *bytes;
static char refs[16];
#define OBJ(i) ((jobject)&refs[i])
#define PAINT OBJ(1)
#define FACE OBJ(2)
#define BITMAP OBJ(3)
#define PIXELS OBJ(4)
#define CANVAS OBJ(5)
#define END OBJ(6)
#define CONFIG OBJ(7)
#define BYTES OBJ(8)
#define IS(id, name) (!strcmp((const char *)(id), (name)))
#define ENV() assert(j == app.env && frame && !pending && !pinned)
static int failure(void) {
    assert(!pending && !pinned);
    return pending = (++calls == fault);
}
static jint push(JNIEnv *j, jint capacity) {
    assert(j == app.env && !frame && capacity >= 24);
    if (failure()) return -1;
    frame = 1;
    return 0;
}
static jobject pop(JNIEnv *j, jobject o) {
    ENV();
    assert(!o && !owned);
    frame = 0;
    return NULL;
}
static jboolean check(JNIEnv *j) {
    assert(j == app.env && !pinned);
    return pending;
}
static void clear(JNIEnv *j) {
    assert(j == app.env && !pinned);
    pending = 0;
}
static jclass find(JNIEnv *j, const char *name) {
    ENV();
    return failure() ? NULL : (jclass)name;
}
static jmethodID method(JNIEnv *j, jclass c, const char *name, const char *sig) {
    ENV();
    assert(c && sig[0] == '(');
    return failure() ? NULL : (jmethodID)name;
}
static jfieldID field(JNIEnv *j, jclass c, const char *name, const char *sig) {
    ENV();
    assert(c && sig[0] == 'L' && (IS(name,"END") || IS(name,"ARGB_8888")));
    return failure() ? NULL : (jfieldID)name;
}
static jobject constant(JNIEnv *j, jclass c, jfieldID field) {
    ENV();
    assert(c);
    if (failure()) return NULL;
    return IS(field, "END") ? END : CONFIG;
}
static jstring ascii(JNIEnv *j, const char *s) {
    ENV();
    assert(IS(s,"UTF-8"));
    return failure() ? NULL : (jstring)s;
}
static jbyteArray byte_array(JNIEnv *j, jsize n) {
    ENV();
    bytes_n = n;
    return failure() ? NULL : BYTES;
}
static void fill(JNIEnv *j, jbyteArray arr, jsize index, jsize n, const jbyte *p) {
    ENV();
    assert(arr == BYTES && index == 0 && n == bytes_n && n == (int)strlen((const char *)p));
    if (!failure()) bytes = (const char *)p;
}
static jobject construct(JNIEnv *j, jclass c, jmethodID id, const jvalue *a) {
    ENV();
    assert(IS(id,"<init>"));
    if (failure()) return NULL;
    if (IS(c,"java/lang/String")) {
        assert(a[0].l == BYTES && IS(a[1].l,"UTF-8"));
        return (jobject)bytes;
    }
    if (IS(c,"android/text/TextPaint")) {
        assert(a[0].i & 1);
        return PAINT;
    }
    assert(IS(c,"android/graphics/Canvas") && a[0].l == BITMAP && owned);
    return CANVAS;
}
static jobject factory(JNIEnv *j, jclass c, jmethodID id, const jvalue *a) {
    ENV();
    if (failure()) return NULL;
    if (IS(id,"create")) {
        assert(IS(c,"android/graphics/Typeface") && (void *)a[0].l == font.family);
        assert(a[1].i == (font.weight >= 600));
        return FACE;
    }
    if (IS(id,"ellipsize")) {
        assert(IS(c,"android/text/TextUtils") && IS(a[0].l, text) && a[1].l == PAINT);
        assert(a[2].f == bounds.w && a[3].l == END);
        ++ellipsis;
        return a[0].l;
    }
    assert(IS(id,"createBitmap") && IS(c,"android/graphics/Bitmap"));
    assert(a[0].i == w && a[1].i == h && a[2].l == CONFIG && !owned);
    owned = 1;
    return BITMAP;
}
static jobject object(JNIEnv *j, jobject o, jmethodID id, const jvalue *a) {
    ENV();
    if (failure()) return NULL;
    if (IS(id,"setTypeface")) {
        assert(o == PAINT && a[0].l == FACE);
        return FACE;
    }
    assert(IS(id,"toString") && IS(o,text));
    return o;
}
static jfloat metric(JNIEnv *j, jobject o, jmethodID id, const jvalue *a) {
    ENV();
    assert(o == PAINT);
    if (failure()) return 0;
    if (IS(id,"ascent")) return -6.5f;
    if (IS(id,"descent")) return 2.25f;
    assert(IS(id,"measureText") && IS(a[0].l, text));
    return 10.75f;
}
static jintArray ints(JNIEnv *j, jsize size) {
    ENV();
    assert(size == w*h);
    return failure() ? NULL : PIXELS;
}
static void *pin(JNIEnv *j, jarray o, jboolean *copy) {
    ENV();
    assert(o == PIXELS && !copy && owned);
    if (failure()) return NULL;
    pinned = 1;
    return array;
}
static void unpin(JNIEnv *j, jarray o, void *ptr, jint mode) {
    assert(j == app.env && pinned && o == PIXELS && ptr == array);
    assert(mode == 0 || mode == JNI_ABORT);
    pinned = 0;
}
static void action(JNIEnv *j, jobject o, jmethodID id, const jvalue *a) {
    ENV();
    if (IS(id,"recycle")) {
        assert(o == BITMAP && owned);
        owned = 0;
        return;
    }
    if (failure()) return;
    if (IS(id,"setColor")) {
        assert(o == PAINT && (uint32_t)a[0].i == font.argb);
    } else if (IS(id,"setTextSize")) {
        assert(o == PAINT && a[0].f == font.size);
    } else if (IS(id,"drawText")) {
        assert(o == CANVAS && a[3].l == PAINT && IS(a[0].l,text));
        float align = (font.flags & AUI_LABEL_RIGHT) ? 1 :
                      (font.flags & AUI_LABEL_CENTER) ? 0.5f : 0;
        assert(a[1].f == bounds.x - x0 + (bounds.w - 10.75f)*align);
        assert(a[2].f == bounds.y - y0 + (bounds.h + 6.5f - 2.25f)*0.5f);
        assert(ellipsis == !!(font.flags & AUI_LABEL_ELLIPSIS));
        for (int i = 0; i < w*h; i++) bitmap[i] ^= 0x00aa5623;
    } else {
        assert(o == BITMAP && a[0].l == PIXELS && a[1].i == 0 && a[2].i == w);
        assert(!a[3].i && !a[4].i && a[5].i == w && a[6].i == h);
        if (IS(id,"setPixels")) {
            for (int y = 0; y < h; ++y)
                assert(!memcmp(array + y*w, saved + (y+y0)*STRIDE+x0, w*4));
            memcpy(bitmap, array, w*h*4);
        } else {
            assert(IS(id,"getPixels"));
            memcpy(array, bitmap, w*h*4);
        }
    }
}
static const struct JNINativeInterface api = {
    .PushLocalFrame=push, .PopLocalFrame=pop, .ExceptionCheck=check, .ExceptionClear=clear,
    .FindClass=find, .GetMethodID=method, .GetStaticMethodID=method,
    .GetStaticFieldID=field, .GetStaticObjectField=constant,
    .NewObjectA=construct, .CallObjectMethodA=object, .CallStaticObjectMethodA=factory,
    .CallVoidMethodA=action, .CallFloatMethodA=metric, .NewStringUTF=ascii,
    .NewByteArray=byte_array, .SetByteArrayRegion=fill, .NewIntArray=ints,
    .GetPrimitiveArrayCritical=pin, .ReleasePrimitiveArrayCritical=unpin
};
static void run(AuiRect rect, int flags, const char *family, int weight) {
    bounds = rect;
    font = (AuiFont){family, 17, weight, 0xff8a2577, flags};
    x0 = rect.x > 0 ? rect.x : 0;
    y0 = rect.y > 0 ? rect.y : 0;
    w = (rect.x + rect.w < W ? rect.x + rect.w : W) - x0;
    h = (rect.y + rect.h < H ? rect.y + rect.h : H) - y0;
    calls = ellipsis = 0;
    memcpy(data, saved, sizeof(data));
    int rc = aui_android_label(&app, &surface, &rect, text, &font);
    assert(!pending && !frame && !pinned && !owned);
    assert(rc == !fault && (!fault || calls == fault));
    for (int y = 0; y < H; ++y)
        for (int x = 0; x < STRIDE; ++x) {
            int touched = rc && x >= x0 && x < x0+w && y >= y0 && y < y0+h;
            int i = y*STRIDE+x;
            assert(data[i] == (saved[i] ^ (touched ? 0x00aa5623u : 0)));
        }
}
int main(void) {
    JNIEnv env = &api;
    app.env = &env;
    for (int i = 0; i < H*STRIDE; ++i) saved[i] = 0xff000000u | (unsigned)i*19;
    for (int flags = 0; flags < 8; ++flags) {
        run((AuiRect){-3,-2,21,10}, flags, NULL, 400);
        run((AuiRect){17,6,12,9}, flags, NULL, 700);
        run((AuiRect){0,0,W,H}, flags, "sans-serif", 400);
        run((AuiRect){0,H-1,1,1}, flags, "中文", 700);
    }
    int count = calls;
    for (fault = 1; fault <= count; ++fault) run((AuiRect){1,2,15,9}, 7, "中文", 700);
    AuiRect off = {INT_MAX, INT_MIN, 10, 10};
    assert(!aui_android_label(&app, &surface, &off, text, &font));
    assert(!aui_android_label(NULL, &surface, &bounds, text, &font));
    assert(!aui_android_label(&app, &surface, NULL, text, &font));
    assert(!aui_android_label(&app, &surface, &bounds, NULL, &font));
    assert(!aui_android_label(&app, &surface, &bounds, text, NULL));
    surface.stride = W-1;
    assert(!aui_android_label(&app, &surface, &bounds, text, &font));
    printf("androidlabel: 32 clip/alignment cases, %d JNI faults, stride and recycling OK\n", count);
    return 0;
}
