/* One real client connection and several independent roles. */
#include <assert.h>
#include <signal.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <wayland-server.h>
#include "xdg-shell.h"

typedef struct wl_resource Resource;
typedef struct wl_client Client;
typedef struct Window {
    Resource *surface, *xdg, *role, *buffer;
    struct Window *parent;
    int configured, acked, mapped, popup, children;
} Window;
static struct wl_display *display;
static Window windows[128];
static Resource *pointers[128];
static int nwin, nptr, parents, popups, released, done, expect_popup, posmask;
static Resource *make(Client *, const struct wl_interface *, uint32_t, Window *);

static void commit(Window *w) {
    assert(w->role && w->xdg);
    if (!w->configured) {
        assert(!w->buffer && (w == windows || (w->parent && w->parent->mapped)));
        if (w->popup) {
            xdg_popup_send_configure(w->role, 1, 7, 29, 18);
        } else {
            struct wl_array states = {0};
            xdg_toplevel_send_configure(w->role, 0, 0, &states);
        }
        xdg_surface_send_configure(w->xdg, 123);
        w->configured = 1;
        return;
    }
    assert(w->acked && w->buffer);
    struct wl_shm_buffer *b = wl_shm_buffer_get(w->buffer);
    assert(b && wl_shm_buffer_get_width(b) > 0);
    wl_shm_buffer_begin_access(b);
    assert(*(uint32_t *)wl_shm_buffer_get_data(b) == 0xffabcdef);
    wl_shm_buffer_end_access(b);
    wl_buffer_send_release(w->buffer);
    w->buffer = NULL;
    w->mapped = 1;
    if (w == &windows[1]) {
        assert(nptr == 2);
        for (int i = 0; i < nptr; i++) {
            Resource *p = pointers[i];
            wl_pointer_send_enter(p, 42, w->surface, 3 * 256, 4 * 256);
            wl_pointer_send_motion(p, 5, 12 * 256, 16 * 256);
            wl_pointer_send_button(p, 43, 6, 0x110, WL_POINTER_BUTTON_STATE_PRESSED);
            wl_pointer_send_axis(p, 7, WL_POINTER_AXIS_VERTICAL_SCROLL, -3 * 256);
            wl_pointer_send_leave(p, 44, w->surface);
        }
    }
    if (w->popup == 1) xdg_popup_send_popup_done(w->role);
}
static void parent(Window *w, Resource *r) {
    assert(r);
    w->parent = wl_resource_get_user_data(r);
    assert(w->parent && w->parent->mapped && w->parent != w);
    if (w->popup) {
        assert(r == w->parent->xdg);
        if (w->popup == 3) assert(w->parent->popup == 2);
        else assert(w->parent == &windows[1]);
    } else {
        assert(r == w->parent->role && !w->parent->popup);
        assert(w->parent == &windows[parents < 2 ? 0 : 2]);
        ++parents;
    }
    ++w->parent->children;
}
static int dispatch(const void *impl, void *target, uint32_t opcode,
                    const struct wl_message *msg, union wl_argument *a) {
    (void)impl;
    (void)opcode;
    Resource *r = target;
    Client *c = wl_resource_get_client(r);
    Window *w = wl_resource_get_user_data(r);
    const char *klass = wl_resource_get_class(r);
    const char *method = msg->name;
#define IS(C, M) (!strcmp(klass, #C) && !strcmp(method, #M))
    if (!strcmp(method, "destroy")) {
        if (w) {
            if (r == w->role) {
                assert(w->parent && !w->children);
                --w->parent->children;
                w->role = NULL;
            } else if (r == w->xdg) {
                assert(!w->role);
                w->xdg = NULL;
            } else {
                assert(r == w->surface && !w->xdg);
                w->surface = NULL;
                ++released;
            }
        }
        wl_resource_destroy(r);
    } else if (IS(wl_compositor, create_surface)) {
        assert(nwin < 128);
        w = &windows[nwin++];
        w->surface = make(c, &wl_surface_interface, a[0].n, w);
    } else if (IS(xdg_wm_base, get_xdg_surface)) {
        w = wl_resource_get_user_data((Resource *)a[1].o);
        assert(w && !w->xdg && w->surface == (Resource *)a[1].o);
        w->xdg = make(c, &xdg_surface_interface, a[0].n, w);
    } else if (IS(xdg_surface, get_toplevel)) {
        w->role = make(c, &xdg_toplevel_interface, a[0].n, w);
    } else if (IS(xdg_toplevel, set_parent)) {
        parent(w, (Resource *)a[0].o);
    } else if (IS(xdg_wm_base, create_positioner)) {
        assert(expect_popup);
        make(c, &xdg_positioner_interface, a[0].n, NULL);
        posmask = 0;
    } else if (IS(xdg_positioner, set_size)) {
        assert(a[0].i == 30 && a[1].i == 20);
        posmask |= 1;
    } else if (IS(xdg_positioner, set_anchor_rect)) {
        assert(a[0].i == 1 && a[1].i == 2 && a[2].i == 4 && a[3].i == 5);
        posmask |= 2;
    } else if (IS(xdg_positioner, set_anchor)) {
        assert(a[0].u == XDG_POSITIONER_ANCHOR_BOTTOM_LEFT);
        posmask |= 4;
    } else if (IS(xdg_positioner, set_gravity)) {
        assert(a[0].u == XDG_POSITIONER_GRAVITY_BOTTOM_RIGHT);
        posmask |= 8;
    } else if (IS(xdg_positioner, set_constraint_adjustment)) {
        assert(a[0].u == 15);
        posmask |= 16;
    } else if (IS(xdg_surface, get_popup)) {
        assert(posmask == 31 && a[2].o);
        w->popup = ++popups;
        w->role = make(c, &xdg_popup_interface, a[0].n, w);
        parent(w, (Resource *)a[1].o);
    } else if (IS(xdg_surface, ack_configure)) {
        assert(w->configured && a[0].u == 123);
        w->acked = 1;
    } else if (IS(wl_surface, attach)) {
        w->buffer = (Resource *)a[0].o;
    } else if (IS(wl_surface, commit)) {
        commit(w);
    } else if (IS(wl_seat, get_pointer)) {
        assert(nptr < 128);
        pointers[nptr++] = make(c, &wl_pointer_interface, a[0].n, NULL);
    } else if (IS(wl_surface, damage) || IS(xdg_toplevel, set_title) ||
               IS(xdg_toplevel, set_app_id)) {
        /* No display attached. */
    } else {
        fprintf(stderr, "Unexpected request %s.%s\n", klass, method);
        abort();
    }
    return 0;
}
static Resource *make(Client *c, const struct wl_interface *iface, uint32_t id, Window *w) {
    Resource *r = wl_resource_create(c, iface, 1, id);
    assert(r);
    wl_resource_set_dispatcher(r, dispatch, NULL, w, NULL);
    return r;
}
static void bind_global(Client *c, void *data, uint32_t v, uint32_t id) {
    assert(v == 1);
    Resource *r = make(c, data, id, NULL);
    if (data == &wl_seat_interface)
        wl_seat_send_capabilities(r, WL_SEAT_CAPABILITY_POINTER);
}
static int control(int fd, uint32_t mask, void *data) {
    (void)mask;
    (void)data;
    char cmd;
    if (read(fd, &cmd, 1) == 1) {
        assert(cmd == 'D' && parents == 103);
        assert(popups == (expect_popup ? 3 : 0));
        assert(released >= 100 + popups);
        assert(write(fd, &cmd, 1) == 1);
        done = 1;
    }
    wl_display_terminate(display);
    return 0;
}
int main(int argc, char **argv) {
    assert(argc == 4);
    signal(SIGPIPE, SIG_IGN);
    expect_popup = !strncmp(argv[3], "wlpopup-", 8);
    display = wl_display_create();
    assert(display && !wl_display_init_shm(display));
    const struct wl_interface *globals[] = {
        &wl_compositor_interface, &xdg_wm_base_interface, &wl_seat_interface
    };
    for (int i = 0; i < 3; i++)
        assert(wl_global_create(display, globals[i], 1, (void *)globals[i], bind_global));
    assert(wl_client_create(display, atoi(argv[1])));
    struct wl_event_loop *loop = wl_display_get_event_loop(display);
    struct wl_event_source *source = wl_event_loop_add_fd(loop, atoi(argv[2]),
                                                         WL_EVENT_READABLE, control, NULL);
    assert(source);
    wl_display_run(display);
    wl_event_source_remove(source);
    wl_display_destroy_clients(display);
    wl_display_destroy(display);
    return !done;
}
