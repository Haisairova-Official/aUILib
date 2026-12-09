"""Build-only JSON reader. Emit integer constants, never raw JSON into GAS."""
import argparse
if __package__:
    from .platforms import roots, libraries
    from .modules import sources
    from .graph import resolve_plan
    from .targets import normalize, source_paths
else:
    from platforms import roots, libraries
    from modules import sources
    from graph import resolve_plan
    from targets import normalize, source_paths
import json
import re
from pathlib import Path

DEFAULTS = {"version": 1, "handoffWindowControls": False, "openWindow": True,
            "initialLayout": "system", "transparent": True}
LAYOUTS = ("system", "floating", "tiled")


PALETTES = {
    "dark": ("65dfc7", "85efdb", "41bba4", "344652", "edf7fb", "90ffec"),
    "light": ("006b61", "007e72", "005449", "d7e2e4", "ffffff", "003f38"),
    "contrast": ("ffff00", "ffffff", "00ffff", "000000", "ffffff", "ff00ff"),
}


def colors(theme):
    if not isinstance(theme, dict):
        raise ValueError("theme must be an object")
    base = theme.pop("base", "dark")
    if not isinstance(base, str) or base not in PALETTES:
        raise ValueError("theme.base must be dark, light or contrast")
    fields = "accent hover pressed track thumb focus".split()
    palette = dict(zip(fields, PALETTES[base]))
    for key, color in theme.items():
        if key not in palette or not isinstance(color, str) or not re.fullmatch(r"#[0-9a-fA-F]{6}", color):
            raise ValueError(f"invalid theme color {key!r}, expected #RRGGBB")
        palette[key] = color[1:]
    return ", ".join("0xff" + palette[field] for field in fields)


def unique(pairs):
    result = {}
    for key, value in pairs:
        if key in result:
            raise ValueError(f"duplicate key {key!r}")
        result[key] = value
    return result


def library_sources(enabled, native, target=None):
    """Use the same target-specific filenames in dynamic, static and Makefile builds."""
    files = [stem + ".S" for stem in sources(enabled)] + ["platform/" + p + ".S" for p in native]
    return source_paths(files, target)


def generate(source, output, full=False, *, platforms=None, demo=False, selected=None, target=None):
    try:
        target = normalize(target)
        obj = json.loads(source.read_text(encoding="utf-8"), object_pairs_hook=unique)
        if type(obj) is not dict:
            raise ValueError("expected a JSON object")
        if "modules" in obj and not isinstance(obj["modules"], dict):
            raise ValueError("modules must be an object")
        version = obj.get("version", 1)
        if type(version) is not int or version not in (1, 2):
            raise ValueError("version must be 1 or 2")
        if version == 1 and "extensions" in obj:
            raise ValueError("extensions requires manifest version 2")
        requested = roots(obj, platforms, demo, target=target)
        enabled, native, paths = resolve_plan(
            obj.pop("modules", None), obj.pop("extensions", {}), requested,
            target=target, full=full, no_platforms=platforms == ["none"], legacy=version == 1)
        if "theme" in obj and "theme" not in enabled:
            raise ValueError("theme settings require modules.theme")
        palette = colors(obj.pop("theme", {}))
        for key, value in obj.items():
            if key not in DEFAULTS:
                raise ValueError(f"unknown key {key!r}")
            if type(value) is not type(DEFAULTS[key]):
                raise ValueError(f"{key} must be {type(DEFAULTS[key]).__name__}")
        config = {**DEFAULTS, **obj}
        if config["initialLayout"] not in LAYOUTS:
            raise ValueError(f"initialLayout must be one of {LAYOUTS}")
        # Fail before touching an existing header. For an unsupported build,
        # identify the first missing dependency and the request that pulled it in.
        try:
            library_sources(enabled, native, target)
        except ValueError:
            for key, chain in paths.items():
                try:
                    library_sources([key] if key in enabled else [],
                                    [key] if key in native else [], target)
                except ValueError as exc:
                    raise ValueError(f"{exc} (dependency {' -> '.join(chain)})") from exc
            raise
    except (ValueError, OSError) as exc:
        raise SystemExit(f"{source}: {exc}") from exc
    values = [config["handoffWindowControls"], config["openWindow"],
              LAYOUTS.index(config["initialLayout"]), config["transparent"]]
    output.parent.mkdir(parents=True, exist_ok=True)
    macros = ["#define AUI_SELECT 1", "#define AUI_MANIFEST_VALUES " +
              ", ".join(str(int(v)) for v in values)]
    if selected is not None:
        selected.extend(native)
    macros.extend("#define AUI_PLATFORM_" + name.upper() + " 1" for name in native)
    if "theme" in enabled:
        macros.append("#define AUI_THEME_VALUES " + palette)
    macros.extend("#define AUI_USE_" + k.upper() + " 1" for k in sorted(enabled))
    output.write_text("\n".join(macros) + "\n", encoding="ascii")
    return enabled


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("source", type=Path)
    parser.add_argument("output", type=Path)
    parser.add_argument("--make", type=Path)
    parser.add_argument("--target-triple", help="select assembly for a specific target")
    parser.add_argument("--full", action="store_true", help="include the complete v1 core")
    args = parser.parse_args()
    try:
        target = normalize(args.target_triple)
    except ValueError as exc:
        parser.error(str(exc))
    native = []
    enabled = generate(args.source, args.output, full=args.full, selected=native, target=target)
    if args.make:
        files = library_sources(enabled, native, target)
        args.make.write_text("AUI_SOURCES := " + " ".join(files) +
                             "\nAUI_LIBS := " + " ".join(libraries(native)) + "\n")
