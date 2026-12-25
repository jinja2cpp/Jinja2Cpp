"""Unit tests of scripts/check_conan_pins.py (docs/tasks/0006): each misalignment fails, the real tree passes.

    python3 -m unittest discover -s test/release -v
"""

import importlib.util
import sys
import unittest
from pathlib import Path

ROOT = Path(__file__).resolve().parents[2]
spec = importlib.util.spec_from_file_location("check_conan_pins", ROOT / "scripts/check_conan_pins.py")
ccp = importlib.util.module_from_spec(spec)
sys.modules["check_conan_pins"] = ccp
spec.loader.exec_module(ccp)

INTERNAL = {"fmt": "12.2.0", "boost": "1.92.0"}


class CheckConanPins(unittest.TestCase):
    def test_repository_is_aligned(self):
        self.assertEqual(ccp.check(ccp.internal_pins(ROOT), ccp.conan_requires(ROOT), ccp.CONANCENTER_NEWEST), [])

    def test_aligned_and_allowed(self):
        self.assertEqual(ccp.check(INTERNAL, {"fmt": "12.2.0", "boost": "1.91.0"}, {"boost": "1.91.0"}), [])

    def test_unexplained_difference(self):
        problems = ccp.check(INTERNAL, {"fmt": "12.1.0", "boost": "1.92.0"}, {})
        self.assertEqual(len(problems), 1)
        self.assertIn("fmt", problems[0])

    def test_pin_other_than_the_allowance(self):
        problems = ccp.check(INTERNAL, {"fmt": "12.2.0", "boost": "1.85.0"}, {"boost": "1.91.0"})
        self.assertEqual(len(problems), 1)
        self.assertIn("1.91.0", problems[0])

    def test_stale_allowance(self):
        problems = ccp.check(INTERNAL, {"fmt": "12.2.0", "boost": "1.92.0"}, {"boost": "1.91.0"})
        self.assertEqual(len(problems), 1)
        self.assertIn("stale", problems[0])

    def test_missing_requirement(self):
        problems = ccp.check(INTERNAL, {"fmt": "12.2.0"}, {})
        self.assertEqual(len(problems), 1)
        self.assertIn("boost", problems[0])

    def test_unknown_requirement(self):
        self.assertTrue(ccp.check(INTERNAL, {"fmt": "12.2.0", "boost": "1.92.0", "zlib": "1.3"}, {}))

    def test_online_newer_release_than_the_allowance(self):
        problems = ccp.check(INTERNAL, {"fmt": "12.2.0", "boost": "1.91.0"}, {"boost": "1.91.0"}, {"boost": "1.92.0", "fmt": "12.2.0"})
        self.assertEqual(len(problems), 1)
        self.assertIn("ConanCenter's newest is now 1.92.0", problems[0])

    def test_online_matches(self):
        self.assertEqual(ccp.check(INTERNAL, {"fmt": "12.2.0", "boost": "1.91.0"}, {"boost": "1.91.0"}, {"boost": "1.91.0", "fmt": "12.2.0"}), [])

    def test_version_order_is_numeric(self):
        self.assertGreater(ccp.vkey("1.100.0"), ccp.vkey("1.99.0"))


if __name__ == "__main__":
    unittest.main()
