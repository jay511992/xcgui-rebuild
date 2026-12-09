"""Compare image observations from separate absolute-path original/rebuilt processes."""
import argparse
import json
from pathlib import Path
import re
import subprocess


def expected_observations(backend: str, mode: str) -> dict[str, str]:
    """Literal native-pixel/ownership contract from the pinned original records."""
    if backend not in ('gdi', 'd2d'):
        raise ValueError(f'unknown backend: {backend}')
    expected = {'backend': '1' if backend == 'd2d' else '0'}
    if mode == 'data':
        pixels = ('3,2,ff123456,80008000,40000040,00000000,ffffa500,80201008' if backend == 'd2d'
                  else '3,2,ff123456,8000ff00,400000ff,00112233,ffffa500,80402010')
        expected.update({
            'invalid_creation_delta': '0', 'copied_3x2': pixels,
            'failed_modify_atomic': '1', 'shared_replacement': '2,2,ff102030,ff405060,ff708090,ffa0b0c0',
            'source_replacement': pixels, 'direct_frame_pixels': pixels, 'data_cleanup_delta': '0',
            'manual_source_refs': '-2', 'manual_frame_refs': '-2',
            'manual_source_after_frame_destroy': pixels, 'lifetime_cleanup_delta': '0',
        })
        if backend == 'gdi':
            expected['native_write_visible'] = '3,2,ff123456,8000ff00,400000ff,00112233,ffffa500,ffabcdef'
        else:
            expected['retained_wic_replacement'] = '1'
    elif mode == 'empty-source':
        expected.update({'non_source_load_creates_frame': '1', 'empty_source_is_null': '1',
                         'empty_width': '0', 'empty_height': '0', 'empty_cleanup_delta': '0'})
    elif mode == 'destroyed-source':
        expected.update({'destroy_referenced_source_type': '-1', 'surviving_frame_type': '88',
                         'surviving_frame_keeps_source_handle': '1', 'destroy_referenced_delta': '1'})
    else:
        raise ValueError(f'unknown mode: {mode}')
    return expected


def validate(stdout: str, stderr: str, returncode: int, backend: str, mode: str) -> dict[str, str]:
    expected = expected_observations(backend, mode)
    if returncode != 0 or stderr.strip():
        raise ValueError(f'{backend}/{mode}: process failed ({returncode}): {stderr[:200]}')
    lines = stdout.splitlines()
    if any(not line.startswith(('EXPORTS|', 'OBS|', 'RESULT=', 'CHECKPOINT|')) for line in lines):
        raise ValueError(f'{backend}/{mode}: unknown output record')
    exports = [line for line in lines if line.startswith('EXPORTS|')]
    if exports != ['EXPORTS|present=24|missing=0']:
        raise ValueError(f'{backend}/{mode}: expected one complete export record')
    verdicts = [line for line in lines if line.startswith('RESULT=')]
    checkpoints = [line for line in lines if line.startswith('CHECKPOINT|')]
    if mode == 'destroyed-source':
        if verdicts or checkpoints != ['CHECKPOINT|before-dangling-frame-destroy'] or lines[-1] != checkpoints[0]:
            raise ValueError(f'{backend}/{mode}: expected the fatal before-checkpoint only, without a verdict')
    elif (checkpoints or len(verdicts) != 1 or
          not re.fullmatch(r'RESULT=PASS checks=[1-9][0-9]* failures=0', verdicts[0]) or lines[-1] != verdicts[0]):
        raise ValueError(f'{backend}/{mode}: expected exactly one complete PASS with positive checks and failures=0')
    observations = {}
    for line in lines:
        if not line.startswith('OBS|'):
            continue
        match = re.fullmatch(r'OBS\|([^=|]+)=(.+)', line)
        if not match:
            raise ValueError(f'{backend}/{mode}: malformed observation: {line}')
        key, value = match.groups()
        if key not in expected or key in observations:
            raise ValueError(f'{backend}/{mode}: unknown or duplicate observation: {key}')
        if value != expected[key]:
            raise ValueError(f'{backend}/{mode}: {key}: expected {expected[key]!r}, got {value!r}')
        observations[key] = value
    if observations.keys() != expected.keys():
        raise ValueError(f'{backend}/{mode}: missing observations: {sorted(expected.keys() - observations.keys())}')
    return observations


def main():
    parser = argparse.ArgumentParser()
    parser.add_argument('--probe', type=Path, required=True)
    parser.add_argument('--original-dll', type=Path, required=True)
    parser.add_argument('--rebuilt-dll', type=Path, required=True)
    parser.add_argument('--evidence-dir', type=Path, required=True)
    args = parser.parse_args()
    args.evidence_dir.mkdir(parents=True, exist_ok=True)
    summary = []
    try:
        for backend in ('gdi', 'd2d'):
            for mode in ('data', 'empty-source', 'destroyed-source'):
                observations = []
                for role, dll in (('original', args.original_dll), ('rebuilt', args.rebuilt_dll)):
                    command = [str(args.probe.resolve()), '--' + role, str(dll.resolve()), backend, mode]
                    result = subprocess.run(command, capture_output=True, timeout=30)
                    stem = args.evidence_dir / f'{role}-{backend}-{mode}'
                    stem.with_suffix('.stdout.log').write_bytes(result.stdout)
                    stem.with_suffix('.stderr.log').write_bytes(result.stderr)
                    observations.append(validate(result.stdout.decode('utf-8', errors='replace'),
                                                 result.stderr.decode('utf-8', errors='replace'),
                                                 result.returncode, backend, mode))
                if observations[0] != observations[1]:
                    raise ValueError(f'{backend}/{mode}: original/rebuilt observations differ')
                summary.append({'backend': backend, 'mode': mode, 'matched_observations': len(observations[0])})
    except (ValueError, subprocess.TimeoutExpired) as error:
        (args.evidence_dir / 'comparison.json').write_text(json.dumps({'status': 'FAIL', 'error': str(error),
                                                                     'completed': summary}, indent=2), encoding='utf-8')
        print(f'FAIL image oracle: {error}')
        return 1
    (args.evidence_dir / 'comparison.json').write_text(json.dumps(summary, indent=2), encoding='utf-8')
    print('PASS image oracle:', sum(item['matched_observations'] for item in summary), 'matched observations')
    return 0


if __name__ == '__main__':
    raise SystemExit(main())
