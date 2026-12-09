"""Build-time dependency graph. Each module owns exactly its listed exports."""
# key: (assembly file stem, exported suffixes, dependencies)
MODULES = {
    "bitmap": ("bitmap", "bitmap_text", ""),
    "multiline": ("lines", "edit_insert_lines edit_line_key", "edit"),
    "popup": ("popup", "popup", ""),
    "align": ("align", "align", ""),
    "theme": ("theme", "theme", ""),
    "route": ("route", "dispatch", ""),
    "hscroll": ("hscroll", "hscroll_pointer hscroll_paint", "scroll raster"),
    "captionIcon": ("caption", "caption_icon", "raster"),
    "viewport": ("viewport", "viewport", "scroll"),
    "step": ("step", "step", ""),
    "select": ("select", "select", "focus"),
    "checkbox": ("", "", "input paint"),
    "radio": ("", "", "input paint"),
    "box": ("layout", "box", ""),
    "grid": ("layout", "grid_cell", ""),
    "focus": ("window", "focus_next", ""),
    "hit": ("window", "hit", ""),
    "frame": ("window", "frame_hit", ""),
    "caption": ("window", "caption_layout", "hit"),
    "progress": ("progress", "progress", "raster"),
    "raster": ("raster", "round", ""),
    "blur": ("blur", "blur", ""),
    "glass": ("glass", "glass", "blur raster"),
    "manifest": ("manifest", "manifest", ""),
    "animate": ("motion", "animate", ""),
    "crossfade": ("motion", "crossfade", ""),
    "matte": ("motion", "matte", ""),
    "input": ("input", "event_dpi", ""),
    "paint": ("paint", "paint_dpi", "raster"),
    "legacy": ("", "event paint", "input paint"),
    "button": ("", "", "input paint"),
    "switch": ("", "", "input paint crossfade"),
    "slider": ("", "", "input paint"),
    "edit": ("edit", "edit_init edit_insert edit_move edit_key edit_reveal", ""),
    "imeEdit": ("imeedit", "edit_apply_ime", "edit"),
    "editPaint": ("edit", "edit_paint", "edit raster"),
    "scroll": ("scroll", "scroll_by scroll_range scroll_thumb scroll_pointer", ""),
    "scrollPaint": ("scroll", "scroll_paint", "scroll raster"),
}
DEMO = set("button switch slider glass animate matte".split())


# New opt-in controls use this separate registry, with the same tuple format.
# Listing them here never changes the v1 default or --full.
EXTENSIONS = {
    "actions": ("ext/actions", "action_match", ""),
    "focusRoute": ("ext/actions", "focus_route", "route"),
    "touch": ("ext/touch", "touch", ""),
    "gestureScroll": ("ext/touch", "gesture_scroll", "touch scroll"),
    "longPress": ("ext/touch", "long_press", "touch"),
    "inertia": ("ext/touch", "inertia", "gestureScroll"),
    "textIndex": ("ext/transaction", "text_index", ""),
    "transaction": ("ext/transaction", "transaction", "textIndex imeEdit"),
    "textGeometry": ("ext/geometry", "text_geometry", ""),
    "semantics": ("ext/semantics", "semantic_snapshot", ""),
    "field": ("ext/field", "field", "transaction textGeometry"),
    "history": ("ext/history", "history", ""),
    "softWrap": ("ext/softwrap", "soft_wrap", ""),
    "flex": ("ext/flex", "flex", ""),
    "menu": ("ext/menu", "menu", "popup select"),
    "virtualList": ("ext/virtual", "virtual_list", ""),
    "multiEdit": ("ext/multiedit", "multi_edit", "multiline transaction textGeometry softWrap history"),
    "damage": ("ext/damage", "damage", ""),
}


def definitions():
    if MODULES.keys() & EXTENSIONS.keys():
        raise ValueError("duplicate core/extension registration")
    return {**MODULES, **EXTENSIONS}


def resolve(request):
    if __package__:
        from .graph import resolve_plan
    else:
        from graph import resolve_plan
    return resolve_plan(request, {}, [])[0]


def sources(enabled):
    specs = definitions()
    return sorted({specs[k][0] for k in enabled if specs[k][0]})


def exports(enabled):
    specs = definitions()
    return sorted("aui_" + name for k in enabled for name in specs[k][1].split())
