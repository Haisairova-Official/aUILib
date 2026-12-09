#ifndef AUI_TRANSACTION_H
#define AUI_TRANSACTION_H
#include "aui_edit.h"
#ifdef __cplusplus
extern "C" {
#endif

/* Exact byte span, no terminator required. For conversions involving graphemes,
 * supply count strictly increasing UTF-8 byte offsets from the layout engine,
 * including 0 and bytes. The empty string requires a single offset of 0.
 * Other conversions ignore breaks. No normalization or segmentation here. */
typedef struct {
    const char *text;
    const int *breaks;
    int count, bytes;
} AuiTextMap;
enum { AUI_INDEX_UTF8, AUI_INDEX_UTF16, AUI_INDEX_SCALAR, AUI_INDEX_GRAPHEME };
/* Return the converted offset or -1. Reject invalid UTF-8, embedded NUL,
 * split code points, split surrogate pairs and non-boundary grapheme offsets. */
int aui_text_index(const AuiTextMap *map, int offset, int from, int to);

/* One state per editor. Zero-init, set a positive id distinct from other
 * fields and bind a nonoverlapping caller-owned preedit buffer (initially
 * empty, capacity includes NUL). Revision advances on every accepted change.
 * Apply CANCEL on blur or before out-of-band changes to invalidate old reads.
 * Never recycle an id/revision pair while an asynchronous result can arrive. */
typedef struct {
    char *preedit;
    uint64_t revision;
    int id, capacity, length, caret, anchor;
} AuiComposition;
typedef struct {
    const char *text;
    uint64_t revision;
    int id, kind, before, after, caret, anchor;
} AuiChange;
enum { AUI_TX_PREEDIT=1, AUI_TX_COMMIT, AUI_TX_SELECT, AUI_TX_CANCEL, AUI_TX_PASTE };
enum { AUI_TX_STALE=-1, AUI_TX_REJECT=0, AUI_TX_OK=1 };
/* Snapshot id/revision at request time. Text is a NUL-terminated input used
 * only during this call. PREEDIT copies it and sets its UTF-8 byte selection.
 * Set both positions to -1 to hide the preedit caret. COMMIT atomically
 * replaces the selected text plus before/after UTF-8 bytes (empty deletes).
 * SELECT sets absolute UTF-8 byte positions. CANCEL changes no editor bytes.
 * PASTE replaces the selection only and rejects active compositions.
 * Except PREEDIT, success ends composition. Rejection leaves both states and
 * buffers untouched. Check for AUI_TX_OK explicitly. No retained text pointers. */
int aui_transaction(AuiEdit *editor, AuiComposition *state, const AuiChange *change);

#ifdef __cplusplus
}
#endif
#endif
