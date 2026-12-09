"""Strict comparison of complete records and actual API calls against pinned observations."""
from pathlib import Path
import json
import re

PIN = 'fd3e5d32244633d77342265b7e210486678219a06d3fc630049f6dab0e1f880d'

def validate(stdout, stderr, returncode, expected, role='candidate', linked=False):
    if returncode != 0 or stderr.strip():
        raise ValueError('failed process or stderr')
    lines = stdout.splitlines()
    if any(not s.startswith(('OBS|', 'CALL|', 'ORDINAL|', 'RESULT=', 'ORIGINAL_LOAD|')) for s in lines):
        raise ValueError('unknown record')
    result = [s for s in lines if s.startswith('RESULT=')]
    ending = 'linked=1' if linked else 'unloaded=1'
    if len(result) != 1 or not re.fullmatch(r'RESULT=PASS\|checks=[1-9][0-9]*\|' + ending, result[0]):
        raise ValueError('missing successful verdict / actual unload')
    loads = [s for s in lines if s.startswith('ORIGINAL_LOAD|')]
    if loads != ([f'ORIGINAL_LOAD|sha256={PIN}'] if role == 'original' else []):
        raise ValueError('original isolation mismatch')
    ordinals = [s for s in lines if s.startswith('ORDINAL|')]
    if ordinals != expected['ordinals']:
        raise ValueError('incomplete or wrong ordinals')
    obs = [s for s in lines if s.startswith('OBS|')]
    if obs != expected['observations']:
        for i, (a, b) in enumerate(zip(expected['observations'], obs)):
            if a != b:
                raise ValueError(f'observation {i}: {a!r} != {b!r}')
        raise ValueError(f'observation count {len(obs)} != {len(expected["observations"])}')
    calls = {}
    for s in lines:
        if s.startswith('CALL|'):
            match = re.fullmatch(r'CALL\|([A-Za-z0-9_]+)\|([1-9][0-9]*)', s)
            if not match:
                raise ValueError('nonpositive or malformed call')
            name, count = match.groups()
            if name in calls:
                raise ValueError('duplicate CALL')
            calls[name] = int(count)
    if calls != expected['calls']:
        raise ValueError('missing, unexpected or incorrect actual call count')
    return dict(status='PASS', observations=len(obs), api_count=len(calls), checks=int(result[0].split('|')[1].split('=')[1]))

def expected(backend, mode='ready'):
    path = Path(__file__).resolve().parents[1] / 'tests/fixtures/adapter_images_expected.json'
    return json.loads(path.read_text(encoding='utf-8'))[f'{mode}-{backend}']
