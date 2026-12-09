import importlib.util
from pathlib import Path
import unittest

ROOT = Path(__file__).resolve().parents[1]
SPEC = importlib.util.spec_from_file_location("image_copy_edge", ROOT / "tools/compare_image_copy_edge.py")
edge = importlib.util.module_from_spec(SPEC)
SPEC.loader.exec_module(edge)


class InvalidNativeBitmapTests(unittest.TestCase):
    def test_native_failure_state_matches_each_backend_contract(self):
        for backend, expected in edge.EXPECTED.items():
            output = "\n".join([
                "EXPORTS|present=4|missing=0",
                *expected,
                "RESULT=PASS checks=32 failures=0",
            ]) + "\n"
            self.assertEqual(edge.validate(output, "", 0, backend), expected)

    def test_old_candidate_null_behavior_is_rejected_for_gdi(self):
        output = "\n".join([
            "EXPORTS|present=4|missing=0",
            "OBS|failed-native|frame=0|created=0",
            "OBS|failed-native|frame=1|created=0",
            "OBS|cleanup|delta=0",
            "RESULT=PASS checks=32 failures=0",
        ]) + "\n"
        with self.assertRaisesRegex(ValueError, "differs"):
            edge.validate(output, "", 0, "gdi")


if __name__ == "__main__":
    unittest.main()
