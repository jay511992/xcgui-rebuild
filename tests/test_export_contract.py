"""Breaks caught: compact/shifted ordinals, hidden implementations, unsafe PE exports.

The byte fixtures are real PE32+ files parsed by the production reader. Layout
expectations below are hand-derived, independent of expected_subset_layout.
"""
from __future__ import annotations

import json
import os
from pathlib import Path
import struct
import subprocess
import sys
import tempfile
import unittest

TOOLS = Path(__file__).resolve().parents[1] / "tools"
sys.path.insert(0, str(TOOLS))

from export_contract import expected_subset_layout, load_original_ordinals
from check_binary import PEError, PEImage, inspect, validate_subset_exports


def pe_fixture(
    path: Path,
    *,
    base: int = 2,
    slots: tuple[int, ...] = (0x1800, 0, 0, 0, 0, 0, 0, 0x1810),
    names: tuple[tuple[str, int], ...] = (("A", 0), ("C", 7)),
    imports: tuple[str, ...] = (),
    machine: int = 0x8664,
    delay: bool = False,
    export_present: bool = True,
) -> Path:
    """Single section, file backed; names contain EAT indexes, not ordinals."""
    # Reserve disjoint tables and strings for the full 2006-name contract.
    data = bytearray(0x20200)
    data[:2] = b"MZ"
    struct.pack_into("<I", data, 0x3C, 0x80)
    data[0x80:0x84] = b"PE\0\0"
    struct.pack_into("<HHIIIHH", data, 0x84, machine, 1, 0, 0, 0, 0xF0, 0x2022)
    optional = 0x98
    struct.pack_into("<H", data, optional, 0x20B)
    struct.pack_into("<I", data, optional + 60, 0x200)
    struct.pack_into("<I", data, optional + 108, 16)
    if export_present:
        struct.pack_into("<II", data, optional + 112, 0x1000, 0x400)
    if imports:
        struct.pack_into("<II", data, optional + 120, 0x2600, (len(imports) + 1) * 20)
    if delay:
        struct.pack_into("<II", data, optional + 112 + 13 * 8, 0x2900, 32)
    section = optional + 0xF0
    data[section:section + 8] = b".test\0\0\0"
    struct.pack_into("<IIII", data, section + 8, 0x20000, 0x1000, 0x20000, 0x200)
    struct.pack_into("<I", data, section + 36, 0x60000020)

    def offset(rva: int) -> int:
        return 0x200 + rva - 0x1000

    # The export directory includes forwarder strings at 0x1300..0x13ff.
    struct.pack_into("<IIHH7I", data, offset(0x1000), 0, 0, 0, 0,
                     0x1090, base, len(slots), len(names), 0x1400, 0x6000, 0x8000)
    data[offset(0x1090):offset(0x1090) + 9] = b"test.dll\0"
    struct.pack_into(f"<{len(slots)}I", data, offset(0x1400), *slots)
    cursor = 0xA000
    for index, (name, eat_index) in enumerate(names):
        encoded = name.encode("ascii") + b"\0"
        struct.pack_into("<I", data, offset(0x6000) + 4 * index, cursor)
        struct.pack_into("<H", data, offset(0x8000) + 2 * index, eat_index)
        data[offset(cursor):offset(cursor) + len(encoded)] = encoded
        cursor += len(encoded)
    for index, name in enumerate(imports):
        name_rva = 0x2800 + 0x60 * index
        struct.pack_into("<5I", data, offset(0x2600) + 20 * index, 0x2700, 0, 0, name_rva, 0x2710)
        encoded = name.encode("ascii") + b"\0"
        data[offset(name_rva):offset(name_rva) + len(encoded)] = encoded
    data[offset(0x1300):offset(0x1300) + 13] = b"XCGUI.XThing\0"
    data[offset(0x5000)] = 0xC3
    path.write_bytes(data)
    return path


