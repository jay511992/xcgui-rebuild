"""Read-only verification of the generated ledger against the original export dump.

This does not generate coverage or substitute for actual DLL behavior tests.
"""
from __future__ import annotations

import csv
import json
import sys
from collections import Counter
from pathlib import Path

sys.dont_write_bytecode = True
from api_catalog import ALL_APIS, VERIFIED_APIS, PENDING_BEHAVIOR_APIS, ORACLE_COMPARED_APIS, PHASE1_APIS, XML_APIS
ORACLE_VERIFIED = ORACLE_COMPARED_APIS

PROJECT = Path(__file__).resolve().parents[1]
ROOT = PROJECT.parent


def require(condition: bool, message: str) -> None:
    if not condition:
        raise ValueError(message)


def main() -> int:
    try:
        entries = json.loads((ROOT / "xcgui_recovered" / "exports.json").read_text(encoding="utf-8-sig"))["named_entries"]
        with (PROJECT / "docs" / "coverage.csv").open(encoding="utf-8-sig", newline="") as stream:
            rows = list(csv.DictReader(stream))
        markdown = (PROJECT / "docs" / "COVERAGE.md").read_text(encoding="utf-8-sig")
        names = [row["name"] for row in rows]
        require(len(rows) == 2006 and len(set(names)) == 2006, "ledger must contain 2006 unique names")
        require(names == [entry["name"] for entry in entries], "ledger differs from the original ordered export table")
        status = Counter(row["status"] for row in rows)
        implemented = len(VERIFIED_APIS)
        require(VERIFIED_APIS | PENDING_BEHAVIOR_APIS == ALL_APIS and
                not VERIFIED_APIS & PENDING_BEHAVIOR_APIS, "exported behavioral status partition differs")
        require(status == {"implemented": implemented, "not_implemented": 2006 - implemented},
                f"incorrect status counts: {dict(status)}")
        require({row["name"] for row in rows if row["status"] == "implemented"} == VERIFIED_APIS,
                f"implemented name set differs from the verified {implemented}-export catalogue")
        for index, (row, entry) in enumerate(zip(rows, entries), 1):
            require(row["order"] == str(index) and row["ordinal"] == str(entry["ordinal"]) and row["va"] == str(entry["va"]),
                    f"original export identity differs: {row['name']}")
            family_index = row["name"].find("_")
            expected_family = row["name"][:family_index + 1] if family_index > 0 else "OTHER"
            require(row["family"] == expected_family, f"incorrect family: {row['name']}")
            line = f"| {index} | `{row['name']}` | {row['family']} | {row['status']} | {row['phase']} | {row['dependency_or_blocker']} |"
            require(line in markdown, f"CSV/Markdown disagreement: {row['name']}")
            if row["name"] in PHASE1_APIS:
                require(row["phase"].startswith("phase 1 "), "legacy API moved out of phase 1")
            if row["name"] in XML_APIS:
                require(row["phase"].startswith("phase 2 "), "new XML API must remain in phase 2")
            if row["name"] in ORACLE_VERIFIED:
                require(row["status"] == "implemented" and row["dependency_or_blocker"].startswith("implemented:"),
                        f"oracle-verified API not recorded as implemented: {row['name']}")
                require("isolated original" in row["dependency_or_blocker"],
                        f"oracle evidence note missing: {row['name']}")
        phase_numbers = Counter(int(row["phase"].split()[1]) for row in rows)
        require(phase_numbers == {1: 16, 2: 55, 3: 1185, 4: 301, 5: 449}, f"phase classification changed: {dict(phase_numbers)}")
        phase2 = [row for row in rows if row["phase"].startswith("phase 2 ")]
        categories = Counter("XC_Load*" if row["name"].startswith("XC_Load") else row["family"] + "*" for row in phase2)
        require(categories == {"XTemp_*": 13, "XC_Load*": 27, "XLayout_*": 7, "XRes_*": 8},
                f"incorrect phase-2 taxonomy: {dict(categories)}")
        phase2_implemented = {row["name"] for row in phase2 if row["status"] == "implemented"}
        require(phase2_implemented == XML_APIS | {"XRes_EnableDelayLoad", "XRes_SetLoadFileCallback"},
                "phase 2 must contain exactly the six XML APIs and two file-loading controls")
        pending_temp = sorted(row["name"] for row in rows if row["family"] == "XTemp_" and row["status"] == "not_implemented")
        expected_temp = sorted(entry["name"] for entry in entries if entry["name"].startswith("XTemp_") and entry["name"] not in VERIFIED_APIS)
        require(pending_temp == expected_temp and len(pending_temp) == 7, "incorrect remaining XTemp_* set")
        phases = {}
        for phase in sorted({row["phase"] for row in rows}):
            group = [row for row in rows if row["phase"] == phase]
            done = sum(row["status"] == "implemented" for row in group)
            require(f"| {phase} | {len(group)} | {done} | {len(group) - done} |" in markdown,
                    f"Markdown phase summary differs: {phase}")
            phases[phase] = {"total": len(group), "implemented": done, "not_implemented": len(group) - done}
        print(f"PASS coverage: 2006 unique exports; implemented={implemented}; "
              f"not_implemented={2006 - implemented}; remaining XTemp_*=7")
        print("PASS phase 2: 55 total = 13 XTemp_* + 27 XC_Load* + 7 XLayout_* + 8 XRes_*; "
              f"{sum(row['status'] == 'implemented' for row in phase2)} implemented, "
              f"{sum(row['status'] != 'implemented' for row in phase2)} pending")
        print("PASS CSV and Markdown identities/statuses/phases agree with the read-only original export dump")
        print(json.dumps({"total": len(rows), "statuses": dict(status), "remaining_XTemp": pending_temp,
                          "phase2_categories": dict(categories), "phases": phases}, ensure_ascii=False, indent=2))
        return 0
    except (OSError, ValueError, KeyError, csv.Error) as error:
        print(f"FAIL coverage: {error}", file=sys.stderr)
        return 1


if __name__ == "__main__":
    raise SystemExit(main())
