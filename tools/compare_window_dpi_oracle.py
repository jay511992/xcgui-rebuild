"""Run the isolated XWnd DPI oracle and rebuilt package, preserving full evidence.

The original DLL identity is pinned before execution. The two test binaries are
launched one after another as independent processes; the C++ probes reject the
other DLL image. Complete stdout/stderr, hashes, verdicts and record counts are
written beneath the caller-provided scratch evidence directory.
"""
from __future__ import annotations

import argparse
import hashlib
import json
import subprocess
import sys
from datetime import datetime, timezone
from pathlib import Path

ORIGINAL_SHA256 = "fd3e5d32244633d77342265b7e210486678219a06d3fc630049f6dab0e1f880d"
RESULT_PREFIX = "RESULT="
def sha256(path: Path) -> str:
    digest = hashlib.sha256()
    with path.open("rb") as stream:
        for block in iter(lambda: stream.read(1024 * 1024), b""):
            digest.update(block)
    return digest.hexdigest()


def run(role: str, executable: Path, evidence_dir: Path) -> dict[str, object]:
    completed = subprocess.run(
        [str(executable)],
        cwd=executable.parent,
        capture_output=True,
        text=False,
        check=False,
    )
    stdout = completed.stdout.decode("utf-8", errors="replace")
    stderr = completed.stderr.decode("utf-8", errors="replace")
    (evidence_dir / f"{role}.stdout.txt").write_text(stdout, encoding="utf-8", newline="")
    (evidence_dir / f"{role}.stderr.txt").write_text(stderr, encoding="utf-8", newline="")
    lines = [line.rstrip("\r") for line in (stdout + stderr).split("\n") if line.strip()]
    verdicts = [line for line in lines if line.startswith(RESULT_PREFIX)]
    observations = [line for line in lines if not line.startswith(RESULT_PREFIX)]
    return {
        "role": role,
        "executable": str(executable.resolve()),
        "executableSha256": sha256(executable),
        "exitCode": completed.returncode,
        "verdicts": verdicts,
        "observationRecordCount": len(observations),
        "apiCallRecord": next((line for line in observations if line.startswith("API_CALLS|")), None),
        "stdoutFile": str((evidence_dir / f"{role}.stdout.txt").resolve()),
        "stderrFile": str((evidence_dir / f"{role}.stderr.txt").resolve()),
        "stdoutSha256": sha256(evidence_dir / f"{role}.stdout.txt"),
        "stderrSha256": sha256(evidence_dir / f"{role}.stderr.txt"),
        "observations": observations,
    }


