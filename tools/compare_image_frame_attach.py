"""Compare frozen original slot/ref/native observations with actual public calls."""
import argparse
from datetime import datetime, timezone
import json
from pathlib import Path
import re
import subprocess

from image_frame_attach_inventory import CASES, HANDLES, INPUTS, PHASES, REQUIRED_CALLS

ORIGINAL_SHA256 = 'fd3e5d32244633d77342265b7e210486678219a06d3fc630049f6dab0e1f880d'
HEX64 = re.compile(r'[0-9a-f]{16}\Z')


def raw_handle(value):
    if not isinstance(value, str) or not HEX64.fullmatch(value):
        raise ValueError('exact raw 64-bit hex required')
    return int(value, 16)


def handle_token(value, raw):
    if not value:
        return 'zero'
    for name in HANDLES:
        if value & 0xffffffff == raw_handle(raw['handle.' + name]) & 0xffffffff:
            return f'{name}:{value & 0xffffffff00000000:016x}'
    return f'literal:{value:016x}'


def input_value(name, raw):
    if name == 'zero': return 0
    if name == 'invalid': return 0x7fffffff
    if name.startswith('alias_'):
        return raw_handle(raw['handle.' + name[6:]]) | 0x100000000
    return raw_handle(raw['handle.' + name])


def audit(record):
    if (record.get('schema') != 1 or record.get('status') != 'PASS' or record.get('failures') != 0 or
            record.get('case') not in CASES or record.get('backend') not in ('gdi', 'wic') or
            record.get('ordinal') != 22 or type(record.get('checks')) is not int or record['checks'] <= 0):
        raise ValueError('complete successful input identity required')
    role = record.get('role')
    if role not in ('original', 'rebuilt', 'linked'):
        raise ValueError('known process role required')
    if record.get('original_gate') != (ORIGINAL_SHA256 if role == 'original' else None):
        raise ValueError('fixed original gate or rebuilt isolation required')
    if record.get('unloaded') is not (role != 'linked'):
        raise ValueError('real dynamic unload or linked mapping required')
    if record.get('fixture_runtime') != dict(premise='caller-sync-notifications-v1', startup='1', hook='1',
                                          unhook='1', shutdown='1', **{'remaining-hook-windows': '0'}):
        raise ValueError('complete caller-owned fixture runtime and symmetric cleanup required')
    calls = record.get('calls', {})
    if not REQUIRED_CALLS <= calls.keys() or any(type(n) is not int or n < 1 for n in calls.values()):
        raise ValueError('complete positive public API call inventory required')
    if calls['ImgFrame_Attach'] != 1 or calls['ImgFrame_Attach@22'] != 1:
        raise ValueError('one named attach and one ordinal clear required')
    obs, raw = record.get('observations', {}), record.get('raw', {})
    for name in HANDLES:
        if not raw_handle(raw.get('handle.' + name)):
            raise ValueError('real fixture handle required')
    if raw_handle(raw.get('clear.input')):
        raise ValueError('ordinal clear input must be null')
    old, new = INPUTS[record['case']]
    if (raw_handle(raw.get('before.slot')) != input_value(old, raw) or
            raw_handle(raw.get('main.input')) != input_value(new, raw)):
        raise ValueError('case-specific raw inputs required')
    native_ids = {}
    for phase in PHASES:
        if (raw_handle(raw.get(phase + '.guard-before')) != 0x1248ace0d159bf37 or
                raw_handle(raw.get(phase + '.guard-after')) != 0xfedcba9876543210 or obs.get(phase + '.guards') != '1,1'):
            raise ValueError('slot storage guards damaged or omitted')
        if obs.get(phase + '.slot') != handle_token(raw_handle(raw.get(phase + '.slot')), raw):
            raise ValueError('raw 64-bit slot and normalized identity disagree')
        if phase + '.slot-type' not in obs:
            raise ValueError('slot type observation required')
        for name in HANDLES:
            key = phase + '.' + name
            kind, refs = obs.get(key + '.type'), obs.get(key + '.refs')
            if kind not in ('88', '82', '-1') or refs is None:
                raise ValueError('complete frame/source type and reference observations required')
            if kind in ('88', '82'):
                if not re.fullmatch(r'-?\d+', refs): raise ValueError('live reference count required')
            elif refs != 'dead':
                raise ValueError('dead object must not be dereferenced')
        if obs[phase + '.slot-type'] == '88':
            fields = ('slot-source', 'size', 'native-id', 'native-source-identity', 'pixels')
            if any(phase + '.' + field not in obs for field in fields):
                raise ValueError('complete slot consumer/native observations required')
            if obs[phase + '.native-source-identity'] != '1':
                raise ValueError('frame and source native identity must agree')
            pixels = obs[phase + '.pixels']
            if ';size=3,2;pixels=' not in pixels or not re.search(r';pixels=[0-9a-f]{48}\Z', pixels):
                raise ValueError('all six native pixels required')
            gdi, wic = (raw_handle(raw.get(phase + '.native-' + suffix)) for suffix in ('gdi', 'wic'))
            if (gdi != 0, wic != 0) != (record['backend'] == 'gdi', record['backend'] == 'wic'):
                raise ValueError('actual native backend required')
            identity = native_ids.setdefault(gdi or wic, len(native_ids) + 1)
            if obs[phase + '.native-id'] != str(identity):
                raise ValueError('native identity must bind actual pointers across phases')
        elif phase + '.pixels' in obs:
            raise ValueError('nonframe slot must not be dereferenced')
    if obs.get('backend.is-d2d') != ('1' if record['backend'] == 'wic' else '0'):
        raise ValueError('actual backend observation required')
    if any(obs.get('cleanup.' + field + '-delta') != '0' for field in ('registry', 'gdi', 'user')):
        raise ValueError('complete registry/GDI/USER recovery required')
    if record['case'].endswith('-native'):
        if (not obs.get('external.before') or obs.get('external.before') != obs.get('external.after-frames') or
                obs.get('external.hold') != ('IWICBitmapSource::AddRef' if record['backend'] == 'wic' else 'XImgSrc_AddRef')):
            raise ValueError('external native hold and complete pixels after frame deletion required')
        if record['backend'] == 'wic' and obs.get('external.native-release') != '0':
            raise ValueError('last external WIC release required')
    return obs, raw


