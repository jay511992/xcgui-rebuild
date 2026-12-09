"""Read-only project census and live packaged smoke for the repair plan."""
from __future__ import annotations

import argparse
import csv
import hashlib
import json
import os
import re
import subprocess
import sys
import time
from collections import Counter, defaultdict
from datetime import datetime
from pathlib import Path

sys.dont_write_bytecode = True
HERE = Path(__file__).resolve().parent
PROJECT = HERE.parents[3]
WORKSPACE = PROJECT.parent
sys.path.insert(0, str(PROJECT / "tools"))
from api_catalog import ALL_APIS, DRAW_GDIPLUS_APIS, ORACLE_COMPARED_APIS
from check_binary import PEImage, inspect


def digest(path: Path) -> str:
    return hashlib.sha256(path.read_bytes()).hexdigest()


def load(path: Path):
    return json.loads(path.read_text(encoding="utf-8-sig"))


def save(path: Path, value) -> None:
    path.write_text(json.dumps(value, ensure_ascii=False, indent=2) + "\n", encoding="utf-8")


def read_csv(path: Path) -> list[dict[str, str]]:
    with path.open(encoding="utf-8-sig", newline="") as stream:
        return list(csv.DictReader(stream))


def census() -> dict:
    original = load(WORKSPACE / "xcgui_recovered" / "exports.json")
    entries = original["named_entries"]
    ledger = read_csv(PROJECT / "docs" / "coverage.csv")
    abi = read_csv(PROJECT / "docs" / "abi-inventory.csv")
    names = {entry["name"] for entry in entries}
    assert len(entries) == len(names) == 2006
    assert [row["name"] for row in ledger] == [entry["name"] for entry in entries]
    assert {row["name"] for row in abi} == names
    published = {row["name"] for row in ledger if row["status"] == "implemented"}
    definition = (PROJECT / "src" / "exports.def").read_text(encoding="utf-8-sig")
    declared = set(re.findall(r"^\s*(\w+)(?:\s+@\d+)?(?:\s+NONAME)?\s*$", definition, re.M))
    declared -= {"LIBRARY", "EXPORTS"}
    image = PEImage(PROJECT / "dist" / "x64" / "XCGUI_rebuilt.dll")
    packaged = set(image.export_names())
    assert packaged == published
    assert declared == set(ALL_APIS)
    assert declared - published == set(DRAW_GDIPLUS_APIS)
    by_abi = {row["name"]: row for row in abi}
    by_ledger = {row["name"]: row for row in ledger}
    families = defaultdict(Counter)
    backlog = []
    for order, entry in enumerate(entries, 1):
        name = entry["name"]
        family = by_abi[name]["family"]
        families[family]["total"] += 1
        families[family]["published" if name in published else "pending"] += 1
        if name in declared - published:
            families[family]["scoped_candidate"] += 1
        if name not in published:
            artifact = WORKSPACE / "xcgui_recovered" / entry["artifact_path"]
            assert artifact.is_file() and artifact.stat().st_size
            backlog.append({
                "order": order, "name": name, "ordinal": entry["ordinal"],
                "va": entry["va"], "target_va": entry.get("function_address", entry["va"]),
                "family": family, "abi_source": by_abi[name]["abi_source"],
                "return_type": by_abi[name]["return_type"],
                "parameters": by_abi[name]["parameters"],
                "official_line": by_abi[name]["official_line"],
                "artifact_path": "../xcgui_recovered/" + entry["artifact_path"],
                "artifact_sha256": digest(artifact),
                "delivery_state": "scoped_candidate" if name in declared else "not_implemented",
                "legacy_phase": by_ledger[name]["phase"],
                "legacy_blocker": by_ledger[name]["dependency_or_blocker"],
            })
    path = HERE / "remaining-functions.csv"
    with path.open("w", encoding="utf-8-sig", newline="") as stream:
        writer = csv.DictWriter(stream, fieldnames=list(backlog[0]), lineterminator="\n")
        writer.writeheader()
        writer.writerows(backlog)
    prior_root = PROJECT / ".scratch" / "sdd-20261201-gdiplus"
    audit_path = prior_root / "implementation" / "tom-acceptance" / "final-audit.json"
    receipt_path = prior_root / "implementation" / "tom-acceptance" / "final-receipt.json"
    prior_audit, receipt = load(audit_path), load(receipt_path)
    matched = {}
    for relative, expected in prior_audit["allowedChangedFiles"].items():
        current = digest(PROJECT / relative)
        matched[relative] = {"sha256": current, "matches_scoped_receipt": current == expected["sha256"]}
    report_path = Path(receipt["report"])
    report_matches = digest(report_path) == receipt["reportSha256"]
    audit_matches = digest(audit_path) == receipt["finalAuditSha256"]
    aliases = Counter(entry["va"] for entry in entries)
    summary = {
        "checked_at": datetime.now().astimezone().isoformat(),
        "python": sys.executable,
        "original_names": len(entries), "original_slots": original["export_slots"],
        "unique_original_addresses": len(aliases),
        "shared_address_groups": sum(count > 1 for count in aliases.values()),
        "published_count": len(published), "pending_delivery_count": len(backlog),
        "source_declared_count": len(declared),
        "source_oracle_catalogue_count": len(ORACLE_COMPARED_APIS),
        "scoped_candidates": sorted(declared - published),
        "not_source_declared_count": len(names - declared),
        "packaged_names": len(packaged), "packaged_slots": image.export_slots,
        "original_ordinal_mismatches": sum(image.export_ordinals[n] != e["ordinal"]
                                             for e in entries if (n := e["name"]) in packaged),
        "sdk_known_all": sum(row["abi_source"] == "official_sdk" for row in abi),
        "undocumented_all": sum(row["abi_source"] != "official_sdk" for row in abi),
        "sdk_known_pending": sum(row["abi_source"] == "official_sdk" for row in backlog),
        "undocumented_pending": sum(row["abi_source"] != "official_sdk" for row in backlog),
        "family_counts": {name: dict(counts) for name, counts in sorted(families.items())},
        "dist_files": {p.relative_to(PROJECT).as_posix(): {"sha256": digest(p), "bytes": p.stat().st_size}
                       for p in sorted((PROJECT / "dist" / "x64").rglob("*")) if p.is_file()},
        "scoped_receipt": {"status": receipt["status"], "path": str(receipt_path),
                           "sha256": digest(receipt_path), "report_matches": report_matches,
                           "audit_matches": audit_matches, "product_files": matched},
        "backlog": {"path": str(path), "rows": len(backlog), "sha256": digest(path)},
        "scope": "Source declarations and scoped receipts do not grant released behavior coverage.",
    }
    assert all(item["matches_scoped_receipt"] for item in matched.values())
    assert report_matches and audit_matches
    save(HERE / "current-state.json", summary)
    print(f"CENSUS published={len(published)} pending_delivery={len(backlog)} source_declared={len(declared)} "
          f"scoped_candidates={len(declared-published)} pending_source={len(names-declared)}")
    print(f"ABI sdk={summary['sdk_known_all']} undocumented={summary['undocumented_all']} "
          f"pending_undocumented={summary['undocumented_pending']}")
    print(f"PE names={len(packaged)} slots={image.export_slots} ordinal_mismatches={summary['original_ordinal_mismatches']}")
    print(f"SCOPED receipt hashes matched: {len(matched)}/9 files; dist files={len(summary['dist_files'])}")
    for family, counts in sorted(families.items(), key=lambda item: (-item[1]["pending"], item[0])):
        print(f"FAMILY {family} total={counts['total']} published={counts['published']} "
              f"pending={counts['pending']} candidate={counts['scoped_candidate']}")
    return summary


