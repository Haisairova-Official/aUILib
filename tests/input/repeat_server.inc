/* The v4 suite advertises seat v9. Never send any higher-version event on
 * the negotiated v4 objects. Commands are acknowledged only after flush. */
static void key_event(uint32_t key, int pressed) {
    static uint32_t serial = 400;
    ++serial;
    wl_keyboard_send_key(seats[0].keyboard, serial, serial+200, key, pressed);
}
static void repeat_marker(void) {
    wl_pointer_send_motion(seats[0].pointer, 100, wl_fixed_from_int(8), wl_fixed_from_int(12));
}
static void repeat_enter(void) {
    struct wl_array keys;
    wl_array_init(&keys);
    R *kbd = seats[0].keyboard;
    wl_keyboard_send_enter(kbd, 395, surface, &keys);
    wl_keyboard_send_modifiers(kbd, 396, 0, 0, 0, 0);
    wl_array_release(&keys);
}
static void repeat_start(void) {
    assert(seats[0].keyboard && seats[0].pointer && !stage);
    assert(wl_resource_get_version(seats[0].keyboard) == repeat_version);
    stage = 1;
    repeat_enter();
    wl_pointer_send_enter(seats[0].pointer, 397, surface, 0, 0);
}
static int repeat_control(char cmd) {
    R *kbd = seats[0].keyboard;
    if (cmd == 'C' || cmd == 'D') return 0;
    assert(stage == 1);
    if (repeat_version == 1) assert(cmd == 'A' || cmd == 'a');
    switch (cmd) {
    case 'A': /* A very long initial delay, to be shortened while held. */
        if (repeat_version == 4) wl_keyboard_send_repeat_info(kbd, 1, 1500);
        key_event(30, 1);
        break;
    case 'a': key_event(30, 0); break;
    case 'F': wl_keyboard_send_repeat_info(kbd, 1, 40); break;
    case 'T': /* New rate while active, delay does not restart. */
        wl_keyboard_send_repeat_info(kbd, 25, 1500);
        break;
    case 'Z':
        wl_keyboard_send_repeat_info(kbd, 0, 0);
        repeat_marker();
        break;
    case 'E':
        wl_keyboard_send_repeat_info(kbd, 25, 25);
        repeat_marker();
        break;
    case 'S':
        key_event(42, 1); /* Left Shift never repeats. */
        wl_keyboard_send_modifiers(kbd, 425, 1, 0, 0, 0);
        break;
    case 's':
        key_event(42, 0);
        wl_keyboard_send_modifiers(kbd, 426, 0, 0, 0, 0);
        break;
    case 'L': key_event(105, 1); break;
    case 'l': key_event(105, 0); break;
    case 'B': key_event(14, 1); break;
    case 'b': key_event(14, 0); break;
    case 'K': key_event(30, 1); break;
    case 'M':
        /* Modifier changes must affect subsequent generated keysyms. */
        wl_keyboard_send_modifiers(kbd, 427, 1, 0, 0, 0);
        break;
    case 'G':
        keymap(kbd);
        repeat_marker();
        break;
    case 'U': {
        int fd = memfd_create("aui-no-keymap", MFD_CLOEXEC);
        assert(fd >= 0);
        wl_keyboard_send_keymap(kbd, WL_KEYBOARD_KEYMAP_FORMAT_NO_KEYMAP, fd, 0);
        close(fd);
        repeat_marker();
        break;
    }
    case 'O': wl_keyboard_send_leave(kbd, 428, surface); break;
    case 'I':
        repeat_enter();
        repeat_marker();
        break;
    case 'P':
        wl_seat_send_capabilities(seats[0].seat, 0);
        break;
    default: abort();
    }
    if (cmd == 'P' || (repeat_version == 1 && cmd == 'a')) stage = 2;
    return 1;
}
