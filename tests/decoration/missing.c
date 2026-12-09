/* Reuse the input fixture's one-frame path with no decoration global. */
#include "../input/common.h"
#include "aui_decoration.h"

int main(void) {
    control_fd = atoi(getenv("AUI_CONTROL"));
    assert(aui_window_decoration(NULL, AUI_DECOR_QUERY) == -1);
    window = aui_window_create("no manager", "org.auilib.Decoration", 216, 128);
    assert(window);
    next(AUI_WIN_RESIZE);
    assert(aui_window_decoration(window, AUI_DECOR_QUERY) == AUI_DECOR_DRAW);
    assert(aui_window_decoration(window, AUI_DECOR_HANDOFF) == 0);
    assert(aui_window_decoration(window, 3) == -1);
    assert(aui_window_decoration(window, -2) == -1);
    assert(aui_window_decoration(window, AUI_DECOR_QUERY) == 0);
    assert(aui_window_decoration(window, AUI_DECOR_AUTO) == AUI_DECOR_DRAW);
    assert(aui_window_decoration(window, AUI_DECOR_CLIENT) == AUI_DECOR_DRAW);
    AuiSurface s;
    assert(aui_window_begin(window, &s) == 1);
    assert(aui_window_present(window));
    next(AUI_WIN_CLOSE);
    request('D');
    aui_window_destroy(window);
    return 0;
}
