# Wayland input fixture

Run `python3 tests/input/check.py` from the repository root. It builds separate
wlkeyboard, wlime, wlclipboard, wldnd and wlrepeat configurations. Each C
client links directly to its shared object. `--lib path/to/libaui.so` tests an existing build with the
selected features. Use `--case ime`, for example, to select a single scenario.
Set `WAYLAND_DEBUG=1` for a protocol trace.

Requirements include Python, GCC, pkg-config, wayland-scanner, wayland-protocols,
the Wayland server and client libraries, xkbcommon and the US XKB keymap.
Temporary build products are removed on exit. The server and client are test
binaries only. No generated C enters the library.

The client receives a dedicated anonymous Wayland socket. The server never
registers a display name. A second private socket acts as a barrier so the
client can request the next burst after consuming events from the previous one.
It carries no UI data. The test sends no input to the desktop.

* `v1` advertises only version-1 globals and no scaling protocols. It exercises
  initial configuration, frame presentation, pointer and keyboard events, focus
  loss, overflow of the event queue, recovery and a compositor close request.
* `seats` adds a 175% scale, a primary seat advertising v9 and a fallback
  advertising v1. Removal must invalidate the pointer grab serial and emit a
  new RESET, followed by pointer and keyboard events from the fallback.

* `ime` uses text-input-v3 version 1 and no client-side XKB dependency. The
  server verifies the sequence of enable, update and disable requests, the
  175% cursor rectangle, a mismatched followed by a matching serial, the
  4000-byte UTF-8 limit, password hints and withheld context. The client
  checks a combined delete/commit/preedit batch with Chinese and emoji,
  cancellation, editor changes, late commits from the old field, surface focus
  changes and explicit disable.
* `ime-rebind` removes the input manager, advertises it again and checks
  that the library sends no stale text or enable request before a fresh
  focus call. The new field signals an external change via the protocol.
* `ime-missing` omits the IME global. The same library must report the
  unavailable feature while still rendering, receiving close and exiting.

* `clipboard` exercises wl_data_device on a private v3 manager. It cycles
  external and self-owned UTF-8 and plain text, empty strings and a 192 KiB
  same-client transfer. It verifies that focus loss retires the offer but
  preserves the copy source across re-entry. It checks press serials, cancellation, replacement,
  clearing, a closed reader, truncated UTF-8, non-text offers and manager loss
  during a pending read. The compositor rejects drag-only finish requests on
  clipboard offers. All I/O uses actual Wayland fd passing.
* `clipboard-missing` verifies operation without a data-device manager even
  after receiving a valid pointer press serial.

* `dnd-v1` and `dnd-v3` cover destination refusal, hover and leave, URI
  lists, plain text, UTF-8 preference, invalid bytes, a 1 MiB + 1 byte stream,
  and a manager disappearing during a pending read. They also exercise a
  cancelled outbound source, serial rejection and 175% coordinate conversion.
  Version 3 additionally revokes COPY before drop, refuses premature finish,
  and verifies that a performed source stays alive to serve the target until
  dnd_finished. Version 1 must never receive a version-3 request.

* `repeat-v1` expects no synthetic keys without repeat_info. `repeat-v4`
  advertises seat v9 but requires a v4 binding. It uses real blocking polls,
  updates the delay and rate during a hold, checks rate zero, Shift, changing
  modifiers, Left and Backspace, and stops repeat on release, focus loss,
  keymap replacement, NO_KEYMAP and loss of keyboard capability. Synthetic events must
  have value 2 and serial zero.

The fixture checks the wire protocol and app-visible events. It cannot check
the placement or appearance of a particular input method's candidate popup.

To extend the fixture, add optional XML entries in check.py for server headers
and metadata, advertise the associated globals only in the relevant scenarios,
and drive requests from the native client. Use explicit barriers for ordering
rather than sleeps. Bound waits so a missing callback yields a test failure.
