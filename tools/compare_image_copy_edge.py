"""Compare invalid-state native Bitmap clone behavior with the pinned DLL."""
import argparse
import json
from pathlib import Path
import re
import subprocess


EXPECTED = {
    "gdi": [
        "OBS|failed-native|frame=0|created=1|size=0,0|bitmap=0|wic=0|refs=0|file=0",
        "OBS|failed-native|frame=1|created=1|size=0,0|bitmap=0|wic=0|refs=1|file=0",
        "OBS|cleanup|delta=0",
    ],
    "d2d": [
        "OBS|failed-native|frame=0|created=0",
        "OBS|failed-native|frame=1|created=0",
        "OBS|cleanup|delta=0",
    ],
}


def validate(stdout, stderr, code, backend):
    if code or stderr.strip():
        raise ValueError(f"failed process: {code}: {stderr[:200]}")
    lines = stdout.splitlines()
    observations = [line for line in lines if line.startswith("OBS|")]
    results = [line for line in lines if line.startswith("RESULT=")]
    if observations != EXPECTED[backend]:
        raise ValueError(f"{backend} invalid-Bitmap result differs: {observations!r}")
    if "EXPORTS|present=4|missing=0" not in lines:
        raise ValueError("incomplete image API exports")
    if len(results) != 1 or not re.fullmatch(r"RESULT=PASS checks=[1-9][0-9]* failures=0", results[0]):
        raise ValueError("registry cleanup or process checks failed")
    if lines[-1] != results[0]:
        raise ValueError("missing final positive PASS")
    return observations


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--probe", type=Path, required=True)
    parser.add_argument("--original-dll", type=Path, required=True)
    parser.add_argument("--rebuilt-dll", type=Path, required=True)
    parser.add_argument("--fixture", type=Path, required=True)
    parser.add_argument("--evidence-dir", type=Path, required=True)
    args = parser.parse_args()
    args.evidence_dir.mkdir(parents=True, exist_ok=True)
    records = []
    try:
        for backend in ("gdi", "d2d"):
            observations = []
            for role, dll in (("original", args.original_dll), ("rebuilt", args.rebuilt_dll)):
                command = [str(args.probe.resolve()), str(dll.resolve()), backend,
                           str(args.fixture.resolve()), "failed-native", role]
                result = subprocess.run(command, capture_output=True, text=True,
                                        encoding="utf-8", errors="replace", timeout=60)
                stem = args.evidence_dir / f"{role}-{backend}"
                stem.with_suffix(".stdout.log").write_text(result.stdout, encoding="utf-8")
                stem.with_suffix(".stderr.log").write_text(result.stderr, encoding="utf-8")
                records.append(dict(role=role, backend=backend, command=command,
                                    exit_code=result.returncode))
                observations.append(validate(result.stdout, result.stderr, result.returncode, backend))
            if observations[0] != observations[1]:
                raise ValueError(f"{backend} original/rebuilt observations differ")
        status, error = "PASS", None
    except (OSError, ValueError, subprocess.TimeoutExpired) as exc:
        status, error = "FAIL", str(exc)
    (args.evidence_dir / "receipt.json").write_text(
        json.dumps(dict(status=status, error=error, records=records), ensure_ascii=False, indent=2) + "\n",
        encoding="utf-8")
    print(f"{status} invalid native Bitmap original comparison {error or 'GDI and D2D matched'}")
    return int(status != "PASS")


if __name__ == "__main__":
    raise SystemExit(main())
