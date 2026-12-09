#ifndef AUI_ANDROID_IME_H
#define AUI_ANDROID_IME_H
#include "aui.h"
#ifdef __cplusplus
extern "C" {
#endif

/* Optional androidime, Android ARM64. Call on the activity's main thread
 * with a live ANativeActivity*, an attached window and no pending exception.
 * The editor is a system EditText in a titleless dialog. The dialog can
 * take window focus. Close it before its activity window is destroyed. */
typedef struct {
    int anchor, caret, composing_start, composing_end;
} AuiAndroidImeRange;

/* Bounds in NativeActivity canvas pixels. utf8 is a NUL-terminated initial value
 * or NULL. The result is an owned opaque handle or NULL on failure. */
void *aui_android_ime_open(void *activity, const AuiRect *bounds, const char *utf8);
/* Return 1 when dispatched without a JNI error, 0 on failure. Visibility
 * remains subject to Android policy, the active IME and hardware keyboard. */
int aui_android_ime_layout(void *activity, void *editor, const AuiRect *bounds);
int aui_android_ime_focus(void *activity, void *editor, int focused);
/* Snapshot includes composing text. All four indices are UTF-8 byte offsets,
 * or -1 if absent. range may be NULL. Returns bytes excluding NUL, or -1
 * on error. Pass NULL,0 to measure. If bytes >= capacity no partial text is
 * returned, only a NUL when capacity > 0. */
int aui_android_ime_read(void *activity, void *editor, char *dst, int capacity,
                         AuiAndroidImeRange *range);
/* Consumes a valid handle even if dismissing its dialog failed. */
int aui_android_ime_close(void *activity, void *editor);
#ifdef __cplusplus
}
#endif
#endif