def validate_record(expected, actual, stdout, stderr, returncode, role):
    if returncode or stderr.strip():
        raise ValueError('failed or incomplete process')
    audit(expected)
    audit(actual)
    if expected['role'] != 'original' or actual['role'] != role:
        raise ValueError('original reference and actual process role required')
    for field in ('case', 'backend', 'ordinal', 'checks', 'calls', 'observations'):
        if actual[field] != expected[field]:
            raise ValueError('exact original comparison differs: ' + field)
    # Absolute handle indices/native pointers may differ across processes. Every
    # raw slot is bound above; input relations and native identity remain exact.
    for phase in ('main', 'clear'):
        if handle_token(raw_handle(actual['raw'][phase + '.input']), actual['raw']) != handle_token(
                raw_handle(expected['raw'][phase + '.input']), expected['raw']):
            raise ValueError('raw input identity differs')
    verdict = f'RESULT=PASS|checks={actual["checks"]}|failures=0'
    wanted = ([f'ORIGINAL_LOAD|sha256={ORIGINAL_SHA256}'] if role == 'original' else []) + [verdict]
    if stdout.splitlines() != wanted:
        raise ValueError('stdout/receipt mismatch or unexpected error output')
    return dict(observations=len(actual['observations']), checks=actual['checks'],
                public_calls=sum(actual['calls'].values()), actual_dynamic_unloads=int(role != 'linked'))


def run_case(probe, dll, output, backend, case, role, expected=None):
    output = Path(output).resolve()
    if output.exists(): raise ValueError('fresh evidence directory required')
    output.mkdir(parents=True)
    command = [str(Path(probe).resolve()), str(Path(dll).resolve()), str(output / 'result'), backend, case, role]
    result = dict(status='FAIL', command=command, role=role, backend=backend, case=case,
                  started_utc=datetime.now(timezone.utc).isoformat())
    try:
        process = subprocess.run(command, capture_output=True, timeout=45, cwd=Path(dll).resolve().parent)
        (output / 'stdout.log').write_bytes(process.stdout); (output / 'stderr.log').write_bytes(process.stderr)
        result['returncode'] = process.returncode
        actual = json.loads((output / 'result/receipt.json').read_text(encoding='utf-8'))
        reference = actual if expected is None and role == 'original' else expected
        if reference is None: raise ValueError('frozen original expected record required')
        result.update(validate_record(reference, actual, process.stdout.decode('utf-8'),
                                      process.stderr.decode('utf-8'), process.returncode, role), status='PASS')
    except subprocess.TimeoutExpired as error:
        (output / 'stdout.log').write_bytes(error.stdout or b''); (output / 'stderr.log').write_bytes(error.stderr or b'')
        result['error'] = 'process timeout'
    except (OSError, ValueError, KeyError) as error:
        result['error'] = str(error)
    result['finished_utc'] = datetime.now(timezone.utc).isoformat()
    (output / 'run.json').write_text(json.dumps(result, ensure_ascii=False, indent=2) + '\n', encoding='utf-8')
    return result


def load_expected(path):
    value = json.loads(Path(path).read_text(encoding='utf-8'))
    if value.get('schema') != 1 or value.get('original_sha256') != ORIGINAL_SHA256:
        raise ValueError('frozen original identity required')
    if set(value.get('cases', {})) != {'gdi', 'wic'}:
        raise ValueError('both backends required')
    for backend in ('gdi', 'wic'):
        if set(value['cases'][backend]) != set(CASES): raise ValueError('complete input inventory required')
        for case, record in value['cases'][backend].items():
            audit(record)
            if (record['role'], record['backend'], record['case']) != ('original', backend, case):
                raise ValueError('original identity per case required')
    return value


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    for name in ('probe', 'dll', 'expected', 'evidence-dir'):
        parser.add_argument('--' + name, type=Path, required=True)
    parser.add_argument('--backend', choices=('gdi', 'wic'), required=True)
    parser.add_argument('--case', choices=CASES, required=True)
    parser.add_argument('--role', choices=('rebuilt', 'linked'), required=True)
    args = parser.parse_args()
    expected = load_expected(args.expected)['cases'][args.backend][args.case]
    result = run_case(args.probe, args.dll, args.evidence_dir, args.backend, args.case, args.role, expected)
    print(json.dumps(result, ensure_ascii=False))
    return int(result['status'] != 'PASS')


if __name__ == '__main__': raise SystemExit(main())
