#ifndef AUI_HISTORY_H
#define AUI_HISTORY_H
#include "aui_transaction.h"
#ifdef __cplusplus
extern "C" {
#endif
/* Opt-in undo for a single non-secret editor. Provide capacity+1 AuiEdit
 * slots initialized with distinct buffers of the same size as the editor.
 * The last slot stages a change. Descriptors rotate, the active buffer does
 * not. Set slots and capacity, zero the other fields. Treat slots, counters
 * and their buffers as private until the history is reset. Never share them
 * between fields. Clear storage yourself before reuse for sensitive data. */
typedef struct {
    AuiEdit *slots;
    int capacity, next, undo, redo, pending, id;
} AuiHistory;
enum { AUI_HISTORY_BEGIN=1, AUI_HISTORY_END, AUI_HISTORY_UNDO, AUI_HISTORY_REDO };
/* Bracket a whole edit or IME batch with BEGIN and END. Only a change in
 * committed bytes consumes one entry. END after a failed edit is safe.
 * Undo/redo restore text, selection and scroll, cancel preedit and advance
 * the revision to reject late paste. Returns 1 on success, 0 on invalid
 * state, missing undo/redo or END with unchanged text. A second BEGIN
 * before END is rejected. This module does not allocate memory. */
int aui_history(AuiHistory *history, AuiEdit *editor, AuiComposition *state, int command);
#ifdef __cplusplus
}
#endif
#endif
