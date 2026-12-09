/* Real Pango fonts and glyph runs, no synthetic cells or mock shaping. */
#include "aui_field.h"
#include "shape.h"
#include <pango/pangocairo.h>
#include <assert.h>
#include <stddef.h>
#include <stdio.h>
#include <string.h>

_Static_assert(sizeof(PangoLogAttr) == 4 && offsetof(PangoLayoutLine, start_index) == 8 &&
               offsetof(PangoLayoutLine, length) == 12, "Pango LP64 layout ABI");
_Static_assert(sizeof(AuiTextCell) == 24, "aUILib geometry ABI");

enum { CAP = 128 };
static AuiTextCell cells[CAP];
static AuiRect rects[CAP];
static int count;

static int query(int kind, int first, int last) {
    AuiGeometry q = {kind, first, last, CAP, rects};
    return aui_text_geometry(cells, count, &q);
}

static void shape(PangoLayout *l, const char *s, int width, int fixed) {
    pango_layout_set_width(l, width < 0 ? -1 : width * PANGO_SCALE);
    pango_layout_set_text(l, s, -1);
    count = shape_cells(l, NULL, 0, fixed);
    assert(count > 0 && count < CAP);
    memset(cells, 0x33, sizeof cells);
    AuiTextCell sentinel = cells[0];
    assert(shape_cells(l, cells, count-1, fixed) == count);
    assert(!memcmp(cells+count-1, &sentinel, sizeof sentinel));
    assert(shape_cells(l, cells, count, fixed) == count);
    assert(!memcmp(cells+count, &sentinel, sizeof sentinel));

    /* Every edge has to be a Pango cursor stop, including RTL edges. */
    const PangoLogAttr *attrs = pango_layout_get_log_attrs_readonly(l, NULL);
    for (int i = 0; i < count; ++i) {
        AuiTextCell c = cells[i];
        AuiRect r = c.bounds;
        int start = MIN(c.left, c.right), end = MAX(c.left, c.right);
        assert(start >= 0 && end <= (int)strlen(s) && r.w >= 0 && r.h > 0);
        assert(attrs[g_utf8_pointer_to_offset(s, s + start)].is_cursor_position);
        assert(attrs[g_utf8_pointer_to_offset(s, s + end)].is_cursor_position);
        if (fixed) assert(r.y == 0 && r.h == fixed);
        if (i) {
            AuiRect prev = cells[i-1].bounds;
            assert(prev.y < r.y || (prev.y == r.y && prev.x <= r.x && prev.h == r.h));
        }
        if (r.w >= 4) {
            assert(query(AUI_GEOM_HIT, r.x+1, r.y+r.h/2) == c.left);
            assert(query(AUI_GEOM_HIT, r.x+r.w-1, r.y+r.h/2) == c.right);
        }
    }
}

static void mixed(PangoLayout *l, int height) {
    const char *s = "A中e\xcc\x81👩‍💻אבB";
    static const int edges[][2] = {{0,1},{1,4},{4,7},{7,18},{22,20},{20,18},{22,23}};
    for (int i = 0; i < 2; ++i) {
        shape(l, s, -1, i ? height : 0);
        assert(count == 7 && pango_layout_get_unknown_glyphs_count(l) == 0);
        for (int j = 0; j < count; ++j)
            assert(cells[j].left == edges[j][0] && cells[j].right == edges[j][1]);
        assert(query(AUI_GEOM_CARET, 5, 0) == -1);   /* combining mark */
        assert(query(AUI_GEOM_CARET, 11, 0) == -1);  /* ZWJ */
        assert(query(AUI_GEOM_SELECTION, 20, 7) == 2);
        assert(rects[0].x + rects[0].w < rects[1].x);
        /* Independent range oracle for the disjoint logical selection. */
        int *ranges = NULL, n = 0;
        pango_layout_line_get_x_ranges(pango_layout_get_line_readonly(l, 0), 7, 20, &ranges, &n);
        /* A fallback run for the zero-width joiner can add an empty span. */
        int visible = 0;
        for (int j = 0; j < n; ++j) {
            int x = PANGO_PIXELS(ranges[2*j]), end = PANGO_PIXELS(ranges[2*j+1]);
            if (x == end) continue;
            assert(visible < 2 && rects[visible].x == x && x + rects[visible].w == end);
            ++visible;
        }
        assert(visible == 2);
        g_free(ranges);
        assert(query(AUI_GEOM_CARET, 18, 0) == 1);
        int left = rects[0].x;
        assert(query(AUI_GEOM_CARET, 18, 1) == 1 && rects[0].x > left);
    }
}

