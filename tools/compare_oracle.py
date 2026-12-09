"""Diff one rebuilt-DLL test process against its isolated original-DLL twin.

Both executables are compiled from the same observation source. The oracle build
loads only the original XCGUI.dll, the rebuilt build loads only
XCGUI_rebuilt.dll. Neither process may load the other image; each executable
enforces that itself and exits non-zero when it is violated.

This tool only compares observations. It refuses to pass unless both processes
exit 0, both print a RESULT=PASS verdict, and every non-RESULT output line is
identical between the two runs.
"""
from __future__ import annotations

import argparse
import subprocess
import sys
from pathlib import Path

RESULT_PREFIX = "RESULT="
PASS_PREFIX = "RESULT=PASS"


def run(executable: Path) -> tuple[int, list[str]]:
    completed = subprocess.run(
        [str(executable)],
        capture_output=True,
        text=False,
        check=False,
        cwd=str(executable.parent),
    )
    raw = (completed.stdout + completed.stderr).decode("utf-8", errors="replace")
    lines = [line.rstrip("\r") for line in raw.split("\n") if line.strip()]
    return completed.returncode, lines


def strip_verdict(lines: list[str]) -> list[str]:
    return [line for line in lines if not line.startswith(RESULT_PREFIX)]


def main() -> int:
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--oracle", type=Path, required=True)
    parser.add_argument("--rebuilt", type=Path, required=True)
    parser.add_argument("--label", default="oracle comparison")
    args = parser.parse_args()

    problems: list[str] = []
    observed: dict[str, list[str]] = {}

    for role, executable in (("oracle", args.oracle), ("rebuilt", args.rebuilt)):
        if not executable.is_file():
            print(f"FAIL {args.label}: missing {role} executable {executable}", file=sys.stderr)
            return 1
        code, lines = run(executable)
        observed[role] = lines
        if code != 0:
            problems.append(f"{role} process exited {code}")
        verdicts = [line for line in lines if line.startswith(RESULT_PREFIX)]
        if not verdicts:
            problems.append(f"{role} process printed no {RESULT_PREFIX} verdict")
        elif not verdicts[-1].startswith(PASS_PREFIX):
            problems.append(f"{role} process reported {verdicts[-1]!r}")

    original_data = strip_verdict(observed["oracle"])
    rebuilt_data = strip_verdict(observed["rebuilt"])
    if original_data != rebuilt_data:
        original_set = set(original_data)
        rebuilt_set = set(rebuilt_data)
        only_original = [line for line in original_data if line not in rebuilt_set]
        only_rebuilt = [line for line in rebuilt_data if line not in original_set]
        problems.append(
            f"observations differ: {len(only_original)} original-only, "
            f"{len(only_rebuilt)} rebuilt-only"
        )
        for line in only_original[:10]:
            print(f"  only original: {line}", file=sys.stderr)
        for line in only_rebuilt[:10]:
            print(f"  only rebuilt : {line}", file=sys.stderr)

    if problems:
        for problem in problems:
            print(f"FAIL {args.label}: {problem}", file=sys.stderr)
        return 1

    print(
        f"PASS {args.label}: {len(original_data)} identical observations; both processes "
        f"exit 0 with RESULT=PASS and neither loaded the other DLL"
    )
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
