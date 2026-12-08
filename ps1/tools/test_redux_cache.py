#!/usr/bin/env python3
"""Exercise cache integrity and source-pin checks with a real temporary Git tree."""
import importlib.util
from pathlib import Path
import shutil
import subprocess
import tempfile
import unittest


SPEC = importlib.util.spec_from_file_location("redux_cache", Path(__file__).with_name("redux_cache.py"))
CACHE = importlib.util.module_from_spec(SPEC)
SPEC.loader.exec_module(CACHE)


class ReduxCacheTests(unittest.TestCase):
    def setUp(self):
        self.tmp = tempfile.TemporaryDirectory()
        self.addCleanup(self.tmp.cleanup)
        self.root = Path(self.tmp.name)
        self.prefix = self.root / "cached emulator"
        self.src = self.prefix / "src"
        self.src.mkdir(parents=True)
        self.git("init", "-q")
        (self.src / "resource.lua").write_text("return 'pinned resource'\n")
        self.git("add", "resource.lua")
        self.git("-c", "user.name=Cache Test", "-c", "user.email=cache@example.invalid", "commit", "-qm", "fixture")
        self.commit = self.git("rev-parse", "HEAD").strip()
        (self.src / "pcsx-redux").write_bytes(b"fixture emulator")
        (self.src / "pcsx-redux").chmod(0o755)
        (self.prefix / "pcsx-redux").symlink_to("src/pcsx-redux")
        (self.prefix / "openbios.bin").write_bytes(b"fixture OpenBIOS")
        (self.prefix / "redux.commit").write_text(self.commit + "\n")
        self.recipe = self.root / "setup.sh"
        self.recipe.write_text(f"REDUX_COMMIT={self.commit}\nSDL3_TAG=release-3.4.20\n")
        self.sdl = self.root / "installed SDL"
        self.sdl.mkdir()
        (self.sdl / "libSDL3.so.0.4.20").write_bytes(b"fixture SDL3 runtime")
        (self.sdl / "libSDL3.so.0").symlink_to("libSDL3.so.0.4.20")
        (self.sdl / "libSDL3.so").symlink_to("libSDL3.so.0")
        CACHE.seal(self.prefix, self.recipe, self.sdl, "3.4.20")

    def git(self, *args):
        return subprocess.check_output(["git", "-C", str(self.src), *args], text=True)

    def verify(self):
        return CACHE.verify(self.prefix, self.recipe)

    def test_restored_runtime_survives_missing_original_sdl_install(self):
        shutil.rmtree(self.sdl)
        record = self.verify()
        self.assertEqual(record["commit"], self.commit)
        self.assertEqual((self.prefix / "runtime-lib/libSDL3.so.0").read_bytes(), b"fixture SDL3 runtime")
        self.assertFalse((self.prefix / "runtime-lib/libSDL3.so.0").is_symlink())

    def test_changed_binary_bios_library_and_resource_are_each_rejected(self):
        for name in ("src/pcsx-redux", "openbios.bin", "runtime-lib/libSDL3.so.0", "src/resource.lua"):
            with self.subTest(name=name):
                path = self.prefix / name
                original = path.read_bytes()
                path.write_bytes(original + b"changed")
                with self.assertRaisesRegex(ValueError, "contents changed"):
                    self.verify()
                path.write_bytes(original)

    def test_missing_resource_and_unrecorded_resource_are_rejected(self):
        path = self.src / "resource.lua"
        original = path.read_bytes()
        path.unlink()
        with self.assertRaisesRegex(ValueError, "contents changed"):
            self.verify()
        path.write_bytes(original)
        (self.src / "unrecorded.lua").write_text("altered resolution")
        with self.assertRaisesRegex(ValueError, "contents changed"):
            self.verify()

    def test_wrong_source_head_or_stamp_is_rejected(self):
        (self.prefix / "redux.commit").write_text("0" * 40)
        with self.assertRaisesRegex(ValueError, "source/stamp"):
            self.verify()
        (self.prefix / "redux.commit").write_text(self.commit + "\n")
        self.git("-c", "user.name=Cache Test", "-c", "user.email=cache@example.invalid", "commit", "--allow-empty", "-qm", "other")
        with self.assertRaisesRegex(ValueError, "source/stamp"):
            self.verify()

    def test_changed_setup_recipe_is_rejected(self):
        self.recipe.write_text(self.recipe.read_text() + "# changed build flags\n")
        with self.assertRaisesRegex(ValueError, "pin or setup recipe"):
            self.verify()

    def test_wrong_sdl_version_is_not_sealed(self):
        with self.assertRaisesRegex(ValueError, "installed SDL3"):
            CACHE.seal(self.prefix, self.recipe, self.sdl, "3.4.19")

    def test_empty_bios_and_external_emulator_link_are_rejected(self):
        (self.prefix / "openbios.bin").write_bytes(b"")
        with self.assertRaisesRegex(ValueError, "missing, empty or external"):
            self.verify()
        (self.prefix / "openbios.bin").write_bytes(b"fixture OpenBIOS")
        other = self.root / "external-emulator"
        other.write_bytes((self.src / "pcsx-redux").read_bytes())
        other.chmod(0o755)
        (self.prefix / "pcsx-redux").unlink()
        (self.prefix / "pcsx-redux").symlink_to(other)
        with self.assertRaisesRegex(ValueError, "missing, empty or external"):
            self.verify()


if __name__ == "__main__":
    unittest.main()
