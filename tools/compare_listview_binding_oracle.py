"""Validate complete, isolated ListView binding runs against retained original records."""
import argparse
import json
from pathlib import Path
import re


def validate(stdout, stderr, returncode, fixture):
    if returncode or stderr.strip():
        raise ValueError('probe process failed')
    lines = stdout.splitlines()
    if not fixture.get('records') or not fixture.get('calls') or not fixture.get('ordinals'):
        raise ValueError('empty fixture')
    if not lines or lines[0] != 'LOADED|candidate':
        raise ValueError('candidate isolation record required')
    results = [line for line in lines if line.startswith('RESULT=')]
    if len(results) != 1 or results[0] != lines[-1] or not re.fullmatch(r'RESULT=PASS checks=[1-9][0-9]*', results[0]):
        raise ValueError('one final positive-check verdict required')
    if [line for line in lines if line.startswith('UNLOADED|')] != ['UNLOADED|1']:
        raise ValueError('actual unload required')
    if [line for line in lines if line.startswith('ORD|')] != fixture['ordinals']:
        raise ValueError('exact unique ordinal records required')
    if [line for line in lines if line.startswith(('OBS|','EVENT|'))] != fixture['records']:
        raise ValueError('missing, changed or reordered original observation/event')
    calls = {}
    for line in lines:
        if line.startswith('CALL|'):
            match = re.fullmatch(r'CALL\|([A-Za-z0-9_]+)\|([1-9][0-9]*)',line)
            if not match:
                raise ValueError('CALL must be positive integer')
            name,count=match.groups()
            if name not in fixture['calls'] or name in calls:
                raise ValueError('unknown or duplicate CALL')
            calls[name]=int(count)
        elif not line.startswith(('LOADED|','ORD|','OBS|','EVENT|','STAGE|','UNLOADED|','RESULT=')):
            raise ValueError('unknown output')
    if set(calls) != set(fixture['calls']):
        raise ValueError('missing actual invocation')
    if lines.count('LOADED|candidate') != 1 or 'OBS|cleanup-delta=0' not in lines:
        raise ValueError('isolation or cleanup evidence missing')
    return dict(checks=int(results[0].split('=')[-1]),records=len(fixture['records']),
                calls=calls,actual_unloads=1,source=fixture['source'])


def main():
    parser=argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--fixture',type=Path,required=True)
    parser.add_argument('--case',required=True)
    parser.add_argument('--evidence',type=Path,required=True)
    args=parser.parse_args()
    try:
        fixture=json.loads(args.fixture.read_text(encoding='utf-8'))['cases'][args.case]
        process=json.loads((args.evidence/'process.json').read_text(encoding='utf-8'))
        result=validate((args.evidence/'stdout.log').read_text(encoding='utf-8-sig'),
                        (args.evidence/'stderr.log').read_text(encoding='utf-8-sig'),process['exit_code'],fixture)
        report=dict(status='PASS',**result)
    except (OSError,ValueError,KeyError) as error:
        report=dict(status='FAIL',error=str(error))
    (args.evidence/'comparison.json').write_text(json.dumps(report,indent=2),encoding='utf-8')
    print(json.dumps(report))
    return report['status']!='PASS'


if __name__=='__main__':
    raise SystemExit(main())
