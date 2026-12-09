"""Exact scale/split state, full native data, ABI, lifetime and fixed-client RGB."""
import argparse
import base64
import json
from pathlib import Path
import re
import subprocess
import zlib

from compare_image_center import ORIGINAL_SHA256, read_bmp
from compare_image_draw_modes import comparison_mask

ORDINALS = dict(XImage_SetScaleSize=984, XImage_SetSplitEqual=985)


def scene_names():
    result = []
    for mode in range(6):
        result += [f'control-m{mode}-v{v}' for v in range(5)]
        result += [f'slice-{f}-m{mode}-i{i}' for i in range(3) for f in (0, 1)]
        result += [f'mixed-m{mode}-d{d}-o{o}-v{v}' for d in (96, 144) for o in (16, 17) for v in range(4)]
    result += [name+'-border' for name in result if re.search(r'-m5(?:-|$)', name)]
    for mode in range(6):
        result += [f'zero-m{mode}']
        result += [f'scale-small-m{mode}-i{i}' for i in range(-1, 3)]
        result += [f'recompute-m{mode}-d{d}-o{o}' for d in (96, 144) for o in (16, 17)]
    result += [f'visible-tile-d{d}-o{o}-{kind}' for d in (96, 144) for o in (16, 17) for kind in ('full', 'clip')]
    result += [f'recompute-m5-d{d}-o{o}-border' for d in (96, 144) for o in (16, 17)]
    return result


SCENES = scene_names()
SUITES = ['state', 'empty', *SCENES]
GROUPS = {'state': ['state', 'empty'], **{
    f'mode{mode}': [s for s in SCENES if re.search(rf'-m{mode}(?:-|$)', s) or
                   (mode == 3 and s.startswith('visible-tile-'))] for mode in range(6)}}


def stages(suite):
    if suite in ('state', 'empty'):
        return []
    if suite.startswith('recompute-'):
        return [suite+suffix for suffix in ('', '-frame-modify', '-frame-modify-peer', '-source-modify', '-source-modify-peer')]
    if suite.startswith('mixed-') and re.search(r'-v3(?:-border)?$', suite):
        return [suite+suffix for suffix in ('', '-refresh', '-modify', '-peer')]
    return [suite]


def expected_case(fixture, backend, suite):
    if (fixture.get('schema') != 1 or fixture.get('original_sha256') != ORIGINAL_SHA256 or
            fixture.get('ordinals') != ORDINALS or set(fixture.get('cases', {})) != {'gdi', 'wic'}):
        raise ValueError('fixed-original two-backend fixture required')
    if backend not in ('gdi', 'wic') or suite not in SUITES:
        raise ValueError('unknown backend or suite')
    if any(set(fixture['cases'][b]) != set(SUITES) for b in ('gdi', 'wic')):
        raise ValueError('complete immutable case inventory required')
    case = fixture['cases'][backend][suite]
    if set(case['screenshots']) != set(stages(suite)):
        raise ValueError('complete immutable capture inventory required')
    return case