static void lines(PangoLayout *l, int width) {
    shape(l, "", -1, 0);
    assert(count == 1 && !cells[0].bounds.w && !cells[0].left && !cells[0].right);
    shape(l, "a\r\n\nבג\n", -1, 0);
    assert(count == 5 && cells[1].left == 3 && cells[1].right == 3);
    assert(cells[4].left == 9 && cells[4].right == 9 && !cells[4].bounds.w);
    assert(shape_cells(l, cells, CAP, 32) == -1);
    shape(l, "Alpha beta 中英 e\xcc\x81 👩‍💻 xyz 123456789", width, 0);
    assert(pango_layout_get_line_count(l) >= 3);
    int wrap = pango_layout_get_line_readonly(l,1)->start_index;
    assert(query(AUI_GEOM_CARET, wrap, 0) == 1);
    AuiRect upper = rects[0];
    assert(query(AUI_GEOM_CARET, wrap, 1) == 1 && rects[0].y == upper.y + upper.h);
    assert(query(AUI_GEOM_SELECTION, 0, wrap+1) >= 2 && rects[0].y == upper.y);
    PangoLayoutIter *it = pango_layout_get_iter(l);
    int j = 0;
    do {
        int y, bottom;
        pango_layout_iter_get_line_yrange(it, &y, &bottom);
        assert(j < count && cells[j].bounds.y == PANGO_PIXELS(y));
        while (j < count && cells[j].bounds.y == PANGO_PIXELS(y)) {
            assert(cells[j].bounds.h == PANGO_PIXELS(bottom) - PANGO_PIXELS(y));
            ++j;
        }
    } while (pango_layout_iter_next_line(it));
    pango_layout_iter_free(it);
    assert(j == count);
}

static void candidate(PangoLayout *l, int h) {
    char text[80], mark[32] = {0}, display[112];
    AuiEdit edit;
    assert(aui_edit_init(&edit, text, sizeof text) && aui_edit_insert(&edit, "甲A乙"));
    edit.caret = edit.anchor = 4;
    AuiComposition ime = {.id=1, .preedit=mark, .capacity=sizeof mark};
    AuiField f = {&edit, &ime, {31,22,600,h}, 0,0};
    AuiFieldView view = {.text=display,.size=sizeof display,.cells=cells,.rects=rects,.capacity=CAP};
    assert(aui_field(&f,&(AuiFieldEvent){.kind=AUI_FIELD_FOCUS},NULL) == 1);
    AuiChange preedit = {"拼e\xcc\x81音",ime.revision,1,AUI_TX_PREEDIT,0,0,6,3};
    assert(aui_field(&f,&(AuiFieldEvent){.kind=AUI_FIELD_CHANGE,.change=&preedit},NULL) == 1);
    assert(aui_field(&f,&(AuiFieldEvent){.kind=AUI_FIELD_DISPLAY},&view) == 1);
    assert(!strcmp(text,"甲A乙") && !strcmp(display,"甲A拼e\xcc\x81音乙"));
    shape(l,display,-1,h);
    view.count = count;
    assert(aui_field(&f,&(AuiFieldEvent){.kind=AUI_FIELD_LAYOUT},&view) == 1);
    assert(view.visible && view.required == 1 && view.first == 10 && view.last == 7);
    PangoRectangle strong;
    pango_layout_get_cursor_pos(l,10,&strong,NULL);
    assert(view.caret.x == f.inner.x + PANGO_PIXELS(strong.x));
    assert(view.caret.y == f.inner.y && view.caret.h == h && view.caret.w == 1);
    assert(rects[0].x + rects[0].w == view.caret.x && rects[0].h == h);
}

int main(void) {
    PangoContext *ctx = pango_font_map_create_context(pango_cairo_font_map_get_default());
    PangoLayout *l = pango_layout_new(ctx);
    PangoFontDescription *font = pango_font_description_from_string("Noto Sans");
    pango_layout_set_wrap(l,PANGO_WRAP_WORD_CHAR);
    assert(shape_cells(NULL,cells,CAP,0) == -1 && shape_cells(l,NULL,1,0) == -1);
    assert(shape_cells(l,cells,-1,0) == -1 && shape_cells(l,cells,CAP,-1) == -1);
    assert(shape_cells(l,cells,CAP,16385) == -1);
    for (int scale = 100; scale <= 200; scale += 25) {
        int px = 16*scale/100;
        pango_font_description_set_absolute_size(font,px*PANGO_SCALE);
        pango_layout_set_font_description(l,font);
        mixed(l,px*2);
        lines(l,px*5);
        candidate(l,px*2);
    }
    pango_font_description_free(font);
    g_object_unref(l);
    g_object_unref(ctx);
    printf("Pango %s: 100..200%% mixed RTL, graphemes, wraps, selection, IME PASS\n",pango_version_string());
}
