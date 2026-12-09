#ifndef AUI_TOUCH_H
#define AUI_TOUCH_H
#include "aui_edit.h"
#ifdef __cplusplus
extern "C" {
#endif

/* Each surface owns a zero-initialized array of 1..4096 contacts. IDs may
 * be zero and must be stable from DOWN through UP or CANCEL. Coordinates
 * in [-2^30, 2^30) are buffer pixels. Time is monotonic milliseconds modulo
 * 2^32. Keep consecutive samples less than 2^31 ms apart. */
typedef struct {
    int state, id, start_x, start_y, x, y;
    uint32_t start_ms, last_ms;
} AuiContact;
typedef struct {
    int kind, id, x, y;
    uint32_t time_ms;
    int slop;
} AuiTouchEvent;
typedef struct {
    int kind, id, x, y, dx, dy;
    uint32_t time_ms, elapsed_ms;
} AuiTouchResult;
enum {
    AUI_TOUCH_INVALID = -1,
    AUI_TOUCH_NONE = 0,
    AUI_TOUCH_DOWN,
    AUI_TOUCH_MOVE,
    AUI_TOUCH_UP,
    AUI_TOUCH_CANCEL,
    AUI_TOUCH_CANCEL_ALL,
    AUI_TOUCH_TIMER,
    AUI_TOUCH_DRAG,
    AUI_TOUCH_TAP,
    AUI_TOUCH_END,
    AUI_TOUCH_HELD
};

/* Pass a distinct output buffer. A TAP on release is the only activation.
 * Exceeding the nonnegative slop along either axis permanently suppresses
 * it. DRAG and END carry pointer deltas since the previous sample. Use
 * CANCEL_ALL on focus loss, rotation, suspension or capture takeover.
 * The return value matches out->kind. Only positive results carry data.
 * Repeated DOWN, stale motion and unknown IDs return NONE. A full table or
 * invalid arguments return INVALID. No memory is retained by the library. */
int aui_touch(AuiContact *slots, int count, const AuiTouchEvent *event,
              AuiTouchResult *out);

/* Optional gestureScroll. Apply one DRAG or END to a pixel-based AuiScroll.
 * Zero chooses vertical, nonzero horizontal. Returns 1 if position changed. */
int aui_gesture_scroll(AuiScroll *scroll, const AuiTouchResult *event, int horizontal);

/* Optional longPress. Submit TIMER with the contact id and current time.
 * HELD is delivered once after delay_ms (0..INT_MAX), suppressing both
 * scrolling and TAP until release. All other cases return NONE. */
int aui_long_press(AuiContact *slots, int count, const AuiTouchEvent *timer,
                   uint32_t delay_ms);

/* Optional inertia. Keep one zeroed state per scroll axis and feed it the
 * owner's positive results including DOWN and cancellation. Event calls
 * only update velocity. Tick with event=NULL and apply the returned signed
 * pixel delta via aui_scroll_by. mode=2 requests another tick. A new DOWN
 * or CANCEL_ALL stops coasting. Gaps over 250 ms never cause a catch-up. */
typedef struct {
    int mode, id, speed, carry;
    uint32_t stamp_ms;
} AuiKinetic;
int aui_inertia(AuiKinetic *state, const AuiTouchResult *event,
                uint32_t now_ms, int horizontal);
#ifdef __cplusplus
}
#endif
#endif