def validate(stdout, stderr, returncode, fixture, receipt, backend, suite, role='rebuilt'):
    case = expected_case(fixture, backend, suite)
    if returncode or stderr.strip() or role not in ('rebuilt', 'linked', 'original'):
        raise ValueError('failed process or invalid role')
    observations, calls = {}, {}
    ordinals, roles, pins, unloads, verdicts = [], [], [], [], []
    lines = stdout.splitlines()
    for line in lines:
        if line.startswith('OBS|'):
            _, key, value = line.split('|', 2)
            if not key or key in observations:
                raise ValueError('duplicate or empty observation')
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
        else: raise ValueError('unknown/failure output: '+line[:120])
    verdict = f'RESULT=PASS|checks={case["checks"]}|failures=0'
    if not lines or lines[-1] != verdict or verdicts != [verdict]:
        raise ValueError('exact final check count/PASS required')
    if ordinals != [f'ORDINAL|{name}|{ordinal}' for name, ordinal in ORDINALS.items()] or roles != ['ROLE|'+role]:
        raise ValueError('wrong/missing/duplicate original ordinals or role')
    if pins != ([f'ORIGINAL_LOAD|sha256={ORIGINAL_SHA256}'] if role == 'original' else []):
        raise ValueError('original gate/isolation mismatch')
    if unloads != ['UNLOAD|'+('0' if role == 'linked' else '1')]:
        raise ValueError('actual dynamic unload required')
    # A default/no-split control intentionally does not call SplitEqual.
    required = {'XImage_SetScaleSize', 'XImage_GetWidth', 'XImage_GetHeight'}
    if suite == 'state' or not re.fullmatch(r'control-m[0-5]-v0(?:-border)?|scale-small-m[0-5]-i-1', suite):
        required.add('XImage_SetSplitEqual')
    if not required <= calls.keys() or calls != case['calls']:
        raise ValueError('missing/mismatched positive calls')
    if observations != case['observations']:
        different = sorted(k for k in set(observations) | set(case['observations'])
                           if observations.get(k) != case['observations'].get(k))
        raise ValueError('exact state/native/geometry/ownership mismatch: '+', '.join(different[:8]))
    if observations.get('cleanup.registry-delta') != '0':
        raise ValueError('source/frame/window registry not recovered')
    if (receipt.get('status') != 'PASS' or receipt.get('role') != role or receipt.get('backend') != backend or
            receipt.get('suite') != (suite if suite in ('state', 'empty') else 'render') or
            type(receipt.get('checks')) is not int or receipt['checks'] != case['checks'] or
            receipt.get('failures') != 0 or receipt.get('unloaded') is not (role != 'linked') or
            receipt.get('observations') != observations or receipt.get('calls') != calls):
        raise ValueError('receipt disagrees with exact process record')
    return dict(checks=case['checks'], calls=len(calls), observations=len(observations), actual_unloads=int(role != 'linked'))


