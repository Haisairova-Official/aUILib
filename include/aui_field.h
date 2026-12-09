#ifndef AUI_FIELD_H
#define AUI_FIELD_H
#include "aui_geometry.h"
#include "aui_transaction.h"
#ifdef __cplusplus
extern "C" {
#endif

/* Single-line field. Bind an initialized editor and composition, then
 * zero both flags. inner is the text viewport in physical pixels. */
typedef struct {
    AuiEdit *edit;
    AuiComposition *composition;
    AuiRect inner;
    int focused, dragging;
} AuiField;

enum {
    AUI_FIELD_FOCUS = 1, AUI_FIELD_BLUR, AUI_FIELD_DOWN, AUI_FIELD_DRAG,
    AUI_FIELD_UP, AUI_FIELD_KEY, AUI_FIELD_CHANGE, AUI_FIELD_DISPLAY, AUI_FIELD_LAYOUT
};
enum { AUI_FIELD_SHIFT = 1, AUI_FIELD_SHORTCUT = 2 };
typedef struct {
    int kind, x, y, key, modifiers, affinity;
    const AuiChange *change;
} AuiFieldEvent;

typedef struct {
    const AuiTextCell *cells;
    AuiRect *rects;
    char *text;
    int count, capacity, size, bytes;
    AuiRect caret;
    int required, first, last, marked_first, marked_last, visible;
} AuiFieldView;

enum {
    AUI_FIELD_STALE = -1, AUI_FIELD_IGNORED = 0, AUI_FIELD_OK,
    AUI_FIELD_CHANGED, AUI_FIELD_COPY, AUI_FIELD_CUT, AUI_FIELD_PASTE,
    AUI_FIELD_UNDO, AUI_FIELD_REDO
};

/* DISPLAY writes UTF-8 to text[size] including a trailing NUL. A NULL
 * buffer with size=0 only measures. bytes excludes NUL. Use a separate
 * output buffer. Marked text replaces the selection for display only.
 * first and last are display caret and anchor byte offsets. Marked
 * endpoints are both -1 outside composition.
 *
 * Shape that string once. Pass the same trusted cells[count] to LAYOUT
 * and pointer events, refreshing after any display text change. Include
 * an empty-line cell. LAYOUT reveals the caret horizontally in edit->offset.
 * Draw at inner.x - offset, inner.y. caret and up to capacity selection
 * rects are clipped surface coordinates. required counts all selected
 * cells including clipped ones. Use caret for IME even if visible=0.
 * affinity=1 chooses the last visual occurrence at a bidi boundary.
 *
 * DOWN inside focuses and captures. DRAG extends outside. UP releases.
 * BLUR and outside DOWN cancel preedit and invalidate deferred paste.
 * KEY takes AUI_EDIT_* or Escape (27), or ASCII A/C/V/X/Y/Z with the
 * SHORTCUT modifier. SHIFT extends or requests redo with shortcut Z.
 * With a shaped view, arrows and deletion use adjacent logical cell
 * boundaries. Without cells they use the editor's UTF-8 scalar steps.
 * The input method owns keys during preedit except Escape. CHANGE passes
 * a revision-checked transaction. CHANGED denotes an accepted commit,
 * paste or actual deletion. COPY..REDO ask the host to do the operation
 * without modifying text. For CUT only submit an empty COMMIT after a
 * successful clipboard write. Paste using the original id and revision.
 * View may be NULL except for DISPLAY, LAYOUT, inside DOWN and DRAG. */
int aui_field(AuiField *field, const AuiFieldEvent *event, AuiFieldView *view);
#ifdef __cplusplus
}
#endif
#endif
