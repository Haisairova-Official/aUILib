#include "aui_wayland.h"
#include <assert.h>
#include <stdarg.h>
#include <stddef.h>
#include <stdio.h>
#include <string.h>
_Static_assert(sizeof(AuiWaylandBlur) == 56 &&
                   offsetof(AuiWaylandBlur, provider) == 44,
               "adapter ABI");
_Static_assert(sizeof(struct wl_interface) == 40 &&
                   sizeof(struct wl_message) == 24,
               "Wayland ABI");
const struct wl_interface wl_surface_interface = {.name = "wl_surface"};
const struct wl_interface wl_region_interface = {.name = "wl_region"};
#define OBJ(x) ((struct wl_proxy *)(uintptr_t)(x))
static int calls, listener_error, create_error, region_error, commits, unsets,
    releases, destroyed;
static AuiWaylandBlur b;
static void (**listener)(void);
static const char *ext = "ext_background_effect_manager_v1",
                  *kde = "org_kde_kwin_blur_manager";
uint32_t wl_proxy_get_version(struct wl_proxy *p) {
  assert(p == OBJ(3) || p == OBJ(4));
  return 4;
}
void wl_proxy_destroy(struct wl_proxy *p) {
  assert(p == OBJ(2));
  destroyed++;
}
int wl_proxy_add_listener(struct wl_proxy *p, void (**cb)(void), void *data) {
  assert(p == OBJ(1) && data == &b);
  listener = cb;
  return listener_error;
}
struct wl_proxy *wl_proxy_marshal_flags(struct wl_proxy *p, uint32_t op,
                                        const struct wl_interface *iface,
                                        uint32_t ver, uint32_t flags, ...) {
  va_list a;
  va_start(a, flags);
  struct wl_proxy *result = NULL;
  calls++;
  assert(ver == ((p == OBJ(3) || p == OBJ(4)) ? 4 : 1));
  if (p == OBJ(9)) {
    int id = va_arg(a, int);
    const char *name = va_arg(a, const char *);
    assert(!op && !flags && iface && iface->version == 1 &&
           iface->method_count == 2);
    assert(!strcmp(name, iface->name) && !strcmp(name, id == 11 ? ext : kde));
    assert(va_arg(a, int) == 1 && !va_arg(a, void *));
    result = id == 11 ? OBJ(1) : OBJ(2);
  } else if (p == OBJ(3)) {
    assert(op == 1 && iface == &wl_region_interface && !flags &&
           !va_arg(a, void *));
    result = region_error ? NULL : OBJ(4);
  } else if (p == OBJ(4)) {
    if (op == 1) {
      assert(!flags && !va_arg(a, int) && !va_arg(a, int));
      assert(va_arg(a, int) == 800 && va_arg(a, int) == 600);
    } else
      assert(!op && flags == 1);
  } else if (iface) {
    assert(p == OBJ(1) || p == OBJ(2));
    assert(op == (p == OBJ(1)) && !flags);
    assert(!strcmp(iface->name, op ? "ext_background_effect_surface_v1"
                                   : "org_kde_kwin_blur"));
    assert(!strcmp(iface->methods[1].signature, "?o"));
    assert(!va_arg(a, void *) && va_arg(a, void *) == OBJ(5));
    result = create_error ? NULL : OBJ(6);
  } else if (p == OBJ(1)) {
    assert(!op && flags == 1);
  } else if (p == OBJ(2)) {
    assert(op == 1 && !flags && va_arg(a, void *) == OBJ(5));
    unsets++;
  } else {
    assert(p == OBJ(6));
    if (flags) {
      assert(op == 0 || op == 2);
      releases++;
    } else if (op == 1)
      assert(va_arg(a, void *) == OBJ(4));
    else {
      assert(!op);
      commits++;
    }
  }
  va_end(a);
  return result;
}
static int apply(int on) {
  return aui_wl_apply(&b, (void *)OBJ(3), (void *)OBJ(5), 800, 600, on);
}
int main(void) {
  struct wl_registry *registry = (void *)OBJ(9);
  assert(!aui_wl_available(NULL) && !apply(1));
  aui_wl_global(&b, registry, 12, kde, 1);
  assert(aui_wl_available(&b) == 2);
  assert(apply(1) && commits == 1);
  int n = calls;
  assert(apply(1) && calls == n);
  listener_error = 1;
  aui_wl_global(&b, registry, 11, ext, 1);
  assert(!b.ext);
  listener_error = 0;
  aui_wl_global(&b, registry, 11, ext, 1);
  assert(listener && b.ext);
  ((void (*)(void *, struct wl_proxy *, uint32_t))*listener)(&b, b.ext, 1);
  assert(aui_wl_available(&b) == 1 && apply(1) && unsets == 1 && releases == 1);
  aui_wl_capabilities(&b, b.ext, 0);
  assert(!b.effect && releases == 2);
  create_error = 1;
  assert(!apply(1) && !b.effect);
  create_error = 0;
  region_error = 1;
  assert(!apply(1));
  region_error = 0;
  assert(apply(1) && !apply(0) && !b.effect);
  aui_wl_dispose(&b);
  aui_wl_dispose(&b);
  assert(!b.ext && !b.kde && destroyed == 1);
  puts("Wayland ABI: KDE, EXT, handoff, failure, cache and cleanup OK (mock)");
}
