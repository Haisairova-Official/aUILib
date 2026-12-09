/* Compile with the generated auimanifest.inc. No windows or settings changed. */
#include <stdio.h>
#ifdef AUI_PLATFORM_WAYLAND
#include "aui_wayland.h"
static void added(void *ctx, struct wl_registry *registry, uint32_t id,
                  const char *name, uint32_t version) {
    aui_wl_global(ctx, registry, id, name, version);
}
static void removed(void *ctx, struct wl_registry *registry, uint32_t id) {
    (void)registry;
    aui_wl_remove(ctx, id);
}
static int probe_wayland(void) {
    static const struct wl_registry_listener listener = {added, removed};
    AuiWaylandBlur blur = {0};
    struct wl_display *d = wl_display_connect(NULL);
    if (!d) return 1;
    struct wl_registry *r = wl_display_get_registry(d);
    int failed = !r || wl_registry_add_listener(r, &listener, &blur) < 0 ||
                 wl_display_roundtrip(d) < 0 || wl_display_roundtrip(d) < 0;
    if (!failed) printf("Wayland blur provider = %d (0 none, 1 EXT, 2 KDE)\n",
                        aui_wl_available(&blur));
    aui_wl_dispose(&blur);
    if (r) wl_registry_destroy(r);
    wl_display_disconnect(d);
    return failed;
}
#endif
#ifdef AUI_PLATFORM_X11
#include "aui_x11.h"
static int probe_x11(void) {
    Display *d = XOpenDisplay(NULL);
    if (!d) return 1;
    int screen = DefaultScreen(d);
    printf("X11 ARGB = %d, composited = %d, blur = %d\n",
           aui_x11_argb_visual(d,screen)!=NULL, aui_x11_composited(d,screen),
           aui_x11_blur_available(d,screen));
    XCloseDisplay(d);
    return 0;
}
#endif
#ifdef AUI_PLATFORM_WIN32
#include "aui_win32.h"
#endif
#if !defined(AUI_PLATFORM_WIN32) && !defined(AUI_PLATFORM_WAYLAND) && !defined(AUI_PLATFORM_X11)
#error "Build with a platform and pass -include <output>/auimanifest.inc"
#endif
int main(void) {
    int failed = 0;
#ifdef AUI_PLATFORM_WAYLAND
    failed |= probe_wayland();
#endif
#ifdef AUI_PLATFORM_X11
    failed |= probe_x11();
#endif
#ifdef AUI_PLATFORM_WIN32
    printf("Win32 DWM policy allows blur = %d\n", (int)aui_win32_can_blur());
#endif
    if (failed) fputs("Cannot connect to one or more requested displays.\n", stderr);
    return failed;
}
