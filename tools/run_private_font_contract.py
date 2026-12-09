"""Isolated source/size/style/reference/lifetime comparisons (native execution)."""
import argparse
import json
from pathlib import Path

from compare_private_font import FAMILY, check_clone_bridge, check_format_order, compare_pixels, need, read_process_record
from private_font_cases import CLONE_LIFETIMES, case_output, contract_cases, format_order_input
from run_private_font_scenes import run_probe

def reference_boundary(case):
    """Exact observed original failures; no other abnormal exit is accepted."""
    if case['lifetime'] == 'after-xexit':
        return ('last-access-after-xexit', 0xc0000005)
    if case['backend'] == 'gdi' and case['lifetime'] in CLONE_LIFETIMES:
        return (('bridge-after-source-destroy', 0xc0000005) if case['lifetime'] == 'clone-source-first'
                else ('bridge-source-destroy', 0xc0000002))
    if case['backend'] == 'dwrite' and case['source'] in ('bad-file', 'bad-memory', 'truncated-memory', 'empty-memory', 'res-bad'):
        return ('create-private', 0xc0000005)
    return None


def read_reference(record, case):
    boundary = reference_boundary(case)
    if boundary is None:
        parsed = check_contract(record, case)
        # The original opens/caches a DWrite file before rejecting its size.
        # The candidate rejects the size before opening; do not emulate a lock.
        if case['backend'] == 'dwrite' and case['source'] == 'file' and case['size'] <= 0:
            parsed['safe_rejection'] = True
        if case['backend'] == 'gdi' and case['size'] <= 0:
            parsed['invalid_native_size'] = True
        return parsed
    stage, code = boundary
    need(record['process_ended'] and not record['timed_out'], 'original boundary needs an ended non-timeout process')
    need(record['exit_code'] == code, 'original negative boundary exception code differs')
    obs, stages, exceptions = {}, [], []
    for line in Path(record['log']).read_text(encoding='utf-8-sig').splitlines():
        need(not line.startswith(('MISSING|', 'FAIL|', 'RESULT=')), 'test failure/success cannot replace original native boundary')
        if line.startswith('OBS|'):
            _, key, value = line.split('|', 2)
            need(key not in obs, 'duplicate original prefix observation')
            obs[key] = value
        elif line.startswith('STAGE|'):
            stages.append(line.split('|', 1)[1])
        elif line.startswith('NATIVE_EXCEPTION|'):
            exceptions.append(line)
    need(exceptions == [f'NATIVE_EXCEPTION|stage={stage}|code=0x{code:08X}'] and stages[-1:] == [stage],
         'original negative boundary stage differs')
    for key in ('backend', 'source', 'lifetime', 'size', 'style'):
        need(obs.get('input.' + key) == str(case[key]), 'negative reference input differs: ' + key)
    need(obs.get('fixture.installed') == '0', 'negative reference lacks uninstalled witness')
    if stage != 'create-private':
        need(obs.get('create.present') == '1', 'original must reach actual private creation')
        label = 'bridge.source' if case['lifetime'] in CLONE_LIFETIMES else 'initial'
        need(obs.get(label + '.info', '').endswith(',' + FAMILY), 'original prefix private family differs')
        need(sum(k.startswith(label + '.measure.') for k in obs) == 60, 'original successful measure prefix incomplete')
    return dict(observations=obs, calls={}, stages=stages,
                reference_failure=dict(status='ORIGINAL_NATIVE_FAILURE', stage=stage, exception_code=code))


def check_contract(record, case, linked=False):
    need(record['process_ended'] and not record['timed_out'], 'process did not finish normally')
    need(record.get('file_after_process', {}).get('released', True), 'font file still locked after process exit')
    parsed = read_process_record(Path(record['log']), record['exit_code'])
    obs, stages = parsed['observations'], parsed['stages']
    for key in ('backend', 'source', 'lifetime', 'size', 'style'):
        need(obs.get('input.' + key) == str(case[key]), 'executed input differs: ' + key)
    source = case['source']
    order = format_order_input(case['lifetime'])
    bridge = case['lifetime'] in CLONE_LIFETIMES
    entry = 'XFont_CreateFromMem' if 'memory' in source else 'XFont_CreateFromRes' if source.startswith('res-') else 'XFont_CreateFromFile'
    need(parsed['calls'].get(entry, 0) == (3 if order else 1), 'source entry call count differs')
    need(obs.get('fixture.installed') == '0', 'uninstalled witness gate absent')
    created = obs.get('create.present') == '1'
    if order:
        need(created, 'format-order private font was not created')
        parsed['format_order'] = check_format_order(parsed, case)
    elif bridge:
        need(created, 'bridge source private font was not created')
        parsed['clone_bridge'] = check_clone_bridge(parsed, case)
    elif created:
        for label in ('initial', 'last'):
            need(obs.get(label + '.info', '').split(',')[-1] == FAMILY, 'private font family differs')
        need('last-private-access' in stages, 'last access missing')
        if case['lifetime'] in ('destroy', 'copied-input', 'release', 'auto-disabled'):
            need('destroy-font' in stages, 'explicit destruction/release missing')
        if case['lifetime'] == 'copied-input':
            need('release-caller-input' in stages and 'after-input-release.info' in obs, 'copy contract not exercised')
        if case['lifetime'] == 'after-xexit':
            need('last-access-after-xexit' in stages and 'xexit.font-present' in obs, 'post-XExit state missing')
    if case['lifetime'] == 'exit-live':
        retained = 'linked-process-module-retained' if linked else 'process-module-retained'
        retained_key = 'linked.module-present' if linked else 'process.module-retained'
        need(retained in stages and obs.get(retained_key) == '1', 'process-exit module was released early')
        need('xexit' not in stages and 'true-library-unload' not in stages, 'process exit replaced by explicit cleanup')
    else:
        if linked:
            need('linked-process-module-retained' in stages and obs.get('linked.module-present') == '1', 'linked DLL lifetime missing')
        else:
            need('true-library-unload' in stages and obs.get('unload.absent') == '1', 'true DLL unload missing')
        if case['lifetime'] != 'unload-live':
            need('xexit' in stages and obs.get('xexit.returned') == '1', 'XExit return missing')
    return parsed


