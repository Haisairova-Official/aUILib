"""Generate optional Linux static SDK metadata from the resolved adapter flags."""
from pathlib import Path
import re


def write(prefix: Path, flags: list[str], *, cmake=True, pkg_config=True):
    # Linux libraries() returns linker names, never application-supplied paths.
    # Keep each name a single literal in both CMake and pkg-config syntax.
    if any(not re.fullmatch(r"-l[A-Za-z0-9_.+-]+", flag) for flag in flags):
        raise ValueError("expected Linux adapter flags such as -lwayland-client")
    if cmake:
        config = prefix / "lib/cmake/aUILib/aUILibConfig.cmake"
        config.parent.mkdir(parents=True, exist_ok=True)
        config.write_text("""\
if(NOT TARGET aUILib::aui)
  add_library(aUILib::aui STATIC IMPORTED)
  get_filename_component(_auilib_prefix "${CMAKE_CURRENT_LIST_DIR}/../../.." ABSOLUTE)
  set_target_properties(aUILib::aui PROPERTIES
    IMPORTED_LOCATION "${_auilib_prefix}/lib/libaui.a"
    INTERFACE_INCLUDE_DIRECTORIES "${_auilib_prefix}/include"
    INTERFACE_LINK_OPTIONS "-Wl,--gc-sections"
    INTERFACE_LINK_LIBRARIES "%s")
  unset(_auilib_prefix)
endif()
""" % ";".join(flags), encoding="ascii")
    if pkg_config:
        config = prefix / "lib/pkgconfig/auilib.pc"
        config.parent.mkdir(parents=True, exist_ok=True)
        # pkgconf already escapes whitespace in pcfiledir. Quoting again would
        # give the compiler a literal backslash for paths containing spaces.
        config.write_text("""\
prefix=${pcfiledir}/../..
libdir=${prefix}/lib
includedir=${prefix}/include

Name: aUILib
Description: Manifest-selected aUILib static archive
Version: 0
Libs: ${libdir}/libaui.a %s
Cflags: -I${includedir}
""" % " ".join(["-Wl,--gc-sections", *flags]), encoding="ascii")
