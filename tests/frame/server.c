/* A private Wayland compositor with explicit commit barriers. */
#include <assert.h>
#include <signal.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <wayland-server.h>
#include "xdg-shell.h"
#include "viewporter.h"
#include "fractional-scale-v1.h"

typedef struct wl_resource R;
typedef struct wl_client C;
static struct wl_display *display;
static R *surface, *shell, *top, *fraction, *buffer, *callback, *slots[2];
static int modern, fd, configured, acked, phase, damage, frames, done;
static R *make(C *, const struct wl_interface *, int, uint32_t);

static void frame_done(uint32_t time) {
    assert(callback);
    wl_callback_send_done(callback, time);
    wl_resource_destroy(callback);
    callback = NULL;
}

static void commit(void) {
    if (!configured) {
        assert(!buffer && !callback && fraction && shell && top);
        struct wl_array states = {0};
        wp_fractional_scale_v1_send_preferred_scale(fraction, 180);
        xdg_toplevel_send_configure(top, 96, 64, &states);
        xdg_surface_send_configure(shell, 17);
        configured = 1;
        return;
    }
    ++phase;
    static const int order[] = {0,0,1,1,0,1,0};
    int partial = modern && (phase == 2 || phase == 4);
    assert(acked && phase <= 6 && buffer && damage == 1 + partial);
    assert(frames == phase - (phase >= 3) && callback);
    struct wl_shm_buffer *shm = wl_shm_buffer_get(buffer);
    assert(shm && wl_shm_buffer_get_width(shm) == 144 && wl_shm_buffer_get_height(shm) == 96);
    if (phase <= 2) slots[phase-1] = buffer;
    assert(buffer == slots[order[phase]] && slots[0] != slots[1]);
    wl_shm_buffer_begin_access(shm);
    uint32_t *pixels = wl_shm_buffer_get_data(shm);
    assert(pixels[74 * (wl_shm_buffer_get_stride(shm) / 4) + 110] == 0xff000000u + phase);
    wl_shm_buffer_end_access(shm);
    if (phase == 1) {
        frame_done(0xfffffff0u);              /* still holding buffer 0 */
    } else if (phase == 2) {
        wl_buffer_send_release(slots[1]);     /* callback 2 is still held */
    } else if (phase == 3) {
        frame_done(7);
        wl_buffer_send_release(slots[0]);
    } else if (phase == 4 || phase == 5) {
        if (phase == 4) wl_buffer_send_release(slots[1]);
        wl_buffer_send_release(buffer);
        /* Both a dropped queued FRAME and a FRAME arriving at a full ring
         * must survive the input reset, with exactly one completion. */
        if (phase == 4) frame_done(41);
        for (int i = 0; i < 127; ++i)
            xdg_surface_send_configure(shell, 1000*phase + i);
        if (phase == 5) frame_done(42);
    } else {
        xdg_toplevel_send_close(top);         /* leave callback 6 outstanding */
    }
    buffer = NULL;
    damage = 0;
    wl_display_flush_clients(display);
    char mark = '0' + phase;
    assert(write(fd, &mark, 1) == 1);
}

static int dispatch(const void *impl, void *target, uint32_t opcode,
                    const struct wl_message *msg, union wl_argument *a) {
    (void)impl;
    (void)opcode;
    R *r = target;
    C *c = wl_resource_get_client(r);
    int v = wl_resource_get_version(r);
    const char *klass = wl_resource_get_class(r), *method = msg->name;
#define IS(cls, name) (!strcmp(klass, #cls) && !strcmp(method, #name))
    if (!strcmp(method, "destroy")) wl_resource_destroy(r);
    else if (IS(wl_compositor, create_surface)) surface = make(c, &wl_surface_interface, v, a[0].n);
    else if (IS(xdg_wm_base, get_xdg_surface)) {
        assert(surface == (R *)a[1].o);
        shell = make(c, &xdg_surface_interface, 1, a[0].n);
    } else if (IS(xdg_surface, get_toplevel)) top = make(c, &xdg_toplevel_interface, 1, a[0].n);
    else if (IS(xdg_surface, ack_configure)) {
        assert(configured && (a[0].u == 17 || a[0].u >= 4000));
        acked = 1;
    } else if (IS(wp_viewporter, get_viewport)) {
        assert(surface == (R *)a[1].o);
        make(c, &wp_viewport_interface, 1, a[0].n);
    } else if (IS(wp_fractional_scale_manager_v1, get_fractional_scale)) {
        assert(surface == (R *)a[1].o);
        fraction = make(c, &wp_fractional_scale_v1_interface, 1, a[0].n);
    } else if (IS(wp_viewport, set_destination)) {
        assert(a[0].i == 96 && a[1].i == 64);
    } else if (IS(wl_surface, frame)) {
        assert(!callback);
        callback = make(c, &wl_callback_interface, 1, a[0].n);
        ++frames;
    } else if (IS(wl_surface, damage_buffer)) {
        assert(modern && v == 4 && !damage);
        assert(a[0].i == 110 && a[1].i == 74 && a[2].i == 34 && a[3].i == 22);
        damage = 2;
    } else if (IS(wl_surface, damage)) {
        assert(!damage && !a[0].i && !a[1].i && a[2].i == 96 && a[3].i == 64);
        damage = 1;
    } else if (IS(wl_surface, attach)) buffer = (R *)a[0].o;
    else if (IS(wl_surface, commit)) commit();
    else assert(IS(xdg_toplevel, set_title) || IS(xdg_toplevel, set_app_id));
    return 0;
}

static R *make(C *c, const struct wl_interface *iface, int version, uint32_t id) {
    R *r = wl_resource_create(c, iface, version, id);
    assert(r);
    wl_resource_set_dispatcher(r, dispatch, NULL, NULL, NULL);
    return r;
}

static void bind_global(C *c, void *data, uint32_t version, uint32_t id) {
    assert(version == (modern && data == &wl_compositor_interface ? 4u : 1u));
    make(c, data, version, id);
}

static int control(int socket, uint32_t mask, void *data) {
    (void)mask;
    (void)data;
    char mark;
    if (read(socket, &mark, 1) == 1) {
        assert(mark == 'D' && phase == 6 && frames == 5);
        done = 1;
        assert(write(socket, &mark, 1) == 1);
    }
    wl_display_terminate(display);
    return 0;
}

int main(int argc, char **argv) {
    assert(argc == 4);
    signal(SIGPIPE, SIG_IGN);
    fd = atoi(argv[2]);
    modern = !strncmp(argv[3], "v4", 2);
    display = wl_display_create();
    assert(display && !wl_display_init_shm(display));
    const struct wl_interface *globals[] = {&wl_compositor_interface, &xdg_wm_base_interface,
        &wp_viewporter_interface, &wp_fractional_scale_manager_v1_interface};
    for (int i = 0; i < 4; ++i)
        assert(wl_global_create(display, globals[i], i ? 1 : (modern ? 5 : 3),
                                (void *)globals[i], bind_global));
    assert(wl_client_create(display, atoi(argv[1])));
    struct wl_event_source *source = wl_event_loop_add_fd(wl_display_get_event_loop(display), fd,
                                                          WL_EVENT_READABLE, control, NULL);
    assert(source);
    wl_display_run(display);
    wl_event_source_remove(source);
    wl_display_destroy_clients(display);
    wl_display_destroy(display);
    return !done;
}
