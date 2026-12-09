"""Strict W03 native-operations comparison using isolated dynamically loaded DLLs."""
from __future__ import annotations

import argparse
import json
from pathlib import Path
import re
import subprocess

ORIGINAL_SHA256 = 'fd3e5d32244633d77342265b7e210486678219a06d3fc630049f6dab0e1f880d'
ORDINALS = dict(XWnd_Center=1860, XWnd_CenterEx=1861, XWnd_AdjustInScreen=1856,
    XWnd_GetCursorPos=1896, XWnd_CloseWindow=1864, XWnd_SetMinimumSize=1950,
    XWnd_EnableLimitWindowSize=1879, XWnd_GetCursor=1895, XWnd_SetCursor=1942,
    XWnd_SetCursorSys=1943, XWnd_EnableDragFiles=1874)
CALLS = dict(XWnd_Center=14, XWnd_CenterEx=13, XWnd_AdjustInScreen=36,
    XWnd_GetCursorPos=7, XWnd_CloseWindow=4, XWnd_SetMinimumSize=22,
    XWnd_EnableLimitWindowSize=4, XWnd_GetCursor=5, XWnd_SetCursor=3,
    XWnd_SetCursorSys=1, XWnd_EnableDragFiles=6)


def expected_keys() -> list[str]:
    keys = []
    for dpi in (96,120,144,0,-96,2147483647):
        keys += [f'{name}-{dpi}' for name in ('center','center-ex','native-then-center')]
    for child in (0,1):
        keys += [f'{name}-{child}' for name in ('parent-center','parent-center-ex')]
    keys += [f'center-extreme-{n}' for n in (0,-7,2147483647,-2147483648)]
    for dpi in (96,120,144):
        keys += [f'adjust-{dpi*100+i}' for i in range(10)]
        keys += [f'adjust-cached-monitor-{dpi}']
    for dpi in (96,120,144,0,-96,2147483647,-2147483648):
        keys += [f'minmax-{dpi}-{i}' for i in range(3)]
    keys += [f'limit-{n}' for n in (0,2,-1,1)]
    keys += ['limited-max-0','setcursor-message','cursor-ownership']
    keys += [f'cursor-pos-{n}' for n in (96,120,144,0,-96,2147483647,-2147483648)]
    keys += ['drop-filter','drop'] + [f'close-{i}' for i in range(4)] + ['destroy-position','close-parent','cleanup']
    return keys


def validate_output(stdout: str, stderr: str, returncode: int, role: str) -> dict:
    if role not in ('original','rebuilt','package') or returncode or stderr.strip():
        raise ValueError(f'{role}: nonzero exit, stderr, or unknown role')
    lines = stdout.splitlines()
    if any(not line.startswith(('OBS|','ENV|','ORDINAL|','CALL|','RESULT=','ORIGINAL_LOAD|','SAFETY|')) for line in lines):
        raise ValueError('unexpected output line')
    verdict = [s for s in lines if s.startswith('RESULT=')]
    if len(verdict) != 1 or not re.fullmatch(r'RESULT=PASS checks=[1-9]\d* failures=0',verdict[0]):
        raise ValueError('missing unique successful verdict')
    observations = [s for s in lines if s.startswith('OBS|')]
    if [s.split('|')[1] for s in observations] != expected_keys():
        raise ValueError('missing/duplicate/reordered observation')
    ordinals, calls = {}, {}
    for prefix, destination in (('ORDINAL',ordinals),('CALL',calls)):
        for line in (s for s in lines if s.startswith(prefix+'|')):
            match = re.fullmatch(prefix+r'\|(XWnd_\w+)\|([1-9]\d*)',line)
            if not match or match[1] in destination:
                raise ValueError('malformed or duplicate '+prefix)
            destination[match[1]] = int(match[2])
    if ordinals != ORDINALS or calls != CALLS:
        raise ValueError('API coverage/ordinal/call count differs')
    env = [s for s in lines if s.startswith('ENV|')]
    rect = r'-?\d+,-?\d+,-?\d+,-?\d+'
    if len(env) != 2 or not re.fullmatch('ENV\\|work='+rect,env[0]) or not re.fullmatch('ENV\\|monitor='+rect+'\\|work='+rect,env[1]):
        raise ValueError('missing native monitor/workarea measurements')
    loads = [s for s in lines if s.startswith('ORIGINAL_LOAD|')]
    if role == 'original':
        if len(loads) != 1 or not loads[0].startswith(f'ORIGINAL_LOAD|sha256={ORIGINAL_SHA256}|path='):
            raise ValueError('missing pinned original load')
    elif loads:
        raise ValueError('original loaded by rebuilt consumer')
    safety=[s for s in lines if s.startswith('SAFETY|')]
    expected_safety=[] if role=='original' else ['SAFETY|invalid=null,forged,stale|noop=1|buffers=1|cursor=1']
    if safety!=expected_safety:
        raise ValueError('missing or unexpected rebuilt-only safety record')
    fixed = [
        'OBS|setcursor-message|ret=0|applied=1', 'OBS|cursor-ownership|valid=1',
        'OBS|cursor-pos-96|ret=1|point=427,311', 'OBS|cursor-pos-120|ret=1|point=358,306',
        'OBS|cursor-pos-144|ret=1|point=312,240',
        'OBS|cursor-pos-0|ret=1|point=-2147483648,-2147483648',
        'OBS|cursor-pos--96|ret=1|point=-264,458',
        'OBS|cursor-pos-2147483647|ret=1|point=81,97',
        'OBS|cursor-pos--2147483648|ret=1|point=81,97',
        'OBS|drop|received=1',
        'OBS|close-0|close=1|destroy=0|nc=0|live=1|handle=1|sync=1',
        'OBS|close-1|close=1|destroy=1|nc=1|live=0|handle=0|sync=1',
        'OBS|close-2|close=0|destroy=1|nc=1|live=0|handle=0|sync=0',
        'OBS|close-3|close=1|destroy=1|nc=1|live=0|handle=0|sync=1',
        'OBS|destroy-position|callbacks=1|live=0|handle=0',
        'OBS|close-parent|gone=1|released=1',
        'OBS|cleanup|balanced=1',
    ]
    if any(line not in observations for line in fixed):
        raise ValueError('measured scalar contract differs')
    return dict(observations=observations,environment=env,ordinals=ordinals,calls=calls,verdict=verdict[0],loads=loads)


