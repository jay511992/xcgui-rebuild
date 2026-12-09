"""Exact ExtractIcon source/frame, native lifetime and fixed full-client RGB acceptance."""
import argparse
import base64
import json
from pathlib import Path
import re
import subprocess
import zlib

from compare_image_center import ORIGINAL_SHA256, read_bmp
from compare_image_draw_modes import comparison_mask

ORDINALS = dict(XImgSrc_LoadFromExtractIcon=1000, XImage_LoadFromExtractIcon=959)
SUITES = ('contract','window','clip')
INPUTS = ('group-first','group-second','mask-only','zero-alpha','groups-exe','groups-dll')


def stages(suite):
    if suite == 'contract': return set()
    if suite == 'clip':
        return {f'{entry}-group-first-clip-{dpi}' for entry in ('source','frame') for dpi in (96,144)}
    if suite == 'window':
        return {f'{entry}-{image}-{dpi}' for entry in ('source','frame') for image in INPUTS for dpi in (96,144)} | {
            f'{entry}-group-first-{action}-{dpi}' for entry in ('source','frame') for action in ('refresh','replace') for dpi in (96,144)}
    raise ValueError('unknown suite')


def expected_case(fixture, backend, suite):
    if (fixture.get('schema') != 1 or fixture.get('original_sha256') != ORIGINAL_SHA256 or
            fixture.get('ordinals') != ORDINALS or set(fixture.get('cases',{})) != {'gdi','wic'}):
        raise ValueError('complete fixed-original two-backend fixture required')
    if backend not in ('gdi','wic') or suite not in SUITES:
        raise ValueError('unknown backend/suite')
    for cases in fixture['cases'].values():
        if set(cases) != set(SUITES): raise ValueError('complete original suite inventory required')
    case = fixture['cases'][backend][suite]
    if set(case['screenshots']) != stages(suite) or type(case['checks']) is not int or case['checks'] <= 0:
        raise ValueError('complete immutable scenario inventory and positive checks required')
    return case


def validate(stdout, stderr, returncode, fixture, receipt, backend, suite, role='rebuilt'):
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
        else: raise ValueError('unknown/failure output: '+line[:120])
    verdict = f'RESULT=PASS|checks={case["checks"]}|failures=0'
    if not lines or lines[-1] != verdict or verdicts != [verdict]:
        raise ValueError('exact final check count/PASS required')
    if ordinals != [f'ORDINAL|{name}|{ordinal}' for name,ordinal in ORDINALS.items()] or roles != ['ROLE|'+role]:
        raise ValueError('wrong/duplicate/missing ordinal or role')
    if pins != ([f'ORIGINAL_LOAD|sha256={ORIGINAL_SHA256}'] if role == 'original' else []):
        raise ValueError('original gate/isolation mismatch')
    if unloads != ['UNLOAD|'+('0' if role == 'linked' else '1')]:
        raise ValueError('actual dynamic unload required')
    if not set(ORDINALS) <= calls.keys() or calls != case['calls']:
        raise ValueError('missing/mismatched positive calls')
    if observations.keys() != case['observations'].keys():
        raise ValueError('incomplete or extra state observations')
    mismatches = [k for k,v in case['observations'].items() if observations[k] != v]
    if mismatches:
        raise ValueError('state/geometry/native/ownership mismatch: '+', '.join(mismatches[:12]))
    if {k.removesuffix('.sample') for k in observations if k.endswith('.sample')} != stages(suite):
        raise ValueError('complete scenario geometry required')
    if suite == 'clip' and calls.get('XEle_SetRect') != 2:
        raise ValueError('real parent resize at both DPIs required')
    if observations.get('cleanup.handles-delta') != '0' or any(
            v != '1' for k,v in observations.items() if k.endswith(('.native-unchanged','.file-deleted'))):
        raise ValueError('file/native/handle recovery contract violated')
    if backend == 'wic' and any(observations.get(f'cleanup.{entry}.wic-{suffix}') != value
            for entry in ('source','frame') for suffix,value in (('readable','1'),('release','0'))):
        raise ValueError('both retained WIC lifetimes required')
    if (receipt.get('status') != 'PASS' or receipt.get('role') != role or receipt.get('backend') != backend or
            type(receipt.get('checks')) is not int or receipt['checks'] != case['checks'] or receipt.get('failures') != 0 or
            receipt.get('unloaded') is not (role != 'linked') or receipt.get('observations') != observations or receipt.get('calls') != calls):
        raise ValueError('receipt disagrees with exact process record')
    return dict(checks=case['checks'],calls=len(calls),observations=len(observations),actual_unloads=int(role != 'linked'))


