/* Native API only. No Wayland or XKB calls are linked into the test client. */
#include "aui_native.h"
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include <unistd.h>

_Static_assert(sizeof(AuiWindowEvent) == 32, "event ABI changed");
static void *window;
static int control_fd;
static char phase = 'I';

static void request(char command) {
    phase = command;
    char ack;
    assert(write(control_fd, &command, 1) == 1);
    assert(read(control_fd, &ack, 1) == 1 && ack == command);
}
static long milliseconds(void) {
    struct timespec t;
    assert(!clock_gettime(CLOCK_MONOTONIC, &t));
    return t.tv_sec * 1000 + t.tv_nsec / 1000000;
}
static AuiWindowEvent next(int kind) {
    AuiWindowEvent event = {0};
    long deadline = milliseconds() + 1500;
    while (milliseconds() < deadline) {
        int n = aui_window_poll(window, &event, 100);
        assert(n >= 0);
        if (n && event.kind == kind) return event;
        if (n && event.kind == AUI_WIN_CLOSE) break;
    }
    fprintf(stderr, "Input phase %c missing event kind %d, last event %d\n", phase, kind, event.kind);
    abort();
}
