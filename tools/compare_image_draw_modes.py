"""Strict six-mode state/ordinal/lifetime validation and zero-tolerance native RGB."""
import argparse
import base64
import json
import math
from pathlib import Path
import re
import subprocess
import zlib

from compare_image_center import ORIGINAL_SHA256, read_bmp, raster

ORDINALS = dict(XImage_SetDrawType=981, XImage_GetDrawType=943, XImage_IsStretch=953,
               XImage_IsAdaptive=951, XImage_IsTile=954, XImage_SetDrawTypeAdaptive=982)
LEGACY = {'default', 'center-off', 'center-raw2', 'stretch', 'tile', 'fixed-ratio-small',
          'border-unconfigured', 'adaptive', 'adaptive-asymmetric', 'adaptive-border', 'adaptive-zero',
          'dpi144-stretch', 'dpi144-tile', 'dpi144-adaptive', 'large-fixed-ratio', 'large-fixed-ratio-center-off'}
SUPPLEMENT = ({f'{prefix}{dpi}' for prefix in ('negative', 'mixed', 'oversized-left', 'oversized-right',
                 'source-edge', 'asymmetric', 'small-adaptive', 'small-border') for dpi in (96,144)} |
              {f'{prefix}{dpi}-{mode}' for prefix in ('alpha','clip') for dpi in (96,144) for mode in range(6)} |
              {'rejected-border','border144','large-ratio144','refresh-tile','reuse-adaptive','reuse-return','rebound-ratio'})
GEOMETRY = {f'{prefix}{dpi}-{mode}' for prefix in ('tiny','odd') for dpi in (96,144) for mode in range(6)}
ORIGIN = {f'odd-origin144-{mode}' for mode in (1,2,3,4)}
ORIGIN_CONTROLS = {f'odd-origin96-{mode}' for mode in (1,2,3,4,5)} | {'odd-origin144-5'}
STAGES = dict(legacy=LEGACY, supplement=SUPPLEMENT, geometry=GEOMETRY,
              origin=ORIGIN, **{'origin-controls': ORIGIN_CONTROLS})


def expected_case(fixture, backend, suite):
    if (fixture.get('schema') != 1 or fixture.get('original_sha256') != ORIGINAL_SHA256 or
            fixture.get('ordinals') != ORDINALS or set(fixture.get('cases', {})) != {'gdi','wic'}):
        raise ValueError('complete fixed-original two-backend fixture required')
    if backend not in ('gdi','wic') or suite not in STAGES:
        raise ValueError('unknown backend/suite')
    case = fixture['cases'][backend][suite]
    if set(case['screenshots']) != STAGES[suite]:
        raise ValueError('complete immutable scenario inventory required')
    return case


