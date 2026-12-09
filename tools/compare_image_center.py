"""Strict center/state/geometry records plus complete rendered sample RGB."""
import argparse
import base64
import json
from pathlib import Path
import re
import struct
import subprocess
import zlib

ORDINALS = {'XImage_EnableCenter': 941, 'XImage_IsCenter': 952}
ORIGINAL_SHA256 = 'fd3e5d32244633d77342265b7e210486678219a06d3fc630049f6dab0e1f880d'
PALETTE = (0xe5312d, 0xeea422, 0x2867e3, 0xa049c7, 0x20bbc5,
           0xe86d9a, 0x1fb870, 0x765432, 0x273849)
STAGES = ({f'matrix{dpi}-{odd}-{image}-{center}' for dpi in (96, 144)
           for odd in (0, 1) for image in range(3) for center in (0, 2)} |
          {'small-default96', 'small-off96', 'small-raw2-96', 'small-negative96',
           'small-refresh96', 'reuse-off', 'reuse-raw2', 'reuse-return',
           'rebound-off', 'rebound-raw2'})
RECTANGLE = r'-?[0-9]+,-?[0-9]+,-?[0-9]+,-?[0-9]+'


def read_bmp(path):
    data = path.read_bytes()
    if len(data) < 54 or data[:2] != b'BM':
        raise ValueError(f'invalid BMP: {path}')
    size, offset = struct.unpack_from('<IxxxxI', data, 2)
    header, width, height, planes, bits, compression = struct.unpack_from('<IiiHHI', data, 14)
    if (header != 40 or width <= 0 or height >= 0 or planes != 1 or bits != 32 or
            compression != 0 or offset != 54 or size != len(data) or
            len(data) != offset + width * -height * 4):
        raise ValueError(f'incomplete or unsupported BMP: {path}')
    pixels = [value[0] & 0xffffff for value in struct.iter_unpack('<I', data[offset:])]
    return width, -height, pixels


def raster(directory, stage, observations):
    width, height, pixels = read_bmp(directory / (stage + '.bmp'))
    left, top, right, bottom = map(int, observations[stage + '.sample'].split(','))
    if not (0 <= left < right <= width and 0 <= top < bottom <= height):
        raise ValueError('out-of-window image sample')
    samples = [pixels[y * width + x] for y in range(top, bottom) for x in range(left, right)]
    colored = [(x, y) for y in range(top, bottom) for x in range(left, right)
               if pixels[y * width + x] != 0xffffff]
    bounds = (min(x for x, _ in colored), min(y for _, y in colored),
              max(x for x, _ in colored) + 1, max(y for _, y in colored) + 1) if colored else (0, 0, 0, 0)
    outside = sum(pixel in PALETTE for pixel in pixels) - sum(pixel in PALETTE for pixel in samples)
    measured = {'bounds': ','.join(map(str, bounds)), 'nonwhite': str(len(colored)),
                'palette': ','.join(str(samples.count(color)) for color in PALETTE),
                'outside-palette': str(outside)}
    for suffix, value in measured.items():
        if observations.get(stage + '.' + suffix) != value:
            raise ValueError(f'BMP/record mismatch: {stage}.{suffix}')
    rgb = b''.join(value.to_bytes(3, 'big') for value in samples)
    return base64.b64encode(zlib.compress(rgb, 9)).decode('ascii')


