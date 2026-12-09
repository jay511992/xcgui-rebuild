"""Compare deterministic observations from isolated utility oracle/rebuilt runs.

Every required utility API must appear in both logs. Any different value or
failed process is an error, not a tolerance/skip.
"""
from __future__ import annotations

import argparse
import json
import re
import sys
from pathlib import Path

sys.dont_write_bytecode = True
REQUIRED = {
    "XC_UnicodeToAnsi", "XC_AnsiToUnicode", "XC_itoa", "XC_itow", "XC_ftoa", "XC_ftow",
    "XC_atow", "XC_wtoa", "XC_utf8tow", "XC_utf8towEx", "XC_utf8toa", "XC_atoutf8",
    "XC_wtoutf8", "XC_wtoutf8Ex", "XC_i64tow", "XC_fftow", "XC_RectInRect",
    "XC_CombineRect", "XC_Malloc", "XC_Free", "XC_InitFont", "XC_HexToColor",
    "XC_HexToColorA", "XC_HexToDec", "XC_HexToDecA", "XC_ColorToHex",
}


def main() -> int:
    parser = argparse.ArgumentParser()
    parser.add_argument("--original", required=True, type=Path)
    parser.add_argument("--rebuilt", required=True, type=Path)
    parser.add_argument("--report", required=True, type=Path)
    args = parser.parse_args()
    original_lines = args.original.read_text(encoding="utf-8-sig").splitlines()
    rebuilt_lines = args.rebuilt.read_text(encoding="utf-8-sig").splitlines()
    assert "RESULT=PASS checks=15 failures=0" in original_lines
    assert "RESULT=PASS checks=15 failures=0" in rebuilt_lines
    original = [line for line in original_lines if not line.startswith("RESULT=")]
    rebuilt = [line for line in rebuilt_lines if not line.startswith("RESULT=")]
    if original != rebuilt:
        differences = [{"index": i + 1, "original": a, "rebuilt": b}
                       for i, (a, b) in enumerate(zip(original, rebuilt)) if a != b]
        if len(original) != len(rebuilt):
            differences.append({"original_lines": len(original), "rebuilt_lines": len(rebuilt)})
        raise AssertionError(f"Behavior observations differ: {differences}")
    called = {line.split("|", 1)[0] for line in original}
    assert called == REQUIRED, f"Missing={sorted(REQUIRED - called)}, extra={sorted(called - REQUIRED)}"
    report = {
        "schema_version": 1, "suite": "core_utility", "status": "passed",
        "implemented_apis": sorted(REQUIRED), "observation_records": len(original),
        "behavior_assertions_per_process": 15, "differences": [],
        "isolation": "original process excludes rebuilt DLL; rebuilt process excludes original DLL",
        "original_log": str(args.original), "rebuilt_log": str(args.rebuilt),
    }
    scratch = Path(__import__("os").environ["PI_SCRATCH_DIR"]).resolve()
    target = args.report.resolve()
    if not target.is_relative_to(scratch):
        raise ValueError("Comparison report must be in session scratch")
    target.parent.mkdir(parents=True, exist_ok=True)
    target.write_text(json.dumps(report, ensure_ascii=False, indent=2) + "\n", encoding="utf-8")
    print(f"PASS utility oracle comparison: {len(REQUIRED)} APIs, {len(original)} identical observations, zero differences")
    print(f"REPORT={target}")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
