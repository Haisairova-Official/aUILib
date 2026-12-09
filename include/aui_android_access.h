#ifndef AUI_ANDROID_ACCESS_H
#define AUI_ANDROID_ACCESS_H
#include "aui_geometry.h"
#ifdef __cplusplus
extern "C" {
#endif
/* Optional androidaccess. Delivered to aui_android_event on the main
 * thread. Handle the action, update the semantic snapshot as appropriate,
 * and return AUI_ANDROID_HANDLED plus optional AUI_ANDROID_REDRAW. */
enum {
    AUI_ANDROID_ACCESS_ACTION = 18, AUI_ACCESS_FOCUS = 1,
    AUI_ACCESS_CLEAR_FOCUS = 2, AUI_ACCESS_CLICK = 16
};
typedef struct { int id, action, operation, reserved; } AuiAndroidAction;

/* Use after window attachment, once per activity. The adapter owns its
 * accessibility delegate until close. Returns an opaque handle or NULL. */
void *aui_android_access_open(void *activity);
/* Copy a complete P7 snapshot on the owning UI thread. Positive unique IDs,
 * parents before children, parent=0 at the root. Bounds use canvas pixels.
 * Mark the selected input node FOCUSED. Progress level is 0..1000.
 * A protected field publishes its public label only. count 0 clears the
 * tree. No caller pointers are retained. Returns 1 on success, 0 on error. */
int aui_android_access_update(void *activity, void *access, const AuiSemantic *nodes, int count);
/* Close once before DESTROY returns. A closed handle cannot be used again. */
int aui_android_access_close(void *activity, void *access);
#ifdef __cplusplus
}
#endif
#endif
