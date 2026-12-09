/* Compare visible editor state, pixels and callback order across Linux ABIs.
 * Never emit native pointers, struct padding or uninitialized buffer capacity. */
#include "aui_edit.h"
#include "aui_route.h"
#include <assert.h>
#include <limits.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>

static uint32_t seed = 0x10ffffu;
static void emit(const void *data, size_t length) {
    assert(fwrite(data, 1, length, stdout) == length);
}
static void feed(uint32_t n) { emit(&n, sizeof n); }
static int draw(unsigned bound) {
    seed ^= seed << 13;
    seed ^= seed >> 17;
    seed ^= seed << 5;
    return (int)(seed % bound);
}

static void text(void) {
    const char *const inputs[] = {
        "", "a", "abc", "中文", "🙂", "e\xcc\x81", "مرحبا", "x\ny\tz",
        "\n", "\t", "\x1f", "\x7f", "\x80", "\xc2\x9f", "\xc2\xa0",
        "\xe0\x9f\x80", "\xe0\xa0\x80", "\xed\x9f\xbf", "\xed\xa0\x80",
        "\xf0\x8f\xbf\xbf", "\xf0\x90\x80\x80", "\xf4\x8f\xbf\xbf",
        "\xf4\x90\x80\x80", "\xf5\x80\x80\x80", "\xf0\x90\xbf", NULL
    };
    for (int capacity = 1; capacity <= 64; capacity *= 2) {
        char storage[66];
        memset(storage, 0x55, sizeof storage);
        AuiEdit e;
        assert(aui_edit_init(&e, storage + 1, capacity));
        for (int i = 0; i < 4096; ++i) {
            const char *s = inputs[draw(sizeof inputs / sizeof inputs[0])];
            int extend = draw(2);
            int n = draw(10);
            switch (draw(8)) {
            case 0: feed(aui_edit_insert(&e, s)); break;
            case 1: feed(aui_edit_insert_lines(&e, s)); break;
            case 2: aui_edit_key(&e, n - 1, extend); break;
            case 3: aui_edit_line_key(&e, n % 6, extend); break;
            case 4: aui_edit_move(&e, draw(capacity + 4) - 2, extend); break;
            case 5: aui_edit_reveal(&e, draw(101) - 2, n - 1); break;
            case 6: feed(aui_edit_apply_ime(&e, n % 4, draw(4), s)); break;
            case 7: feed(aui_edit_apply_ime(&e, 0, 0, s)); break;
            }
            assert(e.text == storage + 1 && e.capacity == capacity);
            assert(storage[0] == 0x55 && storage[1 + capacity] == 0x55);
            assert(e.length >= 0 && e.length < capacity && e.text[e.length] == 0);
            assert((size_t)e.length == strlen(e.text));
            assert((unsigned)e.caret <= (unsigned)e.length);
            assert((unsigned)e.anchor <= (unsigned)e.length);
            assert((e.text[e.caret] & 192) != 128 && (e.text[e.anchor] & 192) != 128);
            feed(e.length);
            feed(e.caret);
            feed(e.anchor);
            feed(e.offset);
            emit(e.text, (size_t)e.length);
        }
    }
}

static void paint(void) {
    AuiTheme theme = {0xff010203, 0xff203040, 0, 0xff304050, 0xff405060, 0xff506070};
    uint32_t buf[31 * 55];
    AuiSurface surface = {buf, 51, 31, 55};
    AuiEdit e;
    char textbuf[16];
    assert(aui_edit_init(&e, textbuf, sizeof textbuf));
    for (int i = 0; i < 256; ++i) {
        for (unsigned j = 0; j < sizeof buf / sizeof *buf; ++j) buf[j] = 0xffabcdef;
        AuiRect box = {1, 1, 49 - (i % 13 == 0 ? 47 : 0), 29};
        AuiRect inner = {4, 4, 43, 23};
        aui_edit_reveal(&e, draw(120), 43);
        int caret = draw(125) - 5;
        int anchor = draw(125) - 5;
        aui_edit_paint(&surface, &box, &inner, &e, caret, anchor, i % 2, (i / 2) % 2, &theme);
        for (int j = 0; j < 31 * 55; ++j)
            if (j % 55 >= 51) assert(buf[j] == 0xffabcdef);
        emit(buf, sizeof buf);
    }
}

static int callback(void *data, int id, const AuiMessage *m) {
    const int *ptr = data;
    assert(ptr && *ptr == id);
    feed(id);
    feed(m->type);
    feed(m->value);
    return (id % 3) == 1;
}

static void dispatch(void) {
    AuiNode nodes[130];
    int ids[130];
    for (int i = 0; i < 130; ++i) {
        ids[i] = i + 1;
        nodes[i] = (AuiNode){{0, 0, 90, 75}, i, AUI_FOCUSABLE, callback, ids + i};
    }
    AuiRoute route = {0};
    AuiMessage m = {AUI_KEY, 0, 0, AUI_BACKTAB, NULL};
    assert(aui_dispatch(&route, nodes, 130, &m) == 0 && route.focus == 130);
    m.type = AUI_DOWN;
    assert(aui_dispatch(&route, nodes, 130, &m) == 130 && route.capture == 130);
    nodes[64].flags = AUI_HIDDEN;
    m.type = AUI_UP;
    assert(!aui_dispatch(&route, nodes, 130, &m) && !route.capture && route.hot == 64);
    nodes[64].flags = AUI_FOCUSABLE;
    for (int i = 0; i < 4096; ++i) {
        int index = draw(130);
        AuiNode *node = &nodes[index];
        node->parent = draw(index + 2);  /* includes deliberately cyclic self-parents */
        node->flags = draw(16);
        node->rect.x = draw(40) - 10;
        node->rect.y = draw(20) - 5;
        node->handler = i % 11 ? callback : NULL;
        m.type = 1 + draw(7);
        m.x = draw(120) - 15;
        m.y = draw(95) - 10;
        m.value = (draw(3) - 1) * 9;
        int count = i % 97 ? 130 : 0;
        feed(aui_dispatch(&route, nodes, count, &m));
        feed(route.hot);
        feed(route.focus);
        feed(route.capture);
    }
}

int main(void) {
    text();
    paint();
    dispatch();
    return ferror(stdout);
}
