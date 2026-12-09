"""Explicit optional system adapters. A full core build remains platform-free."""
import sys

ADAPTERS = {
    "portalbus": ("portal_poll portal_free", ("-ldl", "-lc")),
    "portalfile": ("portal_choose portal_uri", ()),
    "portaluri": ("portal_open_uri", ()),
    "wlparent": ("window_export window_unexport", ()),
    "atspi": ("atspi_open atspi_name atspi_update atspi_dispatch atspi_close", ("-lgio-2.0", "-lgobject-2.0", "-lglib-2.0", "-lc")),
    "androidpicker": ("android_tree_open android_tree_result android_tree_cancel android_tree_grant", ()),
    "androidaccess": ("android_access_open android_access_update android_access_close", ()),
    "iospicker": ("ios_picker_open ios_picker_url ios_picker_cancel ios_picker_close",
                  ("-framework", "UIKit", "-framework", "Foundation", "-framework", "UniformTypeIdentifiers", "-lobjc", "-lSystem")),
    "iosaccess": ("ios_access_create ios_access_update ios_access_destroy",
                  ("-framework", "UIKit", "-framework", "Foundation", "-lobjc", "-lSystem")),
    "android": ("android_draw android_data android_set_data", ("-landroid", "-lc")),
    "androidlabel": ("android_label", ()),
    "androidime": ("android_ime_open android_ime_layout android_ime_focus android_ime_read android_ime_close", ()),
    "ios": ("ios_create ios_destroy ios_redraw",
            ("-framework", "UIKit", "-framework", "Foundation", "-framework", "CoreGraphics", "-lobjc", "-lSystem")),
    "iosime": ("ios_text_create ios_text_frame ios_text_set ios_text_read ios_text_focus ios_text_destroy", ()),
    "wlframe": ("window_slot window_frame", ()),
    "wlwindow": ("window_create window_destroy window_poll window_begin window_present window_action window_scale",
                 ("-lwayland-client", "-lc")),
    "wlwaitset": ("wait_now wait", ()),
    "wlwake": ("wake_open wake_signal wake_take wake_close", ("-lc",)),
    "wldecoration": ("window_decoration", ()),
    "wlgroup": ("window_child window_parent", ()),
    "wlpopup": ("window_popup", ()),
    "wlkeyboard": ("", ("-lxkbcommon",)),
    "wlime": ("ime_focus", ()),
    "wlclipboard": ("clipboard_set clipboard_request", ()),
    "wldnd": ("drag_start drag_target", ()),
    "wlrepeat": ("", ()),
    "wldata": ("", ()),
    "wlpayload": ("window_payload", ()),
    "atspiwait": ("atspi_context", ()),
    "pangogeometry": ("pango_geometry", ("-lpango-1.0", "-lc")),
    "pangotext": ("text_measure label", ("-lpangocairo-1.0", "-lpango-1.0", "-lgobject-2.0", "-lcairo")),
    "wayland": ("wl_clear wl_capabilities wl_global wl_remove wl_available wl_apply wl_dispose",
                ("-lwayland-client",)),
    "x11": ("x11_argb_visual x11_composited x11_blur_available x11_set_blur",
            ("-lXrender", "-lX11")),
    "win32": ("win32_can_blur win32_backdrop", ("-ldwmapi", "-luser32", "-ladvapi32")),
}

# Each entry owns one .S file. Only the public roots may be requested.
PRIVATE = frozenset(("wldata", "wlpayload", "portalbus"))
PUBLIC = tuple(name for name in ADAPTERS if name not in PRIVATE)
# Space-separated edges may name multiple private or public dependencies.
REQUIRES = {
    "wlframe": "wlwindow",
    "atspiwait": "atspi",
    "portalfile": "portalbus",
    "portaluri": "portalbus",
    "wlparent": "wlwindow",
    "atspi": "semantics",
    "androidpicker": "android",
    "androidaccess": "android",
    "iosaccess": "semantics",
    "androidime": "android",
    "androidlabel": "android",
    "iosime": "ios",
    "wlwaitset": "wlwindow",
    "wldecoration": "wlwindow",
    "wlgroup": "wlwindow",
    "wlpopup": "wlgroup",
    "wlkeyboard": "wlwindow",
    "wlrepeat": "wlkeyboard",
    "wlime": "wlpayload",
    "wlclipboard": "wldata",
    "wldnd": "wldata",
    "wldata": "wlpayload",
    "wlpayload": "wlwindow",
}


def _validate(names):
    if not isinstance(names, list) or any(not isinstance(p, str) or p not in PUBLIC for p in names):
        raise ValueError("platforms must be an array of public adapter names")
    if len(set(names)) != len(names):
        raise ValueError("duplicate platform")


def windows(target):
    return "mingw" in target if target else sys.platform == "win32"


def supported(target):
    # Private adapters are allowed only as transitive dependencies.
    android, apple = {"android", "androidime", "androidlabel", "androidpicker", "androidaccess"}, {"ios", "iosime", "iospicker", "iosaccess"}
    if target and "-android" in target:
        return android
    if target and "-apple-ios" in target:
        return apple
    return {"win32"} if windows(target) else ADAPTERS.keys() - {"win32"} - android - apple


def roots(config, override=None, demo=False, *, target=None):
    native = ("win32",) if windows(target) else ("wayland", "x11")
    names = config.pop("platforms", list(native) if demo else [])
    _validate(names)
    if override is not None:
        names = [] if override == ["none"] else override
        _validate(names)
    if demo and not set(names).intersection(native):
        raise ValueError("Material Studio needs a native platform")
    return names


def select(config, override=None, demo=False, *, target=None):
    if __package__:
        from .graph import resolve_plan
    else:
        from graph import resolve_plan
    names = roots(config, override, demo, target=target)
    return resolve_plan({}, {}, names, target=target)[1] if names else []


def libraries(names):
    # Preserve link order and treat each framework pair as a single option.
    out, seen = [], set()
    for name in names:
        flags = iter(ADAPTERS[name][1])
        for flag in flags:
            item = (flag, next(flags)) if flag == "-framework" else (flag,)
            if item not in seen:
                out.extend(item)
                seen.add(item)
    return out


def symbols(names):
    return ["aui_" + n for name in names for n in ADAPTERS[name][0].split()]
