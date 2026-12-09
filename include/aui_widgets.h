#ifndef AUI_WIDGETS_H
#define AUI_WIDGETS_H
#include "aui_edit.h"
#ifdef __cplusplus
extern "C" {
#endif
/* Physical pixels. Rect dimensions, gaps, weights and counts in 0..16384.
 * Box: allocate minimum sizes then divide remaining space by weight.
 * On insufficient space or invalid input return 0 without changing outputs. */
typedef struct {
  AuiRect bounds;
  int gap, vertical;
} AuiBox;
typedef struct {
  int minimum, weight;
  AuiRect rect;
} AuiSlot;
int aui_box(const AuiBox *, AuiSlot *, int count);
/* Equal cells in row-major order. Gaps are shared on both axes. */
typedef struct {
  AuiRect bounds;
  int columns, rows, gap;
} AuiGrid;
int aui_grid_cell(const AuiGrid *, int index, AuiRect *out);
/* Zero based. Bit i marks an enabled target. -1 indicates no focus. */
int aui_focus_next(uint64_t enabled, int current, int backward);
/* Last matching visible region wins. Zero means no match, else one based. */
int aui_hit(const AuiRect *rects, int count, int x, int y);
/* The drag area excludes the caption buttons. border=0 disables resize. */
typedef struct {
  int width, height, border, dragWidth, dragHeight;
} AuiFrame;
enum {
  AUI_CLIENT,
  AUI_DRAG,
  AUI_NW,
  AUI_N,
  AUI_NE,
  AUI_E,
  AUI_SE,
  AUI_S,
  AUI_SW,
  AUI_W
};
int aui_frame_hit(const AuiFrame *, int x, int y);
/* Order: close, maximize, minimize, optional layout toggle. */
typedef struct {
  int right, top, width, height, toggleWidth, gap;
} AuiCaption;
int aui_caption_layout(const AuiCaption *, AuiRect out[4]);
/* Icon IDs 1..3 match caption_layout. */
void aui_caption_icon(const AuiSurface *, const AuiRect *, int id,
                      uint32_t argb);
/* Set vertical range and return visible row count. Draw from scroll.pos. */
int aui_viewport(AuiScroll *, int rows, int height, int row_height);
int aui_step(int *value, int minimum, int maximum, int delta);
typedef struct {
  int selected, highlight, open;
} AuiSelect;
enum {
  AUI_OPEN = -1,
  AUI_NEXT = -2,
  AUI_PREV = -3,
  AUI_COMMIT = -4,
  AUI_CANCEL = -5
};
/* Use -1 for no selection. Command 0..63 commits an enabled item.
 * Returns 1 only when the selection changes. */
int aui_select(AuiSelect *, uint64_t enabled, int command);
/* Place an overlay below or above the anchor. Supply desired w/h in out.
 * Returns 1 below, -1 above, or 0 if there is no usable area. */
int aui_popup(const AuiRect *viewport, const AuiRect *anchor, AuiRect *out,
              int gap);
/* Stack alignment per axis: 0=start, 1=center, 2=end, 3=stretch. */
int aui_align(const AuiRect *parent, AuiRect *child, int horizontal,
              int vertical);
/* Progress in thousandths. Colors: track, accent. */
void aui_progress(const AuiSurface *, const AuiRect *, int value,
                  const AuiTheme *);
#ifdef __cplusplus
}
#endif
#endif
