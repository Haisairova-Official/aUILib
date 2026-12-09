#ifndef AUI_ANDROID_LABEL_H
#define AUI_ANDROID_LABEL_H
#include "aui_native.h"
#ifdef __cplusplus
extern "C" {
#endif

/* Optional androidlabel. Call on the NativeActivity main thread with a
 * live ANativeActivity* and no pending JNI exception. Draw one UTF-8 line
 * into an opaque AARRGGBB surface. Clip to the intersection with bounds,
 * center vertically and apply AUI_LABEL_CENTER, RIGHT or ELLIPSIS. RIGHT
 * takes precedence over CENTER. Use a system family or NULL. For API 24
 * compatibility, weights >=600 select bold, lower values select normal.
 * Returns 1 after writing pixels, 0 for bad inputs, no overlap or JNI error. */
int aui_android_label(void *activity, const AuiSurface *surface, const AuiRect *bounds,
                      const char *utf8, const AuiFont *font);

#ifdef __cplusplus
}
#endif
#endif
