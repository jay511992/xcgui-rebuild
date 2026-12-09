"""Validate complete ListView image records against isolated original observations."""
import argparse
import json
from pathlib import Path
import re
import subprocess


ORIGINAL_SHA256 = 'fd3e5d32244633d77342265b7e210486678219a06d3fc630049f6dab0e1f880d'
ORDINALS = {
    'XAdListView_Group_AddItemImage': 90,
    'XAdListView_Group_AddItemImageEx': 91,
    'XAdListView_Group_GetImage': 97,
    'XAdListView_Group_GetImageEx': 98,
    'XAdListView_Group_GetTextEx': 100,
    'XAdListView_Group_SetImage': 101,
    'XAdListView_Group_SetImageEx': 102,
    'XAdListView_Item_AddItemImage': 106,
    'XAdListView_Item_AddItemImageEx': 107,
    'XAdListView_Item_GetImage': 112,
    'XAdListView_Item_GetImageEx': 113,
    'XAdListView_Item_SetImage': 116,
    'XAdListView_Item_SetImageEx': 117,
}


def validate(stdout, stderr, returncode, expected, role='rebuilt', linked=False):
    if role not in ('original', 'rebuilt') or (linked and role != 'rebuilt'):
        raise ValueError('unknown process role')
    if returncode or stderr.strip():
        raise ValueError(f'failed process: exit={returncode}, stderr={stderr[:200]}')
    ordinals = [f'ORDINAL|{name}|{ordinal}' for name, ordinal in ORDINALS.items()]
    if expected.get('ordinals') != ordinals:
        raise ValueError('fixture must require all 13 original ordinals')
    observations = expected.get('observations')
    if not isinstance(observations, list) or not observations:
        raise ValueError('fixture must require observations')
    if any(not isinstance(line, str) or not re.fullmatch(r'OBS\|[^|]+\|.+', line) for line in observations):
        raise ValueError('malformed expected observation')
    names = [line.split('|', 2)[1] for line in observations]
    if len(names) != len(set(names)):
        raise ValueError('duplicate expected observation')
    calls = expected.get('calls')
    if not isinstance(calls, dict) or set(calls) != set(ORDINALS):
        raise ValueError('fixture must require all 13 positive API calls')
    if any(type(count) is not int or count <= 0 for count in calls.values()):
        raise ValueError('invalid expected call count')
    steps = expected.get('steps')
    if not isinstance(steps, list) or any(not isinstance(line, str) or not re.fullmatch(r'STEP\|[^|]+', line) for line in steps):
        raise ValueError('malformed expected steps')
    checks = expected.get('checks')
    check_role = 'linked' if linked else role
    if not isinstance(checks, dict) or type(checks.get(check_role)) is not int or checks[check_role] <= 0:
        raise ValueError('fixture must require a positive exact check count')

    lines = stdout.splitlines()
    if not lines or any(not line.startswith(('ORIGINAL_LOAD|', 'ORDINAL|', 'OBS|', 'STEP|', 'CALL|', 'RESULT=')) for line in lines):
        raise ValueError('empty or unknown record')
    ending = 'linked=1' if linked else 'unloaded=1'
    verdict = f'RESULT=PASS|checks={checks[check_role]}|{ending}'
    if [line for line in lines if line.startswith('RESULT=')] != [verdict] or lines[-1] != verdict:
        raise ValueError('missing exact final verdict, checks, or actual unload')
    pin = [f'ORIGINAL_LOAD|sha256={ORIGINAL_SHA256}'] if role == 'original' else []
    if [line for line in lines if line.startswith('ORIGINAL_LOAD|')] != pin:
        raise ValueError('original pin or process isolation differs')
    if [line for line in lines if line.startswith('ORDINAL|')] != ordinals:
        raise ValueError('missing, duplicated, or wrong original ordinals')
    actual_observations = [line for line in lines if line.startswith('OBS|')]
    if actual_observations != observations:
        for index, (want, actual) in enumerate(zip(observations, actual_observations)):
            if want != actual:
                raise ValueError(f'observation {index}: expected {want!r}, received {actual!r}')
        raise ValueError(f'observation count {len(actual_observations)} != {len(observations)}')
    if [line for line in lines if line.startswith('STEP|')] != steps:
        raise ValueError('missing, duplicated, or unknown execution step')
    actual_calls = {}
    for line in lines:
        if line.startswith('CALL|'):
            match = re.fullmatch(r'CALL\|([A-Za-z0-9_]+)\|([1-9][0-9]*)', line)
            if not match or match[1] in actual_calls:
                raise ValueError('nonpositive, malformed, or duplicate API call')
            actual_calls[match[1]] = int(match[2])
    if actual_calls != calls:
        raise ValueError('missing, unexpected, or incorrect API call count')
    return dict(status='PASS', apis=13, api_count=13, observations=len(observations),
                checks=checks[check_role], actual_unloads=int(not linked), linked=linked)


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--probe', type=Path, required=True)
    parser.add_argument('--original-dll', type=Path, required=True)
    parser.add_argument('--rebuilt-dll', type=Path, required=True)
    parser.add_argument('--expected', type=Path, required=True)
    parser.add_argument('--linked-probe', type=Path, required=True)
    parser.add_argument('--evidence-dir', type=Path, required=True)
    args = parser.parse_args()
    evidence = args.evidence_dir.resolve()
    evidence.mkdir(parents=True, exist_ok=True)
    records = []
    try:
        expected = json.loads(args.expected.read_text(encoding='utf-8'))
        modes = (
            ('original', args.probe, args.original_dll, False),
            ('rebuilt', args.probe, args.rebuilt_dll, False),
            ('rebuilt', args.linked_probe, args.rebuilt_dll, True),
        )
        for role, probe, dll, linked in modes:
            label = 'linked' if linked else role
            command = [str(probe.resolve()), '--' + role, str(dll.resolve())]
            process = subprocess.run(command, cwd=probe.resolve().parent, capture_output=True, timeout=90)
            (evidence / (label + '.stdout.log')).write_bytes(process.stdout)
            (evidence / (label + '.stderr.log')).write_bytes(process.stderr)
            record = dict(role=role, linked=linked, command=command, exit_code=process.returncode)
            records.append(record)
            record['validation'] = validate(process.stdout.decode('utf-8-sig'),
                                            process.stderr.decode('utf-8-sig'),
                                            process.returncode, expected, role, linked)
        status, error = 'PASS', None
    except (OSError, ValueError, KeyError, subprocess.TimeoutExpired) as exc:
        status, error = 'FAIL', str(exc)
    (evidence / 'receipt.json').write_text(json.dumps(dict(status=status, error=error, records=records),
                                                    ensure_ascii=False, indent=2) + '\n', encoding='utf-8')
    print(json.dumps(dict(status=status, error=error, processes=len(records), apis=13), ensure_ascii=False))
    return int(status != 'PASS')


if __name__ == '__main__':
    raise SystemExit(main())
