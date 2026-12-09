#ifndef AUI_ANDROID_HOST_H
#define AUI_ANDROID_HOST_H
#include "aui_android.h"
#include <stddef.h>
#ifdef __cplusplus
extern "C" {
#endif

/* Link this optional hook into the same Android shared object as the backend.
 * All callbacks run on the NativeActivity main thread. Do not retain payload.
 * CREATE gets the saved bytes, if any. SAVE gets size_t *out_size, initialized
 * to zero. Set the length and return a malloc-owned buffer cast to intptr_t,
 * or return 0. Android frees the buffer. DESTROY ends access to activity.
 * DRAW gets const AuiSurface*. Paint the entire visible region of its
 * pixel buffer in 0xFFRRGGBB, preserving the surface metadata and padding.
 * CONTENT gets the system's AuiAndroidContent in window pixels.
 * TOUCH gets AuiTouchEvent*. Apply application-specific slop before passing
 * it to aui_touch. Return AUI_ANDROID_REDRAW when the frame must change.
 * BACK is sent once on key-up. Return AUI_ANDROID_HANDLED to prevent finish.
 * All other callbacks have a NULL payload and an ignored return value. */
intptr_t aui_android_event(void *activity, int event, void *payload, size_t bytes);

#ifdef __cplusplus
}
#endif
#endif
