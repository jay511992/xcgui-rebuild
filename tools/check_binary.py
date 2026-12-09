"""Offline PE inspections for the rebuilt DLL and its test executable.

Checks architecture, exact export names, and import dependencies without
loading either image. Standard library only.
"""
from __future__ import annotations

import argparse
import json
import struct
import sys
from pathlib import Path

from api_catalog import ALL_APIS
from export_contract import ExportLayout, expected_subset_layout, load_original_ordinals

EXPECTED_EXPORTS = ALL_APIS


class PEError(ValueError):
    pass


class PEImage:
    def __init__(self, path: Path):
        self.path = path
        self.data = path.read_bytes()
        if len(self.data) < 0x40 or self.data[:2] != b"MZ":
            raise PEError("not a DOS/PE image")
        pe = self.u32(0x3C)
        self.check(pe, 24)
        if self.data[pe : pe + 4] != b"PE\0\0":
            raise PEError("missing PE signature")
        self.machine = self.u16(pe + 4)
        section_count = self.u16(pe + 6)
        optional_size = self.u16(pe + 20)
        self.optional = pe + 24
        self.check(self.optional, optional_size)
        self.magic = self.u16(self.optional)
        if self.magic == 0x20B:
            self.format = "PE32+"
        elif self.magic == 0x10B:
            self.format = "PE32"
        else:
            raise PEError(f"unsupported optional header {self.magic:#x}")
        self.size_of_headers = self.u32(self.optional + 60)
        directory_count = self.u32(self.optional + (108 if self.format == "PE32+" else 92))
        directory_base = self.optional + (112 if self.format == "PE32+" else 96)
        self.directories = []
        for index in range(min(directory_count, 16)):
            self.directories.append(self.unpack("<II", directory_base + 8 * index))
        table = self.optional + optional_size
        self.check(table, section_count * 40)
        self.sections = []
        for index in range(section_count):
            offset = table + 40 * index
            self.sections.append(
                {
                    "name": self.data[offset : offset + 8].split(b"\0", 1)[0].decode("ascii"),
                    "virtual_size": self.u32(offset + 8),
                    "rva": self.u32(offset + 12),
                    "raw_size": self.u32(offset + 16),
                    "raw_offset": self.u32(offset + 20),
                }
            )
        self._exports_parsed = False

    def check(self, offset: int, size: int) -> None:
        if offset < 0 or size < 0 or offset + size > len(self.data):
            raise PEError(f"read outside file: {offset:#x}+{size:#x}")

    def unpack(self, fmt: str, offset: int):
        self.check(offset, struct.calcsize(fmt))
        return struct.unpack_from(fmt, self.data, offset)

    def u16(self, offset: int) -> int:
        return self.unpack("<H", offset)[0]

    def u32(self, offset: int) -> int:
        return self.unpack("<I", offset)[0]

    def offset(self, rva: int) -> int:
        if 0 <= rva < self.size_of_headers:
            self.check(rva, 1)
            return rva
        for section in self.sections:
            span = max(section["virtual_size"], section["raw_size"])
            if section["rva"] <= rva < section["rva"] + span:
                delta = rva - section["rva"]
                if delta >= section["raw_size"]:
                    raise PEError(f"RVA not file-backed: {rva:#x}")
                result = section["raw_offset"] + delta
                self.check(result, 1)
                return result
        raise PEError(f"unmapped RVA: {rva:#x}")

    def cstring(self, rva: int) -> str:
        start = self.offset(rva)
        end = self.data.find(b"\0", start)
        if end < 0:
            raise PEError("unterminated string")
        return self.data[start:end].decode("ascii")

    def export_names(self) -> list[str]:
        if self._exports_parsed:
            return list(self._export_names)
        rva, size = self.directories[0] if self.directories else (0, 0)
        self.export_slots = 0
        self.export_ordinals = {}
        self.export_targets = {}
        self._export_base = 0
        self._export_rvas_by_ordinal = {}
        if not rva:
            self._export_names = []
            self._exports_parsed = True
            return []
        base = self.offset(rva)
        fields = self.unpack("<IIHH7I", base)
        function_count, name_count = fields[6:8]
        functions_rva, names_rva, ordinals_rva = fields[8:11]
        self.export_slots = function_count
        self._export_base = fields[5]
        for index in range(function_count):
            self._export_rvas_by_ordinal[self._export_base + index] = self.u32(self.offset(functions_rva + 4 * index))
        names = []
        seen_names = set()
        seen_ordinals = set()
        for index in range(name_count):
            name_pointer = self.u32(self.offset(names_rva + 4 * index))
            ordinal = self.u16(self.offset(ordinals_rva + 2 * index))
            if ordinal >= function_count:
                raise PEError("export ordinal outside function table")
            if ordinal in seen_ordinals:
                raise PEError("multiple names alias the same export slot")
            seen_ordinals.add(ordinal)
            function_rva = self._export_rvas_by_ordinal[self._export_base + ordinal]
            if function_rva == 0 or rva <= function_rva < rva + size:
                raise PEError("NULL export or forwarded export is not an independent implementation")
            self.offset(function_rva)
            name = self.cstring(name_pointer)
            if not name.strip() or name in seen_names:
                raise PEError(f"empty or duplicate export name: {name!r}")
            seen_names.add(name)
            self.export_ordinals[name] = fields[5] + ordinal
            self.export_targets[name] = function_rva
            names.append(name)
        self._export_names = names
        self._exports_parsed = True
        return list(names)

    @property
    def export_base(self) -> int:
        self.export_names()
        return self._export_base

    @property
    def export_rvas_by_ordinal(self) -> dict[int, int]:
        self.export_names()
        return dict(self._export_rvas_by_ordinal)

    def import_dlls(self) -> list[str]:
        rva, size = self.directories[1] if len(self.directories) > 1 else (0, 0)
        if not rva:
            return []
        result = []
        descriptor = self.offset(rva)
        for index in range(4096):
            self.check(descriptor + index * 20, 20)
            entry = self.unpack("<5I", descriptor + index * 20)
            if not any(entry):
                break
            result.append(self.cstring(entry[3]))
        return result


