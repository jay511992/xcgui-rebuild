"""Strict paired-process evidence comparison; does not invoke any native binary."""
from __future__ import annotations
import argparse
import json
from pathlib import Path

from private_font_cases import CLONE_LIFETIMES, ORDER_TEXT_LENGTHS, format_order_input

FAMILY = 'XCPriv_20261207_A'
MEASURERS = ('XC_GetTextSize', 'XC_GetTextShowSize', 'XC_GetTextShowSizeEx', 'XC_GetTextShowRect')
SOURCES = {'file': 'XFont_CreateFromFile', 'memory': 'XFont_CreateFromMem', 'res-int': 'XFont_CreateFromRes'}
REQUIRED_CASES = {f'{backend}.{source}.scene{dpi}' for backend in ('gdi', 'dwrite')
                  for source in SOURCES for dpi in (96, 144)}


class EvidenceError(ValueError):
    pass


def need(ok, message):
    if not ok:
        raise EvidenceError(message)


def check_format_order(record: dict, case: dict) -> dict:
    spec = format_order_input(case['lifetime'])
    need(spec is not None, 'format-order input required')
    obs, calls, stages = (record[key] for key in ('observations', 'calls', 'stages'))
    expected = f"{spec['primer']},{spec['target']},{spec['flags']},{spec['width']}"
    need(obs.get('order.spec') == expected, 'format-order specification differs from the frozen input')
    required_stages = ('format-fresh-before', 'format-reuse-before', 'format-prime-reuse-after',
                       'format-fresh-after', 'destroy-font')
    need(all(stage in stages for stage in required_stages), 'format-order lifecycle stage missing')
    need([stages.index(stage) for stage in required_stages] == sorted(stages.index(stage) for stage in required_stages),
         'format-order lifecycle stages out of order')
    for label in ('fresh-before', 'reuse', 'fresh-after'):
        info = obs.get(f'order.{label}.info', '').split(',')
        need(len(info) == 3 and info[2] == FAMILY and all(value.lstrip('-').isdigit() for value in info[:2]),
             'format-order font has no private family/size/style observation')
    target = MEASURERS[1 if spec['target'] == 'show' else 0]
    primer = MEASURERS[3 if spec['primer'] == 'rectangle' else 2]
    need(calls.get(target) == len(ORDER_TEXT_LENGTHS) * 4 and calls.get(primer) == len(ORDER_TEXT_LENGTHS),
         'format-order consumer call counts differ')
    summary = {}
    for text, length in ORDER_TEXT_LENGTHS.items():
        need(obs.get(f'order.text.{text}.length') == str(length), 'format-order text length differs')
        values = {}
        for label in ('fresh-before', 'reuse-before', 'prime', 'reuse-after', 'fresh-after'):
            key = f'order.{label}.{text}'
            need(key in obs, 'missing format-order measurement: ' + key)
            parts = obs[key].split(',')
            need(len(parts) == 2, 'malformed format-order size: ' + key)
            values[label] = tuple(int(value) for value in parts)
            need(all(value >= 0 for value in values[label]), 'negative format-order size: ' + key)
            if text == 'short' and label != 'prime':
                need(all(value > 0 for value in values[label]), 'format-order private font was not measured')
        # Preserve both possible original contracts. Runtime evidence decides
        # whether state is local, shared by one font, or affects fresh fonts.
        summary[text] = dict(reuse_changed=values['reuse-before'] != values['reuse-after'],
                             fresh_before_differs=values['fresh-before'] != values['reuse-before'],
                             fresh_after_changed=values['fresh-before'] != values['fresh-after'])
    return summary