def complete_geometry(observations, stage):
    values = dict(observations)
    l = list(map(int, values[stage+'.list-rect'].split(',')))
    r = list(map(int, values[stage+'.root-rect'].split(',')))
    p = list(map(int, values[stage+'.picture-rect'].split(',')))
    dpi = int(values[stage+'.dpi'])
    if len(l) != 4 or len(r) != 4 or len(p) != 4 or p[2]-p[0] != 64 or p[3]-p[1] != 48 or dpi not in (96, 144):
        raise ValueError('complete 64x48 picture and established DPI required')
    sample = [l[0]+r[0]+p[0], l[1]+r[1]+p[1], l[0]+r[0]+p[2], l[1]+r[1]+p[3]]
    values[stage+'.sample'] = ','.join(str((x*dpi+48)//96) for x in sample)
    return values


def verify_captures(directory, fixture, receipt, backend, suite):
    case = expected_case(fixture, backend, suite)
    if {p.stem for p in directory.glob('*.bmp')} != set(stages(suite)):
        raise ValueError('missing or extra complete BMP')
    rows = []
    for stage in stages(suite):
        width, height, actual = read_bmp(directory/(stage+'.bmp'))
        screen = case['screenshots'][stage]
        raw = zlib.decompress(base64.b64decode(screen['rgb'], validate=True))
        if (width, height) != (screen['width'], screen['height']) or len(raw) != width*height*3:
            raise ValueError('complete original client RGB required')
        for suffix in ('.list-rect', '.root-rect', '.picture-rect', '.client-rect', '.dpi', '.scroll'):
            if receipt['observations'].get(stage+suffix) != case['observations'].get(stage+suffix):
                raise ValueError('frozen geometry differs: '+stage+suffix)
        # Same fixed UI exclusions as accepted six-mode fixtures. Full picture
        # is re-included, including scrollbar overlap; no color-selected region.
        geometry = complete_geometry(case['observations'], stage)
        mask, exclusions = comparison_mask(width, height, geometry, stage)
        wanted = [int.from_bytes(raw[i:i+3], 'big') for i in range(0, len(raw), 3)]
        differences = sum(a != b for a, b, include in zip(actual, wanted, mask) if include)
        if differences:
            raise ValueError(f'complete image/overflow RGB differs: {stage}: {differences} pixels')
        rows.append(dict(stage=stage, rectangle=[0, 0, width, height], exclusions=exclusions,
                         picture_preserved=True, pixels=sum(mask), differences=0))
    return dict(captures=len(rows), compared_rgb_pixels=sum(r['pixels'] for r in rows), comparisons=rows)


def run_case(probe, dll, fixtures, evidence, fixture, backend, suite, role='rebuilt'):
    evidence.mkdir(parents=True, exist_ok=True)
    index = 1
    while (evidence/f'run-{index}').exists(): index += 1
    directory = evidence/f'run-{index}'
    command = [str(probe.resolve()), str(dll.resolve()), str(directory), backend,
               str(fixtures.resolve()), suite if suite in ('state', 'empty') else 'render']
    if suite not in ('state', 'empty'): command.append(suite)
    result = dict(status='FAIL', command=command, directory=str(directory), backend=backend, suite=suite, role=role)
    try:
        process = subprocess.run(command, cwd=probe.resolve().parent, capture_output=True, timeout=60)
        directory.mkdir(exist_ok=True)
        (directory/'stdout.log').write_bytes(process.stdout); (directory/'stderr.log').write_bytes(process.stderr)
        result['returncode'] = process.returncode
        receipt = json.loads((directory/'receipt.json').read_text(encoding='utf-8'))
        result.update(validate(process.stdout.decode('utf-8-sig'), process.stderr.decode('utf-8-sig'),
                               process.returncode, fixture, receipt, backend, suite, role))
        result.update(verify_captures(directory, fixture, receipt, backend, suite))
        result['status'] = 'PASS'
    except (ValueError, OSError, KeyError, subprocess.TimeoutExpired) as error:
        result['error'] = str(error)
    directory.mkdir(exist_ok=True)
    (directory/'validation.json').write_text(json.dumps(result, ensure_ascii=False, indent=2)+'\n', encoding='utf-8')
    return result


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    for name in ('probe', 'dll', 'expected', 'fixtures', 'evidence-dir'):
        parser.add_argument('--'+name, type=Path, required=True)
    parser.add_argument('--backend', choices=('gdi', 'wic'), required=True)
    selection = parser.add_mutually_exclusive_group(required=True)
    selection.add_argument('--suite', choices=SUITES)
    selection.add_argument('--group', choices=GROUPS)
    parser.add_argument('--role', choices=('rebuilt', 'linked'), default='rebuilt')
    args = parser.parse_args()
    evidence = args.evidence_dir.resolve(); evidence.mkdir(parents=True, exist_ok=True)
    fixture = json.loads(args.expected.read_text(encoding='utf-8'))
    rows = []
    for suite in GROUPS[args.group] if args.group else [args.suite]:
        result = run_case(args.probe, args.dll, args.fixtures, evidence/suite, fixture, args.backend, suite, args.role)
        rows.append(result)
        if result['status'] != 'PASS': break
    summary = dict(status='PASS' if all(r['status']=='PASS' for r in rows) else 'FAIL', rows=rows,
        case_processes=len(rows), captures=sum(r.get('captures',0) for r in rows),
        compared_rgb_pixels=sum(r.get('compared_rgb_pixels',0) for r in rows),
        actual_dynamic_unloads=sum(r.get('actual_unloads',0) for r in rows))
    (evidence/'summary.json').write_text(json.dumps(summary,ensure_ascii=False,indent=2)+'\n',encoding='utf-8')
    print(json.dumps({k:v for k,v in summary.items() if k!='rows'},ensure_ascii=False))
    if summary['status'] != 'PASS': print(rows[-1].get('error'))
    return int(summary['status'] != 'PASS')


if __name__ == '__main__': raise SystemExit(main())
