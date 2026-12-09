/* Two instances of this test run under an isolated nested compositor.
 * Never launch against a user's selection. The harness passes its private
 * absolute socket path twice and injects real keys into its own Xvfb only.
 * Build with -Iinclude -Lbuild/clip -laui, with wlclipboard and wlkeyboard. */
#define _GNU_SOURCE
#include "aui_native.h"
#include <assert.h>
#include <dirent.h>
#include <fcntl.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <time.h>
#include <unistd.h>

static int fd_count(void) {
  DIR *dir = opendir("/proc/self/fd");
  assert(dir);
  int n = 0;
  while (readdir(dir))
    ++n;
  closedir(dir);
  return n - 3; /* exclude '.', '..' and the directory descriptor */
}

static long long milliseconds(void) {
  struct timespec t;
  assert(!clock_gettime(CLOCK_MONOTONIC, &t));
  return 1000LL * t.tv_sec + t.tv_nsec / 1000000;
}

static char *sample(char which) {
  const char *pattern = which == 'A' ? "A你好🙂\n" : "B再见🌍\n";
  size_t n = strlen(pattern);
  char *data = malloc(65536 * n + 1);
  assert(data);
  for (size_t i = 0; i < 65536; ++i)
    memcpy(data + i * n, pattern, n);
  data[65536 * n] = '\0';
  return data;
}

static int draw(void *window, int frame) {
  AuiSurface s;
  int ok = aui_window_begin(window, &s);
  assert(ok >= 0);
  if (!ok)
    return 0;
  assert(s.width > 0 && s.height > 0 && s.stride >= s.width);
  for (int y = 0; y < s.height; ++y)
    for (int x = 0; x < s.width; ++x)
      s.pixels[y * s.stride + x] = 0xff123400u | ((unsigned)frame & 255u);
  assert(aui_window_present(window));
  return 1;
}

int main(int argc, char **argv) {
  const char *socket = getenv("WAYLAND_DISPLAY");
  struct stat st;
  if (argc != 3 || !socket || socket[0] != '/' || strcmp(socket, argv[1]) ||
      getenv("WAYLAND_SOCKET") || stat(socket, &st) || !S_ISSOCK(st.st_mode) ||
      (strcmp(argv[2], "A") && strcmp(argv[2], "B"))) {
    fputs("Requires a dedicated test socket and role A or B.\n", stderr);
    return 2;
  }
  setvbuf(stdout, NULL, _IOLBF, 0);
  int pipefd[2];
  assert(!pipe(pipefd));
  int pipe_size = fcntl(pipefd[0], F_GETPIPE_SZ);
  close(pipefd[0]);
  close(pipefd[1]);
  int initial = fd_count();
  char role = argv[2][0];
  char *mine = sample(role), *peer = sample(role == 'A' ? 'B' : 'A');
  assert(pipe_size > 0 && strlen(mine) > (size_t)pipe_size);
  void *window = aui_window_create(argv[2], "org.auilib.Clipboard", 320, 240);
  assert(window);
  assert(aui_clipboard_set(window, "must not set", 0) == 0);
  printf("OPEN client=%c bytes=%zu pipe=%d invalid_serial_rejected=1\n", role,
         strlen(mine), pipe_size);

  unsigned last = 0;
  int frames = 0, start_frames = 0, baseline = -1, dirty = 0;
  const char *want = NULL;
  long long start_ms = 0;
  for (;;) {
    AuiWindowEvent ev = {0};
    int rc = aui_window_poll(window, &ev, want ? 10 : 3000);
    assert(rc >= 0 && ev.kind != AUI_WIN_RESET);
    if (want)
      assert(milliseconds() - start_ms < 5000);
    if (ev.kind == AUI_WIN_CLOSE)
      break;
    if (ev.kind == AUI_WIN_RESIZE || ev.kind == AUI_WIN_READY)
      dirty = 1;
    if (ev.kind == AUI_WIN_SELECTION)
      printf("SELECTION available=%d\n", ev.value);
    if (ev.kind == AUI_WIN_KEY && ev.value == 1) {
      assert(ev.serial && !want);
      if (last)
        assert(aui_clipboard_set(window, "stale", last) == 0);
      last = ev.serial;
      int result = 0;
      switch (ev.unicode) {
      case 'x':
      case 'e':
      case 'c': {
        const char *data = ev.unicode == 'c'   ? NULL
                           : ev.unicode == 'e' ? ""
                                               : mine;
        char *snapshot = data ? strdup(data) : NULL;
        assert(!data || snapshot);
        result = aui_clipboard_set(window, snapshot, last);
        if (snapshot) {
          memset(snapshot, '!', strlen(snapshot));
          free(snapshot);
        }
        printf("SET key=%c serial=%u status=%d\n", ev.unicode, last, result);
        assert(result == 1);
        break;
      }
      case 's':
      case 'p':
      case 'k':
        want = ev.unicode == 's' ? mine : ev.unicode == 'p' ? peer : "";
        start_ms = milliseconds();
        start_frames = frames;
        result = aui_clipboard_request(window);
        printf("REQUEST key=%c status=%d\n", ev.unicode, result);
        assert(result == 1);
        break;
      case 'n':
        result = aui_clipboard_request(window);
        printf("NO_TEXT status=%d\n", result);
        assert(result == 0);
        break;
      case 'f':
        printf("FD current=%d baseline=%d frames=%d\n", fd_count(), baseline,
               frames);
        assert(fd_count() == baseline);
        break;
      default:
        assert(!"unexpected key");
      }
    }
    if (ev.kind == AUI_WIN_PASTE) {
      int n = -1;
      const char *data = aui_window_payload(window, &n);
      printf("PASTE status=%d bytes=%d redraws=%d elapsed_ms=%lld\n", ev.value,
             n, frames - start_frames, milliseconds() - start_ms);
      assert(want && ev.value == 1 && data && n == (int)strlen(want));
      assert(!memcmp(data, want, (size_t)n + 1));
      if (n > pipe_size)
        assert(frames > start_frames);
      printf("VERIFIED owner=%c bytes=%d\n", n ? want[0] : '-', n);
      want = NULL;
    }
    if ((dirty || want) && draw(window, frames)) {
      ++frames;
      dirty = 0;
      if (baseline < 0) {
        baseline = fd_count();
        printf("READY fd=%d\n", baseline);
      }
    }
  }
  assert(!want);
  aui_window_destroy(window);
  free(mine);
  free(peer);
  printf("CLOSED fd=%d initial=%d frames=%d\n", fd_count(), initial, frames);
  assert(fd_count() == initial);
  return 0;
}
