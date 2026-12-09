#ifndef AUI_FLEX_H
#define AUI_FLEX_H
#include "aui_widgets.h"
#ifdef __cplusplus
extern "C" {
#endif

/* Physical pixels. Set vertical=1 for columns, wrap=1 for line breaks.
 * With no wrapping, items shrink from natural to minimum in proportion
 * to their available slack. Beyond natural size, grow shares spare pixels.
 * Wrapped lines break before the next item's natural outer size would
 * overflow. A single long label can still shrink to its minimum. */
typedef struct {
    AuiRect bounds;
    int gap, line_gap, vertical, wrap;
} AuiFlex;
typedef struct {
    int minimum, natural, grow, cross;
    int margin_start, margin_end, margin_before, margin_after;
    AuiRect rect;
} AuiFlexItem;
/* Main axis: start, minimum..natural, end. Cross axis: before, cross,
 * after. Each line advances by its largest outer cross size plus line_gap.
 * Supply host-measured sizes. Extents, margins, gaps and weights must be
 * 0..16384; origins -16384..16384; count 1..16384. Returns the number of
 * lines, or 0 for invalid/insufficient space without modifying any rect. */
int aui_flex(const AuiFlex *layout, AuiFlexItem *items, int count);

/* Zero initialize, then set choice.selected to -1 for an empty selection.
 * first and visible describe the complete rows to draw in rect. */
typedef struct {
    AuiSelect choice;
    int saved_focus;
    AuiRect rect;
    int first, visible;
} AuiMenu;
typedef struct {
    AuiRect viewport, anchor;
    uint64_t enabled;
    int count, row_height, width, gap, focus_id;
} AuiMenuSpec;
typedef struct { int kind, x, y; } AuiMenuEvent;
enum {
    AUI_MENU_HOVER = -6,
    AUI_MENU_TAP = -7,
    AUI_MENU_BLUR = -8,
    AUI_MENU_LAYOUT = -9
};
enum { AUI_MENU_HANDLED = -1, AUI_MENU_CLOSED = -2 };
/* count 1..64. Bit i enables item i. Width 0 uses the anchor width.
 * Use AUI_OPEN, AUI_NEXT, AUI_PREV, AUI_COMMIT and AUI_CANCEL (Esc), or
 * the events above. A TAP is a completed click, not raw button down/up.
 * TAP on a closed anchor opens it. Outside TAP and BLUR cancel. Resubmit
 * LAYOUT after moving or resizing the anchor or changing enabled items.
 * Focus is borrowed while open and restored on every exit. Returns 0 when
 * ignored, a negative status, or item index + 1 on activation, including
 * reactivating the same choice. Geometry as for aui_popup, in pixels. */
int aui_menu(AuiMenu *state, const AuiMenuSpec *spec,
             const AuiMenuEvent *event, int *focus);

#ifdef __cplusplus
}
#endif
#endif