def validate(stdout, stderr, returncode, fixture, receipt, backend, suite, role='rebuilt'):
    case = expected_case(fixture, backend, suite)
    if returncode or stderr.strip() or role not in ('rebuilt','linked','original'):
        raise ValueError('failed process or invalid role')
    observations, calls, ordinals, roles, pins, unloads, verdicts = {}, {}, [], [], [], [], []
    lines = stdout.splitlines()
    for line in lines:
        if line.startswith('OBS|'):
            _, key, value = line.split('|', 2)
            if not key or key in observations:
                raise ValueError('duplicate/malformed observation')
            observations[key] = value
        elif line.startswith('CALL|'):
            match = re.fullmatch(r'CALL\|([A-Za-z0-9_]+)\|([1-9][0-9]*)', line)
            if not match or match[1] in calls:
                raise ValueError('duplicate/zero/malformed call')
            calls[match[1]] = int(match[2])
        elif line.startswith('ORDINAL|'): ordinals.append(line)
        elif line.startswith('ROLE|'): roles.append(line)
        elif line.startswith('ORIGINAL_LOAD|'): pins.append(line)
        elif line.startswith('UNLOAD|'): unloads.append(line)
        elif line.startswith('RESULT='): verdicts.append(line)
        else: raise ValueError('unknown/failure output: ' + line[:120])
    verdict = f'RESULT=PASS|checks={case["checks"]}|failures=0'
    if not lines or lines[-1] != verdict or verdicts != [verdict]:
        raise ValueError('exact final check count/PASS required')
    if ordinals != [f'ORDINAL|{name}|{ordinal}' for name,ordinal in ORDINALS.items()] or roles != ['ROLE|' + role]:
        raise ValueError('wrong/duplicate/missing ordinal or role')
    if pins != ([f'ORIGINAL_LOAD|sha256={ORIGINAL_SHA256}'] if role == 'original' else []):
        raise ValueError('original gate/isolation mismatch')
    if unloads != ['UNLOAD|' + ('0' if role == 'linked' else '1')]:
        raise ValueError('actual dynamic unload required')
    if not set(ORDINALS) <= calls.keys() or (case['calls'] is not None and calls != case['calls']):
        raise ValueError('missing/mismatched positive calls')
    expected = case['observations']
    mismatches = [k for k,v in expected.items() if observations.get(k) != v]
    if suite != 'legacy' and set(observations) != set(expected):
        raise ValueError('incomplete or extra state observations')
    if mismatches:
        raise ValueError('state/geometry/native/ownership mismatch: ' + ', '.join(mismatches[:12]))
    if {k.removesuffix('.sample') for k in observations if k.endswith('.sample')} != STAGES[suite]:
        raise ValueError('complete scenario geometry required')
    if observations.get('cleanup.handles-delta') != '0' or any(
            value != '1' for key,value in observations.items() if key.endswith('.native-unchanged')):
        raise ValueError('source/handle recovery contract violated')
    if backend == 'wic' and (observations.get('cleanup.wic-readable') != '1' or observations.get('cleanup.wic-release') != '0'):
        raise ValueError('retained native WIC lifetime required')
    if (receipt.get('status') != 'PASS' or receipt.get('role') != role or receipt.get('backend') != backend or
            type(receipt.get('checks')) is not int or receipt['checks'] != case['checks'] or receipt.get('failures') != 0 or
            receipt.get('unloaded') is not (role != 'linked') or receipt.get('observations') != observations or receipt.get('calls') != calls):
        raise ValueError('receipt disagrees with exact process record')
    return dict(checks=case['checks'], calls=len(calls), observations=len(observations), actual_unloads=int(role != 'linked'))


