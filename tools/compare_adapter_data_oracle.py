"""Compare isolated adapter data observations and candidate package unloads."""
from __future__ import annotations

import argparse
import json
from pathlib import Path
import re
import subprocess

ORIGINAL_SHA256 = 'fd3e5d32244633d77342265b7e210486678219a06d3fc630049f6dab0e1f880d'


def validate(stdout: str, stderr: str, returncode: int, expected: dict, role: str, mode: str) -> dict:
    if mode != 'data':
        raise ValueError(f'{role}/{mode}: unsupported mode')
    if returncode != 0 or stderr.strip():
        raise ValueError(f'{role}/{mode}: process failed ({returncode}): {stderr[:200]}')
    lines = stdout.splitlines()
    if any(not line.startswith(('OBS|', 'CALL|', 'ORDINAL|', 'RESULT=', 'ORIGINAL_LOAD|')) for line in lines):
        raise ValueError(f'{role}/{mode}: unknown output record')
    verdict = [line for line in lines if line.startswith('RESULT=')]
    if len(verdict) != 1 or not re.fullmatch(r'RESULT=PASS\|checks=[1-9][0-9]*\|unloaded=1', verdict[0]):
        raise ValueError(f'{role}/{mode}: expected one successful unload verdict with positive checks')
    loads = [line for line in lines if line.startswith('ORIGINAL_LOAD|')]
    if loads != ([f'ORIGINAL_LOAD|sha256={ORIGINAL_SHA256}'] if role == 'oracle' else []):
        raise ValueError(f'{role}/{mode}: original load isolation/gate mismatch')
    ordinals = [line for line in lines if line.startswith('ORDINAL|')]
    if ordinals != expected['ordinals']:
        raise ValueError(f'{role}/{mode}: incomplete original ordinal validation')
    observations = [line for line in lines if line.startswith('OBS|')]
    wanted = expected['data']
    if observations != wanted:
        for index, (left, right) in enumerate(zip(wanted, observations)):
            if left != right:
                raise ValueError(f'{role}/{mode}: observation {index}: expected {left!r}, got {right!r}')
        raise ValueError(f'{role}/{mode}: observation count {len(observations)} != {len(wanted)}')
    names = {line.split('|')[1] for line in ordinals}
    calls = {}
    for line in lines:
        if line.startswith('CALL|'):
            match = re.fullmatch(r'CALL\|([^|]+)\|([1-9][0-9]*)', line)
            if not match:
                raise ValueError(f'{role}/{mode}: expected positive integer call count: {line}')
            name, count = match.groups()
            if name not in names:
                raise ValueError(f'{role}/{mode}: unknown API call: {name}')
            if name in calls:
                raise ValueError('duplicate call record')
            calls[name] = int(count)
    if set(calls) != names:
        raise ValueError(f'{role}/{mode}: missing actual API invocation')
    return dict(observations=len(observations), calls=calls, verdict=verdict[0])


def run(executable: Path, dll: Path, role: str, mode: str, expected: dict, evidence: Path) -> dict:
    command = [str(executable.resolve()), '--original' if role == 'oracle' else '--dll', str(dll.resolve())]
    result = subprocess.run(command, cwd=executable.resolve().parent, capture_output=True, timeout=30)
    stdout, stderr = result.stdout.decode('utf-8', errors='replace'), result.stderr.decode('utf-8', errors='replace')
    prefix = f'{role}-{mode}'
    (evidence / f'{prefix}.stdout.txt').write_text(stdout, encoding='utf-8')
    (evidence / f'{prefix}.stderr.txt').write_text(stderr, encoding='utf-8')
    return dict(command=command, exit_code=result.returncode, **validate(stdout, stderr, result.returncode, expected, role, mode))


def main() -> int:
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--probe', type=Path, required=True)
    parser.add_argument('--original-dll', type=Path, required=True)
    parser.add_argument('--rebuilt-dll', type=Path, required=True)
    parser.add_argument('--evidence-dir', type=Path, required=True)
    parser.add_argument('--expected', type=Path, default=Path(__file__).resolve().parents[1] / 'tests/fixtures/adapter_data_expected.json')
    args = parser.parse_args()
    args.evidence_dir.mkdir(parents=True, exist_ok=True)
    expected = json.loads(args.expected.read_text(encoding='utf-8'))
    results = {}
    try:
        results['oracle-data'] = run(args.probe, args.original_dll, 'oracle', 'data', expected, args.evidence_dir)
        results['rebuilt-data'] = run(args.probe, args.rebuilt_dll, 'rebuilt', 'data', expected, args.evidence_dir)
        report = dict(status='PASS', results=results)
    except (ValueError, subprocess.TimeoutExpired) as error:
        report = dict(status='FAIL', error=str(error), results=results)
    (args.evidence_dir / 'comparison.json').write_text(json.dumps(report, ensure_ascii=False, indent=2), encoding='utf-8')
    print(json.dumps(dict(status=report['status'], error=report.get('error'), evidence=str(args.evidence_dir)), ensure_ascii=False))
    return 0 if report['status'] == 'PASS' else 1


if __name__ == '__main__':
    raise SystemExit(main())
