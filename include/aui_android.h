#ifndef AUI_ANDROID_H
#define AUI_ANDROID_H
#include "aui_touch.h"
#ifdef __cplusplus
extern "C" {
#endif

/* Main thread only. The activity is the framework-owned ANativeActivity*.
 * Supply the optional application callback declared in aui_android_host.h. */
enum {
    AUI_ANDROID_CREATE = 1, AUI_ANDROID_START, AUI_ANDROID_RESUME,
    AUI_ANDROID_SAVE, AUI_ANDROID_PAUSE, AUI_ANDROID_STOP,
    AUI_ANDROID_DESTROY, AUI_ANDROID_FOCUS, AUI_ANDROID_BLUR,
    AUI_ANDROID_WINDOW, AUI_ANDROID_WINDOW_LOST, AUI_ANDROID_DRAW,
    AUI_ANDROID_CONTENT, AUI_ANDROID_CONFIG, AUI_ANDROID_LOW_MEMORY,
    AUI_ANDROID_TOUCH, AUI_ANDROID_BACK
};
enum { AUI_ANDROID_HANDLED = 1, AUI_ANDROID_REDRAW = 2 };
typedef struct { int left, top, right, bottom; } AuiAndroidContent;

/* The application owns this pointer. Release it from DESTROY. */
void *aui_android_data(void *activity);
void aui_android_set_data(void *activity, void *data);
/* Synchronously request a complete opaque frame. 1 posted, 0 when paused,
 * unattached or already drawing, -1 on lock, format, size or post failure. */
int aui_android_draw(void *activity);

#ifdef __cplusplus
}
#endif
#endif
