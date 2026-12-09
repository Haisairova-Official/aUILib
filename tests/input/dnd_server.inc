/* Private compositor peer for COPY-only drag and drop. A request on the
 * xdg_toplevel serves as a deterministic barrier on the same protocol stream. */
#include "dnd_cases.h"
#include <fcntl.h>
static const char drag_uri[] = "text/uri-list";
static const char drag_utf[] = "text/plain;charset=utf-8";
static const char drag_plain[] = "text/plain";
static R *drag_device, *drag_offer, *drag_source;
static int drag_case, drag_accepts, drag_actions, drag_reads, drag_finish, drag_write_fd = -1;
static int drag_types, drag_started, drag_can_destroy;
static uint32_t drag_serial;
static const char *chosen;
static struct wl_event_source *large_watch;
static size_t left;

static void drag_start_fixture(void) {
    assert(drag_device && seats[0].pointer);
    wl_pointer_send_enter(seats[0].pointer, 199, surface, 0, 0);
    wl_pointer_send_button(seats[0].pointer, 201, 1, 0x110, WL_POINTER_BUTTON_STATE_PRESSED);
    wl_pointer_send_button(seats[0].pointer, 202, 2, 0x110, WL_POINTER_BUTTON_STATE_RELEASED);
}
static void drag_marker(void) {
    wl_pointer_send_motion(seats[0].pointer, 3, wl_fixed_from_int(32), wl_fixed_from_int(36));
}
static void drag_destroyed(R *r) {
    if (r == drag_offer) {
        assert(drag_write_fd < 0 && !large_watch && !left);
        assert(drag_finish == (drag_version == 3 && drag_reads && drag_case < DRAG_INVALID));
        drag_offer = NULL;
    } else if (r == drag_source) {
        assert(drag_can_destroy);
        drag_source = NULL;
    } else abort();
}

static void drag_next(void) {
    assert(!drag_offer && !drag_source && drag_write_fd < 0);
    if (drag_case >= DRAG_DISABLED && drag_case <= DRAG_REVOKE) {
        assert(drag_accepts == 1);
        assert(drag_reads == (drag_case >= DRAG_FILES && drag_case <= DRAG_LARGE));
    }
    drag_accepts = drag_actions = drag_reads = drag_finish = 0;
    drag_types = drag_started = drag_can_destroy = 0;
    drag_case++;
    if (drag_version == 1 && drag_case == DRAG_REVOKE) drag_case++;
    if (drag_case == DRAG_SOURCE_CANCEL || drag_case == DRAG_SOURCE_COPY) {
        drag_serial = drag_case == DRAG_SOURCE_CANCEL ? 301 : 303;
        wl_pointer_send_button(seats[0].pointer, drag_serial, 4, 0x110, WL_POINTER_BUTTON_STATE_PRESSED);
        return;
    }
    Client *c = wl_resource_get_client(drag_device);
    drag_offer = make(c, &wl_data_offer_interface, drag_version, 0);
    wl_resource_set_destructor(drag_offer, drag_destroyed);
    wl_data_device_send_data_offer(drag_device, drag_offer);
    if (drag_case == DRAG_IMAGE) {
        wl_data_offer_send_offer(drag_offer, "image/png");
    } else {
        wl_data_offer_send_offer(drag_offer, drag_plain);
        if (drag_case != DRAG_PLAIN) wl_data_offer_send_offer(drag_offer, drag_utf);
        if (drag_case == DRAG_FILES) wl_data_offer_send_offer(drag_offer, drag_uri);
    }
    if (drag_version == 3) wl_data_offer_send_source_actions(drag_offer, 1);
    chosen = drag_case <= DRAG_IMAGE ? NULL : drag_case == DRAG_FILES ? drag_uri :
             drag_case == DRAG_PLAIN ? drag_plain : drag_utf;
    drag_serial = 210 + drag_case;
    wl_data_device_send_enter(drag_device, drag_serial, surface,
                              wl_fixed_from_int(4), wl_fixed_from_int(8), drag_offer);
}
static void drag_accept(uint32_t serial, const char *mime) {
    assert(serial == drag_serial && !drag_accepts++);
    if (!chosen) {
        assert(!mime);
        wl_data_device_send_leave(drag_device);
        drag_marker();
        return;
    }
    assert(mime && !strcmp(mime, chosen));
    if (drag_version == 3) {
        assert(drag_actions == 1);
        wl_data_offer_send_action(drag_offer, 1);
        if (drag_case == DRAG_REVOKE) wl_data_offer_send_action(drag_offer, 0);
    }
    wl_data_device_send_motion(drag_device, 9, wl_fixed_from_int(12), wl_fixed_from_int(16));
    if (drag_case == DRAG_LEAVE) {
        wl_data_device_send_leave(drag_device);
        drag_marker();
    } else {
        wl_data_device_send_drop(drag_device);
        /* Some peers send leave before the fd has finished streaming. */
        wl_data_device_send_leave(drag_device);
    }
}

