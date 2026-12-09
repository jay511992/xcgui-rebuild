"""Compare complete isolated original/rebuilt real-window state observations."""
from __future__ import annotations

import argparse
import hashlib
import json
from pathlib import Path
import re
import subprocess

ORIGINAL_SHA256 = "fd3e5d32244633d77342265b7e210486678219a06d3fc630049f6dab0e1f880d"
EXPECTED_CALLS = {"XWnd_MaxWindow": 23, "XWnd_IsMaxWindow": 33, "XWnd_SetTop": 17}
EXPECTED_ORDINALS = {"XWnd_MaxWindow": 1926, "XWnd_IsMaxWindow": 1923, "XWnd_SetTop": 1961}
SAFETY = "SAFETY|invalid=null,forged,stale|max=noop|top=noop|query=0"
# Literal original observations; only native environment coordinates are parameters.
EXPECTED_TEMPLATE = [
    'OBS|state-96-hidden|zoom=0|visible=0|outer=80,80,400,280|client=320,200|placement=1|normal=80,80,400,280|style-delta=00000000',
    'OBS|minmax-96|min=100,100|max={size}|pos={position}|track={size}',
    'OBS|state-96-api0|zoom=1|visible=1|outer={work}|client={size}|placement=3|normal=80,80,400,280|style-delta=11000000',
    'OBS|state-96-api1|zoom=1|visible=1|outer={work}|client={size}|placement=3|normal=80,80,400,280|style-delta=11000000',
    'OBS|state-96-api2|zoom=1|visible=1|outer={work}|client={size}|placement=3|normal=80,80,400,280|style-delta=11000000',
    'OBS|state-96-api3|zoom=1|visible=1|outer={work}|client={size}|placement=3|normal=80,80,400,280|style-delta=11000000',
    'OBS|state-96-api4|zoom=0|visible=1|outer=80,80,400,280|client=320,200|placement=1|normal=80,80,400,280|style-delta=10000000',
    'OBS|state-96-api5|zoom=0|visible=1|outer=80,80,400,280|client=320,200|placement=1|normal=80,80,400,280|style-delta=10000000',
    'OBS|state-96-native-max|zoom=1|visible=1|outer={work}|client={size}|placement=3|normal=80,80,400,280|style-delta=11000000',
    'OBS|minimized-96|zoom=0|iconic=1',
    'OBS|state-96-native-restore|zoom=1|visible=1|outer={work}|client={size}|placement=3|normal=80,80,400,280|style-delta=11000000',
    'OBS|state-96-native-normal|zoom=0|visible=1|outer=80,80,400,280|client=320,200|placement=1|normal=80,80,400,280|style-delta=10000000',
    'OBS|sizes-96|sequence=2:{size};0:320,200;2:{size};1:{minimized};2:{size};0:320,200|owner=1',
    'OBS|state-120-hidden|zoom=0|visible=0|outer=80,80,400,280|client=320,200|placement=1|normal=80,80,400,280|style-delta=00000000',
    'OBS|minmax-120|min=125,125|max={size}|pos={position}|track={size}',
    'OBS|state-120-api0|zoom=1|visible=1|outer={work}|client={size}|placement=3|normal=80,80,400,280|style-delta=11000000',
    'OBS|state-120-api1|zoom=1|visible=1|outer={work}|client={size}|placement=3|normal=80,80,400,280|style-delta=11000000',
    'OBS|state-120-api2|zoom=1|visible=1|outer={work}|client={size}|placement=3|normal=80,80,400,280|style-delta=11000000',
    'OBS|state-120-api3|zoom=1|visible=1|outer={work}|client={size}|placement=3|normal=80,80,400,280|style-delta=11000000',
    'OBS|state-120-api4|zoom=0|visible=1|outer=80,80,400,280|client=320,200|placement=1|normal=80,80,400,280|style-delta=10000000',
    'OBS|state-120-api5|zoom=0|visible=1|outer=80,80,400,280|client=320,200|placement=1|normal=80,80,400,280|style-delta=10000000',
    'OBS|state-120-native-max|zoom=1|visible=1|outer={work}|client={size}|placement=3|normal=80,80,400,280|style-delta=11000000',
    'OBS|minimized-120|zoom=0|iconic=1',
    'OBS|state-120-native-restore|zoom=1|visible=1|outer={work}|client={size}|placement=3|normal=80,80,400,280|style-delta=11000000',
    'OBS|state-120-native-normal|zoom=0|visible=1|outer=80,80,400,280|client=320,200|placement=1|normal=80,80,400,280|style-delta=10000000',
    'OBS|sizes-120|sequence=2:{size};0:320,200;2:{size};1:{minimized};2:{size};0:320,200|owner=1',
    'OBS|state-144-hidden|zoom=0|visible=0|outer=80,80,400,280|client=320,200|placement=1|normal=80,80,400,280|style-delta=00000000',
    'OBS|minmax-144|min=150,150|max={size}|pos={position}|track={size}',
    'OBS|state-144-api0|zoom=1|visible=1|outer={work}|client={size}|placement=3|normal=80,80,400,280|style-delta=11000000',
    'OBS|state-144-api1|zoom=1|visible=1|outer={work}|client={size}|placement=3|normal=80,80,400,280|style-delta=11000000',
    'OBS|state-144-api2|zoom=1|visible=1|outer={work}|client={size}|placement=3|normal=80,80,400,280|style-delta=11000000',
    'OBS|state-144-api3|zoom=1|visible=1|outer={work}|client={size}|placement=3|normal=80,80,400,280|style-delta=11000000',
    'OBS|state-144-api4|zoom=0|visible=1|outer=80,80,400,280|client=320,200|placement=1|normal=80,80,400,280|style-delta=10000000',
    'OBS|state-144-api5|zoom=0|visible=1|outer=80,80,400,280|client=320,200|placement=1|normal=80,80,400,280|style-delta=10000000',
    'OBS|state-144-native-max|zoom=1|visible=1|outer={work}|client={size}|placement=3|normal=80,80,400,280|style-delta=11000000',
    'OBS|minimized-144|zoom=0|iconic=1',
    'OBS|state-144-native-restore|zoom=1|visible=1|outer={work}|client={size}|placement=3|normal=80,80,400,280|style-delta=11000000',
    'OBS|state-144-native-normal|zoom=0|visible=1|outer=80,80,400,280|client=320,200|placement=1|normal=80,80,400,280|style-delta=10000000',
    'OBS|sizes-144|sequence=2:{size};0:320,200;2:{size};1:{minimized};2:{size};0:320,200|owner=1',
    'OBS|numeric-96|min=100,100',
    'OBS|numeric-120|min=125,125',
    'OBS|numeric-144|min=150,150',
    'OBS|numeric-0|min=0,0',
    'OBS|numeric--96|min=-100,-100',
    'OBS|numeric-1073741824|min=0,0',
    'OBS|numeric-2147483647|min=-1,-1',
    'OBS|top-0-0|value=1|top=1|geometry=1|visible=0|active=1|focus=1|foreground=1|sibling=0',
    'OBS|top-0-1|value=1|top=1|geometry=1|visible=0|active=1|focus=1|foreground=1|sibling=0',
    'OBS|top-0-2|value=0|top=0|geometry=1|visible=0|active=1|focus=1|foreground=1|sibling=0',
    'OBS|top-0-3|value=0|top=0|geometry=1|visible=0|active=1|focus=1|foreground=1|sibling=0',
    'OBS|top-0-4|value=2|top=1|geometry=1|visible=0|active=1|focus=1|foreground=1|sibling=0',
    'OBS|top-0-5|value=-1|top=1|geometry=1|visible=0|active=1|focus=1|foreground=1|sibling=0',
    'OBS|top-0-6|value=0|top=0|geometry=1|visible=0|active=1|focus=1|foreground=1|sibling=0',
    'OBS|top-1-0|value=1|top=1|geometry=1|visible=1|active=1|focus=1|foreground=1|sibling=0',
    'OBS|top-1-1|value=1|top=1|geometry=1|visible=1|active=1|focus=1|foreground=1|sibling=0',
    'OBS|top-1-2|value=0|top=0|geometry=1|visible=1|active=1|focus=1|foreground=1|sibling=0',
    'OBS|top-1-3|value=0|top=0|geometry=1|visible=1|active=1|focus=1|foreground=1|sibling=0',
    'OBS|top-1-4|value=2|top=1|geometry=1|visible=1|active=1|focus=1|foreground=1|sibling=0',
    'OBS|top-1-5|value=-1|top=1|geometry=1|visible=1|active=1|focus=1|foreground=1|sibling=0',
    'OBS|top-1-6|value=0|top=0|geometry=1|visible=1|active=1|focus=1|foreground=1|sibling=0',
    'OBS|combination|max-top=1|un-top-max=1|restore-normal=1',
    'OBS|reenter|callbacks=1|zoom=0',
    'OBS|destroy-max|callbacks=1|live=0',
    'OBS|destroy-top|callbacks=1|live=0',
    'OBS|ordinal-calls|max=2|query=1|top=2|zoom=1',
    'OBS|cleanup|xc=1|user=1|process=1',
]

