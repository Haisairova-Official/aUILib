#ifndef AUI_IOS_H
#define AUI_IOS_H
#include "aui_touch.h"
#ifdef __cplusplus
extern "C" {
#endif

/* UIKit main thread only. Pointers are opaque UIView handles. The caller
 * owns each canvas until destroy. Its attached fields are borrowed and
 * expire when removed or when their canvas is destroyed. Never transfer
 * these views to another parent. Dispatch destruction outside callbacks. */
enum {
    AUI_IOS_LAYOUT = 1, AUI_IOS_DRAW, AUI_IOS_TOUCH,
    AUI_IOS_ACTIVE, AUI_IOS_INACTIVE, AUI_IOS_BACKGROUND,
    AUI_IOS_FOREGROUND, AUI_IOS_LOW_MEMORY, AUI_IOS_TEXT
};
typedef struct {
    int width, height, scale_milli, top, left, bottom, right;
} AuiIosLayout;
void *aui_ios_create(void *parent, void *context);
void aui_ios_destroy(void *canvas);
/* Invalidate asynchronously. Returns 0 on invalid thread or NULL. */
int aui_ios_redraw(void *canvas);

/* Optional iosime. A native UITextView owns selection, marked text, input
 * geometry and editing. Frames and caret rectangles are canvas pixels.
 * All text offsets and lengths are UTF-16 code units. marked_start=-1
 * means no composition. Text includes the tentative marked range.
 * Never append a callback as a delta. Reconcile the complete snapshot. */
typedef struct {
    int bytes, selection_start, selection_length, marked_start, marked_length;
    AuiRect caret;
} AuiIosText;
void *aui_ios_text_create(void *canvas, const AuiRect *frame);
int aui_ios_text_frame(void *field, const AuiRect *frame);
/* A host replacement is refused while marked text is active. */
int aui_ios_text_set(void *field, const char *utf8, int start, int length);
/* Pass NULL,0 to query the required byte count (excluding the terminator).
 * Returns byte count or -1 on error. A nonnull buffer needs bytes+1. */
int aui_ios_text_read(void *field, char *out, int capacity, AuiIosText *state);
int aui_ios_text_focus(void *field, int focused);
void aui_ios_text_destroy(void *field);

#ifdef __cplusplus
}
#endif
#endif
