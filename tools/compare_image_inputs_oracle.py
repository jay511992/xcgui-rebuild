"""Strict nine-entry image input contract; fixed observations from pinned originals."""
import argparse
import json
from pathlib import Path
import re
import subprocess

APIS = {'XImgSrc_LoadMemory': 1004, 'XImage_LoadMemory': 963,
        'XImgSrc_LoadRes': 1006, 'XImage_LoadRes': 966,
        'XImgSrc_LoadFromHBITMAP': 1001, 'XImage_LoadFromHBITMAP': 960,
        'XImgSrc_LoadFromHICON': 1002, 'XImage_LoadFromHICON': 961, 'XImgSrc_GetFile': 991}
BGRA = 'ff123456,8000ff00,400000ff,00112233,ffffa500,80402010,'
PBGRA = 'ff123456,80008000,40000040,00000000,ffffa500,80201008,'
OPAQUE = 'ff123456,ff00ff00,ff0000ff,ff112233,ffffa500,ff402010,'


def text_label(text):
    return ''.join(f'{ord(c):04x},' for c in text) if text is not None else 'NULL'


def expected_observations(backend, mode='contract'):
    if backend not in ('gdi', 'd2d') or mode not in ('contract', 'cycles', 'resource-unload', 'retained'):
        raise ValueError('unknown backend/mode')
    d2d = backend == 'd2d'
    pixels = PBGRA if d2d else BGRA
    memory_label = text_label('从内存加载:' if d2d else '从内存加载')
    expected = {'backend': str(int(d2d)), 'cleanup': '0'}
    for frame in (False, True):
        prefix = 'frame-' if frame else 'source-'

        def image(name, fmt, label, data):
            expected[prefix + name] = f'3,2;refs={int(frame)};format={0 if d2d else fmt};file={label};pixels={data}'
            expected[prefix + name + '-modify'] = label + ';stable=1'

        image('pixels.png', 2498570, memory_label, pixels)
        for bits, fmt in ((8, 198659), (24, 137224), (32, 139273)):
            image(f'pixels{bits}.bmp', fmt, memory_label, OPAQUE)
        expected[prefix + 'failures'] = '12;delta=0'
        for base in (100, 200):
            for index in range(1, 6):
                name = f'resource-{base + index}'
                supported = not (d2d and index == 5)
                expected[prefix + name + '-created'] = str(int(supported))
                if supported:
                    label = text_label(f'资源ID({base + index}),类型(从资源中加载的图片)')
                    image(name, 137224 if index == 5 else 2498570, label, OPAQUE if index == 5 else pixels)
        image('hbitmap24', 137224, 'NULL', OPAQUE)
        image('hbitmap32', 139273, 'NULL', OPAQUE)
        image('hicon', 2498570, 'NULL', PBGRA if d2d else OPAQUE)
        image('raw', 2498570, 'NULL', pixels)
    if mode == 'cycles':
        expected['cycles'] = '40;gdi=0;user=0;handles=0'
    return expected


def validate(stdout, stderr, returncode, backend, mode='contract'):
    if returncode != 0 or stderr.strip():
        raise ValueError(f'failed process: {returncode}: {stderr[:200]}')
    lines = stdout.splitlines()
    expected = expected_observations(backend, mode)
    observations, calls = {}, {}
    exports, results = [], []
    for line in lines:
        if line.startswith('EXPORTS|'):
            exports.append(line)
        elif line.startswith('RESULT='):
            results.append(line)
        elif line.startswith('CALL|'):
            match = re.fullmatch(r'CALL\|([^|]+)\|ordinal=([1-9][0-9]*)\|count=([1-9][0-9]*)', line)
            if not match:
                raise ValueError('malformed/nonpositive CALL')
            name, ordinal, count = match.groups()
            if name not in APIS or name in calls or int(ordinal) != APIS[name]:
                raise ValueError('unknown/duplicate/wrong-ordinal CALL')
            calls[name] = int(count)
        elif line.startswith('OBS|'):
            match = re.fullmatch(r'OBS\|([^=|]+)=(.+)', line)
            if not match:
                raise ValueError('malformed OBS')
            key, value = match.groups()
            if key not in expected or key in observations or expected[key] != value:
                raise ValueError(f'unknown/duplicate/wrong OBS: {key}={value}')
            observations[key] = value
        else:
            raise ValueError(f'unknown output: {line}')
    if exports != ['EXPORTS|present=9|missing=0']:
        raise ValueError('missing/duplicate/incomplete exports')
    if len(results) != 1 or not re.fullmatch(r'RESULT=PASS checks=[1-9][0-9]* failures=0', results[0]) or lines[-1] != results[0]:
        raise ValueError('requires one final PASS with positive checks')
    if calls.keys() != APIS.keys():
        raise ValueError('missing CALL')
    if observations.keys() != expected.keys():
        raise ValueError(f'missing OBS: {sorted(expected.keys() - observations.keys())}')
    return observations


def main():
    parser = argparse.ArgumentParser()
    parser.add_argument('--probe', type=Path, required=True)
    parser.add_argument('--original-dll', type=Path, required=True)
    parser.add_argument('--rebuilt-dll', type=Path, required=True)
    parser.add_argument('--fixtures', type=Path, required=True)
    parser.add_argument('--resource-dll', type=Path, required=True)
    parser.add_argument('--evidence-dir', type=Path, required=True)
    args = parser.parse_args()
    args.evidence_dir.mkdir(parents=True, exist_ok=True)
    records = []
    try:
        for backend in ('gdi', 'd2d'):
            pair = []
            for role, dll in (('original', args.original_dll), ('rebuilt', args.rebuilt_dll)):
                command = [str(args.probe.resolve()), '--' + role, str(dll.resolve()), backend,
                           str(args.fixtures.resolve()), str(args.resource_dll.resolve())]
                result = subprocess.run(command, capture_output=True, timeout=60)
                stem = args.evidence_dir / f'{role}-{backend}'
                stem.with_suffix('.stdout.log').write_bytes(result.stdout)
                stem.with_suffix('.stderr.log').write_bytes(result.stderr)
                record = {'role': role, 'backend': backend, 'command': command, 'exit': result.returncode}
                records.append(record)
                pair.append(validate(result.stdout.decode('utf-8'), result.stderr.decode('utf-8'), result.returncode, backend))
                record['matched_observations'] = len(pair[-1])
            if pair[0] != pair[1]:
                raise ValueError('original/candidate mismatch')
        status, error = 'PASS', None
    except (ValueError, subprocess.TimeoutExpired) as exc:
        status, error = 'FAIL', str(exc)
    (args.evidence_dir / 'comparison.json').write_text(json.dumps({'status': status, 'error': error, 'records': records}, ensure_ascii=False, indent=2) + '\n', encoding='utf-8')
    print(status, 'image inputs oracle', error or 'all fixed observations matched')
    return int(status != 'PASS')


if __name__ == '__main__':
    raise SystemExit(main())
