"""One dependency walk for core modules, opt-in extensions and system adapters."""


def resolve_plan(request, extensions, native, *, target=None, full=False,
                 no_platforms=False, legacy=True):
    # The two legacy public helpers also enter here. Read the registries at
    # call time so imports have no side effects or initialization ordering.
    if __package__:
        from .modules import MODULES, EXTENSIONS, definitions
        from .platforms import ADAPTERS, REQUIRES, supported
    else:
        from modules import MODULES, EXTENSIONS, definitions
        from platforms import ADAPTERS, REQUIRES, supported

    def flags(given, registry, field):
        if not isinstance(given, dict):
            raise ValueError(f"{field} must be an object")
        for key, value in given.items():
            if key not in registry or type(value) is not bool:
                raise ValueError(f"invalid {field} flag {key!r}")

    # Omitted modules on a version 1 manifest mean *only* the original core.
    # A version 2 platform-only or extension-only profile does not pay for it.
    if request is None:
        request = dict.fromkeys(MODULES, True) if legacy else {}
    flags(request, MODULES, "modules")
    flags(extensions, EXTENSIONS, "extensions")
    options = {**request, **extensions}
    edges = {k: spec[2].split() for k, spec in definitions().items()}
    if edges.keys() & ADAPTERS.keys():
        raise ValueError("duplicate platform/module registration")
    for name in ADAPTERS:
        edges[name] = REQUIRES.get(name, "").split()

    eligible = supported(target)
    paths = {}  # dependency-first, with the first root-to-node path for diagnostics
    active = set()

    def visit(key, ancestors):
        if key in paths:
            return
        path = (*ancestors, key)

        def reject(reason):
            raise ValueError(reason + ": " + " -> ".join(path))

        if key in active:
            reject("dependency cycle")
        if key not in edges:
            reject("unknown dependency")
        if options.get(key) is False or (key in ADAPTERS and no_platforms):
            reject("disabled dependency")
        if key in ADAPTERS and key not in eligible:
            reject(f"unsupported platform on {target or 'this host'}")
        if key in EXTENSIONS and (legacy or path[0] not in (EXTENSIONS.keys() | ADAPTERS.keys())):
            reject("extension requires an opt-in v2 extension or platform root")
        active.add(key)
        for dep in edges[key]:
            visit(dep, path)
        active.remove(key)
        paths[key] = path

    for name, enabled in options.items():
        if enabled:
            visit(name, ())
    for name in native:
        visit(name, ())
    if not paths and (legacy or not full):
        raise ValueError("enable at least one module, extension or platform")
    if full:
        # Preserve the original v1 --full override after validating the request.
        if legacy:
            options.clear()
        for name in MODULES:
            visit(name, ())
    return paths.keys() - ADAPTERS.keys(), sorted(paths.keys() & ADAPTERS.keys()), paths
