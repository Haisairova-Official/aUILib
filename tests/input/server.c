/* Minimal protocol peer for the input tests. Never listens on a named socket. */
#define _GNU_SOURCE
#include <assert.h>
#include <errno.h>
#include <signal.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/mman.h>
#include <unistd.h>
#include <wayland-server.h>
#include <xkbcommon/xkbcommon.h>
#include "xdg-shell.h"
#include "viewporter.h"
#include "fractional-scale-v1.h"

typedef struct wl_resource R;
typedef struct wl_client Client;
typedef struct {
    struct wl_global *global;
    R *seat, *pointer, *keyboard;
} Seat;
static struct wl_display *display;
static Seat seats[2];
static R *surface, *shell, *top, *fraction, *attached;
static int multi, acked, configured, presented, done, stage, dest_w, dest_h;
static int repeat_version, released;
static int active, scaled, ime, ime_missing, clipboard, clipboard_missing, drag_version;

static R *make(Client *, const struct wl_interface *, uint32_t, uint32_t);

#include "ime_server.inc"
#include "clipboard_server.inc"
#include "dnd_server.inc"

/* Generate a deterministic US keymap, independent of the user's layout. */
static void keymap(R *keyboard) {
    struct xkb_context *ctx = xkb_context_new(XKB_CONTEXT_NO_ENVIRONMENT_NAMES);
    assert(ctx);
    struct xkb_rule_names rules = {.layout = "us"};
    struct xkb_keymap *map = xkb_keymap_new_from_names(ctx, &rules, 0);
    assert(map);
    char *data = xkb_keymap_get_as_string(map, XKB_KEYMAP_FORMAT_TEXT_V1);
    assert(data);
    size_t n = strlen(data) + 1;
    int fd = memfd_create("aui-test-keymap", MFD_CLOEXEC);
    assert(fd >= 0 && write(fd, data, n) == (ssize_t)n);
    wl_keyboard_send_keymap(keyboard, WL_KEYBOARD_KEYMAP_FORMAT_XKB_V1, fd, n);
    close(fd);
    free(data);
    xkb_keymap_unref(map);
    xkb_context_unref(ctx);
    if (wl_resource_get_version(keyboard) >= 4 && !presented)
        wl_keyboard_send_repeat_info(keyboard, 25, 300);
}

#include "repeat_server.inc"

static void focus(Seat *s) {
    struct wl_array keys;
    wl_array_init(&keys);
    wl_keyboard_send_enter(s->keyboard, 40, surface, &keys);
    wl_keyboard_send_modifiers(s->keyboard, 41, 0, 0, 0, 0);
    wl_array_release(&keys);
    wl_pointer_send_enter(s->pointer, 42, surface, wl_fixed_from_int(4), wl_fixed_from_int(8));
}

/* Wait for a real frame plus both input devices before sending test input. */
static void maybe_input(void) {
    if (repeat_version || ime || ime_missing || clipboard || clipboard_missing || drag_version) return;
    Seat *s = &seats[active];
    if (!presented || !s->keyboard || !s->pointer) return;
    if (!stage) {
        stage = 1;
        focus(s);
        wl_pointer_send_motion(s->pointer, 5, wl_fixed_from_int(12), wl_fixed_from_int(16));
        wl_pointer_send_button(s->pointer, 43, 6, 0x110, WL_POINTER_BUTTON_STATE_PRESSED);
        wl_pointer_send_button(s->pointer, 44, 7, 0x110, WL_POINTER_BUTTON_STATE_RELEASED);
        wl_pointer_send_axis(s->pointer, 8, WL_POINTER_AXIS_VERTICAL_SCROLL, wl_fixed_from_int(-3));
        wl_keyboard_send_key(s->keyboard, 45, 9, 30, WL_KEYBOARD_KEY_STATE_PRESSED);
        wl_keyboard_send_key(s->keyboard, 46, 10, 30, WL_KEYBOARD_KEY_STATE_RELEASED);
        wl_keyboard_send_leave(s->keyboard, 47, surface);
        wl_pointer_send_leave(s->pointer, 48, surface);
    } else if (stage == 3 && active == 1) {
        stage = 4;
        focus(s);
        wl_keyboard_send_key(s->keyboard, 91, 90, 48, WL_KEYBOARD_KEY_STATE_PRESSED);
        wl_keyboard_send_key(s->keyboard, 92, 91, 48, WL_KEYBOARD_KEY_STATE_RELEASED);
    }
}