class LayoutTests(unittest.TestCase):
    def test_preserves_sparse_original_ordinals_instead_of_renumbering(self):
        layout = expected_subset_layout({"A": 2, "B": 7, "C": 9}, {"A", "C"})
        self.assertEqual((layout.base, layout.slot_count), (2, 8))
        self.assertEqual(layout.ordinals, {"A": 2, "C": 9})
        self.assertEqual(layout.empty_ordinals, (3, 4, 5, 6, 7, 8))

    def test_single_export_has_one_slot_and_no_holes(self):
        layout = expected_subset_layout({"A": 2, "B": 7}, {"B"})
        self.assertEqual((layout.base, layout.slot_count, layout.ordinals, layout.empty_ordinals),
                         (7, 1, {"B": 7}, ()))

    def test_rejects_empty_subset(self):
        with self.assertRaises(ValueError):
            expected_subset_layout({"A": 2}, set())

    def test_rejects_unknown_name(self):
        with self.assertRaises(ValueError):
            expected_subset_layout({"A": 2}, {"Unknown"})

    def test_rejects_duplicate_original_ordinals_even_outside_subset(self):
        with self.assertRaises(ValueError):
            expected_subset_layout({"A": 2, "B": 7, "C": 7}, {"A"})

    def test_rejects_empty_original_or_implemented_name(self):
        for original, accepted in (({"": 2}, {""}), ({" ": 2}, {" "}), ({"A": 2, "": 3}, {"A"})):
            with self.subTest(original=original), self.assertRaises(ValueError):
                expected_subset_layout(original, accepted)

    def test_rejects_non_lookupable_original_ordinals(self):
        for ordinal in (0, -1, 65536, True, 2.0, "2"):
            with self.subTest(ordinal=ordinal), self.assertRaises(ValueError):
                expected_subset_layout({"A": ordinal}, {"A"})


