#include <X11/Xatom.h>
#include <X11/Xlib.h>
#include <X11/extensions/XTest.h>
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
int main(int argc, char **argv) {
  assert(argc >= 5 && argv[1][0] == ':' && atoi(argv[1] + 1) >= 500);
  /* PID values come from the active lab, never from the user session. */
  assert(getenv("AUI_LAB_XVFB_PID") &&
         !strcmp(getenv("AUI_LAB_XVFB_PID"), argv[2]));
  assert(getenv("AUI_LAB_NIRI_PID") &&
         !strcmp(getenv("AUI_LAB_NIRI_PID"), argv[3]));
  assert(getenv("LAB") && getenv("XAUTHORITY") && !getenv("DISPLAY"));
  char name[100];
  snprintf(name, sizeof name, "/tmp/.X%d-lock", atoi(argv[1] + 1));
  FILE *f = fopen(name, "r");
  int pid = 0;
  assert(f && fscanf(f, "%d", &pid) == 1 && pid == atoi(argv[2]));
  fclose(f);
  Display *d = XOpenDisplay(argv[1]);
  assert(d);
  Window root = DefaultRootWindow(d), r, p, *list = NULL, w = 0;
  unsigned n = 0;
  XQueryTree(d, root, &r, &p, &list, &n);
  for (unsigned i = 0; i < n; i++) {
    Atom type;
    int fmt;
    unsigned long count, left;
    unsigned char *data = NULL;
    XGetWindowProperty(d, list[i], XInternAtom(d, "_NET_WM_PID", False), 0, 1,
                       False, XA_CARDINAL, &type, &fmt, &count, &left, &data);
    XWindowAttributes a;
    XGetWindowAttributes(d, list[i], &a);
    if (data && count == 1 &&
        *(unsigned long *)data == (unsigned long)atoi(argv[3]) &&
        a.map_state == IsViewable && a.width > 100) {
      w = list[i];
      XFree(data);
      break;
    }
    if (data)
      XFree(data);
  }
  XFree(list);
  if (!w) {
    fprintf(stderr, "Nested niri X window not found\n");
    return 2;
  }
  XAutoRepeatOff(d); /* The compositor supplies the only client repeat rate. */
  XSetInputFocus(d, w, RevertToParent, CurrentTime);
  XSync(d, False);
  usleep(100000);
  int rapid = 0;
  for (int i = 4; i < argc; i++) {
    if (!strcmp(argv[i], "rapid")) {
      rapid = 1;
      continue;
    }
    int x, y;
    if (sscanf(argv[i], "at:%d,%d", &x, &y) == 2) {
      Window child;
      int rx, ry;
      XWindowAttributes a;
      assert(XGetWindowAttributes(d, w, &a));
      assert(x >= 0 && x < a.width && y >= 0 && y < a.height);
      assert(XTranslateCoordinates(d, w, root, x, y, &rx, &ry, &child));
      assert(XTestFakeMotionEvent(d, DefaultScreen(d), rx, ry, 0));
      XSync(d, False);
      if (!rapid)
        usleep(90000);
      continue;
    }
    if (!strcmp(argv[i], "down") || !strcmp(argv[i], "up")) {
      assert(XTestFakeButtonEvent(d, 1, !strcmp(argv[i], "down"), 0));
      XSync(d, False);
      usleep(120000);
      continue;
    }
    if (!strcmp(argv[i], "wheelup")) {
      assert(XTestFakeButtonEvent(d, 4, True, 0));
      assert(XTestFakeButtonEvent(d, 4, False, 0));
      XSync(d, False);
      usleep(140000);
      continue;
    }
    int press = !strncmp("press:", argv[i], 6);
    int release = !strncmp("release:", argv[i], 8);
    KeyCode code =
        XKeysymToKeycode(d, XStringToKeysym(argv[i] + (press     ? 6
                                                       : release ? 8
                                                                 : 0)));
    if (press || release) {
      assert(code && XTestFakeKeyEvent(d, code, press, 0));
      XSync(d, False);
      continue;
    }
    assert(code && XTestFakeKeyEvent(d, code, True, 0));
    XSync(d, False);
    usleep(50000);
    assert(XTestFakeKeyEvent(d, code, False, 0));
    XSync(d, False);
    usleep(65000);
  }
  XCloseDisplay(d);
  return 0;
}
