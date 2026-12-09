"""Transparent-color ABI, native ownership and the entire client RGB, without exclusions."""
import argparse
import base64
import json
import math
from pathlib import Path
import re
import subprocess
import zlib

from compare_image_center import ORIGINAL_SHA256, read_bmp

from image_transparent_color_inventory import CAPTURES, CLIP_CAPTURES, CLIP_LAYOUT

ORDINALS = dict(XImage_EnableTranColor=942, XImage_SetTranColor=986, XImage_SetTranColorEx=987)
SUITES = [f'mode{i}' for i in range(6)]


def audit_clip_guards(case):
    """Require a visible later opaque picture and real main-image clipping.

    These rectangles establish input discrimination only. RGB acceptance still
    compares the complete 360x260 client, without masks or tolerances.
    """
    observations = case['observations']
    screenshots = case['screenshots']
    rows = []
    def rect(stage, suffix):
        return list(map(int, observations[stage+suffix].split(',')))
    def pixels(stage):
        raw = zlib.decompress(base64.b64decode(screenshots[stage]['rgb'], validate=True))
        return [int.from_bytes(raw[i:i+3], 'big') for i in range(0, len(raw), 3)]
    for stage in screenshots:
        if not stage.startswith('clip-') or not stage.endswith('-cut-baseline'):
            continue
        full = stage.replace('-cut-baseline', '-full-baseline')
        filtered = stage.replace('-baseline', '-filtered')
        control = stage.replace('-baseline', '-guard-filter-positive')
        scale = int(observations[stage+'.dpi']) / 96
        l, r = rect(stage, '.list-rect'), rect(stage, '.root-rect')
        p, g = rect(stage, '.picture-rect'), rect(stage, '.neighbor-103')
        if observations.get(stage+'.clip-layout') != 'vertical;101,102,103;150,100;48,140;guard-key-columns0..2':
            raise ValueError('T1 fixed clip layout/order missing: '+stage)
        if [l[2]-l[0],l[3]-l[1]] != CLIP_LAYOUT['cut_viewport'] or [r[2]-r[0],r[3]-r[1]] != CLIP_LAYOUT['item_size']:
            raise ValueError('T1 fixed clip viewport or item size differs: '+stage)
        native = observations[stage+'.guard-native']
        values = [int(native[i:i+8],16) for i in range(0,len(native),8)]
        if len(values) != 99 or any(v >> 24 != 255 for v in values) or values.count(0xff123456) != 27:
            raise ValueError('T1 guard must be opaque with 27 exact-key pixels: '+stage)
        # Guard must be below main and wholly in the parent content viewport.
        # The fixture appends 101, 102, 103 in that paint order.
        absolute = [l[0]+r[0]+g[0], l[1]+r[1]+g[1], l[0]+r[0]+g[2], l[1]+r[1]+g[3]]
        if (g[1] < p[3] or absolute[0] <= l[0] or absolute[1] <= l[1] or
                absolute[2] >= l[2] or absolute[3] >= l[3]):
            raise ValueError('T1 cut guard not visible below main: '+stage)
        device = [math.ceil(absolute[0]*scale), math.ceil(absolute[1]*scale),
                  math.floor(absolute[2]*scale), math.floor(absolute[3]*scale)]
        a, b, wide = pixels(stage), pixels(filtered), pixels(full)
        indices = [y*360+x for y in range(device[1], device[3]) for x in range(device[0], device[2])]
        nonwhite = sum(a[i] != 0xffffff for i in indices)
        if nonwhite < 20 or len({a[i] for i in indices}) < 8:
            raise ValueError('T1 opaque guard has no distinctive visible pixels: '+stage)
        if any(a[i] != b[i] or a[i] != wide[i] for i in indices):
            raise ValueError('T1 later opaque guard changed after main filtering or clipping: '+stage)
        positive = pixels(control)
        positive_changes = sum(b[i] != positive[i] for i in indices)
        wic = observations['backend.is-d2d'] == '1'
        if (positive_changes != 0 if wic else positive_changes == 0):
            raise ValueError('T1 guard filtering positive control is not discriminating: '+stage)
        guard_indices = set(indices)
        if any(b[i] != positive[i] for i in range(len(b)) if i not in guard_indices):
            raise ValueError('T1 guard positive control changed outside guard: '+stage)
        main = [math.ceil((l[0]+r[0]+p[0])*scale), math.ceil((l[1]+r[1]+p[1])*scale),
                math.floor((l[0]+r[0]+p[2])*scale), math.floor((l[1]+r[1]+p[3])*scale)]
        witnesses = {}
        for phase in ('baseline', 'filtered'):
            cut_pixels = pixels(stage.replace('-baseline', '-'+phase))
            full_pixels = pixels(full.replace('-baseline', '-'+phase))
            removed = [(x, y) for y in range(main[1], main[3]) for x in range(main[0], main[2])
                       if x > math.ceil(l[2]*scale) and full_pixels[y*360+x] != 0xffffff
                       and cut_pixels[y*360+x] == 0xffffff]
            if not removed:
                raise ValueError('T1 main has no actual image pixels clipped: '+stage+'/'+phase)
            witnesses[phase] = dict(pixels=len(removed), first=list(removed[0]))
        rows.append(dict(stage=stage, guard_rectangle=device, visible_guard_pixels=nonwhite,
                         guard_filter_differences=0, guard_full_cut_differences=0,
                         guard_positive_changes=positive_changes,
                         guard_below_main=True, main_clip_witnesses=witnesses))
    if not rows:
        raise ValueError('T1 clip guard inventory missing')
    return rows


def stages(suite):
    if suite == 'clip':
        return CLIP_CAPTURES
    if suite not in SUITES:
        raise ValueError('unknown transparent-color mode suite')
    return CAPTURES[suite]


