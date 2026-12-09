"""Check the verified development subset against SDK and undocumented x64 evidence.

Checks the shipped declarations by default. An external SDK header is optional.
"""
from __future__ import annotations

import argparse
import csv
import re
import sys
from pathlib import Path
from api_catalog import ALL_APIS, UNDOCUMENTED_APIS
from sdk_declarations import declaration_pattern


def normalize(text: str) -> str:
    return re.sub(r"\s+", " ", text).strip()


def extract(path: Path, macro: str) -> dict[str, tuple[str, str]]:
    text = path.read_text(encoding="utf-8-sig")
    found = {}
    for match in declaration_pattern(macro).finditer(text):
        name = match.group(2)
        if name in found:
            raise ValueError(f"duplicate declaration: {name}")
        found[name] = (normalize(match.group(1)), normalize(match.group(3)))
    return found


def main() -> int:
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--sdk-header", type=Path, help="Also compare public signatures with a local SDK header")
    args = parser.parse_args()
    project = Path(__file__).resolve().parents[1]
    try:
        public = extract(project / "include" / "xcgui_rebuild.h", "XC_API")
        undocumented = extract(project / "include" / "xcgui_undocumented.h", "XCGUI_UNDOCUMENTED_API")
        sdk = extract(args.sdk_header, "XC_API") if args.sdk_header is not None else None
        with (project / "docs" / "undocumented-abi.csv").open(encoding="utf-8-sig", newline="") as stream:
            evidence = {row["name"]: row for row in csv.DictReader(stream)}
        definition = (project / "src" / "exports.def").read_text(encoding="utf-8-sig")
        exported = re.findall(r"^\s*(\w+)(?:\s+@\d+)?(?:\s+NONAME)?\s*$", definition, re.MULTILINE)
        exported = [name for name in exported if name not in {"LIBRARY", "EXPORTS"}]
        if len(exported) != len(ALL_APIS) or set(exported) != ALL_APIS:
            raise ValueError(f"Current .def is not the verified {len(ALL_APIS)}-API subset")
        for name in sorted(ALL_APIS):
            if name in UNDOCUMENTED_APIS:
                row = evidence.get(name)
                if not row or not row.get("x64_evidence") or not row.get("static_artifact"):
                    raise ValueError(f"missing undocumented x64 ABI evidence: {name}")
                declaration = undocumented.get(name)
                expected = (row["return_type"], normalize(row["parameters"]))
                if declaration != expected:
                    raise ValueError(f"undocumented declaration/evidence mismatch: {name}: {declaration} != {expected}")
                continue
            if name not in public:
                raise ValueError(f"public declaration missing: {name}")
            if sdk is not None and public[name] != sdk.get(name):
                raise ValueError(f"SDK ABI mismatch: {name}: {public[name]} != {sdk.get(name)}")
        print(f"PASS {len(ALL_APIS)} export declarations match the export list, including "
              f"{len(UNDOCUMENTED_APIS)} supplemental signatures")
        if sdk is not None:
            print(f"PASS {len(ALL_APIS - UNDOCUMENTED_APIS)} public signatures match the supplied SDK header")
        return 0
    except (OSError, ValueError, UnicodeError, csv.Error) as error:
        print(f"FAIL ABI: {error}", file=sys.stderr)
        return 1


if __name__ == "__main__":
    raise SystemExit(main())
