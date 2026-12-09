/* Scripted wl_data_device peer. Every transfer goes through a real fd. */
#include <poll.h>

static const char utf8[] = "text/plain;charset=utf-8";
static const char plain[] = "text/plain";
static struct wl_global *clip_manager;
static R *clip_device, *current_offer, *owner, *pending_source;
static int source_types, num_sets, num_receives, live_offers, cancelled, closed_reader;
static int abandoned_fd = -1;
enum { INITIAL, EXTERNAL, SELF, EMPTY, BULK, CLEARED, CANCEL, IMAGE, TRUNCATED, LOST };
static int clip_phase, regained;

static void clip_destroyed(R *r) {
    if (r == owner) owner = NULL;
    if (r == pending_source) pending_source = NULL;
    if (r == current_offer) current_offer = NULL;
    if (!strcmp(wl_resource_get_class(r), "wl_data_offer")) {
        assert(live_offers > 0);
        live_offers--;
    }
}
static void clip_offer(int kind) {
    clip_phase = kind;
    Client *c = wl_resource_get_client(clip_device);
    R *offer = make(c, &wl_data_offer_interface, wl_resource_get_version(clip_device), 0);
    wl_resource_set_destructor(offer, clip_destroyed);
    current_offer = offer;
    live_offers++;
    wl_data_device_send_data_offer(clip_device, offer);
    if (kind == IMAGE) {
        wl_data_offer_send_offer(offer, "image/png");
    } else {
        if (kind != TRUNCATED) wl_data_offer_send_offer(offer, plain);
        if (kind != EXTERNAL) wl_data_offer_send_offer(offer, utf8);
    }
    wl_data_device_send_selection(clip_device, offer);
}

static void click(uint32_t serial) {
    R *p = seats[0].pointer;
    wl_pointer_send_button(p, serial, 100, 0x110, WL_POINTER_BUTTON_STATE_PRESSED);
    wl_pointer_send_button(p, serial + 1, 101, 0x110, WL_POINTER_BUTTON_STATE_RELEASED);
}

static void clipboard_enter(uint32_t serial) {
    R *kbd = seats[0].keyboard;
    assert(kbd);
    struct wl_array keys;
    wl_array_init(&keys);
    wl_keyboard_send_enter(kbd, serial, surface, &keys);
    wl_keyboard_send_modifiers(kbd, serial + 1, 0, 0, 0, 0);
    wl_array_release(&keys);
}

static void clipboard_start(void) {
    assert(seats[0].pointer && clip_phase == INITIAL);
    if (clipboard) clipboard_enter(97);
    wl_pointer_send_enter(seats[0].pointer, 99, surface, 0, 0);
    click(101);
    if (clipboard) {
        assert(clip_device);
        clip_offer(EXTERNAL);
    }
}

static void clip_receive(R *offer, const char *mime, int fd) {
    assert(offer == current_offer);
    assert(!strcmp(mime, clip_phase == EXTERNAL ? plain : utf8));
    num_receives++;
    switch (clip_phase) {
    case EXTERNAL: {
        const char text[] = "外部🙂";
        assert(write(fd, text, sizeof(text) - 1) == (ssize_t)sizeof(text) - 1);
        break;
    }
    case SELF:
    case EMPTY:
    case BULK:
        assert(owner);
        /* Forward the client's write end back to that same client's source.
           A blocking reader or writer would hang on the large transfer. */
        wl_data_source_send_send(owner, mime, fd);
        break;
    case TRUNCATED:
        /* Simulate a source crashing part way through a UTF-8 code point. */
        assert(write(fd, "\xf0\x9f", 2) == 2);
        break;
    case LOST:
        /* Keep our write end open. Removing the global must cancel the read. */
        abandoned_fd = fd;
        wl_global_remove(clip_manager);
        click(109);
        return;
    default:
        abort();
    }
    close(fd);
}