def validate(stdout, stderr, returncode, fixture, receipt, backend, role='rebuilt', required_stages=STAGES):
    if backend not in ('gdi', 'wic') or role not in ('original', 'rebuilt', 'linked'):
        raise ValueError('unknown center process role/backend')
    if returncode or stderr.strip():
        raise ValueError(f'failed process: exit={returncode}, stderr={stderr[:200]}')
    if fixture.get('schema') != 1 or fixture.get('ordinals') != ORDINALS or set(fixture.get('cases', {})) != {'gdi', 'wic'}:
        raise ValueError('complete two-backend fixture and original ordinals required')
    expected = fixture['cases'][backend]
    observations, calls, checks = expected.get('observations'), expected.get('calls'), expected.get('checks')
    if not isinstance(observations, dict) or any(type(v) is not str for v in observations.values()):
        raise ValueError('complete string observations required')
    stages = {key.removesuffix('.sample') for key in observations if key.endswith('.sample')}
    if stages != required_stages or any(not re.fullmatch(RECTANGLE, observations.get(stage + suffix, ''))
                              for stage in required_stages for suffix in ('.root-rect', '.picture-rect', '.list-rect', '.sample', '.bounds')):
        raise ValueError('every complete geometry/stage required')
    if (observations.get('peer-default.center') != '1' or observations.get('peer-new-default.center') != '1' or
            observations.get('main-independent.center') != '0' or observations.get('small-raw2-96.center') != '2' or
            observations.get('small-negative96.center') != '-7' or observations.get('cleanup.handles-delta') != '0'):
        raise ValueError('raw BOOL, independent defaults and cleanup contract required')
    if (not isinstance(calls, dict) or not set(ORDINALS) <= set(calls) or
            any(type(v) is not int or v <= 0 for v in calls.values()) or type(checks) is not int or checks <= 0):
        raise ValueError('positive exact call/check counts required')
    if 'pending_raster' in expected:
        raise ValueError('renderer parity requires original RGB; pending overrides are not accepted')
    wanted = dict(observations)
    lines = stdout.splitlines()
    verdict = f'RESULT=PASS|checks={checks}|failures=0'
    if not lines or lines[-1] != verdict or [x for x in lines if x.startswith('RESULT=')] != [verdict]:
        raise ValueError('exact final PASS/check count required')
    actual, actual_calls, ordinals, roles, unloads, pins = {}, {}, [], [], [], []
    for line in lines[:-1]:
        if line.startswith('OBS|'):
            parts = line.split('|', 2)
            if len(parts) != 3 or not parts[1] or parts[1] in actual:
                raise ValueError('malformed or duplicate observation')
            actual[parts[1]] = parts[2]
        elif line.startswith('CALL|'):
            match = re.fullmatch(r'CALL\|([A-Za-z0-9_]+)\|([1-9][0-9]*)', line)
            if not match or match[1] in actual_calls:
                raise ValueError('malformed, zero or duplicate call')
            actual_calls[match[1]] = int(match[2])
        elif line.startswith('ORDINAL|'): ordinals.append(line)
        elif line.startswith('ROLE|'): roles.append(line)
        elif line.startswith('UNLOAD|'): unloads.append(line)
        elif line.startswith('ORIGINAL_LOAD|'): pins.append(line)
        else: raise ValueError('unknown or failed record: ' + line[:160])
    if ordinals != [f'ORDINAL|{name}|{ordinal}' for name, ordinal in ORDINALS.items()] or roles != ['ROLE|' + role]:
        raise ValueError('missing/duplicate/wrong ordinal or role')
    if pins != ([f'ORIGINAL_LOAD|sha256={ORIGINAL_SHA256}'] if role == 'original' else []):
        raise ValueError('wrong original gate or process isolation')
    if unloads != (['UNLOAD|0'] if role == 'linked' else ['UNLOAD|1']):
        raise ValueError('real dynamic unload or honest linked lifetime required')
    if actual != wanted:
        mismatches = sorted(key for key in set(actual) | set(wanted) if actual.get(key) != wanted.get(key))
        raise ValueError('center observations differ: ' + ', '.join(mismatches[:12]))
    if actual_calls != calls:
        raise ValueError('missing/unexpected/incorrect positive call count')
    if (receipt.get('status') != 'PASS' or receipt.get('role') != role or receipt.get('backend') != backend or
            type(receipt.get('checks')) is not int or receipt['checks'] != checks or receipt.get('failures') != 0 or
            receipt.get('unloaded') is not (role != 'linked') or receipt.get('observations') != actual or receipt.get('calls') != calls):
        raise ValueError('receipt disagrees with full process record')
    return dict(status='PASS',
                observations=len(actual), calls=len(calls), checks=checks,
                actual_unloads=int(role != 'linked'))


def verify_captures(directory, fixture, receipt, backend, role='rebuilt', required_stages=STAGES):
    expected = fixture['cases'][backend]
    expected_pixels = expected.get('sample_rgb', {})
    if set(expected_pixels) != required_stages:
        raise ValueError('complete original sample RGB required')
    differences = {}
    for stage in sorted(required_stages):
        actual = raster(directory, stage, receipt['observations'])
        wanted = expected_pixels[stage]
        source_rgb = zlib.decompress(base64.b64decode(wanted, validate=True))
        actual_rgb = zlib.decompress(base64.b64decode(actual, validate=True))
        if len(source_rgb) != len(actual_rgb):
            raise ValueError('rendered sample dimensions differ: ' + stage)
        changed = sum(source_rgb[i:i+3] != actual_rgb[i:i+3] for i in range(0, len(source_rgb), 3))
        if changed:
            differences[stage] = {'different_pixels': changed, 'pixels': len(source_rgb) // 3,
                                  'original_bounds': expected['observations'][stage + '.bounds'],
                                  'actual_bounds': receipt['observations'][stage + '.bounds']}
        if actual != wanted:
            raise ValueError('complete rendered RGB differs: ' + stage)
    return dict(captures=len(required_stages), exact_original_rgb=len(required_stages) - len(differences),
                renderer_parity='PASS', raster_differences=differences)


def main(required_stages=STAGES):
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--probe', type=Path, required=True)
    parser.add_argument('--dll', type=Path, required=True)
    parser.add_argument('--backend', choices=('gdi', 'wic'), required=True)
    parser.add_argument('--role', choices=('original', 'rebuilt', 'linked'), default='rebuilt')
    parser.add_argument('--expected', type=Path, required=True)
    parser.add_argument('--evidence-dir', type=Path, required=True)
    args = parser.parse_args()
    directory = args.evidence_dir.resolve()
    directory.mkdir(parents=True, exist_ok=True)
    command = [str(args.probe.resolve()), str(args.dll.resolve()), str(directory), args.backend]
    result = {'command': command, 'role': args.role, 'backend': args.backend}
    try:
        process = subprocess.run(command, cwd=args.probe.resolve().parent, capture_output=True, timeout=90)
        (directory / 'stdout.log').write_bytes(process.stdout)
        (directory / 'stderr.log').write_bytes(process.stderr)
        result['returncode'] = process.returncode
        fixture = json.loads(args.expected.read_text(encoding='utf-8'))
        receipt = json.loads((directory / 'receipt.json').read_text(encoding='utf-8'))
        result.update(validate(process.stdout.decode('utf-8-sig'), process.stderr.decode('utf-8-sig'), process.returncode,
                               fixture, receipt, args.backend, args.role, required_stages))
        result.update(verify_captures(directory, fixture, receipt, args.backend, args.role, required_stages))
    except (OSError, ValueError, KeyError, subprocess.TimeoutExpired) as error:
        result.update(status='FAIL', error=str(error))
    (directory / 'validation.json').write_text(json.dumps(result, ensure_ascii=False, indent=2) + '\n', encoding='utf-8')
    print(json.dumps(result, ensure_ascii=False))
    return int(result['status'] != 'PASS')


if __name__ == '__main__':
    raise SystemExit(main())
