#include "aui_transaction.h"
#include <assert.h>
#include <limits.h>
#include <stddef.h>
#include <stdio.h>
#include <string.h>

_Static_assert(sizeof(AuiTextMap) == 24 && offsetof(AuiTextMap, bytes) == 20, "map ABI");
_Static_assert(sizeof(AuiComposition) == 40 && offsetof(AuiComposition, anchor) == 32,
               "composition ABI");
_Static_assert(sizeof(AuiChange) == 40 && offsetof(AuiChange, caret) == 32, "change ABI");

static void indices(void) {
    const char text[] = "A中e\xcc\x81👨‍👩‍👧‍👦ب";
    const int breaks[] = {0, 1, 4, 7, 32, 34};
    const AuiTextMap map = {text, breaks, 6, sizeof text - 1};
    /* One row per scalar boundary. -1 indicates a position inside a cluster. */
    static const int pos[][4] = {
        {0,0,0,0}, {1,1,1,1}, {4,2,2,2}, {5,3,3,-1}, {7,4,4,3},
        {11,6,5,-1}, {14,7,6,-1}, {18,9,7,-1}, {21,10,8,-1},
        {25,12,9,-1}, {28,13,10,-1}, {32,15,11,4}, {34,16,12,5}
    };
    assert(map.bytes == 34);
    for (int from=0; from<4; ++from) for (int to=0; to<4; ++to) {
        for (int index=-1; index<=map.bytes+1; ++index) {
            int expected = -1;
            for (unsigned n=0; index>=0 && n<sizeof pos/sizeof *pos; ++n)
                if (pos[n][from] == index) expected = pos[n][to];
            assert(aui_text_index(&map, index, from, to) == expected);
        }
    }
    assert(aui_text_index(NULL, 0, 0, 1) == -1);
    assert(aui_text_index(&map, 0, -1, 1) == -1);
    assert(aui_text_index(&map, 0, 1, 4) == -1);
    assert(aui_text_index(&map, INT_MAX, 0, 1) == -1);
    const int malformed[][4] = {
        {1,2,3,34}, {0,2,4,34}, {0,1,1,34}, {0,4,1,34}, {0,1,7,32}, {0,1,4,35}
    };
    for (unsigned n=0; n<sizeof malformed/sizeof *malformed; ++n) {
        AuiTextMap bad = {text, malformed[n], 4, map.bytes};
        assert(aui_text_index(&bad, 0, 0, 3) == -1);
        assert(aui_text_index(&bad, 0, 3, 1) == -1);
        assert(aui_text_index(&bad, 0, 0, 1) == 0);
    }
    AuiTextMap empty = {"", breaks, 1, 0};
    assert(aui_text_index(&empty, 0, 3, 0) == 0);
    empty.count = 0;
    assert(aui_text_index(&empty, 0, 3, 0) == -1);
    empty.bytes = -1;
    assert(aui_text_index(&empty, 0, 0, 1) == -1);

    /* No implicit NUL terminator. Even a request for byte zero must fail
     * if a later byte in the declared span is invalid. */
    const char bounded[3] = {'a', (char)0xc2, (char)0x80};
    AuiTextMap span = {bounded, NULL, 0, 3};
    assert(aui_text_index(&span, 3, 0, 1) == 2);
    assert(aui_text_index(&span, 0, 0, 3) == -1);
    span.bytes = 2;
    assert(aui_text_index(&span, 0, 0, 1) == -1);
    span.text = "a\0b";
    span.bytes = 3;
    assert(aui_text_index(&span, 0, 0, 1) == -1);
    const char *const invalid[] = {
        "a\x80","a\xc0\x80","a\xc1\xbf","a\xe0\x9f\x80","a\xed\xa0\x80",
        "a\xf0\x8f\xbf\xbf","a\xf4\x90\x80\x80","a\xf5\x80\x80\x80",
        "a\xe2\x80","a\xf0\x9f\x99","a\xe1\x80z"
    };
    for (unsigned i=0; i<sizeof invalid/sizeof *invalid; ++i) {
        span.text = invalid[i];
        span.bytes = (int)strlen(span.text);
        assert(aui_text_index(&span, 0, 0, 1) == -1);
    }
}

static void unchanged(AuiEdit *e, AuiComposition *s, AuiChange change, int expected) {
    unsigned char edit[sizeof *e], previous[sizeof *s], buf[64], pre[64];
    assert((unsigned)e->capacity <= sizeof buf && (unsigned)s->capacity <= sizeof pre);
    memcpy(edit, e, sizeof edit);
    memcpy(previous, s, sizeof previous);
    memcpy(buf, e->text, e->capacity);
    memcpy(pre, s->preedit, s->capacity);
    assert(aui_transaction(e, s, &change) == expected);
    assert(!memcmp(edit, e, sizeof edit) && !memcmp(previous, s, sizeof previous));
    assert(!memcmp(buf, e->text, e->capacity) && !memcmp(pre, s->preedit, s->capacity));
}