def check_clone_bridge(record: dict, case: dict) -> dict:
    need(case['lifetime'] in CLONE_LIFETIMES, 'clone bridge input required')
    obs, calls, stages = (record[key] for key in ('observations', 'calls', 'stages'))
    need(obs.get('bridge.source.getfont') in ('0', '1') and obs.get('bridge.clone.present') in ('0', '1'),
         'bridge native/clone result missing')
    native = obs['bridge.source.getfont'] == '1'
    cloned = obs['bridge.clone.present'] == '1'
    need(native or not cloned, 'NULL native input unexpectedly cloned')
    expected_outcome = 'cloned' if cloned else 'clone-rejected' if native else 'no-native'
    need(obs.get('bridge.outcome') == expected_outcome, 'bridge result boundary differs')
    need(calls.get('XFont_CreateFromFont') == 1, 'bridge clone entry was not called once')
    required_stages = ['bridge-source-access', 'bridge-clone-create']
    labels, images = ['source'], ['source.bgra'] if native else []
    if cloned:
        need(obs.get('bridge.clone.distinct') == '1', 'bridge clone aliases the source native Font')
        need(obs.get('bridge.scene') == '96', 'bridge cloned type62 scene missing')
        need(calls.get('XShapeText_Create', 0) > 0 and calls.get('XWnd_DestroyWindow', 0) > 0,
             'bridge clone did not reach actual type62 consumers')
        canvas = obs.get('scene.canvas', '').split(',')
        need(len(canvas) == 2 and all(int(value) > 0 for value in canvas), 'bridge cloned type62 canvas missing')
        required_stages.append('bridge-clone-access')
        labels.append('clone-before'); images.append('clone-before.bgra')
        if case['lifetime'] == 'clone-source-first':
            required_stages += ['bridge-source-destroy', 'bridge-after-source-destroy', 'bridge-type62-clone', 'bridge-clone-destroy']
            labels.append('clone-after'); images.append('clone-after.bgra')
        else:
            required_stages += ['bridge-type62-clone', 'bridge-clone-destroy', 'bridge-after-clone-destroy', 'bridge-source-destroy']
            labels.append('source-after'); images.append('source-after.bgra')
    else:
        need(obs.get('bridge.scene') == '0', 'bridge scene claimed for a rejected clone')
        required_stages.append('bridge-source-destroy')
    required_stages.append('destroy-font')
    need(all(stage in stages for stage in required_stages), 'bridge lifecycle stage missing')
    need([stages.index(stage) for stage in required_stages] == sorted(stages.index(stage) for stage in required_stages),
         'bridge lifecycle stages out of order')
    need(obs.get('bridge.images') == ','.join(images), 'bridge canvas inventory differs')
    if native:
        need(obs.get('bridge.canvas') == '256,96', 'bridge full canvas dimensions missing')
    for label in labels:
        info = obs.get(f'bridge.{label}.info', '').split(',')
        need(len(info) == 3 and info[2] == FAMILY, 'private bridge family differs: ' + label)
        if native:
            value = obs.get(f'bridge.{label}.native', '')
            need(value.startswith(FAMILY + ',') and value == obs.get('bridge.source.native'),
                 'private bridge native family/size/style/unit differs: ' + label)
        for text, length in enumerate((4, 9, 5, 3, 6)):
            for span in (length, -1, 0):
                for kind in range(4):
                    key = f'bridge.{label}.measure.{text}.{span}.{kind}'
                    need(key in obs, 'missing bridge measurement: ' + key)
                    if cloned:
                        need(obs[key] == obs.get(f'bridge.source.measure.{text}.{span}.{kind}'),
                             'bridge clone metrics differ from source: ' + key)
    return dict(outcome=expected_outcome, release_order=case['lifetime'], images=images)


def read_process_record(log: Path, exit_code: int) -> dict:
    need(exit_code == 0, f'{log}: native exit={exit_code} (cleanup failure is not PASS)')
    observations, calls, stages = {}, {}, []
    lines = log.read_text(encoding='utf-8-sig').splitlines()
    for line in lines:
        if line.startswith('OBS|'):
            _, key, value = line.split('|', 2)
            need(key not in observations, f'{log}: duplicate observation {key}')
            observations[key] = value
        elif line.startswith('CALL|'):
            _, key, value = line.split('|', 2)
            need(key not in calls, f'{log}: duplicate call count {key}')
            calls[key] = int(value)
        elif line.startswith('STAGE|'):
            stages.append(line.split('|', 1)[1])
        need(not line.startswith(('MISSING|', 'FAIL|', 'NATIVE_EXCEPTION|')), f'{log}: {line}')
    need(sum(line.startswith('RESULT=PASS') for line in lines) == 1, f'{log}: exact one success marker')
    need(stages and stages[-1] == 'normal-process-exit', f'{log}: missing lifecycle stage normal-process-exit')
    return dict(observations=observations, calls=calls, stages=stages)


def read_record(log: Path, exit_code: int, linked: bool = False) -> dict:
    record = read_process_record(log, exit_code)
    observations, calls, stages = (record[key] for key in ('observations', 'calls', 'stages'))
    unload_stage = 'linked-process-module-retained' if linked else 'true-library-unload'
    for stage in ('last-private-access', 'destroy-font', 'xexit', unload_stage, 'normal-process-exit'):
        need(stage in stages, f'{log}: missing lifecycle stage {stage}')
    need(stages.index('destroy-font') < stages.index('xexit') < stages.index(unload_stage) < stages.index('normal-process-exit'),
         f'{log}: lifecycle stages out of order')
    need(observations.get('create.present') == '1', f'{log}: font not created')
    for label in ('initial', 'last'):
        info = observations.get(f'{label}.info', '').split(',')
        need(len(info) == 3 and info[2] == FAMILY, f'{log}: wrong private family ({label})')
        for kind in range(4):
            value = observations.get(f'{label}.measure.0.4.{kind}', '')
            size = value.split(',')
            need(len(size) == 2 and all(int(v) > 0 for v in size), f'{log}: private font not measured ({label}/{kind})')
    for label in ('initial', 'last', 'default'):
        for text, length in enumerate((4, 9, 5, 3, 6)):
            for span in (length, -1, 0):
                for kind in range(4):
                    need(f'{label}.measure.{text}.{span}.{kind}' in observations,
                         f'{log}: missing text/length/consumer {label}/{text}/{span}/{kind}')
    unload_key = 'linked.module-present' if linked else 'unload.absent'
    need(observations.get('xexit.returned') == '1' and observations.get(unload_key) == '1', f'{log}: exit or module lifetime missing')
    for name in (*MEASURERS, 'XFont_GetFont', 'XFont_GetFontInfo', 'XFont_GetLOGFONTW',
                 'XC_SetDefaultFont', 'XShapeText_Create', 'XWnd_DestroyWindow'):
        need(calls.get(name, 0) > 0, f'{log}: direct consumer never called: {name}')
    return record