static int feed_large(int fd, uint32_t mask, void *data) {
    (void)mask;
    (void)data;
    char bytes[16384];
    memset(bytes, 'a', sizeof bytes);
    ssize_t n = write(fd, bytes, left < sizeof bytes ? left : sizeof bytes);
    if (n < 0 && (errno == EINTR || errno == EAGAIN)) return 0;
    assert(n > 0);
    left -= (size_t)n;
    if (!left) {
        wl_event_source_remove(large_watch);
        large_watch = NULL;
        close(fd);
    }
    return 0;
}

static void drag_receive(const char *mime, int fd) {
    assert(chosen && !strcmp(mime, chosen) && drag_accepts == 1 && !drag_reads++);
    if (drag_case == DRAG_REMOVED) {
        abandoned_fd = fd;
        wl_global_remove(clip_manager);
        return;
    }
    if (drag_case == DRAG_LARGE) {
        left = 1048577;
        assert(!fcntl(fd, F_SETFL, O_NONBLOCK));
        large_watch = wl_event_loop_add_fd(wl_display_get_event_loop(display), fd,
                                           WL_EVENT_WRITABLE, feed_large, NULL);
        assert(large_watch);
        return;
    }
    assert(drag_case >= DRAG_FILES && drag_case <= DRAG_INVALID);
    /* Leave the write end open. The peer must not finish before EOF. */
    drag_write_fd = fd;
    const char *first = drag_case == DRAG_FILES ? URI_LIST : drag_case == DRAG_PLAIN ?
                        PLAIN_TEXT : drag_case == DRAG_INVALID ? "\xf0\x9f" : UTF8_TEXT;
    size_t size = strlen(first);
    assert(write(fd, first, size) == (ssize_t)size);
    drag_marker();
}
static void drag_eof(void) {
    assert(drag_offer && drag_write_fd >= 0 && !drag_finish);
    close(drag_write_fd);
    drag_write_fd = -1;
}

/* Observe source output on the compositor loop, without blocking dispatch. */
static char drag_data[256];
static size_t drag_length;
static struct wl_event_source *drag_watch;
static int drag_read_source(int fd, uint32_t mask, void *unused) {
    (void)mask;
    (void)unused;
    assert(drag_source && drag_length < sizeof(drag_data));
    ssize_t n = read(fd, drag_data + drag_length, sizeof(drag_data) - drag_length);
    assert(n >= 0);
    if (n) {
        drag_length += (size_t)n;
        return 0;
    }
    assert(drag_length == strlen(URI_LIST) && !memcmp(drag_data, URI_LIST, drag_length));
    close(fd);
    wl_event_source_remove(drag_watch);
    drag_watch = NULL;
    drag_can_destroy = 1;
    wl_data_source_send_dnd_finished(drag_source);
    return 0;
}
static void drag_out(union wl_argument *a) {
    assert((R *)a[0].o == drag_source && (R *)a[1].o == surface && !a[2].o);
    assert(a[3].u == drag_serial && !drag_started++);
    assert(drag_actions == (drag_version == 3));
    assert(drag_types == (drag_case == DRAG_SOURCE_CANCEL ? 3 : 4));
    wl_pointer_send_button(seats[0].pointer, drag_serial + 1, 7, 0x110, WL_POINTER_BUTTON_STATE_RELEASED);
    if (drag_case == DRAG_SOURCE_CANCEL) {
        drag_can_destroy = 1;
        wl_data_source_send_cancelled(drag_source);
        return;
    }
    assert(drag_version == 3 && drag_case == DRAG_SOURCE_COPY);
    wl_data_source_send_action(drag_source, 1);
    wl_data_source_send_dnd_drop_performed(drag_source);
    int p[2];
    assert(!pipe(p));
    drag_watch = wl_event_loop_add_fd(wl_display_get_event_loop(display), p[0],
                                      WL_EVENT_READABLE, drag_read_source, NULL);
    assert(drag_watch);
    wl_data_source_send_send(drag_source, drag_uri, p[1]);
    close(p[1]);
}