def validate_subset_exports(image: PEImage, original_ordinals: dict[str, int], implemented_names: set[str]) -> ExportLayout:
    """Require exact names and original slots; every other EAT slot is zero."""
    try:
        layout = expected_subset_layout(original_ordinals, implemented_names)
    except ValueError as error:
        raise PEError(str(error)) from error
    names = image.export_names()
    if len(names) != len(layout.ordinals) or set(names) != layout.ordinals.keys():
        missing = sorted(layout.ordinals.keys() - set(names))
        extra = sorted(set(names) - layout.ordinals.keys())
        raise PEError(f"export set mismatch; missing={missing} extra={extra}")
    if image.export_base != layout.base or image.export_slots != layout.slot_count:
        raise PEError(f"sparse export layout mismatch; base={image.export_base} expected={layout.base}; "
                      f"slots={image.export_slots} expected={layout.slot_count}")
    wrong = {name: (image.export_ordinals[name], ordinal) for name, ordinal in layout.ordinals.items()
             if image.export_ordinals[name] != ordinal}
    if wrong:
        raise PEError(f"original-ordinal mismatches: {wrong}")
    slots = image.export_rvas_by_ordinal
    # export_names already rejects NULL, forwarded and unmapped named targets.
    # The full slot map must also reject implementations hidden in unnamed holes.
    bad_holes = {ordinal: slots[ordinal] for ordinal in layout.empty_ordinals if slots[ordinal] != 0}
    if bad_holes:
        raise PEError(f"unnamed export holes must be zero: {bad_holes}")
    return layout