class PEContractTests(unittest.TestCase):
    def setUp(self):
        self.temp = tempfile.TemporaryDirectory(dir=os.environ.get("TASK3_TEST_TMP"))
        self.addCleanup(self.temp.cleanup)
        self.path = Path(self.temp.name) / "fixture.dll"
        self.original = {"A": 2, "B": 7, "C": 9}

    def image(self, **options):
        return PEImage(pe_fixture(self.path, **options))

    def validate(self, **options):
        return validate_subset_exports(self.image(**options), self.original, {"A", "C"})

    def test_accepts_sparse_image_and_exposes_every_slot_including_zero(self):
        image = self.image()
        self.assertEqual(image.export_base, 2)
        self.assertEqual(image.export_rvas_by_ordinal,
                         {2: 0x1800, 3: 0, 4: 0, 5: 0, 6: 0, 7: 0, 8: 0, 9: 0x1810})
        self.assertEqual(image.export_names(), ["A", "C"])
        self.assertEqual(image.export_ordinals, {"A": 2, "C": 9})
        layout = validate_subset_exports(image, self.original, {"A", "C"})
        self.assertEqual((layout.base, layout.slot_count, len(layout.ordinals)), (2, 8, 2))

    def test_inspection_counts_only_named_implemented_entries(self):
        pe_fixture(self.path)
        report = inspect(self.path, None, original_ordinals=self.original, implemented_names={"A", "C"})
        self.assertEqual((len(report["exports"]), report["export_base"], report["export_slots"],
                          report["export_holes"]), (2, 2, 8, [3, 4, 5, 6, 7, 8]))

    def test_rejects_compact_table_even_when_name_count_matches(self):
        with self.assertRaises(PEError):
            self.validate(slots=(0x1800, 0x1810), names=(("A", 0), ("C", 1)))

    def test_rejects_shifted_base_even_when_every_rva_is_valid(self):
        with self.assertRaises(PEError):
            self.validate(base=3)

    def test_rejects_wrong_actual_ordinal_with_correct_base_and_slot_count(self):
        with self.assertRaises(PEError):
            self.validate(slots=(0x1800, 0x1810, 0, 0, 0, 0, 0, 0), names=(("A", 0), ("C", 1)))

    def test_rejects_swapped_original_ordinals_with_all_slots_nonzero_as_expected(self):
        with self.assertRaises(PEError):
            self.validate(names=(("A", 7), ("C", 0)))

    def test_rejects_named_null(self):
        with self.assertRaises(PEError):
            self.validate(slots=(0, 0, 0, 0, 0, 0, 0, 0x1810))

    def test_rejects_named_forwarder(self):
        with self.assertRaises(PEError):
            self.validate(slots=(0x1300, 0, 0, 0, 0, 0, 0, 0x1810))

    def test_rejects_nonzero_unnamed_hole(self):
        with self.assertRaises(PEError):
            self.validate(slots=(0x1800, 0, 0, 0, 0, 0x1810, 0, 0x1810))

    def test_rejects_unnamed_forwarder_hole(self):
        with self.assertRaises(PEError):
            self.validate(slots=(0x1800, 0x1300, 0, 0, 0, 0, 0, 0x1810))

    def test_rejects_unnamed_extra_slot_even_when_zero(self):
        with self.assertRaises(PEError):
            self.validate(slots=(0x1800, 0, 0, 0, 0, 0, 0, 0x1810, 0))

    def test_rejects_unknown_name_in_expected_hole(self):
        with self.assertRaises(PEError):
            self.validate(names=(("A", 0), ("B", 5), ("C", 7)))

    def test_rejects_missing_name(self):
        with self.assertRaises(PEError):
            self.validate(names=(("A", 0),))

    def test_rejects_empty_export_directory(self):
        with self.assertRaises(PEError):
            self.validate(export_present=False)

    def test_rejects_duplicate_names_with_distinct_ordinals(self):
        with self.assertRaises(PEError):
            self.validate(names=(("A", 0), ("A", 7)))

    def test_rejects_duplicate_ordinal_indexes_with_distinct_names(self):
        with self.assertRaises(PEError):
            self.validate(names=(("A", 0), ("C", 0)))

    def test_rejects_empty_export_name(self):
        with self.assertRaises(PEError):
            self.validate(names=(("", 0), ("C", 7)))

    def test_rejects_ordinal_index_outside_function_table(self):
        with self.assertRaises(PEError):
            self.validate(names=(("A", 0), ("C", 8)))

    def test_rejects_unmapped_named_target(self):
        with self.assertRaises(PEError):
            self.validate(slots=(0xFFFFFFFF, 0, 0, 0, 0, 0, 0, 0x1810))

    def test_keeps_distinct_ordinal_aliases_legal_without_claiming_abi_closure(self):
        layout = self.validate(slots=(0x1800, 0, 0, 0, 0, 0, 0, 0x1800))
        self.assertEqual(layout.ordinals, {"A": 2, "C": 9})

    def test_preserves_no_original_import_rule_case_insensitively(self):
        for imports in (("XCGUI.dll",), ("xCgUi.DlL",)):
            with self.subTest(imports=imports), self.assertRaises(PEError):
                inspect(pe_fixture(self.path, imports=imports), None)

    def test_preserves_no_delay_import_rule(self):
        with self.assertRaises(PEError):
            inspect(pe_fixture(self.path, delay=True), None)

    def test_preserves_x64_rule(self):
        with self.assertRaises(PEError):
            inspect(pe_fixture(self.path, machine=0x14C), None)

    def test_preserves_expected_static_rebuilt_dependency_rule(self):
        with self.assertRaises(PEError):
            inspect(pe_fixture(self.path), "XCGUI_rebuilt.dll")
        report = inspect(pe_fixture(self.path, imports=("XCGUI_rebuilt.dll",)), "XCGUI_rebuilt.dll")
        self.assertEqual(report["imports"], ["XCGUI_rebuilt.dll"])

    def test_rejects_truncated_eat_instead_of_silently_omitting_holes(self):
        pe_fixture(self.path)
        data = bytearray(self.path.read_bytes())
        struct.pack_into("<I", data, 0x200 + 28, 0x20FFC)
        self.path.write_bytes(data)
        with self.assertRaisesRegex(PEError, "unmapped RVA"):
            validate_subset_exports(PEImage(self.path), self.original, {"A", "C"})