static void set_selection(R *source, uint32_t serial) {
    assert(serial == (num_sets ? 107u : 101u));
    if (owner) {
        wl_data_source_send_cancelled(owner);
        owner = NULL;
    }
    assert(source == pending_source);
    if (source) assert(source_types == 3);
    owner = source;
    pending_source = NULL;
    source_types = 0;
    switch (++num_sets) {
    case 1:
        assert(source && clip_phase == EXTERNAL && num_receives == 1);
        clip_offer(SELF);
        break;
    case 2:
        assert(source && clip_phase == SELF && num_receives == 2);
        clip_offer(EMPTY);
        break;
    case 3: {
        assert(source && clip_phase == EMPTY && num_receives == 3);
        /* The receiving peer is gone before the client sees this request.
           A SIGPIPE must not kill the UI thread or alter later transfers. */
        int p[2];
        assert(pipe(p) == 0);
        close(p[0]);
        wl_data_source_send_send(source, plain, p[1]);
        close(p[1]);
        closed_reader = 1;
        clip_offer(BULK);
        break;
    }
    case 4:
        assert(!source && clip_phase == BULK && num_receives == 4);
        wl_data_device_send_selection(clip_device, NULL);
        clip_phase = CLEARED;
        break;
    case 5:
        assert(source && clip_phase == CLEARED);
        clip_offer(CANCEL);
        break;
    default:
        abort();
    }
}

static int clipboard_control(char cmd) {
    switch (cmd) {
    case 'L':
        assert(clip_phase == SELF && owner && current_offer && num_receives == 1);
        wl_keyboard_send_leave(seats[0].keyboard, 103, surface);
        return 1;
    case 'N':
        assert(clip_phase == SELF && regained && num_receives == 2);
        click(107);
        return 1;
    case 'X':
        assert(owner && clip_phase == CANCEL);
        wl_data_source_send_cancelled(owner);
        cancelled = 1;
        clip_offer(IMAGE);
        return 1;
    case 'H':
        assert(clip_phase == TRUNCATED && num_receives == 5);
        clip_offer(LOST);
        return 1;
    default:
        return 0;
    }
}

static int clipboard_dispatch(Client *c, R *r, const char *klass,
                              const char *method, union wl_argument *a) {
#define CLIP_IS(C, M) (!strcmp(klass, #C) && !strcmp(method, #M))
    int v = wl_resource_get_version(r);
    if (CLIP_IS(wl_data_device_manager, get_data_device)) {
        assert(!clip_device && (R *)a[1].o == seats[0].seat);
        clip_device = make(c, &wl_data_device_interface, v, a[0].n);
    } else if (CLIP_IS(wl_data_device_manager, create_data_source)) {
        assert(!pending_source);
        pending_source = make(c, &wl_data_source_interface, v, a[0].n);
        wl_resource_set_destructor(pending_source, clip_destroyed);
    } else if (CLIP_IS(wl_data_source, offer)) {
        assert(pending_source == r);
        if (!strcmp(a[0].s, utf8)) source_types |= 1;
        if (!strcmp(a[0].s, plain)) source_types |= 2;
    } else if (CLIP_IS(wl_data_device, set_selection)) {
        assert(clip_device == r);
        set_selection((R *)a[0].o, a[1].u);
    } else if (CLIP_IS(wl_data_offer, receive)) {
        clip_receive(r, a[0].s, a[1].h);
    } else if (CLIP_IS(xdg_toplevel, unset_maximized)) {
        /* Focus loss retires only the receiving offer, not our copy source.
           A subsequent fresh selection still has to serve the same bytes. */
        assert(!regained && clip_phase == SELF && !current_offer && !live_offers);
        assert(owner && !cancelled && num_sets == 1 && num_receives == 1);
        regained = 1;
        clipboard_enter(104);
        clip_offer(SELF);
    } else if (CLIP_IS(xdg_toplevel, set_minimized)) {
        /* An ordered barrier verifies that cancelled sources have been
           destroyed and no receive was sent for image/png. */
        assert(clip_phase == IMAGE && cancelled && !owner && num_receives == 4);
        clip_offer(TRUNCATED);
    } else if (CLIP_IS(xdg_toplevel, set_maximized)) {
        if (clipboard) {
            assert(clip_phase == LOST && num_sets == 5 && num_receives == 6 && closed_reader);
            assert(abandoned_fd >= 0);
            struct pollfd p = {abandoned_fd, POLLOUT, 0};
            assert(poll(&p, 1, 0) == 1 && (p.revents & (POLLERR | POLLHUP)));
            close(abandoned_fd);
            abandoned_fd = -1;
            assert(!live_offers);
        }
        stage = 5;
        xdg_toplevel_send_close(top);
    } else {
        /* In particular, wl_data_offer.finish is illegal for clipboard
           selection offers. The main dispatcher rejects all other requests. */
        return 0;
    }
    return 1;
#undef CLIP_IS
}