def compare_contract(original, candidate, linked=False, *, original_output=None, candidate_output=None):
    left, right = dict(original['observations']), dict(candidate['observations'])
    if linked:
        left.pop('unload.absent', None)
        left.pop('process.module-retained', None)
        left.pop('file.exclusive-after-unload', None)
        need(right.pop('linked.module-present', None) == '1', 'linked DLL not retained')
    if original.get('safe_rejection'):
        for key in ('file.exclusive-after-xexit', 'file.exclusive-after-unload'):
            if key in left:
                need(left.pop(key) == '0' and right.pop(key, None) == '1', 'early size rejection must release the file')
    if original.get('invalid_native_size'):
        # 21840 returns GdipGetFontSize's unwritten output on InvalidParameter.
        # Only this failed plain path is indeterminate between its two paddings.
        for key in list(left):
            if '.measure.' in key and key.endswith('.0') and int(key.split('.')[-2]) > 0:
                need(left.pop(key) in ('0,0', '1,0') and right.pop(key, None) == '1,0',
                     'invalid native plain measurement must use deterministic failure padding')
    negative = original.get('reference_failure')
    need(all(right.get(key) == value for key, value in left.items()) if negative else left == right,
         'contract observations differ')
    if 'bridge.outcome' in left:
        need(original_output is not None and candidate_output is not None, 'bridge output directories required')
        names = (('source.bgra', 'clone-before.bgra') if negative else filter(None, left['bridge.images'].split(',')))
        for name in names:
            compare_pixels(Path(original_output) / name, Path(candidate_output) / name, 256, 96)
        if 'scene.canvas' in left:
            width, height = (int(value) for value in left['scene.canvas'].split(','))
            for name in ('before-private.bgra', 'private.bgra'):
                compare_pixels(Path(original_output) / name, Path(candidate_output) / name, width, height)
        # Native extension after source destruction must preserve the full glyph
        # canvas, not merely return a non-null cloned handle.
        if negative:
            final = 'clone-after.bgra' if left['input.lifetime'] == 'clone-source-first' else 'source-after.bgra'
            compare_pixels(Path(original_output) / 'source.bgra', Path(candidate_output) / final, 256, 96)
    if negative and negative['stage'] == 'create-private':
        need(right.get('create.present') == '0', 'malformed font must be rejected without publication')


def compare_bridge_scenes(rows):
    """Bind the extended source-first scene to the successful original prefix."""
    by_id = {row['input']['id']: row for row in rows}
    for row in rows:
        case = row['input']
        if case['backend'] != 'gdi' or case['lifetime'] != 'clone-source-first':
            continue
        reference = by_id[case['id'].replace('clone-source-first', 'clone-copy-first')]
        for name in ('before-private.bgra', 'private.bgra'):
            compare_pixels(Path(reference['original']['output']) / name,
                           Path(row['candidate']['output']) / name, 360, 200)


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    for name in ('reference-module', 'original-probe', 'candidate-probe', 'candidate-dll', 'fixtures', 'resource-module', 'evidence-dir'):
        parser.add_argument('--' + name, type=Path, required=True)
    args = parser.parse_args()
    evidence = args.evidence_dir.resolve()
    if evidence.exists(): raise ValueError('fresh evidence directory required')
    evidence.mkdir(parents=True)
    path = evidence / 'contract-receipt.json'
    result = dict(stage='NATIVE_CONTRACT_RUN', status='FAIL', cases=[])
    try:
        for case in contract_cases():
            row = dict(input=case)
            result['cases'].append(row)
            parsed = {}
            for side, exe, dll in (('original', args.original_probe, args.reference_module),
                                   ('candidate', args.candidate_probe, args.candidate_dll)):
                row[side] = run_probe(exe, dll, args.fixtures, args.resource_module,
                                      case_output(evidence, case, side[0]), case['backend'], case['source'],
                                      case['lifetime'], case['size'], case['style'])
                path.write_text(json.dumps(result, ensure_ascii=False, indent=2) + '\n', encoding='utf-8')
                parsed[side] = read_reference(row[side], case) if side == 'original' else check_contract(row[side], case)
            compare_contract(parsed['original'], parsed['candidate'],
                             original_output=row['original']['output'], candidate_output=row['candidate']['output'])
            if 'format_order' in parsed['original']:
                row['format_order'] = {side: parsed[side]['format_order'] for side in ('original', 'candidate')}
            if 'clone_bridge' in parsed['original']:
                row['clone_bridge'] = {side: parsed[side]['clone_bridge'] for side in ('original', 'candidate')}
            if 'reference_failure' in parsed['original']:
                row['reference_failure'] = parsed['original']['reference_failure']
                row['candidate_guarantee'] = 'normal lifecycle, exact successful prefix, private glyphs retained'
            row['status'] = 'PASS'
        compare_bridge_scenes(result['cases'])
        result['status'] = 'PASS'
    except (OSError, ValueError, KeyError) as error:
        result['error'] = str(error)
    path.write_text(json.dumps(result, ensure_ascii=False, indent=2) + '\n', encoding='utf-8')
    print(json.dumps({key: value for key, value in result.items() if key != 'cases'}, ensure_ascii=False))
    return int(result['status'] != 'PASS')


if __name__ == '__main__': raise SystemExit(main())