class MetadataTests(unittest.TestCase):
    def setUp(self):
        self.temp = tempfile.TemporaryDirectory(dir=os.environ.get("TASK3_TEST_TMP"))
        self.addCleanup(self.temp.cleanup)
        self.path = Path(self.temp.name) / "exports.json"

    def load(self, entries):
        self.path.write_text(json.dumps({"named_entries": entries}), encoding="utf-8")
        return load_original_ordinals(self.path)

    def test_reads_original_ordinal_not_list_position_or_va(self):
        self.assertEqual(self.load([{"name": "C", "ordinal": 9, "va": "0x180001800"},
                                    {"name": "A", "ordinal": 2, "va": "0x180001800"}]), {"C": 9, "A": 2})

    def test_rejects_duplicate_metadata_name_before_dictionary_can_hide_it(self):
        with self.assertRaises(ValueError):
            self.load([{"name": "A", "ordinal": 2}, {"name": "A", "ordinal": 9}])

    def test_rejects_duplicate_metadata_ordinal(self):
        with self.assertRaises(ValueError):
            self.load([{"name": "A", "ordinal": 2}, {"name": "C", "ordinal": 2}])

    def test_rejects_empty_metadata(self):
        with self.assertRaises(ValueError):
            self.load([])

    def test_rejects_malformed_metadata_as_value_error(self):
        for entry in ({"name": "A"}, {"ordinal": 2}, {"name": "A", "ordinal": None}):
            with self.subTest(entry=entry), self.assertRaises(ValueError):
                self.load([entry])


class CommandLineTests(unittest.TestCase):
    """Catch a main() that skips validation or continues to count holes as APIs."""
    def setUp(self):
        import api_catalog
        self.temp = tempfile.TemporaryDirectory(dir=os.environ.get("TASK3_TEST_TMP"))
        self.addCleanup(self.temp.cleanup)
        self.directory = Path(self.temp.name)
        self.original_path = Path(api_catalog.__file__).resolve().parents[1].parent / "xcgui_recovered/exports.json"
        entries = json.loads(self.original_path.read_text(encoding="utf-8-sig"))["named_entries"]
        self.accepted = sorted((e for e in entries if e["name"] in api_catalog.ALL_APIS), key=lambda e: e["name"])
        self.ordinals = {entry["ordinal"] for entry in self.accepted}
        self.base = min(self.ordinals)
        self.slot_count = max(self.ordinals) - self.base + 1
        self.holes = sorted(set(range(self.base, self.base + self.slot_count)) - self.ordinals)
        self.dll = self.directory / "XCGUI_rebuilt.dll"
        self.test = pe_fixture(self.directory / "static.exe", imports=("XCGUI_rebuilt.dll",), export_present=False)
        self.load_test = pe_fixture(self.directory / "dynamic.exe", export_present=False)

    def test_full_original_export_fixture_preserves_names_and_ordinals(self):
        entries = json.loads(self.original_path.read_text(encoding="utf-8-sig"))["named_entries"]
        base = min(entry["ordinal"] for entry in entries)
        slots = (0x5000,) * (max(entry["ordinal"] for entry in entries) - base + 1)
        names = tuple((entry["name"], entry["ordinal"] - base) for entry in entries)
        pe_fixture(self.dll, base=base, slots=slots, names=names)
        image = PEImage(self.dll)
        self.assertEqual(set(image.export_names()), {entry["name"] for entry in entries})
        self.assertEqual(image.export_ordinals, {entry["name"]: entry["ordinal"] for entry in entries})

    def write_dll(self, *, compact=False, nonzero_hole=False):
        if compact:
            slots = [0x5000] * len(self.accepted)
            names = tuple((entry["name"], index) for index, entry in enumerate(self.accepted))
            return pe_fixture(self.dll, base=1, slots=tuple(slots), names=names)
        # Derive directly from original metadata, independently of the layout helper.
        slots = [0] * self.slot_count
        for entry in self.accepted:
            slots[entry["ordinal"] - self.base] = 0x5000
        if nonzero_hole:
            self.assertTrue(self.holes, "negative hole fixture requires a partial export set")
            slots[self.holes[0] - self.base] = 0x5000
        names = tuple((entry["name"], entry["ordinal"] - self.base) for entry in self.accepted)
        return pe_fixture(self.dll, base=self.base, slots=tuple(slots), names=names)

    def run_checker(self):
        return subprocess.run([sys.executable, "-B", str(TOOLS / "check_binary.py"),
                               "--dll", str(self.dll), "--test", str(self.test),
                               "--load-test", str(self.load_test), "--original-exports", str(self.original_path)],
                              capture_output=True, text=True, encoding="utf-8")

    def test_cli_accepts_current_sparse_exports_without_counting_holes(self):
        self.write_dll()
        result = self.run_checker()
        self.assertEqual(result.returncode, 0, result.stdout + result.stderr)
        self.assertIn(f"PASS exports {len(self.accepted)}, base={self.base}, slots={self.slot_count}, "
                      f"unnamed zero holes={len(self.holes)}, original-ordinal mismatches=0", result.stdout)

    def test_cli_rejects_compact_ordinals_for_current_exports(self):
        self.write_dll(compact=True)
        result = self.run_checker()
        self.assertEqual(result.returncode, 1, result.stdout + result.stderr)
        self.assertIn("sparse export layout mismatch", result.stderr)

    def test_cli_rejects_hidden_implementation_in_zero_hole(self):
        self.write_dll(nonzero_hole=True)
        result = self.run_checker()
        self.assertEqual(result.returncode, 1, result.stdout + result.stderr)
        self.assertIn("unnamed export holes must be zero", result.stderr)

    def test_cli_rejects_dynamic_executable_with_static_rebuilt_import(self):
        self.write_dll()
        pe_fixture(self.load_test, imports=("XCGUI_rebuilt.dll",), export_present=False)
        result = self.run_checker()
        self.assertEqual(result.returncode, 1, result.stdout + result.stderr)
        self.assertIn("static rebuilt import", result.stderr)