def inspect(path: Path, expected_import: str | None, *,
            original_ordinals: dict[str, int] | None = None,
            implemented_names: set[str] | None = None) -> dict:
    image = PEImage(path)
    exports = image.export_names()
    imports = image.import_dlls()
    delay_directory = image.directories[13] if len(image.directories) > 13 else (0, 0)
    lowered_imports = {name.casefold(): name for name in imports}
    report = {
        "path": str(path),
        "size": len(image.data),
        "machine": f"0x{image.machine:04x}",
        "format": image.format,
        "exports": sorted(exports),
        "export_base": image.export_base,
        "export_slots": image.export_slots,
        "export_ordinals": dict(image.export_ordinals),
        "export_holes": [ordinal for ordinal, target in image.export_rvas_by_ordinal.items() if target == 0],
        "imports": imports,
        "delay_import_directory": {"rva": delay_directory[0], "size": delay_directory[1]},
    }
    if image.machine != 0x8664:
        raise PEError(f"{path.name}: not x64 (machine={image.machine:#x})")
    if image.format != "PE32+":
        raise PEError(f"{path.name}: not PE32+")
    if any(delay_directory):
        raise PEError(f"{path.name}: unexpected delayed imports; inspection will not skip dependencies")
    if "xcgui.dll" in lowered_imports:
        raise PEError(f"{path.name}: imports the original XCGUI.dll")
    if expected_import is not None and expected_import.casefold() not in lowered_imports:
        raise PEError(f"{path.name}: missing import {expected_import}")
    if original_ordinals is not None or implemented_names is not None:
        if original_ordinals is None or implemented_names is None:
            raise PEError("subset inspection requires both original ordinals and implemented names")
        validate_subset_exports(image, original_ordinals, implemented_names)
    return report


def main() -> int:
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--dll", type=Path, required=True)
    parser.add_argument("--test", type=Path, action="append", required=True)
    parser.add_argument("--load-test", type=Path, action="append", default=[], help="dynamic unload tests must NOT statically import rebuilt DLL")
    parser.add_argument("--original-exports", type=Path,
                        default=Path(__file__).resolve().parents[2] / "xcgui_recovered" / "exports.json",
                        help="read-only original named_entries metadata for the sparse subset contract")
    args = parser.parse_args()
    try:
        original_ordinals = load_original_ordinals(args.original_exports)
        dll = inspect(args.dll, expected_import=None, original_ordinals=original_ordinals,
                      implemented_names=set(EXPECTED_EXPORTS))
        tests = [inspect(path, expected_import="XCGUI_rebuilt.dll") for path in args.test]
        load_tests = [inspect(path, expected_import=None) for path in args.load_test]
        for test in load_tests:
            if "xcgui_rebuilt.dll" in {name.casefold() for name in test["imports"]}:
                raise PEError(f"{Path(test['path']).name}: static rebuilt import prevents real unload test")
        print(f"PASS architecture dll={dll['format']}/{dll['machine']}; {len(tests)} x64 test executables")
        print(f"PASS dynamic architecture: {len(load_tests)} x64 load/unload test executables without a static rebuilt import")
        print(f"PASS exports {len(dll['exports'])}, base={dll['export_base']}, slots={dll['export_slots']}, "
              f"unnamed zero holes={len(dll['export_holes'])}, original-ordinal mismatches=0, no forwarders: {', '.join(dll['exports'])}")
        print(f"PASS dll imports: {', '.join(dll['imports']) or '(none)'}")
        for test in tests:
            print(f"PASS {Path(test['path']).name} imports: {', '.join(test['imports'])}")
        for test in load_tests:
            print(f"PASS dynamic {Path(test['path']).name} imports: {', '.join(test['imports'])}")
        print("PASS no inspected image imports XCGUI.dll; no delayed imports")
        print(json.dumps({"dll": dll, "tests": tests, "load_tests": load_tests}, ensure_ascii=True, indent=2))
        return 0
    except (OSError, ValueError, UnicodeError, struct.error) as error:
        print(f"FAIL {type(error).__name__}: {error}", file=sys.stderr)
        return 1


if __name__ == "__main__":
    raise SystemExit(main())
