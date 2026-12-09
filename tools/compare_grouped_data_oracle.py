"""Strict per-API group adapter parity, including real process unload evidence."""
from __future__ import annotations

import argparse
import json
from pathlib import Path
import re
import subprocess

from api_catalog import GROUPED_DATA_APIS

ORIGINAL_SHA256 = 'fd3e5d32244633d77342265b7e210486678219a06d3fc630049f6dab0e1f880d'


def validate(stdout: str, stderr: str, returncode: int, expected: dict, role: str) -> dict:
    if role not in ('original', 'rebuilt', 'linked'):
        raise ValueError('unknown process role')
    if returncode != 0 or stderr.strip():
        raise ValueError(f'{role}: process failed ({returncode}): {stderr[:200]}')
    ordinal_rows = expected['ordinals']
    ordinal_names = [row.split('|')[1] for row in ordinal_rows]
    if len(ordinal_names) != 24 or set(ordinal_names) != GROUPED_DATA_APIS:
        raise ValueError('fixture must enumerate exactly the 24 contracted APIs')
    wanted = expected['observations']
    if role == 'linked':
        wanted = [line for line in wanted if not re.match(r'OBS\|XAdListView_Create\|reference-cycle-[1-8]\|', line)]
    keys = [tuple(row.split('|')[1:3]) for row in wanted]
    if not wanted or len(keys) != len(set(keys)) or {key[0] for key in keys} != GROUPED_DATA_APIS:
        raise ValueError('fixture requires unique observations covering every API')
    lines = stdout.splitlines()
    if not lines or any(not line.startswith(('OBS|', 'CALL|', 'ORDINAL|', 'RESULT=', 'ORIGINAL_LOAD|')) for line in lines):
        raise ValueError(f'{role}: unknown or empty output')
    verdicts = [line for line in lines if line.startswith('RESULT=')]
    ending = 'linked=1' if role == 'linked' else 'unloaded=9'
    if len(verdicts) != 1 or verdicts[0] != lines[-1] or not re.fullmatch(r'RESULT=PASS\|checks=[1-9][0-9]*\|' + ending, verdicts[0]):
        raise ValueError(f'{role}: one final positive-check verdict with {ending} required')
    loads = [line for line in lines if line.startswith('ORIGINAL_LOAD|')]
    if loads != ([f'ORIGINAL_LOAD|sha256={ORIGINAL_SHA256}'] if role == 'original' else []):
        raise ValueError(f'{role}: original process hash gate/isolation mismatch')
    if [line for line in lines if line.startswith('ORDINAL|')] != ordinal_rows:
        raise ValueError(f'{role}: exact original ordinals required')
    observations = [line for line in lines if line.startswith('OBS|')]
    if observations != wanted:
        for index, (left, right) in enumerate(zip(wanted, observations)):
            if left != right:
                raise ValueError(f'{role}: observation {index}: {right!r} != {left!r}')
        raise ValueError(f'{role}: observation count {len(observations)} != {len(wanted)}')
    calls = {}
    for line in lines:
        if not line.startswith('CALL|'):
            continue
        match = re.fullmatch(r'CALL\|([^|]+)\|([1-9][0-9]*)', line)
        if not match:
            raise ValueError(f'{role}: positive integer CALL required: {line}')
        name, count = match.groups()
        if name not in GROUPED_DATA_APIS or name in calls:
            raise ValueError(f'{role}: unknown or duplicate CALL: {name}')
        calls[name] = int(count)
    if set(calls) != GROUPED_DATA_APIS:
        raise ValueError(f'{role}: missing actual API invocation')
    if calls != expected['linked_calls' if role == 'linked' else 'calls']:
        raise ValueError(f'{role}: actual invocation counts differ from the calibrated scenario')
    return dict(observations=len(observations), apis=len(calls), calls=calls,
                checks=int(verdicts[0].split('|')[1].split('=')[1]),
                actual_unloads=0 if role == 'linked' else 9)


def run(probe: Path, dll: Path, role: str, expected: dict, evidence: Path) -> dict:
    command = [str(probe.resolve()), '--original' if role == 'original' else '--dll', str(dll.resolve())]
    process = subprocess.run(command, cwd=evidence, capture_output=True, timeout=30)
    stdout = process.stdout.decode('utf-8', errors='replace')
    stderr = process.stderr.decode('utf-8', errors='replace')
    (evidence / f'{role}.stdout.log').write_text(stdout, encoding='utf-8')
    (evidence / f'{role}.stderr.log').write_text(stderr, encoding='utf-8')
    return dict(command=command, exit_code=process.returncode,
                **validate(stdout, stderr, process.returncode, expected, role))


def main() -> int:
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--probe', type=Path, required=True)
    parser.add_argument('--original-dll', type=Path, required=True)
    parser.add_argument('--rebuilt-dll', type=Path, required=True)
    parser.add_argument('--evidence-dir', type=Path, required=True)
    parser.add_argument('--expected', type=Path, default=Path(__file__).resolve().parents[1] / 'tests/fixtures/grouped_data_expected.json')
    args = parser.parse_args()
    args.evidence_dir.mkdir(parents=True, exist_ok=True)
    expected = json.loads(args.expected.read_text(encoding='utf-8'))
    results = {}
    try:
        results['original'] = run(args.probe, args.original_dll, 'original', expected, args.evidence_dir)
        results['rebuilt'] = run(args.probe, args.rebuilt_dll, 'rebuilt', expected, args.evidence_dir)
        report = dict(status='PASS', results=results)
    except (ValueError, OSError, subprocess.TimeoutExpired) as error:
        report = dict(status='FAIL', error=str(error), results=results)
    (args.evidence_dir / 'comparison.json').write_text(json.dumps(report, indent=2), encoding='utf-8')
    print(json.dumps(dict(status=report['status'], error=report.get('error'), evidence=str(args.evidence_dir))))
    return 0 if report['status'] == 'PASS' else 1


if __name__ == '__main__':
    raise SystemExit(main())
