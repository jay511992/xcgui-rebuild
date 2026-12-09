"""Compare complete isolated original/rebuilt real-window message observations."""
from __future__ import annotations

import argparse
import hashlib
import json
from pathlib import Path
import re
import subprocess
import sys

ORIGINAL_SHA256 = "fd3e5d32244633d77342265b7e210486678219a06d3fc630049f6dab0e1f880d"
EXPECTED_CALLS = {"XC_SendMessage": 6, "XC_PostMessage": 4, "XC_PostQuitMessage": 4}
EXPECTED_ORDINALS = {"XC_SendMessage": 388, "XC_PostMessage": 383, "XC_PostQuitMessage": 384}
EXPECTED_OBSERVATIONS = {
    "sync-negative", "sync-positive", "sync-results", "post-enqueued", "post-first", "post-second",
    "nested-outer", "nested-inner", "nested-results", "cross-send", "cross-send-result",
    "cross-post-enqueued", "cross-post-first", "cross-post-second", "destroy-handler", "destroy-result",
    "quit-0", "quit-37", "quit--123456789", "quit-worker",
}
SAFETY = "SAFETY|invalid=null,forged,stale|send=0|post=0|queued=0"


def validate_output(stdout: str, stderr: str, returncode: int, role: str) -> dict:
    if returncode != 0 or stderr.strip():
        raise ValueError(f"{role}: exit={returncode} or nonempty stderr")
    records = [line for line in stdout.splitlines() if line]
    verdicts = [line for line in records if line.startswith("RESULT=")]
    if len(verdicts) != 1 or not re.fullmatch(r"RESULT=PASS checks=[1-9]\d* failures=0", verdicts[0]):
        raise ValueError(f"{role}: missing unique successful verdict")
    observations = [line for line in records if line.startswith("OBS|")]
    if (len(observations) != len(EXPECTED_OBSERVATIONS) or
            {line.split("|", 2)[1] for line in observations} != EXPECTED_OBSERVATIONS or
            any(len(line.split("|")) < 3 for line in observations)):
        raise ValueError(f"{role}: incomplete or duplicate observation set")
    calls = {}
    ordinals = {}
    for line in records:
        if line.startswith("CALL|"):
            match = re.fullmatch(r"CALL\|([^|]+)\|count=([1-9]\d*)", line)
            if not match or match[1] in calls:
                raise ValueError(f"{role}: malformed or duplicate call record")
            calls[match[1]] = int(match[2])
        elif line.startswith("ORDINAL|"):
            match = re.fullmatch(r"ORDINAL\|([^|]+)\|(\d+)\|equal=1", line)
            if not match or match[1] in ordinals:
                raise ValueError(f"{role}: malformed or duplicate ordinal record")
            ordinals[match[1]] = int(match[2])
    if calls != EXPECTED_CALLS or ordinals != EXPECTED_ORDINALS:
        raise ValueError(f"{role}: incomplete API calls or original ordinals")
    loads = [line for line in records if line.startswith("ORIGINAL_LOAD|")]
    safety = [line for line in records if line.startswith("SAFETY|")]
    if role == "oracle":
        if (len(loads) != 1 or not loads[0].startswith(f"ORIGINAL_LOAD|sha256={ORIGINAL_SHA256}|path=") or safety):
            raise ValueError("oracle: missing pinned original load or unexpected safety record")
    elif loads or safety != [SAFETY]:
        raise ValueError(f"{role}: unexpected original load or missing invalid-handle checks")
    allowed = ("OBS|", "CALL|", "ORDINAL|", "RESULT=", "ORIGINAL_LOAD|", "SAFETY|")
    if any(not line.startswith(allowed) for line in records):
        raise ValueError(f"{role}: unexpected output")
    return dict(observations=observations, calls=calls, ordinals=ordinals, verdict=verdicts[0])


def compare_outputs(original: dict, rebuilt: dict) -> None:
    if original["observations"] != rebuilt["observations"]:
        raise ValueError("original/rebuilt observations differ in values or order")


def run(role: str, executable: Path, evidence: Path) -> dict:
    executable = executable.resolve()
    result = subprocess.run([str(executable)], cwd=executable.parent, capture_output=True, timeout=30)
    stdout = result.stdout.decode("utf-8", errors="replace")
    stderr = result.stderr.decode("utf-8", errors="replace")
    (evidence / f"{role}.stdout.txt").write_text(stdout, encoding="utf-8")
    (evidence / f"{role}.stderr.txt").write_text(stderr, encoding="utf-8")
    parsed = validate_output(stdout, stderr, result.returncode, role)
    return dict(executable=str(executable), exit_code=result.returncode, **parsed)


def main() -> int:
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--oracle", type=Path, required=True)
    parser.add_argument("--rebuilt", type=Path, required=True)
    parser.add_argument("--original-dll", type=Path, required=True)
    parser.add_argument("--evidence-dir", type=Path, required=True)
    parser.add_argument("--package-smoke", type=Path)
    args = parser.parse_args()
    evidence = args.evidence_dir.resolve()
    evidence.mkdir(parents=True, exist_ok=True)
    report = dict(schema="xcgui-core-messages-v1", status="FAIL", results={}, problems=[])
    try:
        original = args.original_dll.resolve(strict=True)
        digest = hashlib.sha256(original.read_bytes()).hexdigest()
        if digest != ORIGINAL_SHA256:
            raise ValueError("original DLL SHA256 mismatch")
        report["original_dll"] = str(original)
        report["original_sha256"] = digest
        results = report["results"]
        results["oracle"] = run("oracle", args.oracle, evidence)
        # The probe pins and loads the same absolute original selected by the caller.
        load_line = (evidence / "oracle.stdout.txt").read_text(encoding="utf-8").splitlines()[0]
        loaded_path = Path(load_line.split("|path=", 1)[1])
        if not loaded_path.is_absolute() or not loaded_path.samefile(original):
            raise ValueError("oracle did not load the requested absolute original DLL")
        results["rebuilt"] = run("rebuilt", args.rebuilt, evidence)
        compare_outputs(results["oracle"], results["rebuilt"])
        if args.package_smoke:
            results["package"] = run("package", args.package_smoke, evidence)
            compare_outputs(results["rebuilt"], results["package"])
        report.update(status="PASS", identical_observations=True, observation_count=20,
                      compared_api_count=3, package_smoke=args.package_smoke is not None)
    except (OSError, ValueError, IndexError, subprocess.TimeoutExpired) as error:
        report["problems"].append(str(error))
    (evidence / "comparison.json").write_text(json.dumps(report, ensure_ascii=False, indent=2)+'\n', encoding="utf-8")
    print(f"{report['status']} core messages: {evidence / 'comparison.json'}")
    return 0 if report["status"] == "PASS" else 1


if __name__ == "__main__":
    raise SystemExit(main())
