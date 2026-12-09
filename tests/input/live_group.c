/* Exercise three real xdg roles at 175% scale, in each destruction order. */
#define _POSIX_C_SOURCE 200809L
#include "aui_wlgroup.h"
#include <assert.h>
#include <dirent.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>

static int descriptors(void) {
    DIR *d = opendir("/proc/self/fd");
    assert(d);
    int n = 0;
    while (readdir(d)) ++n;
    closedir(d);
    return n;
}

static void present(void *w, int color) {
    assert(w);
    for (int i = 0; i < 64; ++i) {
        AuiWindowEvent event;
        assert(aui_window_poll(w, &event, 2000) == 1);
        assert(event.kind != AUI_WIN_CLOSE && event.kind != AUI_WIN_RESET);
        if (event.kind != AUI_WIN_RESIZE) continue;
        AuiSurface s;
        assert(aui_window_begin(w, &s) == 1 && s.width > 0 && s.height > 0);
        /* A visible marker, without populating the whole 175% backing store. */
        for (int y = 0; y < 48 && y < s.height; ++y)
            for (int x = 0; x < 80 && x < s.width; ++x)
                s.pixels[y * s.stride + x] = color;
        assert(aui_window_present(w) == 1);
        return;
    }
    abort();
}

static void closed(void *w) {
    AuiWindowEvent e;
    assert(aui_window_poll(w, &e, 0) == 1 && e.kind == AUI_WIN_CLOSE);
}

int main(int argc, char **argv) {
    const char *socket = getenv("WAYLAND_DISPLAY");
    struct stat st;
    if (argc != 2 || !socket || socket[0] != '/' || strcmp(socket, argv[1]) ||
        getenv("WAYLAND_SOCKET") || stat(socket, &st) || !S_ISSOCK(st.st_mode))
        return 2;
    static const int order[6][3] = {
        {0, 1, 2}, {1, 2, 0}, {2, 0, 1}, {1, 0, 2}, {0, 2, 1}, {2, 1, 0}
    };
    int baseline = descriptors();
    int scaled = 0;
    setvbuf(stdout, NULL, _IOLBF, 0);
    for (int i = 0; i < 100; ++i) {
        void *handles[3];
        handles[0] = aui_window_create("Root", "org.auilib.Group", 320, 240);
        present(handles[0], 0xff112233);
        handles[1] = aui_window_child(handles[0], "Child", "org.auilib.Group", 180, 120);
        assert(aui_window_parent(handles[1]) == handles[0]);
        present(handles[1], 0xff224466);
        AuiRect anchor = {1, 1, 4, 4};
        handles[2] = aui_window_popup(handles[1], &anchor, 90, 42);
        assert(aui_window_parent(handles[2]) == handles[1]);
        present(handles[2], 0xff3388bb);
        if (aui_window_scale(handles[0]) == 210) scaled++;
        for (int j = 0; j < 3; ++j) {
            int k = order[i % 6][j];
            aui_window_destroy(handles[k]);
            handles[k] = NULL;
            for (int z = k + 1; z < 3; z++)
                if (handles[z]) closed(handles[z]);
        }
        assert(descriptors() == baseline);
        if ((i + 1) % 10 == 0) printf("GROUP cycles=%d scaled=%d fds=%d\n", i + 1, scaled, baseline);
    }
    assert(scaled > 0);
    return 0;
}
