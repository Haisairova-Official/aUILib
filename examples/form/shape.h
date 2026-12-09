#ifndef AUI_FORM_SHAPE_H
#define AUI_FORM_SHAPE_H
#include <pango/pango.h>
#include "aui_pango_geometry.h"

static int shape_cells(PangoLayout *layout, AuiTextCell *cells, int capacity, int line_height) {
    return aui_pango_geometry(layout, cells, capacity, line_height);
}
#endif