static int control(int fd, uint32_t mask, void *unused) {
    (void)mask;
    (void)unused;
    char command;
    if (read(fd, &command, 1) != 1) {
        wl_display_terminate(display);
        return 0;
    }
    Seat *s = &seats[active];
    if (clipboard && clipboard_control(command)) goto acknowledge;
    if (repeat_version && repeat_control(command)) goto acknowledge;
    switch (command) {
    case 'Q':
        assert(stage == 1);
        stage = 2;
        /* 160 motions fit a single 4 KiB Wayland read and exceed the 127-event queue. */
        wl_pointer_send_enter(s->pointer, 50, surface, 0, 0);
        for (int i = 0; i < 160; i++)
            wl_pointer_send_motion(s->pointer, i + 12, wl_fixed_from_int(i), 0);
        break;
    case 'R':
        assert(multi && stage == 2 && !seats[1].seat);
        stage = 3;
        active = 1;
        wl_global_remove(seats[0].global);
        break;
    case 'C':
        if (repeat_version == 4) assert(released == 3);
        assert(stage == (multi ? 4 : 2));
        stage = 5;
        xdg_toplevel_send_close(top);
        break;
    case 'D':
        assert(stage == 5);
        done = 1;
        wl_display_terminate(display);
        break;
    default:
        abort();
    }
acknowledge:
    wl_display_flush_clients(display);
    assert(write(fd, &command, 1) == 1);
    return 0;
}

static void commit(void) {
    if (!configured) {
        assert(!attached && shell && top);
        configured = 1;
        struct wl_array states;
        wl_array_init(&states);
        if (scaled) {
            assert(fraction);
            wp_fractional_scale_v1_send_preferred_scale(fraction, 210);
        }
        xdg_toplevel_send_configure(top, 216, 128, &states);
        xdg_surface_send_configure(shell, 123);
        wl_array_release(&states);
        return;
    }
    assert(acked && attached);
    struct wl_shm_buffer *shm = wl_shm_buffer_get(attached);
    assert(shm && wl_shm_buffer_get_width(shm) == (scaled ? 378 : 216));
    assert(wl_shm_buffer_get_height(shm) == (scaled ? 224 : 128));
    assert(!scaled || (dest_w == 216 && dest_h == 128));
    wl_buffer_send_release(attached);
    attached = NULL;
    presented++;
    if (repeat_version) {
        repeat_start();
    } else if (drag_version) {
        drag_start_fixture();
    } else if (clipboard || clipboard_missing) {
        clipboard_start();
    } else if (ime) {
        assert(input);
        zwp_text_input_v3_send_enter(input, surface);
    } else if (ime_missing) {
        stage = 5;
        xdg_toplevel_send_close(top);
    }
    maybe_input();
}

static int dispatch(const void *impl, void *target, uint32_t opcode,
                    const struct wl_message *msg, union wl_argument *a) {
    (void)impl;
    (void)opcode;
    R *r = target;
    Client *c = wl_resource_get_client(r);
    int v = wl_resource_get_version(r);
    const char *klass = wl_resource_get_class(r);
    const char *method = msg->name;
#define IS(C, M) (!strcmp(klass,#C) && !strcmp(method,#M))
    if (IS(wl_pointer, release)) { assert(v >= 3); released |= 1; }
    if (IS(wl_keyboard, release)) { assert(v >= 3); released |= 2; }
    if (!strcmp(method,"destroy") || !strcmp(method,"release"))
        wl_resource_destroy(r);
    else if (drag_version && drag_dispatch(c, r, klass, method, a)) return 0;
    else if ((clipboard || clipboard_missing) && clipboard_dispatch(c, r, klass, method, a)) return 0;
    else if (ime && ime_dispatch(c, r, klass, method, a)) return 0;
    else if (IS(wl_compositor, create_surface))
        surface = make(c, &wl_surface_interface, v, a[0].n);
    else if (IS(xdg_wm_base, get_xdg_surface)) {
        assert((R *)a[1].o == surface);
        shell = make(c, &xdg_surface_interface, v, a[0].n);
    } else if (IS(xdg_surface, get_toplevel))
        top = make(c, &xdg_toplevel_interface, v, a[0].n);
    else if (IS(xdg_surface, ack_configure)) {
        assert(a[0].u == 123);
        acked = 1;
    } else if (IS(wl_surface, attach))
        attached = (R *)a[0].o;
    else if (IS(wl_surface, commit))
        commit();
    else if (IS(wp_viewporter, get_viewport))
        make(c, &wp_viewport_interface, 1, a[0].n);
    else if (IS(wp_viewport, set_destination)) {
        dest_w = a[0].i;
        dest_h = a[1].i;
    } else if (IS(wp_fractional_scale_manager_v1, get_fractional_scale))
        fraction = make(c, &wp_fractional_scale_v1_interface, 1, a[0].n);
    else if (IS(wl_seat, get_pointer)) {
        Seat *s = wl_resource_get_user_data(r);
        s->pointer = make(c, &wl_pointer_interface, v, a[0].n);
        maybe_input();
    } else if (IS(wl_seat, get_keyboard)) {
        Seat *s = wl_resource_get_user_data(r);
        s->keyboard = make(c, &wl_keyboard_interface, v, a[0].n);
        keymap(s->keyboard);
        maybe_input();
    } else if (IS(wl_surface, damage) || IS(xdg_toplevel, set_title) ||
               IS(xdg_toplevel, set_app_id) || IS(xdg_wm_base, pong)) {
        /* No rendering or desktop integration is needed by the fixture. */
    } else {
        fprintf(stderr, "Unexpected request %s.%s\n", klass, method);
        abort();
    }
    return 0;
}

