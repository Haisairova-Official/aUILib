#include "aui_x11.h"
#include <assert.h>
#include <stddef.h>
#include <stdio.h>
#include <string.h>
_Static_assert(sizeof(XVisualInfo) == 64 &&
                   offsetof(XVisualInfo, screen) == 16 &&
                   offsetof(XVisualInfo, depth) == 20 &&
                   offsetof(XVisualInfo, class) == 24,
               "XVisualInfo ABI");
_Static_assert(offsetof(XRenderPictFormat, type) == 8 &&
                   offsetof(XRenderPictFormat, direct.alphaMask) == 30,
               "XRender ABI");
static XVisualInfo list[3];
static Visual vs[3];
static XRenderPictFormat fmt;
static int frees, owner = 1, advertise = 1, changed, removed;
static Display *const display = (Display *)1;
Bool XRenderQueryExtension(Display *d, int *e, int *r) {
  assert(d == display && e && r);
  return True;
}
XVisualInfo *XGetVisualInfo(Display *d, long mask, XVisualInfo *templ, int *n) {
  assert(d == display && mask == 14 && templ->screen == 12 &&
         templ->depth == 32 && templ->class == TrueColor);
  *n = 3;
  for (int i = 0; i < 3; i++)
    list[i].visual = &vs[i];
  return list;
}
XRenderPictFormat *XRenderFindVisualFormat(Display *d, const Visual *v) {
  assert(d == display);
  if (v == vs)
    return NULL;
  fmt.type = PictTypeDirect;
  fmt.direct.alphaMask = v == vs + 2 ? 255 : 1;
  return &fmt;
}
int XFree(void *p) {
  assert(p == list || p == vs);
  frees++;
  return 1;
}
Atom XInternAtom(Display *d, const char *name, Bool existing) {
  assert(d == display);
  if (!strcmp(name, "_NET_WM_CM_S12")) {
    assert(existing);
    return 37;
  }
  assert(!strcmp(name, "_KDE_NET_WM_BLUR_BEHIND_REGION"));
  return 42;
}
Window XGetSelectionOwner(Display *d, Atom a) {
  assert(d == display && a == 37);
  return owner;
}
Window XRootWindow(Display *d, int n) {
  assert(d == display && n == 12);
  return 99;
}
int XGetWindowProperty(Display *d, Window w, Atom a, long off, long length,
                       Bool del, Atom req, Atom *type, int *form,
                       unsigned long *n, unsigned long *rest,
                       unsigned char **out) {
  assert(d == display && w == 99 && a == 42 && !off && !length && !del && !req);
  *type = advertise;
  *form = 32;
  *n = 0;
  *rest = 4;
  *out = (void *)vs;
  return Success;
}
int XChangeProperty(Display *d, Window w, Atom a, Atom type, int f, int m,
                    const unsigned char *data, int n) {
  const long *r = (const long *)data;
  assert(d == display && w == 7 && a == 42 && type == XA_CARDINAL && f == 32 &&
         !m && n == 4);
  assert(r[0] == -2 && r[1] == 3 && r[2] == 800 && r[3] == 600);
  changed++;
  return 1;
}
int XDeleteProperty(Display *d, Window w, Atom a) {
  assert(d == display && w == 7 && a == 42);
  removed++;
  return 1;
}
int main(void) {
  assert(aui_x11_argb_visual(display, 12) == &vs[2] && frees == 1);
  assert(aui_x11_blur_available(display, 12) && frees == 2);
  advertise = 0;
  assert(!aui_x11_blur_available(display, 12) && frees == 3);
  owner = 0;
  assert(!aui_x11_blur_available(display, 12) && frees == 3);
  aui_x11_set_blur(display, 7, -2, 3, 800, 600);
  aui_x11_set_blur(display, 7, 0, 0, 0, 100);
  assert(changed == 1 && removed == 1);
  puts("X11 ABI: ARGB visual, owner, root and window properties OK (mock)");
}