static void transactions(void) {
    AuiEdit e;
    char body[33] = {0}, pre[17] = {0};
    AuiComposition s = {.preedit=pre, .id=77, .capacity=16, .revision=UINT32_MAX};
    assert(aui_edit_init(&e, body, 32));
    body[32] = pre[16] = 'X';
    assert(aui_edit_insert(&e, "A中🙂B"));
    AuiChange old = {.kind=AUI_TX_PASTE, .text="late", .id=s.id, .revision=s.revision};
    AuiChange c = {.kind=AUI_TX_SELECT, .id=s.id, .revision=s.revision, .caret=4, .anchor=8};
    assert(aui_transaction(&e, &s, &c) == AUI_TX_OK);
    assert(s.revision == UINT64_C(4294967296) && e.caret == 4 && e.anchor == 8);
    unchanged(&e, &s, old, AUI_TX_STALE);
    old.revision = s.revision;
    old.id = 78;
    unchanged(&e, &s, old, AUI_TX_STALE);
    c.revision = s.revision;
    c.caret = 7;
    unchanged(&e, &s, c, AUI_TX_REJECT);
    c.caret = -1;
    unchanged(&e, &s, c, AUI_TX_REJECT);

    char pending[] = "ni hao";
    c = (AuiChange){.id=s.id, .revision=s.revision, .kind=AUI_TX_PREEDIT,
                    .text=pending, .caret=6, .anchor=3};
    assert(aui_transaction(&e, &s, &c) == AUI_TX_OK);
    pending[0] = 'X';
    assert(!strcmp(pre, "ni hao") && s.length == 6 && s.caret == 6 && s.anchor == 3);
    assert(!strcmp(body, "A中🙂B") && e.caret == 4 && e.anchor == 8);
    old.id = s.id;
    old.revision = s.revision;
    unchanged(&e, &s, old, AUI_TX_STALE);
    c.revision = s.revision;
    c.text = "1234567890123456";
    unchanged(&e, &s, c, AUI_TX_REJECT);
    c.text = "拼";
    c.caret = 1;
    unchanged(&e, &s, c, AUI_TX_REJECT);
    c.caret = -1;
    unchanged(&e, &s, c, AUI_TX_REJECT);
    c.anchor = -1;
    c.text = "\xf0\x80";
    unchanged(&e, &s, c, AUI_TX_REJECT);
    c.text = "拼";
    assert(aui_transaction(&e, &s, &c) == AUI_TX_OK);
    assert(s.caret == -1 && s.anchor == -1 && s.length == 3);
    c = (AuiChange){.id=s.id, .revision=s.revision, .kind=AUI_TX_COMMIT,
                    .text="你好", .before=2, .after=0};
    unchanged(&e, &s, c, AUI_TX_REJECT);
    c.before = 3;
    c.text = "012345678901234567890123456789";
    unchanged(&e, &s, c, AUI_TX_REJECT);
    c.text = "你好";
    assert(aui_transaction(&e, &s, &c) == AUI_TX_OK);
    assert(!strcmp(body, "A你好B") && e.caret == 7 && e.anchor == 7 && !s.length && !pre[0]);
    unchanged(&e, &s, c, AUI_TX_STALE);  /* replay cannot duplicate the commit */
    c.revision = s.revision;
    c.text = "";
    c.after = 1;
    assert(aui_transaction(&e, &s, &c) == AUI_TX_OK);
    assert(!strcmp(body, "A你"));
    c = (AuiChange){.id=s.id, .revision=s.revision, .kind=AUI_TX_PREEDIT, .text="cancel"};
    assert(aui_transaction(&e, &s, &c) == AUI_TX_OK);
    c.kind = AUI_TX_CANCEL;
    c.revision = s.revision;
    assert(aui_transaction(&e, &s, &c) == AUI_TX_OK);
    assert(!strcmp(body, "A你") && !pre[0] && !s.length && !s.caret && !s.anchor);
    old.revision = s.revision;
    old.before = 1;
    unchanged(&e, &s, old, AUI_TX_REJECT);
    old.before = 0;
    assert(aui_transaction(&e, &s, &old) == AUI_TX_OK && !strcmp(body, "A你late"));
    unchanged(&e, &s, old, AUI_TX_STALE);
    old.revision = s.revision;
    old.text = body;
    unchanged(&e, &s, old, AUI_TX_REJECT);
    s.preedit = body + 8;
    unchanged(&e, &s, old, AUI_TX_REJECT);
    s.preedit = pre;
    s.revision = old.revision = UINT64_MAX;
    unchanged(&e, &s, old, AUI_TX_REJECT);
    assert(body[32] == 'X' && pre[16] == 'X');
}

int main(void) {
    indices();
    transactions();
    puts("transaction: UTF-8/16, scalar, supplied boundaries, IME, cancel and stale paste OK");
    return 0;
}
