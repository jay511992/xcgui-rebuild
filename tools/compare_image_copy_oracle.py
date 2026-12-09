"""Validate image crop/clone calls against the complete pinned-original record."""
import argparse
import json
from pathlib import Path
import re
import subprocess

APIS = {'XImgSrc_LoadMemoryRect': 1005, 'XImage_LoadMemoryRect': 965,
        'XImgSrc_LoadFromImage': 1003, 'XImage_LoadFromImage': 962}


def validate(stdout, stderr, code, backend, expected_path):
    if code or stderr.strip():
        raise ValueError(f'failed process: {code}: {stderr[:160]}')
    fixed = json.loads(Path(expected_path).read_text(encoding='utf-8'))[backend]
    expected = fixed['rect'] + fixed['clone'] + ['OBS|cleanup|delta=0']
    lines = stdout.splitlines()
    observations, calls, exports, results = [], {}, [], []
    for line in lines:
        if line.startswith('OBS|'):
            observations.append(line)
        elif line.startswith('CALL|'):
            match = re.fullmatch(r'CALL\|([^|]+)\|ordinal=([1-9][0-9]*)\|count=([1-9][0-9]*)', line)
            if not match:
                raise ValueError('malformed or nonpositive CALL')
            name, ordinal, count = match.groups()
            if name in calls or name not in APIS or int(ordinal) != APIS[name]:
                raise ValueError('wrong or repeated CALL')
            calls[name] = int(count)
        elif line.startswith('EXPORTS|'):
            exports.append(line)
        elif line.startswith('RESULT='):
            results.append(line)
        else:
            raise ValueError(f'unknown output: {line}')
    if observations != expected:
        raise ValueError('missing, repeated, reordered or changed original observation')
    if exports != ['EXPORTS|present=4|missing=0'] or calls.keys() != APIS.keys():
        raise ValueError('incomplete exports or calls')
    if len(results) != 1 or not re.fullmatch(r'RESULT=PASS checks=[1-9][0-9]* failures=0', results[0]) or lines[-1] != results[0]:
        raise ValueError('missing final positive PASS')
    return observations


def main():
    parser = argparse.ArgumentParser()
    parser.add_argument('--probe', type=Path, required=True)
    parser.add_argument('--original-dll', type=Path, required=True)
    parser.add_argument('--rebuilt-dll', type=Path, required=True)
    parser.add_argument('--fixture', type=Path, required=True)
    parser.add_argument('--expected', type=Path, required=True)
    parser.add_argument('--evidence-dir', type=Path, required=True)
    args = parser.parse_args()
    args.evidence_dir.mkdir(parents=True, exist_ok=True)
    records = []
    try:
        for backend in ('gdi', 'd2d'):
            pair = []
            for role, dll in (('original', args.original_dll), ('rebuilt', args.rebuilt_dll)):
                command = [str(args.probe.resolve()), str(dll.resolve()), backend, str(args.fixture.resolve()), 'contract', role]
                result = subprocess.run(command, capture_output=True, timeout=60)
                stem = args.evidence_dir / f'{role}-{backend}'
                stem.with_suffix('.stdout.log').write_bytes(result.stdout)
                stem.with_suffix('.stderr.log').write_bytes(result.stderr)
                record = {'role': role, 'backend': backend, 'command': command, 'exit': result.returncode}
                records.append(record)
                observations = validate(result.stdout.decode('utf-8'), result.stderr.decode('utf-8'), result.returncode, backend, args.expected)
                record['observations'] = len(observations)
                pair.append(observations)
            if pair[0] != pair[1]:
                raise ValueError('original/rebuilt difference')
        status, error = 'PASS', None
    except (ValueError, subprocess.TimeoutExpired) as exc:
        status, error = 'FAIL', str(exc)
    (args.evidence_dir/'comparison.json').write_text(json.dumps({'status': status, 'error': error, 'records': records},ensure_ascii=False,indent=2)+'\n',encoding='utf-8')
    print(status, 'image crop/clone original comparison', error or '54 observations match')
    return int(status != 'PASS')


if __name__ == '__main__':
    raise SystemExit(main())