static int drag_dispatch(Client *c, R *r, const char *klass, const char *method, union wl_argument *a) {
#define DND_IS(C,M) (!strcmp(klass, #C) && !strcmp(method, #M))
    if (DND_IS(wl_data_device_manager, get_data_device)) {
        assert(!drag_device && (R *)a[1].o == seats[0].seat);
        assert(wl_resource_get_version(r) == drag_version);
        drag_device = make(c, &wl_data_device_interface, drag_version, a[0].n);
    } else if (DND_IS(xdg_toplevel, set_maximized)) {
        drag_next();
    } else if (DND_IS(xdg_toplevel, unset_maximized)) {
        drag_eof();
    } else if (DND_IS(wl_data_offer, set_actions)) {
        assert(r == drag_offer && drag_version == 3 && !drag_actions++);
        if (chosen) assert(a[0].u == 1 && a[1].u == 1);
    } else if (DND_IS(wl_data_offer, accept)) {
        assert(r == drag_offer);
        drag_accept(a[0].u, a[1].s);
    } else if (DND_IS(wl_data_offer, receive)) {
        assert(r == drag_offer);
        drag_receive(a[0].s, a[1].h);
    } else if (DND_IS(wl_data_offer, finish)) {
        assert(r == drag_offer && drag_version == 3 && drag_write_fd < 0);
        assert(drag_reads && drag_case < DRAG_INVALID && !drag_finish++);
    } else if (DND_IS(wl_data_device_manager, create_data_source)) {
        assert(!drag_source && drag_case >= DRAG_SOURCE_CANCEL);
        drag_source = make(c, &wl_data_source_interface, drag_version, a[0].n);
        wl_resource_set_destructor(drag_source, drag_destroyed);
    } else if (DND_IS(wl_data_source, offer)) {
        assert(r == drag_source && !drag_started);
        if (!strcmp(a[0].s, drag_utf)) drag_types |= 1;
        else if (!strcmp(a[0].s, drag_plain)) drag_types |= 2;
        else if (!strcmp(a[0].s, drag_uri)) drag_types |= 4;
        else abort();
    } else if (DND_IS(wl_data_source, set_actions)) {
        assert(r == drag_source && !drag_started && !drag_actions++);
        assert(drag_version == 3 && a[0].u == 1);
    } else if (DND_IS(wl_data_device, start_drag)) {
        drag_out(a);
    } else if (DND_IS(xdg_toplevel, set_minimized)) {
        assert(!drag_offer && !drag_source && !drag_watch);
        if (drag_case != DRAG_REMOVED) {
            assert(drag_case == (drag_version == 3 ? DRAG_SOURCE_COPY : DRAG_SOURCE_CANCEL));
            drag_case = DRAG_SOURCE_COPY;
            drag_next();
            return 1;
        }
        assert(abandoned_fd >= 0 && drag_reads == 1);
        struct pollfd p = {abandoned_fd, POLLOUT, 0};
        assert(poll(&p, 1, 0) == 1 && (p.revents & (POLLERR | POLLHUP)));
        close(abandoned_fd);
        abandoned_fd = -1;
        stage = 5;
        xdg_toplevel_send_close(top);
    } else return 0;
    return 1;
#undef DND_IS
}
