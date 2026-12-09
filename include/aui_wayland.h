#ifndef AUILIB_WAYLAND_H
#define AUILIB_WAYLAND_H
/* Native Wayland backdrop adapter, libwayland-client >= 1.20.
 * Zero-initialize one stable instance per wl_surface. Forward registry
 * global/global_remove events, then dispatch the initial capabilities event
 * (a second roundtrip after registry binding). Call apply before committing
 * your translucent surface. Dispose BEFORE destroying the surface.
 * The application owns the event queue, compositor, surface and commits. */
#include <stdint.h>
#include <wayland-client.h>

enum { AUI_WL_NONE = 0, AUI_WL_EXT = 1, AUI_WL_KDE = 2 };
typedef struct {
    struct wl_proxy *ext, *kde, *effect;
    struct wl_surface *surface;
    uint32_t ext_id, kde_id, capabilities;
    int provider, width, height;
} AuiWaylandBlur;

#ifdef __cplusplus
extern "C" {
#endif
void aui_wl_clear(AuiWaylandBlur *b);
void aui_wl_capabilities(void *data, struct wl_proxy *manager, uint32_t flags);
void aui_wl_global(AuiWaylandBlur *b, struct wl_registry *registry,
                   uint32_t id, const char *name, uint32_t version);
void aui_wl_remove(AuiWaylandBlur *b, uint32_t id);
int aui_wl_available(const AuiWaylandBlur *b);
/* Surface-local units, before commit. Returns 1 for an active request. */
int aui_wl_apply(AuiWaylandBlur *b, struct wl_compositor *compositor,
                 struct wl_surface *surface, int w, int h, int enable);
void aui_wl_dispose(AuiWaylandBlur *b);
#ifdef __cplusplus
}
#endif
#endif
