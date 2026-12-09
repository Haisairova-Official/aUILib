/* Native two-client COPY test, driven by a private nested niri harness.
 * All URI samples are opaque bytes. Never open a URI or touch a real file.
 * Requires wldnd + wlclipboard + wlkeyboard. */
#define _GNU_SOURCE
#include "aui_native.h"
#include <assert.h>
#include <dirent.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>

static int fds(void) {
  DIR *d = opendir("/proc/self/fd");
  int n = 0;
  assert(d);
  while (readdir(d))
    ++n;
  closedir(d);
  return n - 3;
}

static const char *uris(char role) {
  return role == 'A' ? "file:///tmp/%E4%B8%AD%E6%96%87%20A.txt\r\nfile:///tmp/"
                       "A%20sample.png\r\n"
                     : "file:///tmp/%E4%BD%A0%E5%A5%BD%20B.txt\r\nfile:///tmp/"
                       "B%20sample.png\r\n";
}

static char *repeat(const char *s) {
  size_t n = strlen(s);
  char *out = malloc(n * 32768 + 1);
  assert(out);
  for (int i = 0; i < 32768; ++i)
    memcpy(out + n * i, s, n);
  out[n * 32768] = 0;
  return out;
}

static int redraw(void *w, int *width, int *height, int role) {
  AuiSurface s;
  int rc = aui_window_begin(w, &s);
  assert(rc >= 0);
  if (!rc)
    return 0;
  *width = s.width;
  *height = s.height;
  for (int y = 0; y < s.height; ++y)
    for (int x = 0; x < s.width; ++x)
      s.pixels[y * s.stride + x] = role == 'A' ? 0xff005868 : 0xff163462;
  assert(aui_window_present(w));
  return 1;
}

int main(int argc, char **argv) {
  const char *socket = getenv("WAYLAND_DISPLAY");
  struct stat st;
  if (argc != 3 || !socket || socket[0] != '/' || strcmp(argv[1], socket) ||
      getenv("WAYLAND_SOCKET") || stat(socket, &st) || !S_ISSOCK(st.st_mode) ||
      (strcmp(argv[2], "A") && strcmp(argv[2], "B"))) {
    fputs("This test requires a private Wayland socket and role A or B.\n",
          stderr);
    return 2;
  }
  setvbuf(stdout, NULL, _IOLBF, 0);
  int initial = fds(), width = 0, height = 0, format = 1, mask = 3;
  char role = argv[2][0], peer = role == 'A' ? 'B' : 'A';
  char *text[2] = {repeat("A 你好👋\n"), repeat("B 世界🌍\n")};
  char *clip = repeat("粘贴📋\n");
  void *w = aui_window_create(argv[2], "org.auilib.Drag", 320, 240);
  assert(w && aui_drag_target(w, mask) == 1);
  assert(!aui_drag_start(w, AUI_DRAG_TEXT, "no serial", 0));
  int frames = 0, sending = 0, pasting = 0, checked_limit = 0;
  for (;;) {
    AuiWindowEvent e = {0};
    int rc = aui_window_poll(w, &e, 3000);
    assert(rc >= 0 && e.kind != AUI_WIN_RESET);
    if (e.kind == AUI_WIN_CLOSE)
      break;
    if (e.kind == AUI_WIN_RESIZE || e.kind == AUI_WIN_READY) {
      if (redraw(w, &width, &height, role))
        printf("READY width=%d height=%d frame=%d\n", width, height, ++frames);
    }
    if (e.kind == AUI_WIN_KEY && e.value == 1) {
      if (e.unicode == 't' || e.unicode == 'u') {
        format = e.unicode == 't' ? AUI_DRAG_TEXT : AUI_DRAG_URI;
        assert(aui_clipboard_set(w, clip, e.serial) == 1);
        printf("SOURCE format=%d\n", format);
      } else if (e.unicode == 'r' || e.unicode == 'a') {
        mask = e.unicode == 'r' ? AUI_DRAG_URI : 3;
        assert(aui_drag_target(w, mask) == 1);
        printf("ACCEPT mask=%d\n", mask);
      }
    }
    if (e.kind == AUI_WIN_BUTTON && e.code == 0x110 && e.value == 1) {
      const char *data = format == AUI_DRAG_URI ? uris(role) : text[role - 'A'];
      char *copy = strdup(data);
      assert(copy && !sending);
      if (!checked_limit) {
        char *oversized = malloc(1048578);
        assert(oversized);
        memset(oversized, 'x', 1048577);
        oversized[1048577] = 0;
        assert(aui_drag_start(w, AUI_DRAG_TEXT, oversized, e.serial) ==
               AUI_DATA_TOO_LARGE);
        free(oversized);
        checked_limit = 1;
        puts("OVERSIZE rejected=1048577");
      }
      int status = aui_drag_start(w, format, copy, e.serial);
      memset(copy, 0, strlen(copy));
      free(copy);
      printf("START serial=%u format=%d status=%d\n", e.serial, format, status);
      assert(status == 1);
      assert(!aui_drag_start(w, format, data, e.serial)); /* consumed press */
      sending = 1;
      int paste = aui_clipboard_request(w);
      printf("DURING_DRAG request=%d\n", paste);
      if (paste == 1)
        pasting = 1;
    }
    if (e.kind == AUI_WIN_DRAG_ENTER || e.kind == AUI_WIN_DRAG_MOTION) {
      printf("%s formats=%u selected=%d x=%d y=%d size=%dx%d\n",
             e.kind == AUI_WIN_DRAG_ENTER ? "ENTER" : "MOTION", e.code, e.value,
             e.x, e.y, width, height);
      assert(e.x >= 0 && e.x < width && e.y >= 0 && e.y < height);
      assert(!e.value || (e.code & mask & e.value));
      if (!sending && !pasting) {
        int paste = aui_clipboard_request(w);
        printf("AT_TARGET request=%d\n", paste);
        if (paste == 1)
          pasting = 1;
      }
    }
    if (e.kind == AUI_WIN_DRAG_LEAVE)
      puts("LEAVE");
    if (e.kind == AUI_WIN_PASTE || e.kind == AUI_WIN_DROP) {
      int n = -1;
      const char *got = aui_window_payload(w, &n);
      const char *expected =
          e.kind == AUI_WIN_PASTE
              ? clip
              : (e.code == AUI_DRAG_URI ? uris(peer) : text[peer - 'A']);
      printf("RECEIVE kind=%d status=%d bytes=%d format=%u\n", e.kind, e.value,
             n, e.code);
      assert(e.value == 1 && got && (int)strlen(expected) == n &&
             !memcmp(got, expected, (size_t)n + 1));
      if (e.kind == AUI_WIN_PASTE) {
        assert(pasting);
        pasting = 0;
        printf("PASTED bytes=%d\n", n);
      } else {
        assert(e.code == AUI_DRAG_TEXT || e.code == AUI_DRAG_URI);
        printf("DROPPED format=%u bytes=%d x=%d y=%d\n", e.code, n, e.x, e.y);
      }
    }
    if (e.kind == AUI_WIN_DRAG_FINISHED || e.kind == AUI_WIN_DRAG_CANCELLED) {
      assert(sending && e.code == (unsigned)format);
      sending = 0;
      puts(e.kind == AUI_WIN_DRAG_FINISHED ? "FINISHED" : "CANCELLED");
    }
  }
  aui_window_destroy(w);
  free(text[0]);
  free(text[1]);
  free(clip);
  printf("CLOSED fd=%d initial=%d\n", fds(), initial);
  assert(fds() == initial);
  return 0;
}
