#include "common.h"
#include "dnd_cases.h"

static void button(unsigned serial, int pressed) {
    AuiWindowEvent e = next(AUI_WIN_BUTTON);
    assert(e.serial == serial && e.value == pressed && e.code == 0x110);
}
static void marker(void) {
    AuiWindowEvent e = next(AUI_WIN_MOTION);
    assert(e.x == 56 && e.y == 63);
}

static void destination(int scenario) {
    phase = '0' + scenario;
    int configured = scenario == DRAG_DISABLED ? 0 : AUI_DRAG_TEXT | AUI_DRAG_URI;
    int selected = scenario <= DRAG_IMAGE ? 0 : scenario == DRAG_FILES ? AUI_DRAG_URI : AUI_DRAG_TEXT;
    unsigned available = scenario == DRAG_IMAGE ? 0 : scenario == DRAG_FILES ? 3 : AUI_DRAG_TEXT;
    assert(aui_drag_target(window, configured) == 1);
    int action = scenario == DRAG_REMOVED ? AUI_WIN_MINIMIZE : AUI_WIN_MAXIMIZE;
    assert(aui_window_action(window, action, 0));
    AuiWindowEvent e = next(AUI_WIN_DRAG_ENTER);
    assert(e.serial == 210u + scenario && e.x == 7 && e.y == 14);
    assert(e.code == available && e.value == selected);
    if (selected) {
        e = next(AUI_WIN_DRAG_MOTION);
        assert(e.x == 21 && e.y == 28 && e.code == available && e.value == selected);
    }
    if (scenario <= DRAG_LEAVE) {
        next(AUI_WIN_DRAG_LEAVE);
        marker();
        return;
    }
    /* The compositor has written data, but withholds EOF until this barrier.
       A destination cannot report a completed drop or finish its offer yet. */
    if (scenario <= DRAG_INVALID) {
        marker();
        assert(aui_window_action(window, AUI_WIN_RESTORE, 0));
    }
    e = next(AUI_WIN_DROP);
    assert(e.code == (unsigned)selected && e.x == 21 && e.y == 28);
    int size = -1;
    const char *data = aui_window_payload(window, &size);
    if (scenario >= DRAG_INVALID) {
        int error = scenario == DRAG_INVALID ? AUI_DATA_INVALID :
                    scenario == DRAG_LARGE ? AUI_DATA_TOO_LARGE : AUI_DATA_UNAVAILABLE;
        assert(e.value == error && !data && size == 0);
    } else {
        const char *expected = scenario == DRAG_FILES ? URI_LIST :
                               scenario == DRAG_PLAIN ? PLAIN_TEXT : UTF8_TEXT;
        assert(e.value == 1 && data && size == (int)strlen(expected));
        assert(!memcmp(data, expected, (size_t)size + 1));
    }
}
static void source(int copy) {
    phase = copy ? 'F' : 'X';
    unsigned serial = copy ? 303 : 301;
    int format = copy ? AUI_DRAG_URI : AUI_DRAG_TEXT;
    char text[] = URI_LIST;
    assert(aui_window_action(window, AUI_WIN_MAXIMIZE, 0));
    button(serial, 1);
    assert(!aui_drag_start(window, format, text, serial - 1));
    assert(aui_drag_start(window, 3, text, serial) == AUI_DATA_INVALID);
    assert(aui_drag_start(window, format, text, serial) == 1);
    memset(text, 'x', sizeof(text)-1);
    assert(!aui_drag_start(window, format, text, serial));
    button(serial + 1, 0);
    AuiWindowEvent e = next(copy ? AUI_WIN_DRAG_FINISHED : AUI_WIN_DRAG_CANCELLED);
    assert(e.code == (unsigned)format);
    assert(!aui_drag_start(window, format, text, serial));
}

int main(int argc, char **argv) {
    assert(argc == 2 && getenv("WAYLAND_SOCKET") && getenv("AUI_CONTROL"));
    control_fd = atoi(getenv("AUI_CONTROL"));
    window = aui_window_create("Drag and drop test", "org.auilib.DragTest", 100, 100);
    assert(window);
    next(AUI_WIN_RESIZE);
    assert(aui_window_scale(window) == 210);
    assert(aui_drag_target(window, 4) == AUI_DATA_INVALID);
    assert(!aui_drag_start(window, AUI_DRAG_TEXT, "unpressed", 201));
    AuiSurface s;
    assert(aui_window_begin(window, &s) == 1);
    memset(s.pixels, 0, (size_t)s.stride * s.height * 4);
    assert(aui_window_present(window));
    button(201, 1);
    button(202, 0);
    assert(!aui_drag_start(window, AUI_DRAG_TEXT, "released", 201));
    int v3 = !strcmp(argv[1], "dnd-v3");
    for (int scenario = DRAG_DISABLED; scenario <= (v3 ? DRAG_REVOKE : DRAG_LARGE); scenario++)
        destination(scenario);
    source(0);
    if (v3) source(1);
    destination(DRAG_REMOVED);
    assert(!aui_drag_target(window, AUI_DRAG_TEXT));
    assert(aui_window_action(window, AUI_WIN_MINIMIZE, 0));
    next(AUI_WIN_CLOSE);
    request('D');
    aui_window_destroy(window);
    return 0;
}
