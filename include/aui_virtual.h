#ifndef AUI_VIRTUAL_H
#define AUI_VIRTUAL_H
#include "aui_geometry.h"
#ifdef __cplusplus
extern "C" {
#endif

/* Optional virtualList. Keep one zeroed state per fixed-height log. Set
 * follow=1 for an initial tail view. Write selected_id to select by ID
 * (0 clears), or set anchor_id, offset and follow=0 to jump to a row.
 * Offset is the clipped pixel count at the top of the anchor row. */
typedef struct {
    uint64_t anchor_id, selected_id;
    int offset, follow;
    int first, last, visible_first, visible_last, first_y, selected_index;
} AuiVirtualList;

/* IDs are nonzero and strictly increasing. For consecutive IDs pass NULL
 * in ids and the first ID in first_id. Otherwise ids points to count
 * caller-owned IDs only. Row contents remain entirely with the caller.
 * row_height and viewport height are 1..16384 pixels. delta is a signed
 * pixel scroll applied after restoring the anchor or following the tail. */
typedef struct {
    const uint64_t *ids;
    uint64_t first_id;
    int count, row_height, height, delta;
} AuiVirtualSource;

/* Both spans are zero-based and half-open. Fetch only [first,last), at
 * first_y + (index-first)*row_height. Includes up to two extra rows per
 * end around [visible_first,visible_last). Reaching the bottom enables
 * follow, scrolling up disables it. Deleted anchors use their successor.
 * Missing selections clear selected_id with selected_index=-1.
 * Returns last-first, or -1 for an invalid source without changing state.
 * O(1) for consecutive IDs, O(log count) otherwise. No row callbacks. */
int aui_virtual_list(AuiVirtualList *state, const AuiVirtualSource *source);

/* Optional softWrap. Supply P7 cells in the order to place on each line.
 * Each cell is indivisible. The optional array contains one opportunity
 * AFTER each cell, usually from the application's Unicode line breaker.
 * NULL allows a break at every cell. FORCE starts a new line only if a
 * cell follows. Include a zero-width empty cell for a trailing blank line. */
enum { AUI_WRAP_AVOID = 0, AUI_WRAP_ALLOW = 1, AUI_WRAP_FORCE = 2 };
typedef struct {
    int width, line_height;
} AuiSoftWrap;
/* Greedy wrapping. If no opportunity fits, break before the overflowing
 * cell. A single wider cell stays on a line by itself. Updates x, y and h
 * in place. Preserves w and both UTF-8 edges, including reversed RTL cells.
 * No shaping or bidi reordering. Widths 0..16384, layout dimensions 1..16384.
 * count*line_height must fit a signed int. Returns line count, or -1 for
 * invalid arguments without changing cells. */
int aui_soft_wrap(AuiTextCell *cells, int count, const int *breaks,
                  const AuiSoftWrap *layout);

#ifdef __cplusplus
}
#endif
#endif
