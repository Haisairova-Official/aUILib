"""Manifest v1 compatibility and target-aware v2 dependency resolution."""
from itertools import combinations
import json
from pathlib import Path
import subprocess as sp
import sys
from tempfile import TemporaryDirectory
import unittest
from unittest.mock import patch

ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT))

from tools import targets
from tools.manifest import generate, library_sources
from tools.modules import EXTENSIONS, MODULES, exports
from tools.platforms import REQUIRES

LINUX = "x86_64-linux-gnu"
WINDOWS = "x86_64-w64-mingw32"


class Selection(unittest.TestCase):
    def setUp(self):
        tmp = TemporaryDirectory()
        self.addCleanup(tmp.cleanup)
        self.root = Path(tmp.name)
        self.config = self.root / "app.json"
        self.header = self.root / "flags.inc"

    def plan(self, data, target=LINUX, **kwargs):
        self.config.write_text(data if isinstance(data, str) else json.dumps(data))
        adapters = []
        modules = generate(self.config, self.header, selected=adapters, target=target, **kwargs)
        return modules, adapters

    def test_v1_defaults_and_full(self):
        with patch.dict(EXTENSIONS, {"trial": ("", "", "step")}):
            for manifest in ({}, {"version": 1}, {"modules": dict.fromkeys(MODULES, True)}):
                self.assertEqual(self.plan(manifest), (set(MODULES), []))
            self.assertEqual(self.plan({"modules": {"step": True}}, full=True),
                             (set(MODULES), []))
            self.assertEqual(self.plan({"version": 2}, full=True), (set(MODULES), []))
            self.assertEqual(self.plan({"version": 2, "extensions": {"trial": True}}, full=True),
                             ({*MODULES, "trial"}, []))
            self.assertEqual(self.plan({"version": 2, "platforms": ["x11"]}), (set(), ["x11"]))
            self.assertEqual(self.plan({"platforms": ["x11"]}), (set(MODULES), ["x11"]))
            self.assertEqual(len(MODULES), 38)
            self.assertEqual(len(exports(MODULES)), 43)

    def test_explicit_all_extensions_profile(self):
        data = json.loads((ROOT / "profiles/all-extensions.json").read_text())
        self.assertEqual(data["version"], 2)
        self.assertEqual(data["extensions"], dict.fromkeys(EXTENSIONS, True))
        self.assertEqual(data["modules"], dict.fromkeys(MODULES, True))
        self.assertEqual(self.plan(data)[0], {*MODULES, *EXTENSIONS})

    def test_invalid_flags_and_names(self):
        malformed = [
            ({"version": 1, "extensions": {}}, "requires manifest version 2"),
            ({"version": 2, "modules": None}, "modules must be an object"),
            ({"version": 2, "extensions": None}, "extensions must be an object"),
            ({"version": 2, "extensions": {"step": True}}, "invalid extensions"),
            ({"version": 2, "extensions": {"trial": 1}}, "invalid extensions"),
            ({"version": 2, "modules": {"trial": True}}, "invalid modules"),
            ({"version": 2, "platforms": ["wldata"]}, "public adapter"),
            ({"version": 2, "platforms": ["wlime", "wlime"]}, "duplicate platform"),
            ({"version": True}, "version must be"),
            ({"version": 2.0}, "version must be"),
            ({"version": 3}, "version must be"),
            ({"version": 2, "extensions": {}}, "enable at least one"),
            ('{"version":2,"extensions":{"trial":true,"trial":false}}', "duplicate key"),
            ('{"modules":{"step":false,"step":true}}', "duplicate key"),
        ]
        with patch.dict(EXTENSIONS, {"trial": ("", "", "step")}):
            for data, message in malformed:
                with self.subTest(data=data), self.assertRaisesRegex(SystemExit, message):
                    self.plan(data)
        with patch.dict(EXTENSIONS, {"step": ("", "", "")}):
            with self.assertRaisesRegex(SystemExit, "duplicate core/extension"):
                self.plan({})
        with patch.dict(EXTENSIONS, {"wlime": ("", "", "")}):
            with self.assertRaisesRegex(SystemExit, "duplicate platform/module"):
                self.plan({})

    def test_extension_matrix(self):
        # Build-only aliases exercise every mask before a production extension
        # exists. No dummy function or test flag enters the public registries.
        dependencies = {"first": "edit", "second": "edit route", "third": "raster"}
        fixture = {k: ("", "", deps) for k, deps in dependencies.items()}
        with patch.dict(EXTENSIONS, fixture):
            for n in range(4):
                for choices in combinations(fixture, n):
                    flags = {k: k in choices for k in fixture}
                    enabled, native = self.plan({"version": 2, "modules": {"step": True},
                                                 "extensions": flags})
                    expected = {"step", *choices}
                    for k in choices:
                        expected.update(dependencies[k].split())
                    self.assertEqual(enabled, expected)
                    self.assertEqual(native, [])
                    self.assertEqual(library_sources(enabled, native, LINUX),
                                     sorted(k + ".S" for k in expected - fixture.keys()))
                    text = self.header.read_text()
                    for k in fixture:
                        self.assertEqual(f"AUI_USE_{k.upper()} " in text, k in choices)

    def test_cross_registry_diamond(self):
        with patch.dict(EXTENSIONS, {"bridge": ("", "", "child wlrepeat"),
                                     "child": ("", "", "wlime step")}), \
                patch.dict(REQUIRES, {"wlrepeat": "wlkeyboard wldata step"}):
            data = {"version": 2, "extensions": {"bridge": True}}
            modules, adapters = self.plan(data)
            self.assertEqual(modules, {"bridge", "child", "step"})
            self.assertEqual(adapters,
                             ["wldata", "wlime", "wlkeyboard", "wlpayload", "wlrepeat", "wlwindow"])
            self.assertEqual(library_sources(modules, adapters, LINUX),
                             ["step.S"] + [f"platform/{k}.S" for k in adapters])
            with self.assertRaisesRegex(SystemExit, "bridge -> child -> wlime"):
                self.plan(data, platforms=["none"])
            with self.assertRaisesRegex(SystemExit, "bridge -> child -> wlime"):
                self.plan(data, target=WINDOWS)
            with self.assertRaisesRegex(SystemExit, "bridge -> child -> step"):
                self.plan({**data, "modules": {"step": False}})
            with self.assertRaisesRegex(SystemExit, "bridge -> child"):
                self.plan({**data, "extensions": {"bridge": True, "child": False}})

    def test_cycle_and_unknown_dependency(self):
        with patch.dict(EXTENSIONS, {"trial": ("", "", "wlime")}), \
                patch.dict(REQUIRES, {"wlime": "trial"}):
            with self.assertRaisesRegex(SystemExit, "cycle: trial -> wlime -> trial"):
                self.plan({"version": 2, "extensions": {"trial": True}})
        with patch.dict(MODULES, {"step": ("step", "step", "absent")}):
            with self.assertRaisesRegex(SystemExit, "unknown dependency: step -> absent"):
                self.plan({"modules": {"step": True}})

    def test_service_contract(self):
        for platform, target in (("iosaccess", "arm64-apple-ios15.0"), ("atspi", LINUX)):
            req = {"version": 2, "platforms": [platform]}
            self.assertEqual(self.plan(req,target=target), ({"semantics"}, [platform]))
            with self.assertRaisesRegex(SystemExit, platform+" -> semantics"):
                self.plan({**req,"extensions":{"semantics":False}},target=target)
            with self.assertRaisesRegex(SystemExit, "opt-in"):
                self.plan({"version":1,"modules":{},"platforms":[platform]},target=target)
        for platform in ("portalfile","portaluri"):
            self.assertEqual(self.plan({"version":2,"platforms":[platform]}), (set(), ["portalbus",platform]))
        with self.assertRaisesRegex(SystemExit,"public adapter"):
            self.plan({"version":2,"platforms":["portalbus"]})

    def test_target_and_failure_atomicity(self):
        self.assertEqual(self.plan({"modules": {}, "platforms": ["win32"]}, target=WINDOWS),
                         (set(), ["win32"]))
        previous = self.header.read_bytes()
        with self.assertRaisesRegex(SystemExit, "unsupported platform"):
            self.plan({"modules": {}, "platforms": ["win32"]}, target=LINUX)
        with patch.object(targets, "SRC", self.root):
            with self.assertRaisesRegex(SystemExit, "aarch64-linux-gnu.*button -> input"):
                self.plan({"modules": {"button": True}}, target="aarch64-linux-gnu")
        self.assertEqual(previous, self.header.read_bytes())

    def test_makefile_target(self):
        self.config.write_text('{"version":2,"modules":{"step":true}}')
        make = self.root / "modules.mk"
        for cpu in ("x86_64", "aarch64", "riscv64"):
            triple = cpu + "-linux-gnu"
            sp.run([sys.executable, ROOT / "tools/manifest.py", self.config, self.header,
                    "--target-triple", triple, "--make", make], cwd=self.root, check=True)
            prefix = "" if cpu == "x86_64" else "arch/" + cpu + "/"
            self.assertEqual(make.read_text().splitlines(),
                             [f"AUI_SOURCES := {prefix}step.S", "AUI_LIBS := "])


if __name__ == "__main__":
    unittest.main()