def verify_capture(path, case, receipt, name):
    width,height,actual = read_bmp(path)
    screen = case['screenshots'][name]
    raw = zlib.decompress(base64.b64decode(screen['rgb'],validate=True))
    if (width,height) != (screen['width'],screen['height']) or len(raw) != width*height*3:
        raise ValueError('complete original client RGB required')
    for suffix in ('.sample','.list-rect','.root-rect','.picture-rect','.dpi','.scroll'):
        if receipt['observations'].get(name+suffix) != case['observations'].get(name+suffix):
            raise ValueError('frozen geometry differs: '+name+suffix)
    wanted = [int.from_bytes(raw[i:i+3],'big') for i in range(0,len(raw),3)]
    mask,exclusions = comparison_mask(width,height,case['observations'],name)
    differences = sum(a != e for a,e,include in zip(actual,wanted,mask) if include)
    if differences: raise ValueError(f'complete image/overflow RGB differs: {name}: {differences} pixels in fixed client mask')
    return dict(stage=name,rectangle=[0,0,width,height],exclusions=exclusions,
                picture_preserved=True,pixels=sum(mask),differences=0)


def verify_captures(directory, fixture, receipt, backend, suite):
    case = expected_case(fixture,backend,suite)
    if {p.stem for p in directory.glob('*.bmp')} != stages(suite):
        raise ValueError('missing or extra BMP')
    rows = [verify_capture(directory/(name+'.bmp'),case,receipt,name) for name in sorted(stages(suite))]
    return dict(captures=len(rows),compared_rgb_pixels=sum(row['pixels'] for row in rows),comparisons=rows)


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    for name in ('probe','dll','expected','fixtures','modules','evidence-dir'):
        parser.add_argument('--'+name,type=Path,required=True)
    parser.add_argument('--backend',choices=('gdi','wic'),required=True)
    parser.add_argument('--suite',choices=SUITES,required=True)
    parser.add_argument('--role',choices=('rebuilt','linked'),default='rebuilt')
    args = parser.parse_args()
    directory = args.evidence_dir.resolve(); directory.mkdir(parents=True,exist_ok=True)
    command = [str(args.probe.resolve()),str(args.dll.resolve()),str(directory),args.backend,
               str(args.fixtures.resolve()),str(args.modules.resolve()),args.suite]
    result = dict(status='FAIL',command=command,backend=args.backend,suite=args.suite,role=args.role)
    try:
        process = subprocess.run(command,cwd=args.probe.resolve().parent,capture_output=True,timeout=120)
        (directory/'stdout.log').write_bytes(process.stdout); (directory/'stderr.log').write_bytes(process.stderr)
        result['returncode'] = process.returncode
        fixture = json.loads(args.expected.read_text(encoding='utf-8'))
        receipt = json.loads((directory/'receipt.json').read_text(encoding='utf-8'))
        result.update(validate(process.stdout.decode('utf-8-sig'),process.stderr.decode('utf-8-sig'),
                               process.returncode,fixture,receipt,args.backend,args.suite,args.role))
        result.update(verify_captures(directory,fixture,receipt,args.backend,args.suite))
        result['status'] = 'PASS'
    except (ValueError,OSError,KeyError,subprocess.TimeoutExpired) as error:
        result['error'] = str(error)
    (directory/'validation.json').write_text(json.dumps(result,ensure_ascii=False,indent=2)+'\n',encoding='utf-8')
    print(json.dumps({k:v for k,v in result.items() if k != 'comparisons'},ensure_ascii=False))
    return int(result['status'] != 'PASS')


if __name__ == '__main__': raise SystemExit(main())
