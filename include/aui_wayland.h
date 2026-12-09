#ifndef AUILIB_WAYLAND_H
#define AUILIB_WAYLAND_H
/* Native Wayland backdrop adapter, libwayland-client >= 1.20.
 * Zero-initialize one stable instance per wl_surface. Forward registry
 * global/global_remove events, then dispatch the initial capabilities event
 * (a second roundtrip after registry binding). Call apply before committing
 * your translucent surface. Dispose BEFORE destroying the surface.
 * The application owns the event queue, compositor, surface and commits. */
#include <stdint.h>
#include <string.h>
#include <wayland-client.h>

enum { AUI_WL_NONE = 0, AUI_WL_EXT = 1, AUI_WL_KDE = 2 };
typedef struct {
    struct wl_proxy *ext, *kde, *effect;
    struct wl_surface *surface;
    uint32_t ext_id, kde_id, capabilities;
    int provider, width, height;
} AuiWaylandBlur;

/* Version 1 wire descriptions. Message index is the protocol opcode.
 * Both set_region requests take a nullable wl_region at opcode 1. */
static const struct wl_interface *aui_wl_region_types[] = {&wl_region_interface};
static const struct wl_message aui_wl_ext_surface_requests[] = {
    {"destroy", "", NULL}, {"set_blur_region", "?o", aui_wl_region_types}
};
static const struct wl_interface aui_wl_ext_surface = {
    "ext_background_effect_surface_v1", 1, 2, aui_wl_ext_surface_requests, 0, NULL
};
static const struct wl_interface *aui_wl_ext_create_types[] = {
    &aui_wl_ext_surface, &wl_surface_interface
};
static const struct wl_message aui_wl_ext_requests[] = {
    {"destroy", "", NULL}, {"get_background_effect", "no", aui_wl_ext_create_types}
};
static const struct wl_interface *aui_wl_flags_types[] = {NULL};
static const struct wl_message aui_wl_ext_events[] = {
    {"capabilities", "u", aui_wl_flags_types}
};
static const struct wl_interface aui_wl_ext_manager = {
    "ext_background_effect_manager_v1", 1, 2, aui_wl_ext_requests, 1, aui_wl_ext_events
};
static const struct wl_message aui_wl_kde_surface_requests[] = {
    {"commit", "", NULL}, {"set_region", "?o", aui_wl_region_types}, {"release", "", NULL}
};
static const struct wl_interface aui_wl_kde_surface = {
    "org_kde_kwin_blur", 1, 3, aui_wl_kde_surface_requests, 0, NULL
};
static const struct wl_interface *aui_wl_kde_create_types[] = {
    &aui_wl_kde_surface, &wl_surface_interface
};
static const struct wl_message aui_wl_kde_requests[] = {
    {"create", "no", aui_wl_kde_create_types}, {"unset", "o", aui_wl_kde_create_types + 1}
};
static const struct wl_interface aui_wl_kde_manager = {
    "org_kde_kwin_blur_manager", 1, 2, aui_wl_kde_requests, 0, NULL
};

static inline void aui_wl_clear(AuiWaylandBlur *b) {
    if (!b->effect) return;
    if (b->provider == AUI_WL_KDE) {
        wl_proxy_marshal_flags(b->kde, 1, NULL, 1, 0, b->surface);
        wl_proxy_marshal_flags(b->effect, 2, NULL, 1, WL_MARSHAL_FLAG_DESTROY);
    } else {
        /* Destroying the extension clears its regions on the next commit. */
        wl_proxy_marshal_flags(b->effect, 0, NULL, 1, WL_MARSHAL_FLAG_DESTROY);
    }
    b->effect = NULL;
    b->surface = NULL;
    b->provider = b->width = b->height = 0;
}

static inline void aui_wl_capabilities(void *data, struct wl_proxy *manager, uint32_t flags) {
    AuiWaylandBlur *b = (AuiWaylandBlur *)data;
    if (b->ext != manager) return;
    b->capabilities = flags;
    if (!(flags & 1u) && b->provider == AUI_WL_EXT) aui_wl_clear(b);
}