class CoreMessagesComparatorTests(unittest.TestCase):
    """Recorded original observations must survive strict parsing and comparison."""
    # Literal records from the first isolated original run, before implementation.
    OBSERVATIONS = """OBS|sync-negative|msg=32839|w=fedcba9876543210|l=87654321abcdef01|owner=1
OBS|sync-positive|msg=32840|w=12345678abcdef90|l=ffffffffffffffef|owner=1
OBS|sync-results|negative=f123456789abcdef|positive=12345678fedcba98|calls=2
OBS|post-enqueued|first=1|second=1|before=2
OBS|post-first|msg=32841|w=fedcba9876543210|l=87654321abcdef01|owner=1
OBS|post-second|msg=32841|w=fedcba987654320f|l=87654321abcdef02|owner=1
OBS|nested-outer|msg=32842|w=0000000000000013|l=ffffffffffffffe9|owner=1
OBS|nested-inner|msg=32843|w=fedcba9876543210|l=87654321abcdef01|owner=1
OBS|nested-results|outer=12345678fedcba98|inner=f123456789abcdef
OBS|cross-send|msg=32844|w=fedcba9876543210|l=87654321abcdef01|owner=1
OBS|cross-send-result|blocked=1|result=f123456789abcdef|different-thread=1
OBS|cross-post-enqueued|first=1|second=1|before=7
OBS|cross-post-first|msg=32845|w=8000000000000001|l=ffffffffffffffe1|owner=1
OBS|cross-post-second|msg=32845|w=8000000000000002|l=ffffffffffffffe0|owner=1
OBS|destroy-handler|msg=32846|w=fedcba9876543210|l=87654321abcdef01|owner=1
OBS|destroy-result|result=f123456789abcdef|live=0
OBS|quit-0|get=0|msg=18|code32=00000000|hwnd-null=1|l=0
OBS|quit-37|get=0|msg=18|code32=00000025|hwnd-null=1|l=0
OBS|quit--123456789|get=0|msg=18|code32=f8a432eb|hwnd-null=1|l=0
OBS|quit-worker|get=0|msg=18|code32=ffffffff|ui-quit=0|different-thread=1
"""
    COMMON = """ORDINAL|XC_SendMessage|388|equal=1
ORDINAL|XC_PostMessage|383|equal=1
ORDINAL|XC_PostQuitMessage|384|equal=1
CALL|XC_SendMessage|count=6
CALL|XC_PostMessage|count=4
CALL|XC_PostQuitMessage|count=4
RESULT=PASS checks=32 failures=0
"""

    def setUp(self):
        from compare_core_messages_oracle import validate_output, compare_outputs
        self.validate = validate_output
        self.compare = compare_outputs
        self.rebuilt = self.OBSERVATIONS + self.COMMON + "SAFETY|invalid=null,forged,stale|send=0|post=0|queued=0\n"
        self.oracle = ("ORIGINAL_LOAD|sha256=fd3e5d32244633d77342265b7e210486678219a06d3fc630049f6dab0e1f880d|path=I:/XCGUI.dll\n" +
                       self.OBSERVATIONS + self.COMMON)

    def test_messages_accept_complete_original_rebuilt_and_package(self):
        original = self.validate(self.oracle, "", 0, "oracle")
        for role in ("rebuilt", "package"):
            self.compare(original, self.validate(self.rebuilt, "", 0, role))
        self.assertEqual(len(original["observations"]), 20)

    def test_messages_reject_empty_verdict_only_missing_and_duplicate_observations(self):
        for output in ("", "RESULT=PASS checks=32 failures=0\n",
                       self.rebuilt.replace(self.OBSERVATIONS.splitlines()[0] + "\n", ""),
                       self.rebuilt + self.OBSERVATIONS.splitlines()[0] + "\n"):
            with self.subTest(output=output[:80]), self.assertRaises(ValueError):
                self.validate(output, "", 0, "rebuilt")

    def test_messages_reject_missing_zero_duplicate_or_unexpected_api(self):
        for old, new in (("CALL|XC_PostMessage|count=4\n", ""),
                         ("CALL|XC_PostMessage|count=4", "CALL|XC_PostMessage|count=0"),
                         ("CALL|XC_PostMessage|count=4", "CALL|XC_PostMessage|count=4\nCALL|XC_PostMessage|count=4"),
                         ("CALL|XC_PostMessage|count=4", "CALL|Unknown|count=4")):
            with self.subTest(new=new), self.assertRaises(ValueError):
                self.validate(self.rebuilt.replace(old, new), "", 0, "rebuilt")

    def test_messages_reject_bad_ordinals_verdict_exit_stderr_and_missing_safety(self):
        for text, stderr, code in ((self.rebuilt.replace("|383|equal=1", "|384|equal=1"), "", 0),
                                   (self.rebuilt.replace("RESULT=PASS", "RESULT=FAIL"), "", 0),
                                   (self.rebuilt, "", 1), (self.rebuilt, "FAIL payload", 0),
                                   (self.OBSERVATIONS + self.COMMON, "", 0)):
            with self.subTest(code=code, stderr=stderr), self.assertRaises(ValueError):
                self.validate(text, stderr, code, "rebuilt")

    def test_messages_reject_changed_payload_and_record_order(self):
        original = self.validate(self.oracle, "", 0, "oracle")
        lines = self.OBSERVATIONS.splitlines(keepends=True)
        swapped = self.rebuilt.replace(lines[4] + lines[5], lines[5] + lines[4])
        for text in (self.rebuilt.replace("w=fedcba9876543210", "w=0000000076543210"), swapped):
            rebuilt = self.validate(text, "", 0, "rebuilt")
            with self.assertRaises(ValueError):
                self.compare(original, rebuilt)

    def test_messages_reject_missing_original_gate_or_original_in_normal_output(self):
        for output, role in ((self.OBSERVATIONS + self.COMMON, "oracle"), (self.oracle, "rebuilt")):
            with self.assertRaises(ValueError):
                self.validate(output, "", 0, role)


if __name__ == "__main__":
    unittest.main()