def expected_case(fixture, backend, suite):
    if (fixture.get('schema') != 1 or fixture.get('original_sha256') != ORIGINAL_SHA256 or
            fixture.get('ordinals') != ORDINALS or set(fixture.get('cases', {})) != {'gdi', 'wic'}):
        raise ValueError('fixed-original two-backend fixture required')
    if backend not in ('gdi', 'wic') or suite not in SUITES + ['clip']:
        raise ValueError('unknown backend or suite')
    if any(set(fixture['cases'][b]) != set(SUITES) for b in ('gdi', 'wic')):
        raise ValueError('complete immutable case inventory required')
    case = fixture['clip_cases'][backend] if suite == 'clip' else fixture['cases'][backend][suite]
    if set(case['screenshots']) != set(stages(suite)):
        raise ValueError('complete immutable capture inventory required')
    audit_clip_guards(case)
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
    required = {'XImage_EnableTranColor','XImage_SetTranColor','XImage_GetWidth','XImage_GetHeight',
        'XImage_SetScaleSize','XImage_SetRotateAngle','XC_IsEnableD2D','XWnd_Create','XWnd_Redraw',
        'XEle_SetRect','XListView_GetTemplateObject'}
    if suite != 'clip':
        required.update(('XImage_SetTranColorEx','XImage_SetSplitEqual','XImage_ModifyData','XImgSrc_ModifyData'))
    if observations.get('backend.is-d2d') != ('1' if backend == 'wic' else '0'):
        raise ValueError('actual backend differs from requested backend')
    if not required <= calls.keys() or calls != case['calls']:
        raise ValueError('missing/mismatched positive calls')
    if observations != case['observations']:
        different = sorted(k for k in set(observations) | set(case['observations'])
                           if observations.get(k) != case['observations'].get(k))
        raise ValueError('exact state/native/geometry/ownership mismatch: '+', '.join(different[:8]))
    if observations.get('cleanup.registry-delta') != '0':
        raise ValueError('source/frame/window registry not recovered')
    if (receipt.get('status') != 'PASS' or receipt.get('role') != role or receipt.get('backend') != backend or
            receipt.get('suite') != suite or
            type(receipt.get('checks')) is not int or receipt['checks'] != case['checks'] or
            receipt.get('failures') != 0 or receipt.get('unloaded') is not (role != 'linked') or
            receipt.get('observations') != observations or receipt.get('calls') != calls):
        raise ValueError('receipt disagrees with exact process record')
    return dict(checks=case['checks'], calls=len(calls), observations=len(observations), actual_unloads=int(role != 'linked'))


def verify_captures(directory, fixture, receipt, backend, suite):
    case = expected_case(fixture, backend, suite)
    if {p.stem for p in directory.glob('*.bmp')} != set(stages(suite)):
        raise ValueError('missing or extra complete BMP')
    rows = []
    for stage in stages(suite):
        width, height, actual = read_bmp(directory/(stage+'.bmp'))
        screen = case['screenshots'][stage]
        raw = zlib.decompress(base64.b64decode(screen['rgb'], validate=True))
        if (width, height) != (360, 260) or (width, height) != (screen['width'], screen['height']) or len(raw) != 360*260*3:
            raise ValueError('complete original client RGB required')
        for suffix in ('.list-rect','.root-rect','.picture-rect','.client-rect','.dpi','.scroll','.neighbor-102','.neighbor-103'):
            if receipt['observations'].get(stage+suffix) != case['observations'].get(stage+suffix):
                raise ValueError('frozen geometry differs: '+stage+suffix)
        p = list(map(int,case['observations'][stage+'.picture-rect'].split(',')))
        if p[2]-p[0] != 65 or p[3]-p[1] != 49:
            raise ValueError('complete 65x49 picture required')
        # Explicit blank group templates remove unrelated default header controls.
        # Compare EVERY client pixel: picture, parent clip,
        # both neighbors, later drawing, scrollbar and former UI exclusions.
        wanted = [int.from_bytes(raw[i:i+3], 'big') for i in range(0, len(raw), 3)]
        differences = sum(a != b for a,b in zip(actual,wanted))
        if differences:
            raise ValueError(f'complete client RGB differs: {stage}: {differences} pixels')
        rows.append(dict(stage=stage,rectangle=[0,0,width,height],exclusions=[],
                         picture_preserved=True,full_client_covered=True,native_picture_clip_retained=True,
                         pixels=width*height,differences=0))
    return dict(captures=len(rows),compared_rgb_pixels=sum(r['pixels'] for r in rows),comparisons=rows)


def run_case(probe, dll, fixtures, evidence, fixture, backend, suite, role='rebuilt'):
    evidence.mkdir(parents=True, exist_ok=True)
    index = 1
    while (evidence/f'run-{index}').exists(): index += 1
    directory = evidence/f'run-{index}'
    command = [str(probe.resolve()), str(dll.resolve()), str(directory), backend,
               str(fixtures.resolve()), suite]
    result = dict(status='FAIL', command=command, directory=str(directory), backend=backend, suite=suite, role=role)
    try:
        process = subprocess.run(command, cwd=probe.resolve().parent, capture_output=True, timeout=180)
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
    parser.add_argument('--suite', choices=SUITES + ['clip'], required=True)
    parser.add_argument('--role', choices=('rebuilt', 'linked'), default='rebuilt')
    args = parser.parse_args()
    evidence = args.evidence_dir.resolve(); evidence.mkdir(parents=True, exist_ok=True)
    fixture = json.loads(args.expected.read_text(encoding='utf-8'))
    rows = []
    for suite in [args.suite]:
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
