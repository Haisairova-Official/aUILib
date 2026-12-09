/* Native wlclipboard APIs only. The test process is disconnected from the
 * desktop by check.py and uses the normal SIGPIPE process disposition. */
#include "common.h"
#include <signal.h>

static void pressed(unsigned serial) {
    AuiWindowEvent e = next(AUI_WIN_BUTTON);
    assert(e.code == 0x110 && e.serial == serial && e.value == 1);
    e = next(AUI_WIN_BUTTON);
    assert(e.code == 0x110 && e.serial == serial + 1 && !e.value);
}
static void selection(int available) {
    AuiWindowEvent e = next(AUI_WIN_SELECTION);
    assert(e.value == available);
}
static void paste(const char *expected) {
    assert(aui_clipboard_request(window) == 1);
    assert(aui_clipboard_request(window) == AUI_DATA_BUSY);
    AuiWindowEvent e = next(AUI_WIN_PASTE);
    int length = -1;
    const char *data = aui_window_payload(window, &length);
    if (expected) {
        assert(e.value == 1 && data && length == (int)strlen(expected));
        assert(!memcmp(data, expected, (size_t)length + 1));
    } else {
        assert(e.value < 0 && !data && !length);
    }
}

static void test_text(void) {
    phase = 'E';
    selection(1);
    paste("外部🙂");
    /* A released serial and a zero serial cannot own the selection. */
    assert(!aui_clipboard_set(window, "release", 102));
    assert(!aui_clipboard_set(window, "zero", 0));
    char original[] = "粘贴测试🙂";
    assert(aui_clipboard_set(window, original, 101) == 1);
    memset(original, 'x', strlen(original));
    selection(1);
    /* Failed replacement must preserve the previous content. */
    assert(aui_clipboard_set(window, "\xc0\xaf", 101) == AUI_DATA_INVALID);
    char *over = malloc(1048578);
    assert(over);
    memset(over, 'x', 1048577);
    over[1048577] = 0;
    assert(aui_clipboard_set(window, over, 101) == AUI_DATA_TOO_LARGE);
    free(over);
    request('L');
    selection(0);
    assert(aui_clipboard_request(window) == 0);
    assert(!aui_clipboard_set(window, "unfocused", 101));
    /* An ordered wire barrier lets the server check that the offer was
       destroyed while the source survived. Then it re-enters the surface. */
    assert(aui_window_action(window, AUI_WIN_RESTORE, 0));
    selection(1);
    assert(!aui_clipboard_set(window, "focus does not renew serial", 101));
    paste("粘贴测试🙂");
    request('N');
    pressed(107);
    assert(!aui_clipboard_set(window, "stale", 101));
    assert(aui_clipboard_set(window, "", 107) == 1);
    selection(1);
    paste("");
    phase = 'B';
    /* This self-transfer exceeds the pipe capacity. Both sides must make
       progress while dispatching the same event loop. */
    static char large[196608+1];
    for (size_t i = 0; i < sizeof(large)-1; i += 3) memcpy(large+i,"文",3);
    assert(aui_clipboard_set(window, large, 107) == 1);
    selection(1);
    paste(large);
    struct sigaction action;
    assert(!sigaction(SIGPIPE, NULL, &action) && action.sa_handler == SIG_DFL);
    phase = 'Z';
    assert(aui_clipboard_set(window, NULL, 107) == 1);
    selection(0);
    assert(aui_clipboard_request(window) == 0);
    assert(aui_clipboard_set(window, "cancel me", 107) == 1);
    selection(1);
    request('X');
    /* The compositor replaces us with a source offering only image/png. */
    selection(0);
    assert(aui_clipboard_request(window) == 0);
    assert(aui_window_action(window, AUI_WIN_MINIMIZE, 0));
    selection(1);
    paste(NULL);
    request('H');
    selection(1);
    assert(aui_clipboard_request(window) == 1);
    /* The server withholds EOF and removes the manager before this click. */
    pressed(109);
    assert(aui_clipboard_request(window) == 0);
    assert(aui_clipboard_set(window, "manager removed", 109) == 0);
}

int main(int argc, char **argv) {
    assert(argc == 2 && getenv("WAYLAND_SOCKET") && getenv("AUI_CONTROL"));
    control_fd = atoi(getenv("AUI_CONTROL"));
    int missing = !strcmp(argv[1], "clipboard-missing");
    window = aui_window_create("Clipboard test", "org.auilib.ClipboardTest", 100, 100);
    assert(window);
    next(AUI_WIN_RESIZE);
    assert(aui_clipboard_set(window, "no user serial", 101) == 0);
    assert(aui_clipboard_request(window) == 0);
    AuiSurface s;
    assert(aui_window_begin(window, &s) == 1);
    memset(s.pixels, 0, (size_t)s.stride * s.height * 4);
    assert(aui_window_present(window));
    pressed(101);
    if (missing) {
        assert(aui_clipboard_set(window, "unsupported", 101) == 0);
        assert(aui_clipboard_request(window) == 0);
    } else test_text();
    assert(aui_window_action(window, AUI_WIN_MAXIMIZE, 0));
    next(AUI_WIN_CLOSE);
    request('D');
    aui_window_destroy(window);
    return 0;
}