def main() -> int:
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--oracle", type=Path, required=True)
    parser.add_argument("--rebuilt", type=Path, required=True)
    parser.add_argument("--original-dll", type=Path, required=True)
    parser.add_argument("--evidence-dir", type=Path, required=True)
    parser.add_argument("--package-smoke", type=Path)
    args = parser.parse_args()

    original = args.original_dll.resolve()
    evidence_dir = args.evidence_dir.resolve()
    evidence_dir.mkdir(parents=True, exist_ok=True)
    problems: list[str] = []

    if not original.is_file():
        print(f"FAIL missing original DLL: {original}", file=sys.stderr)
        return 1
    original_hash = sha256(original)
    if original_hash != ORIGINAL_SHA256:
        problems.append(f"original XCGUI.dll SHA-256 mismatch: {original_hash}")

    for role, executable in (("oracle", args.oracle), ("rebuilt", args.rebuilt)):
        if not executable.is_file():
            problems.append(f"missing {role} executable: {executable}")

    results: list[dict[str, object]] = []
    package_result: dict[str, object] | None = None
    if not problems:
        # Sequential, separate processes. No process hosting one image ever hosts the other.
        results = [run("oracle", args.oracle.resolve(), evidence_dir),
                   run("rebuilt", args.rebuilt.resolve(), evidence_dir)]
        for result in results:
            if result["exitCode"] != 0:
                problems.append(f"{result['role']} process exited {result['exitCode']}")
            verdicts = result["verdicts"]
            if not verdicts or not str(verdicts[-1]).startswith("RESULT=PASS"):
                problems.append(f"{result['role']} process did not report RESULT=PASS")
            record = result["apiCallRecord"]
            if not isinstance(record, str):
                problems.append(f"{result['role']} did not report API call counts")
            else:
                for name in (
                    "XWnd_GetDPI", "XWnd_SetDPI", "XWnd_PointToDPI", "XWnd_RectToDPI",
                    "XWnd_GetRect", "XWnd_SetRect", "XWnd_GetClientRect", "XWnd_SetPosition",
                    "XWnd_ClientToScreen", "XWnd_ScreenToClient",
                ):
                    try:
                        count = int(record.split(f"{name}=", 1)[1].split("|", 1)[0])
                    except (IndexError, ValueError):
                        count = 0
                    if count <= 0:
                        problems.append(f"{result['role']} has no invocation of {name}")

        if results and results[0]["observations"] != results[1]["observations"]:
            oracle_lines = results[0]["observations"]
            rebuilt_lines = results[1]["observations"]
            oracle_set = set(oracle_lines)
            rebuilt_set = set(rebuilt_lines)
            only_oracle = [line for line in oracle_lines if line not in rebuilt_set]
            only_rebuilt = [line for line in rebuilt_lines if line not in oracle_set]
            problems.append(
                f"observation records differ: {len(only_oracle)} oracle-only, "
                f"{len(only_rebuilt)} rebuilt-only"
            )

        if args.package_smoke is not None:
            package_executable = args.package_smoke.resolve()
            if not package_executable.is_file():
                problems.append(f"missing packaged smoke executable: {package_executable}")
            else:
                package_run = subprocess.run(
                    [str(package_executable)], cwd=package_executable.parent,
                    capture_output=True, text=False, check=False,
                )
                package_stdout = package_run.stdout.decode("utf-8", errors="replace")
                package_stderr = package_run.stderr.decode("utf-8", errors="replace")
                stdout_path = evidence_dir / "package.stdout.txt"
                stderr_path = evidence_dir / "package.stderr.txt"
                stdout_path.write_text(package_stdout, encoding="utf-8", newline="")
                stderr_path.write_text(package_stderr, encoding="utf-8", newline="")
                package_lines = [
                    line.rstrip("\r") for line in (package_stdout + package_stderr).split("\n")
                    if line.strip()
                ]
                package_verdicts = [line for line in package_lines if line.startswith(RESULT_PREFIX)]
                package_observations = [line for line in package_lines if not line.startswith(RESULT_PREFIX)]
                package_result = {
                    "executable": str(package_executable),
                    "executableSha256": sha256(package_executable),
                    "exitCode": package_run.returncode,
                    "verdicts": package_verdicts,
                    "observationRecordCount": len(package_observations),
                    "stdoutFile": str(stdout_path.resolve()),
                    "stderrFile": str(stderr_path.resolve()),
                    "stdoutSha256": sha256(stdout_path),
                    "stderrSha256": sha256(stderr_path),
                }
                if package_run.returncode != 0 or not package_verdicts or not package_verdicts[-1].startswith("RESULT=PASS"):
                    problems.append("packaged smoke did not exit 0 with RESULT=PASS")
                if len(results) == 2 and package_observations != results[1]["observations"]:
                    problems.append("packaged smoke observations differ from scoped rebuilt observations")

    report = {
        "schema": "xcgui-window-dpi-oracle-v1",
        "createdUtc": datetime.now(timezone.utc).isoformat(),
        "originalDll": str(original),
        "originalDllSha256": original_hash,
        "expectedOriginalDllSha256": ORIGINAL_SHA256,
        "oracleAndRebuiltProcessesSequential": True,
        "problems": problems,
        "results": [
            {key: value for key, value in item.items() if key != "observations"}
            for item in results
        ],
        "packageSmoke": package_result,
        "comparedObservationRecordCount": (
            len(results[0]["observations"]) if len(results) == 2 else 0
        ),
        "identicalObservations": bool(
            len(results) == 2 and results[0]["observations"] == results[1]["observations"]
        ),
    }
    report_path = evidence_dir / "comparison.json"
    report_path.write_text(json.dumps(report, ensure_ascii=False, indent=2) + "\n", encoding="utf-8")

    if problems:
        for problem in problems:
            print(f"FAIL {problem}", file=sys.stderr)
        print(f"Evidence: {report_path}", file=sys.stderr)
        return 1
    print(
        "PASS isolated XWnd DPI comparison: "
        f"{report['comparedObservationRecordCount']} identical non-verdict records; "
        f"original SHA-256 {original_hash}; evidence {report_path}"
    )
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
