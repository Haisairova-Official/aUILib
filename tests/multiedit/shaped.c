/* Optional example for a host whose PangoLayout already owns wrapping. */
#include "aui_multiedit.h"
#include "aui_pango_geometry.h"
#include <assert.h>
#include <pango/pangocairo.h>
#include <stdio.h>
#include <string.h>

#define SEND(...) aui_multi_edit(&note, &(AuiMultiEvent){__VA_ARGS__})
#define CHANGE(...) SEND(.kind=AUI_MULTI_CHANGE, .change=&(AuiChange){ \
    .id=ime.id, .revision=ime.revision, __VA_ARGS__ })

static void run(PangoLayout *layout, int points) {
    const char *source = "Tea中e\u0301👩‍💻\nאבZ\n";
    char text[96], preedit[24] = {0}, buffers[4][96];
    AuiEdit edit, slots[4];
    assert(aui_edit_init(&edit, text, sizeof text));
    for (int i = 0; i < 4; ++i)
        assert(aui_edit_init(&slots[i], buffers[i], sizeof buffers[i]));
    AuiComposition ime = {.id=1, .preedit=preedit, .capacity=sizeof preedit};
    AuiHistory undo = {.slots=slots, .capacity=3};
    AuiTextCell cells[32];
    AuiMultiEdit note = {.edit=&edit, .history=&undo, .composition=&ime, .cells=cells};
    assert(CHANGE(.kind=AUI_TX_PASTE, .text=source) == 1);
    PangoFontDescription *font = pango_font_description_from_string("Sans");
    pango_font_description_set_absolute_size(font, points * PANGO_SCALE);
    pango_layout_set_font_description(layout, font);
    pango_font_description_free(font);
    pango_layout_set_width(layout, 3 * points * PANGO_SCALE);
    pango_layout_set_wrap(layout, PANGO_WRAP_CHAR);
    pango_layout_set_text(layout, text, -1);
    assert(pango_layout_get_line_count(layout) >= 4);
    note.count = aui_pango_geometry(layout, cells, 32, 0);
    assert(note.count > 3 && note.count <= 32);
    AuiTextCell *rtl = NULL;
    int accent = 0, emoji = 0;
    for (int i = 0; i < note.count; ++i) {
        AuiTextCell *cell = &cells[i];
        if (cell->left > cell->right) rtl = cell;
        if (cell->left == 6 && cell->right == 9) accent++;
        if (cell->left == 9 && cell->right == 20) emoji++;
    }
    assert(rtl && accent == 1 && emoji == 1);
    AuiRect first = cells[0].bounds;
    assert(SEND(.kind=AUI_MULTI_HIT, .x=first.x, .y=first.y) == 1 && edit.caret == 0);
    assert(SEND(.kind=AUI_MULTI_DOWN, .extend=1) == 1 && edit.caret > 0 && !edit.anchor);
    assert(SEND(.kind=AUI_MULTI_HIT, .x=rtl->bounds.x, .y=rtl->bounds.y, .extend=1) == 1);
    assert(edit.caret == rtl->left && edit.anchor == 0);
    AuiRect rects[32];
    int n = SEND(.kind=AUI_MULTI_SELECTION, .rects=rects, .capacity=32);
    assert(n > 3 && rects[n-1].y > rects[0].y);
    int end = edit.caret;
    assert(CHANGE(.kind=AUI_TX_PREEDIT, .text="cha", .caret=3, .anchor=3) == 1);
    assert(CHANGE(.kind=AUI_TX_COMMIT, .text="茶") == 1 && !strncmp(text, "茶", 3));
    assert(SEND(.kind=AUI_MULTI_UNDO) == 1 && !strcmp(text, source));
    assert(edit.caret == end && edit.anchor == 0 && undo.undo == 1);
}

int main(void) {
    PangoContext *ctx = pango_font_map_create_context(pango_cairo_font_map_get_default());
    PangoLayout *layout = pango_layout_new(ctx);
    for (int pixels = 16; pixels <= 32; pixels += 4) run(layout, pixels);
    g_object_unref(layout);
    g_object_unref(ctx);
    puts("multiEdit: Pango visual rows, RTL drag and candidate undo PASS");
    return 0;
}
