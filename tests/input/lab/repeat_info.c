/* Independent libwayland-client reference. No aUILib declarations or symbols.
 */
#include <assert.h>
#include <stdio.h>
#include <string.h>
#include <unistd.h>
#include <wayland-client.h>
static struct wl_seat *seat;
static struct wl_keyboard *keyboard;
static int seen;

static void repeat_info(void *data, struct wl_keyboard *k, int32_t rate,
                        int32_t delay) {
  (void)data;
  (void)k;
  printf("%d %d\n", rate, delay);
  seen++;
}
static void keymap(void *data, struct wl_keyboard *k, uint32_t format, int fd,
                   uint32_t size) {
  (void)data;
  (void)k;
  (void)format;
  (void)size;
  close(fd);
}
static const struct wl_keyboard_listener listener = {
    .keymap = keymap, .repeat_info = repeat_info};
static void capabilities(void *data, struct wl_seat *s, uint32_t flags) {
  (void)data;
  if (!keyboard && (flags & WL_SEAT_CAPABILITY_KEYBOARD)) {
    keyboard = wl_seat_get_keyboard(s);
    assert(!wl_keyboard_add_listener(keyboard, &listener, NULL));
  }
}
static void name(void *data, struct wl_seat *s, const char *n) {
  (void)data;
  (void)s;
  (void)n;
}
static const struct wl_seat_listener seats = {.capabilities = capabilities,
                                              .name = name};
static void global(void *data, struct wl_registry *r, uint32_t id,
                   const char *type, uint32_t version) {
  (void)data;
  if (!seat && !strcmp(type, "wl_seat") && version >= 4) {
    seat = wl_registry_bind(r, id, &wl_seat_interface, 4);
    assert(!wl_seat_add_listener(seat, &seats, NULL));
  }
}
static const struct wl_registry_listener registry_listener = {.global = global};
int main(void) {
  struct wl_display *d = wl_display_connect(NULL);
  assert(d);
  struct wl_registry *registry = wl_display_get_registry(d);
  assert(!wl_registry_add_listener(registry, &registry_listener, NULL));
  for (int i = 0; i < 3; ++i)
    assert(wl_display_roundtrip(d) >= 0);
  assert(seen);
  wl_keyboard_release(keyboard);
  wl_seat_destroy(seat);
  wl_registry_destroy(registry);
  wl_display_disconnect(d);
  return 0;
}
