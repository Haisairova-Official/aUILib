/* Log monotonic timestamps for real keyboard events. Only use the Wayland
 * socket created by the isolated lab harness. No generated timer events here.
 */
#define _POSIX_C_SOURCE 200809L
#include "aui_native.h"
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <time.h>

static long long now_us(void) {
  struct timespec t;
  assert(!clock_gettime(CLOCK_MONOTONIC, &t));
  return 1000000LL * t.tv_sec + t.tv_nsec / 1000;
}

int main(int argc, char **argv) {
  const char *socket = getenv("WAYLAND_DISPLAY");
  struct stat st;
  if (argc != 3 || !socket || socket[0] != '/' || strcmp(socket, argv[1]) ||
      getenv("WAYLAND_SOCKET") || stat(socket, &st) || !S_ISSOCK(st.st_mode))
    return 2;
  setvbuf(stdout, NULL, _IOLBF, 0);
  void *window = aui_window_create(argv[2], "org.auilib.Repeat", 360, 260);
  assert(window);
  for (;;) {
    AuiWindowEvent e = {0};
    int rc = aui_window_poll(window, &e, -1);
    assert(rc >= 0 && e.kind != AUI_WIN_RESET);
    if (e.kind == AUI_WIN_CLOSE)
      break;
    if (e.kind == AUI_WIN_RESIZE || e.kind == AUI_WIN_READY) {
      AuiSurface s;
      int ok = aui_window_begin(window, &s);
      assert(ok >= 0);
      if (ok) {
        memset(s.pixels, 0xff, (size_t)s.stride * s.height * 4);
        assert(aui_window_present(window));
        printf("READY scale=%d\n", aui_window_scale(window));
      }
    }
    if (e.kind == AUI_WIN_BLUR)
      printf("BLUR %lld\n", now_us());
    if (e.kind == AUI_WIN_KEY) {
      printf("KEY %lld %u %d %u %u\n", now_us(), e.code, e.value, e.serial,
             e.unicode);
      assert((e.value == 2 && !e.serial) ||
             ((e.value == 1 || e.value == 0) && e.serial));
    }
  }
  aui_window_destroy(window);
  return 0;
}