def expected_observations(records: list[str]) -> tuple[list[str], list[str]]:
    environments = [s for s in records if s.startswith("ENV|dpi=")]
    if len(environments) != 3:
        raise ValueError("missing/duplicate DPI environments")
    fields = []
    geometry = []
    for dpi, line in zip((96,120,144), environments):
        match = re.fullmatch(r"ENV\|dpi=(\d+)\|monitor=(-?\d+,-?\d+,-?\d+,-?\d+)\|work=(-?\d+,-?\d+,-?\d+,-?\d+)\|initial-style=([0-9a-f]{8})\|initial-ex=([0-9a-f]{8})", line)
        if not match or int(match[1]) != dpi:
            raise ValueError("malformed/reordered DPI environment")
        m = list(map(int,match[2].split(','))); w = list(map(int,match[3].split(',')))
        if w[2] <= w[0] or w[3] <= w[1]:
            raise ValueError("invalid workarea")
        fields.append(dict(work=match[3],size=f"{w[2]-w[0]},{w[3]-w[1]}",position=f"{w[0]-m[0]},{w[1]-m[1]}"))
        geometry.append(f"{dpi}|monitor={match[2]}|work={match[3]}")
    minimized = [s for s in records if s.startswith("ENV|minimized=")]
    if len(minimized) != 1 or not re.fullmatch(r"ENV\|minimized=[1-9]\d*,[1-9]\d*\|ime=disabled-thread", minimized[0]):
        raise ValueError("missing native minimized metrics/IME isolation")
    dimensions = minimized[0].split('|')[1].split('=')[1]
    geometry.append(minimized[0])
    resources = [s for s in records if s.startswith("ENV|resources|")]
    if len(resources) != 1:
        raise ValueError("missing resource measurements")
    match = re.fullmatch(r"ENV\|resources\|xc=(\d+),(\d+)\|user=(\d+),(\d+)\|process=(\d+),(\d+)",resources[0])
    if not match or any(match[a] != match[b] for a,b in ((1,2),(3,4),(5,6))):
        raise ValueError("raw resource counts did not return to baseline")
    if len([s for s in records if s.startswith('ENV|')]) != 5:
        raise ValueError("unexpected environment record")
    expected=[]
    for line in EXPECTED_TEMPLATE:
        match=re.match(r"OBS\|(?:state|minmax|minimized|sizes)-(96|120|144)(?:-|\|)",line)
        values=fields[(96,120,144).index(int(match[1]))] if match else fields[0]
        expected.append(line.format(**values,minimized=dimensions))
    return expected, geometry


