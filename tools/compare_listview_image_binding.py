"""Validate real ListView image-template records, cleanup and actual module unload."""
import argparse
import base64
import json
from pathlib import Path
import re
import subprocess
import zlib

from compare_listview_images_oracle import ORDINALS
from compare_image_center import read_bmp


def validate(stdout, stderr, returncode, expected, receipt, role='rebuilt'):
    if role not in ('original', 'rebuilt'):
        raise ValueError('unknown binding process role')
    if returncode or stderr.strip():
        raise ValueError(f'failed image binding process: {returncode}: {stderr[:200]}')
    observations = expected.get('observations')
    calls = expected.get('calls')
    checks = expected.get('checks')
    if isinstance(checks, dict):
        checks = checks.get(role)
    if type(checks) is not int or checks <= 0:
        raise ValueError('positive exact binding check count required')
    if not isinstance(observations, dict) or not observations:
        raise ValueError('complete image-template observations required')
    if not isinstance(calls, dict) or not set(ORDINALS) <= set(calls):
        raise ValueError('all 13 image/text API calls required in bound control')
    if any(type(value) is not str for value in observations.values()):
        raise ValueError('binding observation values must be recorded strings')
    steps = {key.removesuffix('.instance') for key in observations if key.endswith('.instance')}
    rectangle = r'-?[0-9]+,-?[0-9]+,-?[0-9]+,-?[0-9]+'
    if not steps or any(not re.fullmatch(rectangle, observations.get(step + '.rect', '')) for step in steps):
        raise ValueError('complete public template-instance rectangles required')
    if any(type(value) is not int or value <= 0 for value in calls.values()):
        raise ValueError('positive exact binding call counts required')
    if observations.get('handles.delta') != '0':
        raise ValueError('zero handle delta required')
    pixels = [value for key, value in observations.items() if re.search(r'\.pixels[0-9]+$', key)]
    if not pixels or not any(re.fullmatch(r'[1-9][0-9]*', value) for value in pixels):
        raise ValueError('positive rendered image pixels required')
    lines = stdout.splitlines()
    verdict = f'RESULT=PASS|checks={checks}|failures=0'
    if not lines or lines[-1] != verdict or [line for line in lines if line.startswith('RESULT=')] != [verdict]:
        raise ValueError('exact final binding PASS/check count required')
    actual_observations, actual_calls, unloads = {}, {}, []
    for line in lines[:-1]:
        if line.startswith('OBS|'):
            values = line.split('|', 2)
            if len(values) != 3 or not values[1] or values[1] in actual_observations:
                raise ValueError('malformed or duplicate binding observation')
            actual_observations[values[1]] = values[2]
        elif line.startswith('CALL|'):
            match = re.fullmatch(r'CALL\|([A-Za-z0-9_]+)\|([1-9][0-9]*)', line)
            if not match or match[1] in actual_calls:
                raise ValueError('nonpositive, malformed or duplicate binding call')
            actual_calls[match[1]] = int(match[2])
        elif line.startswith('UNLOAD|'):
            unloads.append(line)
        else:
            raise ValueError('unknown or failed binding record: ' + line[:160])
    if actual_observations != observations:
        mismatches = sorted(key for key in set(observations) | set(actual_observations)
                            if observations.get(key) != actual_observations.get(key))
        raise ValueError('binding observations differ: ' + ', '.join(mismatches[:8]))
    if actual_calls != calls:
        raise ValueError('missing, unexpected or incorrect binding call count')
    if unloads != ['UNLOAD|1']:
        raise ValueError('real binding DLL unload required')
    if (receipt.get('status') != 'PASS' or type(receipt.get('checks')) is not int or
            receipt['checks'] != checks or receipt.get('failures') != 0 or
            receipt.get('unloaded') is not True or receipt.get('observations') != observations or
            receipt.get('calls') != calls):
        raise ValueError('binding receipt disagrees with complete process records')
    return dict(status='PASS', checks=checks, observations=len(observations),
                api_count=len(calls), actual_unloads=1)


