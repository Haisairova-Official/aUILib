/* Standalone caller: one multiline note, a host-supplied visual cell map,
 * cross-row shift navigation and an IME replacement with surrounding delete. */
#include "aui_multiedit.h"
#include <assert.h>
#include <stddef.h>
#include <stdio.h>
#include <string.h>

_Static_assert(sizeof(AuiMultiEdit) == 56 && offsetof(AuiMultiEdit, wrap) == 44, "model ABI");
_Static_assert(sizeof(AuiMultiEvent) == 40 && offsetof(AuiMultiEvent, change) == 32, "event ABI");

#define SEND(...) aui_multi_edit(&model, &(AuiMultiEvent){__VA_ARGS__})
#define CHANGE(...) SEND(.kind=AUI_MULTI_CHANGE, .change=&(AuiChange){ \
    .id=ime.id, .revision=ime.revision, __VA_ARGS__ })

static void note(int scale) {
    const char *text = "A中e\u0301👩‍💻\nאבZ\n";
    char live[64], marked[32], previous[5][64];
    AuiEdit edit, slots[5];
    assert(aui_edit_init(&edit, live, sizeof live));
    for (int i = 0; i < 5; ++i)
        assert(aui_edit_init(&slots[i], previous[i], sizeof previous[i]));
    AuiHistory history = {.slots=slots, .capacity=4};
    AuiComposition ime = {.preedit=marked, .id=42, .capacity=sizeof marked};
    marked[0] = 0;

    /* Positions scale from 8 px at 100% to 16 px at 200%. Boundaries
     * are UTF-8 byte offsets. The two Hebrew cells are in visual order. */
    int u = 2 * scale, h = 2 * u;
    AuiTextCell cells[] = {
        {0,1,{0,0,u,0}},     {1,4,{0,0,2*u,0}},
        {4,7,{0,0,u,0}},     {7,18,{0,0,2*u,0}},
        {18,19,{0,0,0,0}},   {23,21,{0,0,u,0}},
        {21,19,{0,0,u,0}},   {23,24,{0,0,u,0}},
        {24,25,{0,0,0,0}},   {25,25,{0,0,0,0}}
    };
    const int breaks[] = {0,1,0,0,AUI_WRAP_FORCE,0,0,0,AUI_WRAP_FORCE,0};
    AuiMultiEdit model = {&edit, &ime, &history, cells, breaks, 10, {3*u,h}};
    assert(!SEND(.kind=AUI_MULTI_UNDO));
    assert(!SEND(.kind=AUI_MULTI_CHANGE));
    assert(!SEND(.kind=-1));
    assert(!aui_multi_edit(&model, NULL));
    assert(!aui_multi_edit(NULL, &(AuiMultiEvent){.kind=AUI_MULTI_WRAP}));
    assert(CHANGE(.kind=AUI_TX_PASTE, .text=text) == 1);
    assert(edit.length == 25 && edit.caret == 25 && !strcmp(live, text));
    assert(history.undo == 1 && !history.pending && ime.revision == 1);
    assert(SEND(.kind=AUI_MULTI_WRAP) == 4);
    assert(cells[2].bounds.y == h && cells[5].bounds.y == 2*h && cells[9].bounds.y == 3*h);
    model.wrap.width = 6*u;
    assert(SEND(.kind=AUI_MULTI_WRAP) == 3);
    assert(cells[5].bounds.y == h && cells[9].bounds.y == 2*h);
    model.wrap.width = 3*u;
    assert(SEND(.kind=AUI_MULTI_WRAP) == 4);

    AuiRect rects[8] = {0};
    assert(SEND(.kind=AUI_MULTI_CARET, .rects=rects, .capacity=1, .affinity=1) == 1);
    assert(rects[0].x == 0 && rects[0].y == 3*h);
    assert(SEND(.kind=AUI_MULTI_HIT, .x=3*u, .y=0) == 1 && edit.caret == 4);
    assert(SEND(.kind=AUI_MULTI_CARET, .rects=rects, .capacity=1) == 1);
    assert(rects[0].x == 3*u && rects[0].y == 0);
    assert(SEND(.kind=AUI_MULTI_CARET, .rects=rects, .capacity=1, .affinity=1) == 1);
    assert(rects[0].x == 0 && rects[0].y == h);
    assert(!SEND(.kind=AUI_MULTI_UP) && edit.caret == 4);
    assert(SEND(.kind=AUI_MULTI_HIT, .x=1, .y=h) == 1 && edit.caret == 4);
    assert(SEND(.kind=AUI_MULTI_HIT, .x=u-1, .y=h) == 1 && edit.caret == 7);
    assert(SEND(.kind=AUI_MULTI_HIT, .x=3*u-1, .y=h) == 1 && edit.caret == 18);
    assert(SEND(.kind=AUI_MULTI_HIT, .x=1, .y=2*h) == 1 && edit.caret == 23);
    assert(SEND(.kind=AUI_MULTI_HIT, .x=2*u-1, .y=2*h) == 1 && edit.caret == 19);
    assert(SEND(.kind=AUI_MULTI_HIT, .x=u, .y=0) == 1 && edit.caret == 1);
    assert(SEND(.kind=AUI_MULTI_DOWN, .extend=1) == 1 && edit.caret == 7);
    assert(SEND(.kind=AUI_MULTI_DOWN, .extend=1) == 1 && edit.caret == 21);
    assert(SEND(.kind=AUI_MULTI_UP, .extend=1) == 1 && edit.caret == 7);
    assert(SEND(.kind=AUI_MULTI_DOWN, .extend=1) == 1 && edit.caret == 21);
    assert(edit.anchor == 1 && history.undo == 1);
    rects[2].x = -1;
    assert(SEND(.kind=AUI_MULTI_SELECTION, .rects=rects, .capacity=2) == 5);
    assert(rects[0].x == u && rects[1].y == h && rects[2].x == -1);
    assert(SEND(.kind=AUI_MULTI_SELECTION, .rects=rects, .capacity=8) == 5);
    assert(rects[3].w == 0 && rects[4].x == u && rects[4].y == 2*h);
    assert(CHANGE(.kind=AUI_TX_SELECT, .caret=1, .anchor=21) == 1);
    assert(SEND(.kind=AUI_MULTI_SELECTION) == 5);

    AuiChange late = {.text="late", .id=ime.id, .revision=ime.revision, .kind=AUI_TX_PASTE};
    assert(CHANGE(.kind=AUI_TX_PREEDIT, .text="shuang", .caret=6, .anchor=6) == 1);
    assert(CHANGE(.kind=AUI_TX_PREEDIT, .text="双语", .caret=6, .anchor=6) == 1);
    assert(!SEND(.kind=AUI_MULTI_DOWN));
    assert(CHANGE(.kind=AUI_TX_PASTE, .text="\n") == AUI_TX_STALE);
    /* One byte would split the second Hebrew letter. Preserve the composition. */
    assert(!CHANGE(.kind=AUI_TX_COMMIT, .text="双语", .before=1, .after=1));
    assert(!strcmp(marked, "双语") && !strcmp(live, text) && history.undo == 1);
    assert(CHANGE(.kind=AUI_TX_COMMIT, .text="双语", .before=1, .after=2) == 1);
    assert(!strcmp(live, "双语Z\n") && !*marked && history.undo == 2 && edit.caret == 6);
    assert(SEND(.kind=AUI_MULTI_UNDO) == 1);
    assert(!strcmp(live, text) && edit.caret == 1 && edit.anchor == 21 && history.undo == 1);
    assert(SEND(.kind=AUI_MULTI_CHANGE, .change=&late) == AUI_TX_STALE);
    assert(SEND(.kind=AUI_MULTI_REDO) == 1 && !strcmp(live, "双语Z\n"));
    assert(SEND(.kind=AUI_MULTI_UNDO) == 1 && !strcmp(live, text));
    uint64_t revision = ime.revision;
    assert(!CHANGE(.kind=AUI_TX_PASTE, .text="\r\n"));
    assert(!CHANGE(.kind=AUI_TX_PASTE, .text="\xc0\x80"));
    assert(!CHANGE(.kind=AUI_TX_PASTE, .text=live+1));
    assert(!CHANGE(.kind=AUI_TX_PASTE, .text="\n", .before=1));
    assert(!CHANGE(.kind=AUI_TX_PASTE, .text="012345678901234567890123456789012345678901234567890123456789"));
    assert(ime.revision == revision && !strcmp(live, text) && !history.pending && history.redo == 1);
    assert(CHANGE(.kind=AUI_TX_PASTE, .text="\n\t") == 1);
    assert(!strcmp(live, "A\n\tבZ\n") && !history.redo);
    assert(SEND(.kind=AUI_MULTI_UNDO) == 1 && !strcmp(live, text));
    assert(SEND(.kind=AUI_MULTI_UNDO) == 1 && !*live && !history.undo);
    ime.revision = UINT64_MAX;
    assert(!CHANGE(.kind=AUI_TX_PASTE, .text="\n") && !*live);
}

int main(void) {
    for (int s = 4; s <= 8; ++s) note(s);
    puts("multiEdit: 5 scales, bidi, graphemes, cross-line IME undo PASS");
    return 0;
}
