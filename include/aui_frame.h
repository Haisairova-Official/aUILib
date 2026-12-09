#ifndef AUI_FRAME_H
#define AUI_FRAME_H
#include "aui_native.h"
#ifdef __cplusplus
extern "C" {
#endif

/* Optional wlframe. FRAME.code is the compositor's wrapping millisecond
 * timestamp. This event permits drawing another frame. It does not release
 * a buffer. READY still signals availability after begin returned 0. */
enum { AUI_WIN_FRAME = 21 };

/* Between a successful begin and present, return the active buffer index
 * (0 or 1). Otherwise return -1. Repaint a new slot fully after resize. */
int aui_window_slot(void *window);

/* Request one FRAME for the following commit. Call after begin, before
 * present. Damage is the nonempty change from the previous displayed image
 * in buffer pixels, wholly inside the current buffer. NULL means full damage.
 * Return 1 if queued, 0 on invalid input or another outstanding request.
 * Present without calling this function retains full-surface damage. */
int aui_window_frame(void *window, const AuiRect *damage);
#ifdef __cplusplus
}
#endif
#endif
