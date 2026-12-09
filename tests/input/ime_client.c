/* The only client-side text input interface used here is aUILib's native ABI. */
#include "common.h"

_Static_assert(sizeof(AuiImeBatch) == 32, "IME batch ABI changed");

static void batch(int id, int serial, int before, int after, const char *commit,
                  const char *preedit, int begin, int end) {
    next(AUI_WIN_IME);
    int length = 0;
    const AuiImeBatch *b = aui_window_payload(window, &length);
    assert(b && length >= (int)sizeof(*b));
    if (serial >= 0 && b->serial != (unsigned)serial) {
        fprintf(stderr, "Expected editor %d serial %d, got editor %d serial %u\n",
                id, serial, b->id, b->serial);
        abort();
    }
    assert(length == (int)(sizeof(*b) + strlen(commit) + strlen(preedit) + 2));
    assert(b->id == id);
    assert(b->before == before && b->after == after);
    assert(b->commit_bytes == (int)strlen(commit) && b->preedit_bytes == (int)strlen(preedit));
    const char *strings = (const char *)(b + 1);
    assert(!memcmp(strings, commit, strlen(commit) + 1));
    assert(!memcmp(strings + strlen(commit) + 1, preedit, strlen(preedit) + 1));
    if (*preedit) assert(b->begin == begin && b->end == end);
    assert(aui_window_payload(window, NULL) == b);
}

static void run_ime(void) {
    phase = 'A';
    /* Invalid requests cannot replace the focus state cached before enter. */
    char initial[] = "你🙂好";
    AuiImeState state = {initial, 3, 3, 70, 35, 7, 28, 1, 0};
    assert(aui_ime_focus(window, &state) == 1);
    state.caret = 2;
    assert(aui_ime_focus(window, &state) == -1);
    state.caret = 3;
    state.id = 0;
    assert(aui_ime_focus(window, &state) == -1);
    state.id = 1;
    memset(initial, 'x', strlen(initial));
    /* The server sends enter only after receiving this first frame. */
    assert(aui_window_present(window));
    batch(1, 0, 3, 4, "中文🙂", "nǐ", 1, 3);
    phase = 'B';
    state.text = "中文🙂好";
    state.caret = state.anchor = 10;
    assert(aui_ime_focus(window, &state) == 1);
    /* The ordered wire request is a barrier. No state refresh should have
       arrived at the server before its matching done(1). */
    assert(aui_window_action(window, AUI_WIN_MAXIMIZE, 0));
    batch(1, 1, 0, 0, "", "nihao", 5, 5);
    batch(1, 2, 0, 0, "", "", 0, 0);
    phase = 'L';
    char big[9001];
    for (int i = 0; i < 9000; i += 3) memcpy(big+i, "文", 3);
    memcpy(big+4500, "中", 3);
    big[9000] = 0;
    state.text = big;
    state.caret = 4500;
    state.anchor = 4503;
    assert(aui_ime_focus(window, &state) == 1);
    batch(1, 3, 0, 0, "", "pin", -1, -1);
    phase = 'P';
    state.id = 2;
    state.flags = AUI_IME_PASSWORD;
    state.text = "PRIVATE-密码";
    state.caret = state.anchor = (int)strlen(state.text);
    assert(aui_ime_focus(window, &state) == 1);
    batch(1, -1, 0, 0, "", "", 0, 0);
    /* The old field's clear is expected. The next batch must be the new
       preedit. A late serial 3 must not leak a commit or deletion here. */
    batch(2, 5, 0, 0, "", "mi", 2, 2);
    /* A leave followed by a new enter must clear the composition and restore
       the desired control without exposing the password. */
    phase = 'F';
    batch(2, -1, 0, 0, "", "", 0, 0);
    batch(2, 6, 0, 0, "", "shi", 3, 3);
    assert(aui_ime_focus(window, NULL) == 1);
    batch(2, -1, 0, 0, "", "", 0, 0);
}

static void test_rebind(void) {
    phase = 'R';
    AuiImeState state = {"你🙂好", 3, 3, 70, 35, 7, 28, 1, 0};
    assert(aui_ime_focus(window, &state) == 1);
    assert(aui_window_present(window));
    batch(1, 1, 0, 0, "", "old", 3, 3);
    assert(aui_window_action(window, AUI_WIN_MAXIMIZE, 0));
    batch(1, -1, 0, 0, "", "", 0, 0);
    /* Reconnect without calling focus(NULL). The manager loss alone must
       discard the old context, including the previous field's contents. */
    assert(aui_window_action(window, AUI_WIN_RESTORE, 0));
    next(AUI_WIN_MOTION);
    assert(aui_window_action(window, AUI_WIN_MINIMIZE, 0));
    next(AUI_WIN_MOTION);
    state.id = 2;
    state.text = "新";
    state.flags = AUI_IME_EXTERNAL;
    assert(aui_ime_focus(window, &state) == 1);
    batch(2, 1, 0, 0, "", "new", 3, 3);
    assert(aui_window_action(window, AUI_WIN_MAXIMIZE, 0));
    batch(2, -1, 0, 0, "", "", 0, 0);
    assert(aui_ime_focus(window, NULL) == 0);
    assert(aui_ime_focus(window, &state) == 0);
    assert(aui_window_action(window, AUI_WIN_MINIMIZE, 0));
}

int main(int argc, char **argv) {
    assert(argc == 2 && getenv("WAYLAND_SOCKET") && getenv("AUI_CONTROL"));
    control_fd = atoi(getenv("AUI_CONTROL"));
    int missing = !strcmp(argv[1], "ime-missing");
    window = aui_window_create("IME test", "org.auilib.ImeTest", 100, 100);
    assert(window);
    next(AUI_WIN_RESIZE);
    assert(aui_window_scale(window) == (missing ? 120 : 210));
    AuiSurface s;
    assert(aui_window_begin(window, &s) == 1);
    memset(s.pixels, 0, (size_t)s.stride * s.height * 4);
    if (missing) {
        AuiImeState state = {"abc", 3, 3, 1, 1, 1, 1, 1, 0};
        assert(aui_ime_focus(window, &state) == 0);
        assert(aui_window_present(window));
    } else if (!strcmp(argv[1], "ime-rebind")) {
        test_rebind();
    } else {
        run_ime();
    }
    next(AUI_WIN_CLOSE);
    request('D');
    aui_window_destroy(window);
    return 0;
}
