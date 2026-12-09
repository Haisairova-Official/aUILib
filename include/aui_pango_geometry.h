#ifndef AUI_PANGO_GEOMETRY_H
#define AUI_PANGO_GEOMETRY_H
#include "aui_geometry.h"
#ifdef __cplusplus
extern "C" {
#endif

/* Optional Linux adapter. Pass the PangoLayout used to draw the text, with
 * no ellipsis or truncation. Neither the layout nor its text is retained.
 * cells are in visual order, in pixels, relative to the layout origin.
 * line_height=0 uses Pango line ranges, including wraps and empty lines.
 * A fixed height (1..16384) requires one line, e.g. aui_field's inner.h.
 * Returns the required count (one cell per empty line), or -1 for invalid
 * arguments. Pass NULL and capacity=0 to measure. If capacity is too small
 * the buffer may be partially written; retry before using any of it. */
int aui_pango_geometry(void *layout, AuiTextCell *cells, int capacity, int line_height);

#ifdef __cplusplus
}
#endif
#endif
