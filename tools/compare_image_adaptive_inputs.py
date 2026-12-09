"""Adaptive memory/resource contracts and exact native RGB against frozen originals."""
import argparse
import base64
import json
from pathlib import Path
import re
import subprocess
import zlib

from compare_image_center import ORIGINAL_SHA256, read_bmp, raster
from compare_image_draw_modes import comparison_mask

ORDINALS = dict(XImage_LoadMemoryAdaptive=964, XImage_LoadResAdaptive=967)
STAGES = {f'{source}-{margin}-{dpi}-{size}'
          for source in ('memory-png','memory-bmp','resource-png')
          for margin in ('asymmetric','zero','negative','oversized')
          for dpi in (96,144) for size in ('normal','tiny')} | {
              'memory-after-refresh','dll-resource-after-replace','bmp-after-rebind'}
CLIP_STAGES = {f'parent-clip-{source}-{dpi}' for source in ('memory','resource') for dpi in (96,144)}
SUITES = ('window','resource-unload','clip','clip-resource-unload')


def stages(suite):
    if suite not in SUITES: raise ValueError('unknown suite')
    return CLIP_STAGES if suite.startswith('clip') else STAGES


def expected_case(fixture, backend, suite='window'):
    if (fixture.get('schema') != 1 or fixture.get('original_sha256') != ORIGINAL_SHA256 or
            fixture.get('ordinals') != ORDINALS or set(fixture.get('cases',{})) != {'gdi','wic'}):
        raise ValueError('complete fixed-original two-backend fixture required')
    if backend not in ('gdi','wic'):
        raise ValueError('unknown backend')
    case = fixture['cases'][backend]
    if set(case['screenshots']) != stages(suite):
        raise ValueError('complete immutable scenario inventory required')
    return case


def validate(stdout, stderr, returncode, fixture, receipt, backend, role='rebuilt', suite='window'):
    case = expected_case(fixture,backend,suite)
    if returncode or stderr.strip() or role not in ('rebuilt','linked','original'):
        raise ValueError('failed process or invalid role')
    observations,calls = {},{}
    ordinals,roles,pins,unloads,verdicts = [],[],[],[],[]
    lines = [line for line in stdout.splitlines() if line]
    for line in lines:
        if line.startswith('OBS|'):
            _,key,value = line.split('|',2)
            if not key or key in observations: raise ValueError('duplicate/malformed observation')
            observations[key] = value
        elif line.startswith('CALL|'):
            match = re.fullmatch(r'CALL\|([A-Za-z0-9_]+)\|([1-9][0-9]*)',line)
            if not match or match[1] in calls: raise ValueError('duplicate/zero/malformed call')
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
    if ordinals != [f'ORDINAL|{name}|{ordinal}' for name,ordinal in ORDINALS.items()] or roles != ['ROLE|'+role]:
        raise ValueError('wrong/duplicate/missing ordinal or role')
    if pins != ([f'ORIGINAL_LOAD|sha256={ORIGINAL_SHA256}'] if role == 'original' else []):
        raise ValueError('original gate/isolation mismatch')
    if unloads != ['UNLOAD|' + ('0' if role == 'linked' else '1')]:
        raise ValueError('actual dynamic unload required')
    if not set(ORDINALS) <= calls.keys() or calls != case['calls']:
        raise ValueError('missing/mismatched positive calls')
    if observations.keys() != case['observations'].keys():
        raise ValueError('incomplete or extra state observations')
    mismatches = [k for k,v in case['observations'].items() if observations[k] != v]
    if mismatches:
        raise ValueError('state/geometry/native/ownership mismatch: ' + ', '.join(mismatches[:12]))
    if {k.removesuffix('.sample') for k in observations if k.endswith('.sample')} != stages(suite):
        raise ValueError('complete scenario geometry required')
    if suite.startswith('clip') and calls.get('XEle_SetRect') != 4:
        raise ValueError('both loaders must resize the real parent at both DPIs')
    if observations.get('cleanup.handles-delta') != '0' or any(
            value != '1' for key,value in observations.items() if key.endswith('.native-unchanged')):
        raise ValueError('source/handle recovery contract violated')
    if backend == 'wic' and any(observations.get(f'cleanup.{source}.wic-{suffix}') != value
            for source in ('memory','resource') for suffix,value in (('readable','1'),('release','0'))):
        raise ValueError('both retained WIC lifetimes required')
    if (receipt.get('status') != 'PASS' or receipt.get('role') != role or receipt.get('backend') != backend or
            type(receipt.get('checks')) is not int or receipt['checks'] != case['checks'] or receipt.get('failures') != 0 or
            receipt.get('unloaded') is not (role != 'linked') or receipt.get('observations') != observations or receipt.get('calls') != calls):
        raise ValueError('receipt disagrees with exact process record')
    return dict(checks=case['checks'],calls=len(calls),observations=len(observations),actual_unloads=int(role != 'linked'))