def picture_rgb(entry, step, case, role):
    """Check the two historical background exceptions at the fixture boundary."""
    picture = entry['picture_rect']
    if picture is None:
        if any(key in entry for key in ('rect', 'rgb', 'pending_background_rgb')):
            raise ValueError('unexpected RGB without picture geometry: ' + step)
        return None
    if 'rect' not in entry or 'rgb' not in entry or entry['rect'] != picture:
        raise ValueError('complete picture RGB and full rectangle required: ' + step)
    left, top, right, bottom = picture
    original = zlib.decompress(base64.b64decode(entry['rgb'], validate=True))
    if len(original) != (right-left)*(bottom-top)*3:
        raise ValueError('full picture RGB length differs: ' + step)
    pending = entry.get('pending_background_rgb')
    if pending is None:
        return original
    count = {'default-gdi': 761, 'default-wic': 24}.get(case)
    if count is None or step != 'default-inserted' or picture != [57, 58, 127, 123]:
        raise ValueError('pending background outside the two accepted default cases: ' + step)
    baseline = zlib.decompress(base64.b64decode(pending, validate=True))
    if len(baseline) != len(original):
        raise ValueError('pending background RGB length differs: ' + step)
    changed = 0
    for offset in range(0, len(original), 3):
        before, after = original[offset:offset+3], baseline[offset:offset+3]
        if before == after:
            continue
        x, y = left + (offset//3) % (right-left), top + (offset//3) // (right-left)
        if not (57 <= x < 97 and 103 <= y < 123) or len(set(before)) != 1 or len(set(after)) != 1:
            raise ValueError('pending background changes image pixels or extends outside its accepted region: ' + step)
        changed += 1
    if changed != count or entry.get('pending_background_pixels') != count:
        raise ValueError('pending background difference count changed: ' + step)
    return baseline if role == 'rebuilt' else original


def verify_captures(directory, expected, role='rebuilt', case=None):
    if role not in ('original', 'rebuilt'):
        raise ValueError('unknown binding capture role')
    steps = {key.rsplit('.', 1)[0] for key in expected['observations'] if key.endswith('.instance')}
    rasters = expected.get('image_rasters', {})
    if not steps or set(rasters) != steps:
        raise ValueError('complete template raster evidence required')
    for step in sorted(steps):
        path = directory / (step + '.bmp')
        width, height, pixels = read_bmp(path)
        entry = rasters[step]
        if 'picture_rect' not in entry:
            raise ValueError('explicit full picture geometry required: ' + step)
        picture = entry['picture_rect']
        expected_rgb = picture_rgb(entry, step, case, role)
        left, top, right, bottom = entry['sample']
        sample = [pixels[y*width+x] for y in range(max(0,top),min(height,bottom))
                  for x in range(max(0,left),min(width,right))]
        counts = [sample.count(color) for color in (0xe5312d, 0x2867e3, 0x1fb870)]
        if counts != entry['counts']:
            raise ValueError('complete image color counts differ: ' + step)
        if picture is not None:
            left, top, right, bottom = entry['rect']
            if not 0 <= left < right <= width or not 0 <= top < bottom <= height:
                raise ValueError('full picture rectangle outside capture: ' + step)
            rgb = b''.join(pixels[y*width+x].to_bytes(3, 'big') for y in range(top,bottom) for x in range(left,right))
            if rgb != expected_rgb:
                raise ValueError('complete picture RGB differs: ' + step)
    return len(steps)


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--probe', type=Path, required=True)
    parser.add_argument('--original-dll', type=Path, required=True)
    parser.add_argument('--rebuilt-dll', type=Path, required=True)
    parser.add_argument('--expected', type=Path, required=True)
    parser.add_argument('--evidence-dir', type=Path, required=True)
    args = parser.parse_args()
    evidence = args.evidence_dir.resolve()
    evidence.mkdir(parents=True, exist_ok=True)
    records = []
    try:
        cases = json.loads(args.expected.read_text(encoding='utf-8'))['cases']
        if set(cases) != {'gdi', 'wic', 'default-gdi', 'default-wic'}:
            raise ValueError('all four custom/default GDI/WIC template cases required')
        for mode, expected in cases.items():
            for role, dll in (('original', args.original_dll), ('rebuilt', args.rebuilt_dll)):
                directory = evidence / (role + '-' + mode)
                directory.mkdir(exist_ok=False)
                command = [str(args.probe.resolve()), str(dll.resolve()), str(directory), mode]
                process = subprocess.run(command, capture_output=True, timeout=90)
                (directory / 'stdout.log').write_bytes(process.stdout)
                (directory / 'stderr.log').write_bytes(process.stderr)
                record = dict(role=role, case=mode, command=command, exit_code=process.returncode)
                records.append(record)
                receipt = json.loads((directory / 'receipt.json').read_text(encoding='utf-8'))
                record['validation'] = validate(process.stdout.decode('utf-8-sig'), process.stderr.decode('utf-8-sig'),
                                                process.returncode, expected, receipt, role)
                record['captures'] = verify_captures(directory, expected, role, mode)
        status, error = 'PASS', None
    except (OSError, ValueError, KeyError, subprocess.TimeoutExpired) as exc:
        status, error = 'FAIL', str(exc)
    (evidence / 'receipt.json').write_text(json.dumps(dict(status=status, error=error, records=records),
                                                    ensure_ascii=False, indent=2) + '\n', encoding='utf-8')
    print(json.dumps(dict(status=status, error=error, processes=len(records)), ensure_ascii=False))
    return int(status != 'PASS')


if __name__ == '__main__':
    raise SystemExit(main())