def compare_outputs(left: dict, right: dict) -> None:
    for key in ('environment','observations','ordinals','calls'):
        if left[key] != right[key]:
            raise ValueError(f'original/rebuilt {key} differ')


def run(role: str, executable: Path, dll: Path, evidence: Path) -> dict:
    command = [str(executable.resolve()), '--original' if role=='original' else '--rebuilt', str(dll.resolve(strict=True))]
    result = subprocess.run(command,cwd=evidence,capture_output=True,timeout=30)
    stdout,stderr = (s.decode('utf-8',errors='replace') for s in (result.stdout,result.stderr))
    (evidence/f'{role}.stdout.txt').write_text(stdout,encoding='utf-8',newline='')
    (evidence/f'{role}.stderr.txt').write_text(stderr,encoding='utf-8',newline='')
    record=validate_output(stdout,stderr,result.returncode,role)
    if role=='original':
        loaded=Path(record['loads'][0].split('|path=',1)[1])
        if not loaded.is_absolute() or not loaded.samefile(dll):
            raise ValueError('oracle loaded a different original path')
    return dict(command=command,exit_code=result.returncode,**record)


def main() -> int:
    parser=argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--probe',type=Path,required=True)
    parser.add_argument('--original-dll',type=Path,required=True)
    parser.add_argument('--rebuilt-dll',type=Path,required=True)
    parser.add_argument('--package-dll',type=Path)
    parser.add_argument('--package-probe',type=Path)
    parser.add_argument('--evidence-dir',type=Path,required=True)
    args=parser.parse_args()
    evidence=args.evidence_dir.resolve(); evidence.mkdir(parents=True,exist_ok=True)
    report=dict(status='FAIL',schema='xcgui-window-ops-v1',results={},problems=[])
    try:
        results=report['results']
        results['original']=run('original',args.probe,args.original_dll,evidence)
        results['rebuilt']=run('rebuilt',args.probe,args.rebuilt_dll,evidence)
        compare_outputs(results['original'],results['rebuilt'])
        if args.package_dll:
            if not args.package_probe: raise ValueError('package DLL requires package probe')
            results['package']=run('package',args.package_probe,args.package_dll,evidence)
            compare_outputs(results['rebuilt'],results['package'])
        report.update(status='PASS',api_count=len(ORDINALS),observation_count=len(expected_keys()),package_smoke=bool(args.package_dll))
    except (OSError,ValueError,subprocess.TimeoutExpired) as error:
        report['problems'].append(str(error))
    path=evidence/'comparison.json'
    path.write_text(json.dumps(report,ensure_ascii=False,indent=2)+'\n',encoding='utf-8')
    print(f"{report['status']} window operations: {path}")
    return 0 if report['status']=='PASS' else 1


if __name__=='__main__':
    raise SystemExit(main())
