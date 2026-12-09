#include "aui_edit.h"
#include <assert.h>
#include <limits.h>
#include <stdio.h>
#include <string.h>

static void rejected(AuiEdit *e, int before, int after, const char *commit) {
    char bytes[64];
    AuiEdit saved;
    assert(e->capacity > 0 && e->capacity <= (int)sizeof bytes);
    memcpy(bytes, e->text, e->capacity);
    memcpy(&saved, e, sizeof saved);
    assert(!aui_edit_apply_ime(e, before, after, commit));
    assert(!memcmp(e, &saved, sizeof saved));
    assert(!memcmp(bytes, e->text, e->capacity));
}

int main(void) {
    char storage[34];
    memset(storage, 'X', sizeof storage);
    AuiEdit e = {0};
    assert(!aui_edit_apply_ime(NULL, 0, 0, "x"));
    assert(!aui_edit_apply_ime(&e, 0, 0, "x"));
    assert(aui_edit_init(&e, storage+1, 32));
    assert(aui_edit_apply_ime(&e, 0, 0, "你好"));
    assert(!strcmp(e.text, "你好") && e.length == 6 && e.caret == 6 && e.anchor == 6);
    assert(aui_edit_apply_ime(&e, 0, 0, "🙂界!"));
    assert(e.length == 14);
    aui_edit_move(&e, 10, 0);
    aui_edit_move(&e, 6, 1);  /* reverse selection over the emoji */
    aui_edit_reveal(&e, 100, 50);
    assert(e.offset == 51);
    rejected(&e, 0, 0, NULL);                /* no commit, preserve selection */
    rejected(&e, 1, 3, "a");                 /* splits 好 */
    rejected(&e, 3, 2, "a");                 /* splits 界 */
    rejected(&e, 7, 0, "x");
    rejected(&e, 0, 5, "x");
    rejected(&e, -1, 0, "x");
    rejected(&e, 0, INT_MIN, "x");
    rejected(&e, INT_MAX, 0, "x");
    rejected(&e, 0, INT_MAX, "x");
    rejected(&e, 3, 3, "a\n");
    rejected(&e, 3, 3, "\xed\xa0\x80");
    rejected(&e, 3, 3, "\xf0\x9f\x99");
    rejected(&e, 3, 3, "\xc0\xaf");
    rejected(&e, 3, 3, "012345678901234567890123456789");
    rejected(&e, 3, 3, e.text);
    rejected(&e, 3, 3, e.text + 6);
    rejected(&e, 3, 3, storage);              /* prefix overlaps data */
    assert(aui_edit_apply_ime(&e, 3, 3, "好"));
    assert(!strcmp(e.text, "你好!") && e.length == 7);
    assert(e.caret == 6 && e.anchor == 6 && e.offset == 51);
    aui_edit_move(&e, 0, 0);
    aui_edit_move(&e, 3, 1);                  /* forward selection */
    assert(aui_edit_apply_ime(&e, 0, 0, "🙂"));
    assert(!strcmp(e.text, "🙂好!") && e.caret == 4 && e.anchor == 4);
    rejected(&e, 3, 0, "");
    assert(aui_edit_apply_ime(&e, 4, 3, ""));
    assert(!strcmp(e.text, "!") && e.caret == 0 && e.anchor == 0);
    assert(aui_edit_apply_ime(&e, 0, 0, ""));
    assert(!strcmp(e.text, "!"));
    assert(storage[0] == 'X' && storage[33] == 'X');

    assert(aui_edit_init(&e, storage, 7));
    assert(aui_edit_apply_ime(&e, 0, 0, "你好"));  /* exact fit */
    aui_edit_move(&e, 3, 0);
    rejected(&e, 0, 0, "a");
    rejected(&e, 3, 0, "🙂");
    assert(aui_edit_apply_ime(&e, 3, 0, "中"));
    assert(!strcmp(e.text, "中好"));
    aui_edit_key(&e, AUI_EDIT_ALL, 0);
    assert(aui_edit_apply_ime(&e, 0, 0, "") && !e.text[0] && !e.length);
    puts("imeEdit: UTF-8, surrounding deletion, selection and atomic failures OK");
}