def comparison_mask(width, height, observations, stage):
    # Compare the complete client, independent of BOTH rasters' colors. The
    # only exclusions are the default group header and an active scrollbar:
    # tests use one group (height 24 at y=1), 96x80 items, row/column gaps 5,
    # 1-pixel logical inset, and 12-pixel scrollbar (PaintListView). These
    # existing UI contracts have their own pending acceptance. Their fixed
    # rectangles are derived from the frozen original geometry, never RGB.
    l,t,r,b = map(int, observations[stage + '.list-rect'].split(','))
    dpi = int(observations[stage + '.dpi'])
    scroll = int(observations.get(stage + '.scroll', '0'))
    scale = dpi / 96
    items = 25 if stage in ('reuse-adaptive','reuse-return') else 1
    columns = max(1, (r-l-2+5)//101)
    total_height = 24+5+math.ceil(items/columns)*85
    scrollbar = total_height > b-t-2
    logical = [('group-header', (l+1,t+1-scroll,r-1-(12 if scrollbar else 0),t+25-scroll))]
    if scrollbar:
        logical.append(('scrollbar', (r-13,t+1,r-1,b-1)))
    mask = bytearray(b'\1') * (width*height)
    exclusions = []
    for label,rect in logical:
        # Cover fractional device edge pixels of this known UI rectangle.
        left,top = max(0,math.floor(rect[0]*scale)),max(0,math.floor(rect[1]*scale))
        right,bottom = min(width,math.ceil(rect[2]*scale)),min(height,math.ceil(rect[3]*scale))
        # The group header is itself clipped to the ListView interior.
        left=max(left,math.floor((l+1)*scale)); top=max(top,math.floor((t+1)*scale))
        right=min(right,math.ceil((r-1)*scale)); bottom=min(bottom,math.ceil((b-1)*scale))
        if left<right and top<bottom:
            for y in range(top,bottom): mask[y*width+left:y*width+right]=b'\0'*(right-left)
            exclusions.append(dict(kind=label,rectangle=[left,top,right,bottom]))
    left,top,right,bottom = map(int, observations[stage + '.sample'].split(','))
    if not (0 <= left < right <= width and 0 <= top < bottom <= height):
        raise ValueError('invalid complete picture rectangle')
    # Complete picture always takes precedence, even if it intersects chrome.
    for y in range(top,bottom): mask[y*width+left:y*width+right]=b'\1'*(right-left)
    return mask,exclusions


def verify_captures(directory, fixture, receipt, backend, suite):
    case = expected_case(fixture, backend, suite)
    if {p.stem for p in directory.glob('*.bmp')} != STAGES[suite]:
        raise ValueError('missing or extra BMP')
    rows = []
    for name in sorted(STAGES[suite]):
        raster(directory, name, receipt['observations'])  # recompute all recorded pixel metrics
        width,height,actual = read_bmp(directory / (name + '.bmp'))
        screen = case['screenshots'][name]
        raw = zlib.decompress(base64.b64decode(screen['rgb'], validate=True))
        if (width,height) != (screen['width'],screen['height']) or len(raw) != width * height * 3:
            raise ValueError('complete original client RGB required')
        wanted = [int.from_bytes(raw[i:i+3], 'big') for i in range(0,len(raw),3)]
        for suffix in ('.sample','.list-rect','.root-rect','.picture-rect','.dpi'):
            if receipt['observations'].get(name+suffix) != case['observations'].get(name+suffix):
                raise ValueError('frozen geometry differs: ' + name + suffix)
        mask,exclusions = comparison_mask(width,height,case['observations'],name)
        differences = sum(a != e for a,e,include in zip(actual,wanted,mask) if include)
        if differences:
            raise ValueError(f'complete image/overflow RGB differs: {name}: {differences} pixels in fixed client mask')
        rows.append(dict(stage=name, rectangle=[0,0,width,height], exclusions=exclusions,
                         picture_preserved=True, pixels=sum(mask), differences=0))
    return dict(captures=len(rows), compared_rgb_pixels=sum(r['pixels'] for r in rows), comparisons=rows)


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    for name in ('probe','dll','expected','evidence-dir'):
        parser.add_argument('--' + name, type=Path, required=True)
    parser.add_argument('--backend', choices=('gdi','wic'), required=True)
    parser.add_argument('--suite', choices=tuple(STAGES), required=True)
    parser.add_argument('--role', choices=('rebuilt','linked'), default='rebuilt')
    args = parser.parse_args()
    directory = args.evidence_dir.resolve(); directory.mkdir(parents=True,exist_ok=True)
    command = [str(args.probe.resolve()), str(args.dll.resolve()), str(directory), args.backend, args.suite]
    result = dict(status='FAIL', command=command, backend=args.backend, suite=args.suite, role=args.role)
    try:
        process = subprocess.run(command,cwd=args.probe.resolve().parent,capture_output=True,timeout=120)
        (directory/'stdout.log').write_bytes(process.stdout); (directory/'stderr.log').write_bytes(process.stderr)
        result['returncode'] = process.returncode
        fixture = json.loads(args.expected.read_text(encoding='utf-8'))
        receipt = json.loads((directory/'receipt.json').read_text(encoding='utf-8'))
        result.update(validate(process.stdout.decode('utf-8-sig'),process.stderr.decode('utf-8-sig'),process.returncode,
                               fixture,receipt,args.backend,args.suite,args.role))
        result.update(verify_captures(directory,fixture,receipt,args.backend,args.suite))
        result['status'] = 'PASS'
    except (ValueError,OSError,KeyError,subprocess.TimeoutExpired) as error:
        result['error'] = str(error)
    (directory/'validation.json').write_text(json.dumps(result,ensure_ascii=False,indent=2)+'\n',encoding='utf-8')
    print(json.dumps({k:v for k,v in result.items() if k!='comparisons'},ensure_ascii=False))
    return int(result['status'] != 'PASS')


if __name__ == '__main__':
    raise SystemExit(main())