static R *make(Client *c, const struct wl_interface *iface, uint32_t v, uint32_t id) {
    R *r = wl_resource_create(c, iface, v, id);
    assert(r);
    wl_resource_set_dispatcher(r, dispatch, NULL, NULL, NULL);
    return r;
}
static void bind_seat(Client *c, void *data, uint32_t v, uint32_t id) {
    Seat *s = data;
    assert(s == &seats[active] && !s->seat);
    if (repeat_version) assert(v == (uint32_t)repeat_version);
    s->seat = make(c, &wl_seat_interface, v, id);
    wl_resource_set_user_data(s->seat, s);
    if (v >= 2) wl_seat_send_name(s->seat, active ? "backup" : "primary");
    wl_seat_send_capabilities(s->seat, WL_SEAT_CAPABILITY_POINTER | WL_SEAT_CAPABILITY_KEYBOARD);
}
static void bind_global(Client *c, void *data, uint32_t v, uint32_t id) {
    make(c, data, v, id);
}
static void advertise(const struct wl_interface *iface) {
    assert(wl_global_create(display, iface, 1, (void *)iface, bind_global));
}
int main(int argc, char **argv) {
    assert(argc == 4);
    signal(SIGPIPE, SIG_IGN);
    multi = !strcmp(argv[3], "seats");
    ime_rebind = !strcmp(argv[3], "ime-rebind");
    ime = !strcmp(argv[3], "ime") || ime_rebind;
    ime_missing = !strcmp(argv[3], "ime-missing");
    clipboard = !strcmp(argv[3], "clipboard");
    clipboard_missing = !strcmp(argv[3], "clipboard-missing");
    drag_version = !strcmp(argv[3], "dnd-v3") ? 3 : !strcmp(argv[3], "dnd-v1") ? 1 : 0;
    repeat_version = !strcmp(argv[3], "repeat-v4") ? 4 : !strcmp(argv[3], "repeat-v1") ? 1 : 0;
    scaled = multi || ime || drag_version;
    display = wl_display_create();
    assert(display && !wl_display_init_shm(display));
    advertise(&wl_compositor_interface);
    advertise(&xdg_wm_base_interface);
    if (ime) publish_input_manager();
    if (clipboard || drag_version) {
        clip_manager = wl_global_create(display, &wl_data_device_manager_interface, drag_version ? drag_version : 3,
                                       (void *)&wl_data_device_manager_interface, bind_global);
        assert(clip_manager);
    }
    if (scaled) {
        advertise(&wp_viewporter_interface);
        advertise(&wp_fractional_scale_manager_v1_interface);
    }
    for (int i = 0; i <= multi; i++) {
        int version = ((multi && !i) || repeat_version == 4) ? 9 : 1;
        seats[i].global = wl_global_create(display, &wl_seat_interface, version, &seats[i], bind_seat);
        assert(seats[i].global);
    }
    assert(wl_client_create(display, atoi(argv[1])));
    struct wl_event_loop *loop = wl_display_get_event_loop(display);
    struct wl_event_source *source = wl_event_loop_add_fd(loop, atoi(argv[2]), WL_EVENT_READABLE, control, NULL);
    assert(source);
    wl_display_run(display);
    wl_event_source_remove(source);
    wl_display_destroy_clients(display);
    wl_display_destroy(display);
    return done && presented ? 0 : 1;
}