def checks() -> None:
    run_root = PROJECT / ".scratch" / "plan-20261202" / datetime.now().strftime("run-%H%M%S-%f")
    run_root.mkdir(parents=True)
    env = os.environ.copy()
    env.update(PI_SCRATCH_DIR=str(run_root), PYTHONUTF8="1", PYTHONIOENCODING="utf-8",
               PYTHONDONTWRITEBYTECODE="1")
    python = sys.executable
    tools, dist = PROJECT / "tools", PROJECT / "dist" / "x64"
    historical_baseline = PROJECT / ".scratch" / "sdd-20261201-gdiplus" / "evidence" / "protected-before.json"
    baseline_copy = run_root / "protected-before.json"
    baseline_copy.write_bytes(historical_baseline.read_bytes())
    specs = [
        ("preservation", [python, "-B", str(tools / "check_preservation.py"), "--check",
                          str(baseline_copy)], 0),
        ("recovery", [python, "-B", str(WORKSPACE / "xcgui_recovered" / "verify_recovery.py"), "--json"], 0),
        ("source-abi", [python, "-B", str(tools / "check_abi.py")], 0),
        ("coverage-stage-drift", [python, "-B", str(tools / "check_coverage.py")], 1),
        ("package-stage-drift", [python, "-B", str(tools / "check_binary.py"), "--dll", str(dist / "XCGUI_rebuilt.dll"),
                                 "--test", str(dist / "xcgui_draw_gdi_test.exe")], 1),
        ("full-library-unmet", [python, "-B", str(tools / "check_full_exports.py"), "--dll", str(dist / "XCGUI_rebuilt.dll")], 1),
        ("dist-gdi-smoke", [str(dist / "xcgui_draw_gdi_test.exe")], 0),
        ("dist-dpi-smoke", [str(dist / "xcgui_window_dpi_test.exe")], 0),
        ("dist-font-unload-smoke", [str(dist / "xcgui_default_font_unload_test.exe")], 0),
    ]
    before = {p.relative_to(PROJECT).as_posix(): digest(p)
              for directory in (PROJECT / "src", PROJECT / "include", PROJECT / "tests", PROJECT / "tools", dist)
              for p in directory.rglob("*") if p.is_file() and "__pycache__" not in p.parts}
    results = []
    for label, command, expected in specs:
        started = time.monotonic()
        result = subprocess.run(command, cwd=dist if label.startswith("dist-") else WORKSPACE,
                                env=env, capture_output=True, timeout=60)
        stdout, stderr = run_root / f"{label}.stdout.log", run_root / f"{label}.stderr.log"
        stdout.write_bytes(result.stdout)
        stderr.write_bytes(result.stderr)
        text = result.stdout.decode("utf-8", errors="replace") + result.stderr.decode("utf-8", errors="replace")
        verdict = [line for line in text.splitlines() if line.startswith(("RESULT=", "PASS", "FAIL", "UNMET"))]
        results.append({"label": label, "command": command, "exit_code": result.returncode,
                        "expected_exit": expected, "matches_expectation": result.returncode == expected,
                        "seconds": round(time.monotonic() - started, 3),
                        "stdout": str(stdout), "stderr": str(stderr), "verdict": verdict[-5:]})
        print(f"CHECK {label} exit={result.returncode} expected={expected} seconds={results[-1]['seconds']}")
        for line in verdict[-2:]:
            print(line[:500])
    after = {relative: digest(PROJECT / relative) for relative in before}
    assert before == after, "Read-only audit changed implementation or packaged bytes"
    save(HERE / "verification-results.json", {"run_root": str(run_root), "results": results,
                                               "implementation_and_dist_unchanged": True,
                                               "checked_file_count": len(before)})
    assert all(result["matches_expectation"] for result in results), "Unexpected audit/check result"
    assert all(any(line.startswith("RESULT=PASS") for line in result["verdict"])
               for result in results if result["label"].startswith("dist-"))
    print(f"AUDIT CHECKPOINT {run_root}; {len(before)} implementation/packaged files unchanged")


def main() -> int:
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("mode", choices=("census", "checks"))
    args = parser.parse_args()
    if args.mode == "census":
        census()
    else:
        checks()
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