static inline void aui_wl_global(AuiWaylandBlur *b, struct wl_registry *registry,
                                 uint32_t id, const char *name, uint32_t version) {
    if (!b || !registry || !name || !version) return;
    if (!b->ext && !strcmp(name, aui_wl_ext_manager.name)) {
        static const struct {
            void (*capabilities)(void *, struct wl_proxy *, uint32_t);
        } listener = {aui_wl_capabilities};
        b->ext = (struct wl_proxy *)wl_registry_bind(registry, id, &aui_wl_ext_manager, 1);
        if (!b->ext) return;
        if (wl_proxy_add_listener(b->ext, (void (**)(void))&listener, b) != 0) {
            wl_proxy_marshal_flags(b->ext, 0, NULL, 1, WL_MARSHAL_FLAG_DESTROY);
            b->ext = NULL;
            return;
        }
        b->ext_id = id;
    } else if (!b->kde && !strcmp(name, aui_wl_kde_manager.name)) {
        b->kde = (struct wl_proxy *)wl_registry_bind(registry, id, &aui_wl_kde_manager, 1);
        if (b->kde) b->kde_id = id;
    }
}

static inline void aui_wl_remove(AuiWaylandBlur *b, uint32_t id) {
    if (!b) return;
    if (b->ext && id == b->ext_id) {
        if (b->provider == AUI_WL_EXT) aui_wl_clear(b);
        wl_proxy_marshal_flags(b->ext, 0, NULL, 1, WL_MARSHAL_FLAG_DESTROY);
        b->ext = NULL;
        b->ext_id = b->capabilities = 0;
    }
    if (b->kde && id == b->kde_id) {
        if (b->provider == AUI_WL_KDE) aui_wl_clear(b);
        /* KDE's v1 manager has no wire destructor. */
        wl_proxy_destroy(b->kde);
        b->kde = NULL;
        b->kde_id = 0;
    }
}

/* Returns the preferred provider, so callers can also detect a handoff
 * between two capable globals even if the window remains translucent. */
static inline int aui_wl_available(const AuiWaylandBlur *b) {
    if (b && b->ext && (b->capabilities & 1u)) return AUI_WL_EXT;
    return b && b->kde ? AUI_WL_KDE : AUI_WL_NONE;
}

/* Width and height are surface-local logical units, not buffer pixels.
 * Returns 1 for an active request (including an unchanged cached region).
 * Actual blur strength and presentation remain compositor-controlled. */
static inline int aui_wl_apply(AuiWaylandBlur *b, struct wl_compositor *compositor,
                               struct wl_surface *surface, int w, int h, int enable) {
    if (!b) return 0;
    int provider = aui_wl_available(b);
    if (!enable || !provider || !surface || !compositor || w <= 0 || h <= 0) {
        aui_wl_clear(b);
        return 0;
    }
    if (b->provider != provider || b->surface != surface) aui_wl_clear(b);
    if (b->effect && b->width == w && b->height == h) return 1;
    struct wl_region *region = wl_compositor_create_region(compositor);
    if (!region) {
        aui_wl_clear(b);
        return 0;
    }
    if (!b->effect) {
        int ext = provider == AUI_WL_EXT;
        b->effect = wl_proxy_marshal_flags(ext ? b->ext : b->kde, ext ? 1 : 0,
            ext ? &aui_wl_ext_surface : &aui_wl_kde_surface, 1, 0, NULL, surface);
        if (!b->effect) {
            wl_region_destroy(region);
            return 0;
        }
        b->provider = provider;
        b->surface = surface;
    }
    wl_region_add(region, 0, 0, w, h);
    wl_proxy_marshal_flags(b->effect, 1, NULL, 1, 0, region);
    if (provider == AUI_WL_KDE) wl_proxy_marshal_flags(b->effect, 0, NULL, 1, 0);
    wl_region_destroy(region);
    b->width = w;
    b->height = h;
    return 1;
}

static inline void aui_wl_dispose(AuiWaylandBlur *b) {
    if (!b) return;
    aui_wl_clear(b);
    aui_wl_remove(b, b->ext_id);
    aui_wl_remove(b, b->kde_id);
}
#endif