def compare_pixels(original: Path, candidate: Path, width: int, height: int) -> int:
    left, right = original.read_bytes(), candidate.read_bytes()
    need(len(left) == len(right) == width * height * 4, 'incomplete full client canvas')
    channels = 0
    for offset, (a, b) in enumerate(zip(left, right)):
        if offset % 4 == 3:
            continue
        channels += 1
        need(a == b, f'RGB mismatch at pixel={offset // 4}, channel={offset % 4}, original={a}, candidate={b}')
    return channels


def compare_pair(original: dict, candidate: dict, source: str, linked: bool = False) -> None:
    expected, actual = dict(original['observations']), dict(candidate['observations'])
    if linked:
        # An import-library consumer retains the DLL until its process exits.
        # Dynamic consumers independently prove a real FreeLibrary unload.
        expected.pop('unload.absent', None)
        expected.pop('file.exclusive-after-unload', None)
        need(actual.pop('linked.module-present', None) == '1', 'linked module lifetime missing')
    need(expected == actual, 'original/candidate observations differ')
    for record in (original, candidate):
        need(record['calls'].get(SOURCES[source], 0) > 0, f'{SOURCES[source]} never invoked')
        if record['observations']['initial.getfont'] == '1':
            need(record['observations'].get('initial.native', '').startswith(FAMILY + ','), 'native family fell back to installed font')


def compare_suite(path: Path) -> dict:
    receipt = json.loads(path.read_text(encoding='utf-8-sig'))
    need(receipt.get('stage') == 'NATIVE_PAIRED_RUN', 'an offline preparation receipt cannot establish native success')
    cases = receipt.get('cases', [])
    names = [case['id'] for case in cases]
    need(len(set(names)) == len(names), 'duplicate case id')
    need(REQUIRED_CASES <= set(names), 'missing backend/source/DPI scene: ' + ','.join(sorted(REQUIRED_CASES - set(names))))
    checked_channels = 0
    for case in cases:
        source = case['source']
        need(source in SOURCES, 'unknown scene source')
        for side in ('original', 'candidate'):
            process = case[side]
            need(process.get('process_started') is True and process.get('process_ended') is True and
                 process.get('timed_out') is False, 'scene process has no normal terminal-state receipt')
            need(process.get('file_after_process', {}).get('released', True), 'scene font file locked after process exit')
        original = read_record(Path(case['original']['log']), case['original']['exit_code'])
        linked = case['candidate'].get('role', 'dynamic') == 'linked'
        candidate = read_record(Path(case['candidate']['log']), case['candidate']['exit_code'], linked)
        compare_pair(original, candidate, source, linked)
        for record in (original, candidate):
            obs = record['observations']
            need(obs.get('input.source') == source, 'receipt source differs from executed source')
            case_id = f"{obs.get('input.backend')}.{source}.{obs.get('input.lifetime')}"
            need(case['id'] == case_id, 'receipt backend/DPI differs from executed input')
            need(obs.get('input.lifetime') in ('scene96', 'scene144'), 'paired scene receipt contains a different lifetime')
            need(obs.get('input.size') == '12' and obs.get('input.style') == '0', 'scene size/style differs from frozen witness')
        canvas = original['observations'].get('scene.canvas', '').split(',')
        need(len(canvas) == 2 and all(int(v) > 0 for v in canvas), 'missing full scene dimensions')
        width, height = (int(v) for v in canvas)
        for name in ('before-private.bgra', 'private.bgra'):
            checked_channels += compare_pixels(Path(case['original']['output']) / name, Path(case['candidate']['output']) / name, width, height)
        for side in ('original', 'candidate'):
            baseline = (Path(case[side]['output']) / 'before-private.bgra').read_bytes()
            private = (Path(case[side]['output']) / 'private.bgra').read_bytes()
            need(any(a != b for index, (a, b) in enumerate(zip(baseline, private)) if index % 4 != 3), 'private scene equals system fallback')
    return dict(status='PASS', cases=len(cases), rgb_channels=checked_channels, tolerance=0,
                receipt=str(path), scope='paired scene inputs only; lifetime/fault/package gates remain separate')


def main():
    parser = argparse.ArgumentParser()
    parser.add_argument('receipt', type=Path)
    args = parser.parse_args()
    try:
        print(json.dumps(compare_suite(args.receipt), ensure_ascii=False))
    except (EvidenceError, OSError, KeyError, ValueError) as error:
        print(json.dumps(dict(status='FAIL', reason=str(error)), ensure_ascii=False))
        return 1
    return 0


if __name__ == '__main__':
    raise SystemExit(main())
