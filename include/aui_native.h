#ifndef AUI_NATIVE_H
#define AUI_NATIVE_H
#include "aui.h"
#ifdef __cplusplus
extern "C" {
#endif
/* Optional Linux backends (x86-64, AArch64, RV64GC). One owner thread per window. All public
 * geometry is in buffer pixels except the initial logical window size. */
enum { AUI_WIN_RESIZE=1, AUI_WIN_CLOSE, AUI_WIN_MOTION, AUI_WIN_BUTTON,
       AUI_WIN_WHEEL, AUI_WIN_KEY, AUI_WIN_BLUR, AUI_WIN_LEAVE, AUI_WIN_READY,
       AUI_WIN_RESET, AUI_WIN_IME, AUI_WIN_SELECTION, AUI_WIN_PASTE,
       AUI_WIN_DRAG_ENTER, AUI_WIN_DRAG_MOTION, AUI_WIN_DRAG_LEAVE,
       AUI_WIN_DROP, AUI_WIN_DRAG_FINISHED, AUI_WIN_DRAG_CANCELLED };
enum { AUI_WIN_SENT=20 };
/* KEY.value. A repeat carries serial 0 and cannot authorize a request. */
enum { AUI_KEY_RELEASE=0, AUI_KEY_PRESS=1, AUI_KEY_REPEAT=2 };
enum { AUI_DATA_INVALID=-1, AUI_DATA_IO=-2, AUI_DATA_TOO_LARGE=-3,
       AUI_DATA_TIMEOUT=-4, AUI_DATA_BUSY=-5, AUI_DATA_UNAVAILABLE=-6 };
typedef struct {
    int kind, x, y, value;
    uint32_t code, modifiers, unicode, serial;
} AuiWindowEvent;
enum { AUI_WIN_MINIMIZE=1, AUI_WIN_MAXIMIZE, AUI_WIN_RESTORE,
       AUI_WIN_MOVE, AUI_WIN_RESIZE_EDGE, AUI_WIN_GLASS };
void *aui_window_create(const char *title,const char *app_id,int width,int height);
void aui_window_destroy(void *window);
/* 1 event, 0 timeout/no event, -1 lost connection. Negative timeout waits. */
int aui_window_poll(void *window,AuiWindowEvent *event,int timeout_ms);
/* Optional wl payload. Borrowed bytes for the last event, valid until next poll or destroy. */
const void *aui_window_payload(void *window,int *length);
/* UTF-8 byte offsets, cursor rectangle in buffer pixels. id identifies
 * the editor. Password mode withholds surrounding text. */
/* EXTERNAL marks changes caused by host edits, clicks and paste. */
enum { AUI_IME_PASSWORD=1, AUI_IME_EXTERNAL=2 };
typedef struct {
    const char *text;
    int caret, anchor, x, y, w, h, id, flags;
} AuiImeState;
/* AUI_WIN_IME payload: this header, then commit and preedit (each with a
 * trailing NUL, excluded from lengths). begin/end index preedit bytes.
 * Clear old composition before applying deletion, commit, new composition. */
typedef struct {
    int id, before, after, begin, end, commit_bytes, preedit_bytes;
    uint32_t serial;
} AuiImeBatch;
/* NULL ends editing. 1 saved, 0 protocol unavailable, -1 invalid or OOM. */
int aui_ime_focus(void *window,const AuiImeState *state);
/* Clipboard: text is snapshotted, NULL clears. Use the last real press
 * serial on this seat. Request is asynchronous. Return 1 queued, 0 if
 * unavailable, a negative AUI_DATA_* on error. AUI_WIN_PASTE.value is
 * 1 for a complete payload (length excludes NUL), negative on failure. */
int aui_clipboard_set(void *window,const char *text,uint32_t serial);
int aui_clipboard_request(void *window);
/* Opt into COPY destinations. Set a mask before entering. A drag source
 * uses exactly one format and the serial of a still-held pointer press.
 * URI lists are raw UTF-8 text/uri-list, never opened or deleted here. */
enum { AUI_DRAG_TEXT=1, AUI_DRAG_URI=2 };
int aui_drag_target(void *window,int formats);
int aui_drag_start(void *window,int format,const char *text,uint32_t serial);
/* Get a writable surface. 0 means wait for READY, -1 error. Do not poll
 * or retain the pixels between begin and present. Repaint the entire frame. */
int aui_window_begin(void *window,AuiSurface *out);
int aui_window_present(void *window);
int aui_window_action(void *window,int action,int value);
int aui_window_scale(void *window);
/* Optional Pango/Cairo adapter. Font family may be null. Plain UTF-8 text.
 * size in pixels, weight 100..1000; natural single-line measurement. */
typedef struct {const char *family; int size,weight; uint32_t argb; int flags;} AuiFont;
enum { AUI_LABEL_CENTER=1, AUI_LABEL_RIGHT=2, AUI_LABEL_ELLIPSIS=4 };
int aui_text_measure(const char *utf8,const AuiFont *font,AuiRect *result);
int aui_label(const AuiSurface *surface,const AuiRect *bounds,const char *utf8,const AuiFont *font);
#ifdef __cplusplus
}
#endif
#endif
