#ifndef AUI_GEOMETRY_H
#define AUI_GEOMETRY_H
#include "aui.h"
#ifdef __cplusplus
extern "C" {
#endif
/* One shaped grapheme or ligature subdivision in visual order. Offsets name
 * UTF-8 boundaries at the physical left/right edge. RTL has left > right.
 * Physical pixel coordinates relative to the layout origin. Host owns the
 * array. Supply a zero-width cell with equal offsets for an empty line. */
typedef struct {
    int left, right;
    AuiRect bounds;
} AuiTextCell;
enum {
    AUI_GEOM_MEASURE = 1, AUI_GEOM_HIT, AUI_GEOM_CARET, AUI_GEOM_SELECTION
};
typedef struct {
    int kind, first, last, capacity;
    AuiRect *rects;
} AuiGeometry;
/* HIT: first/last = x/y, returns nearest visual byte offset on that line.
 * CARET: first = byte offset, last = 0 for the first, 1 for last visual
 * occurrence at a bidi or wrap boundary. MEASURE returns the union.
 * SELECTION: first/last = byte range in either order, one rect per intersected
 * cell in visual order. All except HIT return the required rectangle count.
 * With insufficient capacity the first capacity rectangles are written.
 * -1 means invalid arguments or no matching hit/caret. Supply trusted cells
 * with valid absolute coordinates and extents in 0..16384. */
int aui_text_geometry(const AuiTextCell *cells, int count, const AuiGeometry *query);

/* Caller-owned shallow snapshot. name is a public label, never field text.
 * A protected node strips both the value pointer and text selection before
 * any consumer (assistive technology, diagnostic output) sees the snapshot. */
enum {
    AUI_ROLE_BUTTON = 1, AUI_ROLE_FIELD, AUI_ROLE_TOGGLE, AUI_ROLE_PROGRESS,
    AUI_ROLE_MENU, AUI_ROLE_LIST, AUI_ROLE_ITEM, AUI_ROLE_LABEL
};
enum {
    AUI_SEM_PROTECTED = 1, AUI_SEM_DISABLED = 2, AUI_SEM_FOCUSED = 4,
    AUI_SEM_CHECKED = 8, AUI_SEM_HIDDEN = 16
};
typedef struct {
    int id, parent, role, flags;
    AuiRect bounds;
    const char *name;
    const char *value;
    int action, caret, anchor, level;
} AuiSemantic;
int aui_semantic_snapshot(const AuiSemantic *node, AuiSemantic *out);
#ifdef __cplusplus
}
#endif
#endif
