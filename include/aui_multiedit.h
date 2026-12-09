#ifndef AUI_MULTIEDIT_H
#define AUI_MULTIEDIT_H
#include "aui_history.h"
#include "aui_virtual.h"
#ifdef __cplusplus
extern "C" {
#endif

/* Optional multiEdit. Initialize all three caller-owned editor objects as
 * described in aui_edit.h, aui_transaction.h and aui_history.h. Supply fresh
 * visual cells for committed text after edits, undo or redo. Use zero-width
 * LF cells with AUI_WRAP_FORCE and add an empty cell after a final LF.
 * The host may instead provide already positioned cells and skip WRAP. */
typedef struct {
    AuiEdit *edit;
    AuiComposition *composition;
    AuiHistory *history;
    AuiTextCell *cells;
    const int *breaks;
    int count;
    AuiSoftWrap wrap;
} AuiMultiEdit;

enum {
    AUI_MULTI_WRAP = 1, AUI_MULTI_CHANGE, AUI_MULTI_UNDO, AUI_MULTI_REDO,
    AUI_MULTI_SELECTION, AUI_MULTI_CARET, AUI_MULTI_HIT, AUI_MULTI_UP, AUI_MULTI_DOWN
};
typedef struct {
    int kind, x, y, extend, affinity, capacity;
    AuiRect *rects;
    const AuiChange *change;
} AuiMultiEvent;

/* WRAP reflows cells in place, returning aui_soft_wrap's line count.
 * SELECTION and CARET write up to capacity layout-relative rects and return
 * the full count, or -1 for a geometry error. affinity selects the last
 * visual occurrence of a caret at wrap/bidi boundaries when nonzero.
 * HIT uses x/y. UP and DOWN hit the adjacent visual row at the current
 * caret x. Set extend to keep the anchor. During preedit the IME owns
 * navigation. Movement and CHANGE return AUI_TX_OK, REJECT or STALE.
 *
 * Send one CHANGE per AuiChange. Combine IME surrounding deletion and
 * committed text in one COMMIT. Use PASTE for LF/tab input, including
 * Enter. PASTE requires before=after=0 and non-aliasing UTF-8 input.
 * Only changes to committed bytes consume history. UNDO and REDO return
 * 1 on success, 0 otherwise. No allocation or retained event pointers. */
int aui_multi_edit(AuiMultiEdit *model, const AuiMultiEvent *event);
#ifdef __cplusplus
}
#endif
#endif
