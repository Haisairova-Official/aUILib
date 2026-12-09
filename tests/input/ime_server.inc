/* Included by the private compositor only. Distinguish client commit requests
 * from server done serials. Barriers use the same Wayland stream as IME. */
#include "text-input-unstable-v3.h"
static void bind_global(Client *, void *, uint32_t, uint32_t);
static struct wl_global *ime_manager;
static int ime_rebind, removed, reentered, external_change;
static R *input;
static void publish_input_manager(void) {
    ime_manager = wl_global_create(display, &zwp_text_input_manager_v3_interface, 1,
                                   (void *)&zwp_text_input_manager_v3_interface, bind_global);
    assert(ime_manager);
}
static int commits, enabled, disabled, rectangle, surrounding, password, matched;

static void preedit(const char *text, int begin, int end, uint32_t serial) {
    zwp_text_input_v3_send_preedit_string(input, text, begin, end);
    zwp_text_input_v3_send_done(input, serial);
}

static void check_context(const char *text, int caret, int anchor) {
    size_t n = strlen(text);
    assert(n <= 4000 && caret >= 0 && anchor >= 0 && (size_t)caret <= n && (size_t)anchor <= n);
    switch (commits + 1) {
    case 1:
        assert(!strcmp(text, removed ? "新" : "你🙂好") && caret == 3 && anchor == 3);
        break;
    case 2:
        assert(matched && !strcmp(text, "中文🙂好") && caret == 10 && anchor == 10);
        break;
    case 3:
        /* The client may choose how to balance the UTF-8 slice on either side
           of the selection, but must retain the complete selected glyph. */
        assert(n % 3 == 0 && caret % 3 == 0 && anchor == caret + 3);
        assert(!memcmp(text + caret, "中", 3));
        for (int i = 0; i < (int)n; i += 3)
            if (i != caret) assert(!memcmp(text + i, "文", 3));
        break;
    case 5:
    case 6:
        assert(!*text && !caret && !anchor);
        break;
    default:
        abort();
    }
    surrounding++;
}

static void ime_commit(void) {
    assert(presented); /* The compositor has sent enter. */
    switch (++commits) {
    case 1:
        assert(enabled == 1 && !disabled && rectangle && surrounding == 1);
        if (ime_rebind) {
            assert(external_change == (removed == 1));
            preedit(removed ? "new" : "old", 3, 3, 1);
            break;
        }
        zwp_text_input_v3_send_delete_surrounding_text(input, 3, 4);
        zwp_text_input_v3_send_commit_string(input, "中文🙂");
        preedit("nǐ", 1, 3, 0);
        break;
    case 2:
        assert(matched && !enabled && !disabled && surrounding == 1);
        preedit(NULL, -1, -1, 2);
        break;
    case 3:
        assert(!enabled && !disabled && surrounding == 1);
        preedit("pin", -1, -1, 3);
        break;
    case 4:
        assert(disabled == 1 && !enabled && !surrounding);
        break;
    case 5:
        assert(enabled == 1 && !disabled && rectangle && password);
        /* A delayed commit for the previous editor arrives after the new
           control was enabled. Neither the deletion nor its strings belong
           to the password field, even though the object is the same. */
        zwp_text_input_v3_send_delete_surrounding_text(input, 3, 0);
        zwp_text_input_v3_send_commit_string(input, "迟到的中文");
        preedit("jiu", 3, 3, 3);
        preedit("mi", 2, 2, 5);
        zwp_text_input_v3_send_leave(input, surface);
        zwp_text_input_v3_send_enter(input, surface);
        break;
    case 6:
        assert(enabled == 1 && !disabled && rectangle && password);
        zwp_text_input_v3_send_commit_string(input, "失焦前的提交");
        preedit("stale", 5, 5, 5);
        preedit("shi", 3, 3, 6);
        break;
    case 7:
        assert(disabled == 1 && !enabled && !surrounding);
        stage = 5;
        xdg_toplevel_send_close(top);
        break;
    default:
        abort();
    }
    enabled = disabled = rectangle = surrounding = password = 0;
}

static int ime_dispatch(Client *client, R *r, const char *klass,
                        const char *method, union wl_argument *a) {
    if (!strcmp(klass, "zwp_text_input_manager_v3") && !strcmp(method, "get_text_input")) {
        assert(!input && (R *)a[1].o == seats[0].seat);
        input = make(client, &zwp_text_input_v3_interface, 1, a[0].n);
        if (removed) {
            assert(removed == 1 && !reentered);
            zwp_text_input_v3_send_enter(input, surface);
            wl_pointer_send_enter(seats[0].pointer, 650, surface, 0, 0);
        }
        return 1;
    }
    if (ime_rebind && !strcmp(klass, "xdg_toplevel")) {
        if (!strcmp(method, "set_maximized")) {
            assert(input && commits == 1 && removed < 2);
            wl_global_remove(ime_manager);
            removed++;
            input = NULL;
            commits = 0;
            return 1;
        }
        if (!strcmp(method, "unset_maximized")) {
            assert(!input && removed == 1);
            publish_input_manager();
            return 1;
        }
        if (!strcmp(method, "set_minimized")) {
            if (removed == 1) {
                /* The new enter was processed but the app has not requested
                   focus yet. Any IME request before this barrier is stale. */
                assert(input && !reentered && !commits);
                reentered = 1;
                wl_pointer_send_motion(seats[0].pointer, 651, 0, 0);
            } else {
                assert(removed == 2 && !input);
                stage = 5;
                xdg_toplevel_send_close(top);
            }
            return 1;
        }
    }
    if (!strcmp(klass, "xdg_toplevel") && !strcmp(method, "set_maximized")) {
        assert(commits == 1 && !matched && !enabled && !disabled && !surrounding && !rectangle);
        matched = 1;
        preedit("nihao", 5, 5, 1);
        return 1;
    }
    if (r != input) return 0;
    assert(!removed || reentered);
    assert(presented);
    if (!strcmp(method, "enable")) {
        assert(!surrounding && !rectangle && !disabled);
        enabled++;
    } else if (!strcmp(method, "disable")) {
        assert(!surrounding && !rectangle && !enabled);
        disabled++;
    } else if (!strcmp(method, "set_surrounding_text")) {
        check_context(a[0].s, a[1].i, a[2].i);
    } else if (!strcmp(method, "set_content_type")) {
        unsigned hidden = ZWP_TEXT_INPUT_V3_CONTENT_HINT_HIDDEN_TEXT |
                          ZWP_TEXT_INPUT_V3_CONTENT_HINT_SENSITIVE_DATA;
        password = (a[0].u & hidden) == hidden && a[1].u == ZWP_TEXT_INPUT_V3_CONTENT_PURPOSE_PASSWORD;
        assert(password == (commits == 4 || commits == 5));
    } else if (!strcmp(method, "set_cursor_rectangle")) {
        assert(a[0].i == 40 && a[1].i == 20 && a[2].i == 4 && a[3].i == 16);
        rectangle++;
    } else if (!strcmp(method, "set_text_change_cause")) {
        assert(a[0].u <= 1);
        if (ime_rebind) {
            assert(removed == 1 && reentered && a[0].u == 1);
            external_change++;
        }
    } else if (!strcmp(method, "commit")) {
        ime_commit();
    } else return 0;
    return 1;
}
