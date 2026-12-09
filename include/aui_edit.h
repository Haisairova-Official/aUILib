#ifndef AUI_EDIT_H
#define AUI_EDIT_H
#include "aui.h"
#ifdef __cplusplus
extern "C" {
#endif
/* Caller-owned UTF-8 buffer. All offsets are bytes. Initialize once with
 * aui_edit_init. Do not change buffer or indices behind the editor's back. */
typedef struct {
  char *text;
  int capacity, length, caret, anchor, offset;
} AuiEdit;
enum {
  AUI_EDIT_LEFT = 1,
  AUI_EDIT_RIGHT,
  AUI_EDIT_HOME,
  AUI_EDIT_END,
  AUI_EDIT_BACKSPACE,
  AUI_EDIT_DELETE,
  AUI_EDIT_ALL
};
int aui_edit_init(AuiEdit *e, char *buffer, int capacity);
/* Replace selection atomically. Input must not alias buffer. Empty deletes
 * selection. Invalid UTF-8, control characters and overflow are rejected
 * without changes. */
int aui_edit_insert(AuiEdit *e, const char *utf8);
/* Optional imeEdit. Replace the selection and before/after UTF-8 bytes
 * outside it in one single-line edit. An empty commit deletes that range.
 * For preedit or cancellation skip this call. NULL, buffer aliasing,
 * split code points or invalid input return 0 without changing the editor.
 * Success returns 1 and collapses the selection after the inserted text. */
int aui_edit_apply_ime(AuiEdit *e, int before, int after, const char *commit);
/* Optional multiline module. LF and tab are accepted, normalize CRLF first.
 * Navigation keeps the code-point column, clamped to the target line. */
enum { AUI_LINE_HOME = 1, AUI_LINE_END, AUI_LINE_UP, AUI_LINE_DOWN };
int aui_edit_insert_lines(AuiEdit *, const char *utf8);
void aui_edit_line_key(AuiEdit *, int command, int extend);
void aui_edit_move(AuiEdit *e, int byte, int extend);
void aui_edit_key(AuiEdit *e, int command, int extend);
/* Host supplies shaped x positions in pixels, relative to unscrolled text.
 * Paint before drawing clipped text at inner.x - offset. */
void aui_edit_reveal(AuiEdit *e, int caret_x, int width);
void aui_edit_paint(const AuiSurface *s, const AuiRect *box,
                    const AuiRect *inner, const AuiEdit *e, int caret_x,
                    int anchor_x, int focus, int blink, const AuiTheme *theme);
/* Vertical scroll in arbitrary consistent units. All dimensions nonnegative.
 * Pointer coordinates and thumb geometry are in pixels. */
typedef struct {
  int content, page, pos, drag, grab;
} AuiScroll;
void aui_scroll_range(AuiScroll *s, int content, int page);
void aui_scroll_by(AuiScroll *s, int delta);
void aui_scroll_thumb(const AuiScroll *s, const AuiRect *track, AuiRect *out);
int aui_scroll_pointer(AuiScroll *s, const AuiRect *track, int x, int y,
                       int down);
void aui_scroll_paint(const AuiSurface *surface, const AuiScroll *s,
                      const AuiRect *track, const AuiTheme *theme);
/* Horizontal track in normal x/y coordinates, separate state per axis. */
int aui_hscroll_pointer(AuiScroll *, const AuiRect *, int x, int y, int down);
void aui_hscroll_paint(const AuiSurface *, const AuiScroll *, const AuiRect *,
                       const AuiTheme *);
#ifdef __cplusplus
}
#endif
#endif