def validate_output(stdout: str, stderr: str, returncode: int, role: str) -> dict:
    if role not in {"oracle", "rebuilt", "package"}:
        raise ValueError(f"unknown role: {role}")
    if returncode != 0 or stderr.strip():
        raise ValueError(f"{role}: exit={returncode} or nonempty stderr")
    records = [line for line in stdout.splitlines() if line]
    verdicts = [line for line in records if line.startswith("RESULT=")]
    if len(verdicts) != 1 or not re.fullmatch(r"RESULT=PASS checks=[1-9]\d* failures=0", verdicts[0]):
        raise ValueError(f"{role}: missing unique successful verdict")
    observations = [line for line in records if line.startswith("OBS|")]
    expected, environment = expected_observations(records)
    if observations != expected:
        raise ValueError(f"{role}: incomplete, duplicate, reordered or incorrect observations")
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
    boundary = [s for s in records if s.startswith("BOUNDARY|")]
    if boundary != ([] if role == "oracle" else ["BOUNDARY|CreateEx|native-client=1|nccalc=1"]):
        raise ValueError("missing or unexpected CreateEx boundary")
    allowed = ("OBS|", "CALL|", "ORDINAL|", "RESULT=", "ORIGINAL_LOAD|", "SAFETY|", "ENV|", "BOUNDARY|")
    if any(not line.startswith(allowed) for line in records):
        raise ValueError(f"{role}: unexpected output")
    return dict(observations=observations, environment=environment, calls=calls, ordinals=ordinals, verdict=verdicts[0])


def compare_outputs(original: dict, rebuilt: dict) -> None:
    if original["environment"] != rebuilt["environment"]:
        raise ValueError("processes ran on different native geometry environments")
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
    report = dict(schema="xcgui-window-states-v1", status="FAIL", results={}, problems=[])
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
        report.update(status="PASS", identical_observations=True, observation_count=66,
                      compared_api_count=3, package_smoke=args.package_smoke is not None)
    except (OSError, ValueError, IndexError, subprocess.TimeoutExpired) as error:
        report["problems"].append(str(error))
    (evidence / "comparison.json").write_text(json.dumps(report, ensure_ascii=False, indent=2)+'\n', encoding="utf-8")
    print(f"{report['status']} window states: {evidence / 'comparison.json'}")
    return 0 if report["status"] == "PASS" else 1


if __name__ == "__main__":
    raise SystemExit(main())