def verify_capture(path, case, receipt, name):
    raster(path.parent,name,receipt['observations'])
    width,height,actual = read_bmp(path)
    screen = case['screenshots'][name]
    raw = zlib.decompress(base64.b64decode(screen['rgb'],validate=True))
    if (width,height) != (screen['width'],screen['height']) or len(raw) != width*height*3:
        raise ValueError('complete original client RGB required')
    for suffix in ('.sample','.list-rect','.root-rect','.picture-rect','.dpi','.scroll'):
        if receipt['observations'].get(name+suffix) != case['observations'].get(name+suffix):
            raise ValueError('frozen geometry differs: ' + name + suffix)
    wanted = [int.from_bytes(raw[i:i+3],'big') for i in range(0,len(raw),3)]
    mask,exclusions = comparison_mask(width,height,case['observations'],name)
    differences = sum(a != e for a,e,include in zip(actual,wanted,mask) if include)
    if differences: raise ValueError(f'complete image/overflow RGB differs: {name}: {differences} pixels in fixed client mask')
    return dict(stage=name,rectangle=[0,0,width,height],exclusions=exclusions,
                picture_preserved=True,pixels=sum(mask),differences=0)


def verify_captures(directory, fixture, receipt, backend, suite='window'):
    case = expected_case(fixture,backend,suite)
    if {p.stem for p in directory.glob('*.bmp')} != stages(suite):
        raise ValueError('missing or extra BMP')
    rows = [verify_capture(directory/(name+'.bmp'),case,receipt,name) for name in sorted(stages(suite))]
    return dict(captures=len(rows),compared_rgb_pixels=sum(row['pixels'] for row in rows),comparisons=rows)


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    for name in ('probe','dll','expected','fixtures','resource-dll','evidence-dir'):
        parser.add_argument('--'+name,type=Path,required=True)
    parser.add_argument('--backend',choices=('gdi','wic'),required=True)
    parser.add_argument('--suite',choices=SUITES,default='window')
    parser.add_argument('--role',choices=('rebuilt','linked'),default='rebuilt')
    args = parser.parse_args()
    directory = args.evidence_dir.resolve(); directory.mkdir(parents=True,exist_ok=True)
    command = [str(args.probe.resolve()),str(args.dll.resolve()),str(directory),args.backend,
               str(args.fixtures.resolve()),str(args.resource_dll.resolve()),args.suite]
    result = dict(status='FAIL',command=command,backend=args.backend,suite=args.suite,role=args.role)
    try:
        process = subprocess.run(command,cwd=args.probe.resolve().parent,capture_output=True,timeout=120)
        (directory/'stdout.log').write_bytes(process.stdout); (directory/'stderr.log').write_bytes(process.stderr)
        result['returncode'] = process.returncode
        fixture = json.loads(args.expected.read_text(encoding='utf-8'))
        receipt = json.loads((directory/'receipt.json').read_text(encoding='utf-8'))
        result.update(validate(process.stdout.decode('utf-8-sig'),process.stderr.decode('utf-8-sig'),
                               process.returncode,fixture,receipt,args.backend,args.role,args.suite))
        result.update(verify_captures(directory,fixture,receipt,args.backend,args.suite))
        result['status'] = 'PASS'
    except (ValueError,OSError,KeyError,subprocess.TimeoutExpired) as error:
        result['error'] = str(error)
    (directory/'validation.json').write_text(json.dumps(result,ensure_ascii=False,indent=2)+'\n',encoding='utf-8')
    print(json.dumps({k:v for k,v in result.items() if k != 'comparisons'},ensure_ascii=False))
    return int(result['status'] != 'PASS')


if __name__ == '__main__': raise SystemExit(main())
