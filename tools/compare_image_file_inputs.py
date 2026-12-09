"""Compare actual file-input state, ordered callbacks and every client RGB pixel."""
import argparse
import base64
import copy
from datetime import datetime, timezone
import json
import math
import os
from pathlib import Path
import shutil
import subprocess
import zlib

from compare_image_center import ORIGINAL_SHA256, read_bmp
from image_file_inputs_inventory import ORDINALS, SUITES, RENDER_SCENES, PHASES, captures, required_calls


def preserved_template_contract(record):
    """The approved legacy pre-Init local-file contract also accepts relative paths.

    Retain the original record intact. Only this explicitly retained behavior
    uses the identical preinit absolute fixture as its complete expectation.
    """
    result = copy.deepcopy(record)
    if record.get('suite') == 'templates':
        source, destination = 'template.preinit-absolute.', 'template.preinit-relative.'
        obs = result['observations']
        for key in list(obs):
            if key.startswith(destination): del obs[key]
        for key, value in record['observations'].items():
            if key.startswith(source): obs[destination + key[len(source):]] = value
        result['checks'] += 3
        for name in ('XTemp_Destroy', 'XTemp_List_GetCount'): result['calls'][name] += 3
        result['calls']['XTemp_List_GetNode'] += sum(int(obs[source + part + '.columns']) for part in ('ordinary', 'item', 'header'))
    return result


def validate_record(expected, actual, stdout, stderr, returncode, role):
    if role not in ('rebuilt', 'original', 'linked') or returncode or stderr.strip():
        raise ValueError('failed process or invalid role')
    if (expected.get('status') != 'PASS' or expected.get('role') != 'original' or
            expected.get('original_gate') != ORIGINAL_SHA256):
        raise ValueError('fixed original record required')
    if role != 'original':
        expected = preserved_template_contract(expected)
    if expected.get('ordinals') != ORDINALS or actual.get('ordinals') != ORDINALS:
        raise ValueError('seven exact original ordinals required')
    if (actual.get('schema') != 1 or actual.get('status') != 'PASS' or actual.get('failures') != 0 or
            actual.get('role') != role or actual.get('backend') != expected.get('backend') or
            actual.get('suite') != expected.get('suite') or actual.get('checks') != expected.get('checks') or
            type(actual.get('checks')) is not int or actual['checks'] <= 0):
        raise ValueError('exact successful process identity and check count required')
    if actual.get('original_gate') != (ORIGINAL_SHA256 if role == 'original' else None):
        raise ValueError('original gate/isolation mismatch')
    if actual.get('unloaded') is not (role != 'linked'):
        raise ValueError('real dynamic unload or linked mapping required')
    if actual.get('lifecycle_unloads') != (1 if actual['suite'] == 'reload' else 0):
        raise ValueError('real lifecycle unload count required')
    if actual.get('callbacks') != expected.get('callbacks'):
        raise ValueError('exact callback parameters, result and order required')
    if actual.get('calls') != expected.get('calls') or not required_calls(actual['suite']) <= actual.get('calls', {}).keys():
        raise ValueError('complete exact public call inventory required')
    if any(type(value) is not int or value <= 0 for value in actual['calls'].values()):
        raise ValueError('positive call counts required')
    if actual.get('observations') != expected.get('observations'):
        keys = set(actual.get('observations', {})) | set(expected.get('observations', {}))
        changed = sorted(key for key in keys if actual.get('observations', {}).get(key) != expected.get('observations', {}).get(key))
        raise ValueError('exact observation mismatch: ' + ', '.join(changed[:10]))
    observations = actual['observations']
    if (observations.get('backend.is-d2d') != ('1' if actual['backend'] == 'wic' else '0') or
            observations.get('cleanup.registry-delta') != '0'):
        raise ValueError('actual backend and recovered object registry required')
    verdict = f'RESULT=PASS|checks={actual["checks"]}|failures=0|callbacks={len(actual["callbacks"])}'
    wanted_lines = ([f'ORIGINAL_LOAD|sha256={ORIGINAL_SHA256}'] if role == 'original' else []) + [verdict]
    if stdout.splitlines() != wanted_lines:
        raise ValueError('stdout and receipt disagree, or extra failure output')
    return dict(checks=actual['checks'], observations=len(observations), callbacks=len(actual['callbacks']),
                public_calls=len(actual['calls']), actual_dynamic_unloads=int(role != 'linked') + actual['lifecycle_unloads'])


def verify_captures(directory, screens, required):
    if set(screens) != set(required) or {path.stem for path in directory.glob('*.bmp')} != set(required):
        raise ValueError('complete exact capture inventory required')
    total = 0
    for name in sorted(required):
        screen = screens[name]
        width, height, actual = read_bmp(directory / (name + '.bmp'))
        if (width, height) != (360, 260) or (screen.get('width'), screen.get('height')) != (360, 260):
            raise ValueError('complete 360x260 client required')
        try:
            rgb = zlib.decompress(base64.b64decode(screen['rgb'], validate=True))
        except (ValueError, zlib.error) as error:
            raise ValueError('invalid frozen RGB') from error
        if len(rgb) != width * height * 3:
            raise ValueError('complete frozen RGB required')
        wanted = [int.from_bytes(rgb[i:i+3], 'big') for i in range(0, len(rgb), 3)]
        difference = sum(a != b for a, b in zip(actual, wanted))
        if difference:
            raise ValueError(f'full client RGB mismatch: {name}, pixels={difference}, tolerance=0')
        total += width * height
    return dict(captures=len(required), compared_rgb_pixels=total)


def audit_case(record, suite, screens):
    """Reject an incomplete producer input before accepting it as an oracle."""
    observations = record['observations']
    if not required_calls(suite) <= record['calls'].keys():
        raise ValueError('original call inventory incomplete: ' + suite)
    required = set()
    if suite == 's1':
        required = {f's1.first{i}.{field}' for i in range(5) for field in
                    ('load.published', 'load.source-file', 'load.frame-source-identity', 'load.events-before',
                     'load.events-after', 'consume.events-before', 'after.native-events', 'after.native-present',
                     'after.native-identity', 'after.native', 'events-after')}
        required |= {f's1.first{i}.value' for i in range(1, 5)}
        required |= {'s1.first0.consume.' + field for field in ('native-events', 'native-present', 'native-identity', 'native')}
    elif suite.startswith('search-'):
        required = {f'search.load{i}.published' for i in range(4)}
    elif suite == 'extensions':
        required = {f'extension.{name}.load{i}.published' for name in
                    ('lower.png', 'upper.PNG', 'mixed.PnG', 'mismatch.jpg', 'noextension', 'corrupt.png') for i in range(4)}
    elif suite == 'delay':
        required = {f'delay.load{i}.first{first}.callback{mode}.load.published'
                    for i in range(4) for first in range(5) for mode in (-1, 0, 1)}
        required |= {f'missing.load{i}.action{action}.load.published' for i in range(4) for action in (0, 2)}
        required |= {f'modify.load{i}.{route}.{state}.success.result' for i in range(4)
                     for route in ('source', 'frame') for state in ('loaded', 'pending')}
        required |= {f'pending-clear.load{i}.{field}' for i in range(4) for field in
                     ('load.published', 'published.native-present', 'published.native-events', 'cleared.width',
                      'cleared.events-before', 'cleared.events-after', 'after-clear.native', 'after-clear.native-present',
                      'retry.height', 'retry.events-before', 'retry.events-after', 'after-retry.native', 'after-retry.native-present')}
    elif suite == 'crop':
        required = {f'crop.load{i}.rect{rect}.published' for i in (1, 3) for rect in range(9)}
    elif suite == 'locks':
        required = {f'lock.load{i}.op{op}.{phase}' for i in range(4) for op in range(3)
                    for phase in ('before-pixels', 'after-pixels', 'source-destroyed', 'released', 'cleanup')}
        if any(observations.get(f'lock.load{i}.op{op}.released') != '1,0' or
               observations.get(f'lock.load{i}.op{op}.cleanup') != '1' for i in range(4) for op in range(3)):
            raise ValueError('original file handles not fully recovered')
        for loader in (0, 2):
            for first in (0, 1):
                for op in range(3):
                    prefix = f'lock-delayed.load{loader}.first{first}.op{op}.'
                    required |= {prefix + field for field in ('load.published', 'load.source-file', 'published',
                        'observer.native-present', 'observer.native-events', 'after-observer', 'consume.events-before',
                        'consume.events-after', 'decoded.native', 'after-decode', 'frames-released', 'source-released',
                        'released', 'replacement.native', 'cleanup', 'first.width' if first == 0 else 'first.paint-type')}
                    if observations.get(prefix + 'released') != '1,0' or observations.get(prefix + 'cleanup') != '1':
                        raise ValueError('delayed file handles not fully recovered')
    elif suite == 'templates':
        required = {f'template.{case}.{entry}' for case in ('preinit-absolute', 'preinit-relative', 'search', 'absolute',
                    'callback-false', 'callback-create', 'corrupt') for entry in ('ordinary.present', 'ex-result')}
        for part, count in (('ordinary', '8'), ('item', '8'), ('header', '7')):
            prefix = 'template.callback-create.' + part
            required |= {prefix + '.present', prefix + '.columns'} | {prefix + '.column' + str(i) for i in range(int(count))}
            if observations.get(prefix + '.present') != '1' or observations.get(prefix + '.columns') != count:
                raise ValueError('independent callback template contents required')
        expected_events = ['template.callback-create.' + route + ';primary;<callback>\\created-' + route + '.xml;action=2;result=1;error=0'
                           for route in ('ordinary', 'ex')]
        actual_events = [event for event in record['callbacks'] if event.startswith('template.callback-create.')]
        if actual_events != expected_events:
            raise ValueError('independent ordinary/Ex callback creation required')
    elif suite in ('lifecycle', 'reload'):
        required = {'life.first.published', ('life.reloaded' if suite == 'reload' else 'life.reinit') + '.search.published'}
        if suite == 'reload':
            required |= {'reload.' + field for field in ('default-delay.published', 'default-delay.source-file',
                'default-delay.before.native', 'default-delay.after.native', 'old-callback.published',
                'old-callback.events-before', 'old-callback.consume.events-after', 'old-callback.after.native',
                'new-callback.published', 'new-callback.events-before', 'new-callback.consume.events-after', 'new-callback.after.native')}
    elif suite in RENDER_SCENES:
        if observations.get('paint.first-consumer') != 'real-type63;no-public-size-or-native-read':
            raise ValueError('independent first paint source required')
        required = {'paint.load.published', 'paint.first.events-after', 'paint.final.same-source',
                    'paint.replace.result', 'paint.source-modify.result', 'paint.frame-modify.result'}
        for name in captures(suite):
            required |= {name + suffix for suffix in ('.client-rect', '.picture-rect', '.root-rect', '.list-rect',
                                                     '.neighbor-102', '.neighbor-103', '.dpi', '.scroll')}
            rectangle = list(map(int, observations.get(name + '.picture-rect', '').split(',')))
            if len(rectangle) != 4 or rectangle[2]-rectangle[0] != 65 or rectangle[3]-rectangle[1] != 35:
                raise ValueError('complete 65x35 picture required')
            if observations.get(name + '.client-rect') != '0,0,360,260':
                raise ValueError('fixed full client geometry required')
    if not required <= observations.keys():
        raise ValueError('original observation inventory incomplete: ' + suite + ': ' + ','.join(sorted(required-observations.keys())[:8]))
    if set(screens) != captures(suite):
        raise ValueError('original capture inventory incomplete: ' + suite)
    for key, value in observations.items():
        if key.endswith('.native-events'):
            start, end = map(int, value.split(','))
            if start != end:
                raise ValueError('native observer caused early load: ' + key)
    if suite in RENDER_SCENES:
        audit_modifications(dict(record=record, screenshots=screens))


def audit_modifications(row):
    """Both real ModifyData paths must repaint the main image and shared peer."""
    obs = row['record']['observations']
    evidence = {}
    for phase, previous in (('source-modified', 'replaced'), ('frame-modified', 'source-modified')):
        current = zlib.decompress(base64.b64decode(row['screenshots'][phase]['rgb'], validate=True))
        before = zlib.decompress(base64.b64decode(row['screenshots'][previous]['rgb'], validate=True))
        scale = int(obs[phase + '.dpi']) / 96
        layout, root = (list(map(int, obs[phase + '.' + name].split(','))) for name in ('list-rect', 'root-rect'))
        for name, node in (('main', 'picture-rect'), ('peer', 'neighbor-102'), ('guard', 'neighbor-103')):
            rect = list(map(int, obs[phase + '.' + node].split(',')))
            left = math.ceil((layout[0] + root[0] + rect[0])*scale) + 2
            top = math.ceil((layout[1] + root[1] + rect[1])*scale) + 2
            right = min(math.floor((layout[0] + root[0] + rect[2])*scale), math.floor(layout[2]*scale)) - 2
            bottom = min(math.floor((layout[1] + root[1] + rect[3])*scale), math.floor(layout[3]*scale)) - 2
            if not (0 <= left < right <= 360 and 0 <= top < bottom <= 260):
                raise ValueError('ModifyData visible patch required')
            changed = sum(current[(y*360+x)*3:(y*360+x+1)*3] != before[(y*360+x)*3:(y*360+x+1)*3]
                          for y in range(top, bottom) for x in range(left, right))
            if (name == 'guard' and changed) or (name != 'guard' and changed < 8):
                raise ValueError('ModifyData must visibly change main/peer and preserve guard: ' + phase + '.' + name)
            evidence[phase + '.' + name] = changed
    return evidence


def audit_render_pair(full, cut):
    """Prove actual parent clipping and a visible, unaffected later picture."""
    def rect(row, phase, name):
        return list(map(int, row['record']['observations'][phase + '.' + name].split(',')))

    def rgb(row, phase):
        return zlib.decompress(base64.b64decode(row['screenshots'][phase]['rgb'], validate=True))

    def patch(data, bounds):
        left, top, right, bottom = bounds
        if not (0 <= left < right <= 360 and 0 <= top < bottom <= 260):
            raise ValueError('visible client patch required')
        return b''.join(data[(y*360+left)*3:(y*360+right)*3] for y in range(top, bottom))

    def bounds(row, phase, node):
        l, r, n = rect(row, phase, 'list-rect'), rect(row, phase, 'root-rect'), rect(row, phase, node)
        scale = int(row['record']['observations'][phase + '.dpi']) / 96
        return (math.ceil((l[0]+r[0]+n[0])*scale)+2, math.ceil((l[1]+r[1]+n[1])*scale)+2,
                math.floor((l[0]+r[0]+n[2])*scale)-2, math.floor((l[1]+r[1]+n[3])*scale)-2)

    full_rgb, cut_rgb = rgb(full, 'first'), rgb(cut, 'first')
    left, top, right, bottom = bounds(full, 'first', 'picture-rect')
    edge = rect(cut, 'first', 'list-rect')[2] * int(cut['record']['observations']['first.dpi']) / 96
    inside = (left, top, math.floor(edge)-3, bottom)
    outside = (math.ceil(edge)+3, top, right, bottom)
    if patch(full_rgb, inside) != patch(cut_rgb, inside):
        raise ValueError('parent clip changed visible main pixels')
    before, after = patch(full_rgb, outside), patch(cut_rgb, outside)
    changed = sum(before[i:i+3] != after[i:i+3] for i in range(0, len(before), 3))
    if changed < 16 or after != b'\xff' * len(after):
        raise ValueError('actual parent clip must remove visible overflowing pixels')
    guard = None
    for phase in PHASES:
        for row in (full, cut):
            pixels = patch(rgb(row, phase), bounds(row, phase, 'neighbor-103'))
            if len({pixels[i:i+3] for i in range(0, len(pixels), 3)}) < 4:
                raise ValueError('later guard must remain visibly colored')
            if guard is not None and pixels != guard:
                raise ValueError('later guard changed after clipping or shared-source edits')
            guard = pixels
    return dict(clipped_rgb_pixels=changed, visible_guard_rgb_pixels=len(guard)//3)


def load_expected(value):
    fixture = json.loads(value.read_text(encoding='utf-8-sig')) if isinstance(value, Path) else value
    if (fixture.get('schema') != 1 or fixture.get('status') != 'FROZEN_ORIGINAL' or
            fixture.get('original_sha256') != ORIGINAL_SHA256 or fixture.get('ordinals') != ORDINALS):
        raise ValueError('complete frozen original file-input observations required')
    if set(fixture.get('cases', {})) != {'gdi', 'wic'} or any(set(fixture['cases'][b]) != set(SUITES) for b in ('gdi', 'wic')):
        raise ValueError('complete immutable two-backend suite inventory required')
    for backend in ('gdi', 'wic'):
        for suite in SUITES:
            row = fixture['cases'][backend][suite]
            if row['record'].get('backend') != backend or row['record'].get('suite') != suite:
                raise ValueError('original case identity mismatch')
            audit_case(row['record'], suite, row['screenshots'])
        for suite in RENDER_SCENES:
            if suite.endswith('-full'):
                audit_render_pair(fixture['cases'][backend][suite], fixture['cases'][backend][suite[:-4] + 'cut'])
    return fixture


def run_case(probe, dll, fixtures, run_directory, backend, suite, role, expected=None):
    """One fresh process; exe and all mutable input files belong to this case."""
    probe, dll, fixtures, run_directory = (Path(p).resolve() for p in (probe, dll, fixtures, run_directory))
    if run_directory.exists():
        raise ValueError('preserve existing run directory: ' + str(run_directory))
    if suite not in SUITES or backend not in ('gdi', 'wic') or role not in ('original', 'rebuilt', 'linked'):
        raise ValueError('explicit suite, backend and role required')
    if role == 'linked' and suite == 'reload':
        raise ValueError('true reload belongs to the dynamic consumer')
    exe_dir = run_directory / 'exe'; exe_dir.mkdir(parents=True)
    executable = exe_dir / probe.name; shutil.copy2(probe, executable)
    loaded_dll = dll
    if role == 'linked':
        loaded_dll = exe_dir / dll.name; shutil.copy2(dll, loaded_dll)
    command = list(map(str, (executable, loaded_dll, run_directory / 'output', backend, fixtures, suite)))
    started = datetime.now(timezone.utc).isoformat()
    row = dict(status='FAIL', backend=backend, suite=suite, role=role, command=command,
               source_dll=str(dll), source_probe=str(probe), started_utc=started)
    try:
        process = subprocess.run(command, cwd=exe_dir, capture_output=True, timeout=180)
        (run_directory / 'stdout.log').write_bytes(process.stdout); (run_directory / 'stderr.log').write_bytes(process.stderr)
        stdout = process.stdout.decode('utf-8', errors='strict'); stderr = process.stderr.decode('utf-8', errors='strict')
        row['returncode'] = process.returncode
        record = json.loads((run_directory / 'output/receipt.json').read_text(encoding='utf-8'))
        original = record if role == 'original' else expected['record']
        row.update(validate_record(original, record, stdout, stderr, process.returncode, role))
        screenshots = {}
        if role == 'original':
            for name in captures(suite):
                width, height, pixels = read_bmp(run_directory / 'output' / (name + '.bmp'))
                rgb = b''.join(value.to_bytes(3, 'big') for value in pixels)
                screenshots[name] = dict(width=width, height=height, rgb=base64.b64encode(zlib.compress(rgb, 9)).decode('ascii'))
        else:
            screenshots = expected['screenshots']
        audit_case(record, suite, screenshots)
        row.update(verify_captures(run_directory / 'output', screenshots, captures(suite)))
        row['status'] = 'PASS'
    except subprocess.TimeoutExpired as error:
        (run_directory / 'stdout.log').write_bytes(error.stdout or b'')
        (run_directory / 'stderr.log').write_bytes(error.stderr or b'')
        row.update(error='native probe timeout; retained partial evidence', returncode=-999)
    except (OSError, ValueError, KeyError, TypeError) as error:
        row['error'] = str(error)
    row['finished_utc'] = datetime.now(timezone.utc).isoformat()
    (run_directory / 'run.json').write_text(json.dumps(row, ensure_ascii=False, indent=2) + '\n', encoding='utf-8')
    return row


def freeze_original(evidence, destination, overrides=None):
    """Consume successful fixed-gate runs, never a static or rebuilt draft."""
    evidence, destination = Path(evidence), Path(destination)
    if destination.exists():
        existing = json.loads(destination.read_text(encoding='utf-8-sig'))
        if existing.get('status') != 'UNMEASURED':
            raise ValueError('preserve existing frozen original')
    result = dict(schema=1, status='FROZEN_ORIGINAL', original_sha256=ORIGINAL_SHA256,
                  ordinals=ORDINALS, cases={'gdi': {}, 'wic': {}})
    for backend in ('gdi', 'wic'):
        for suite in SUITES:
            directory = Path((overrides or {}).get(backend + '/' + suite, evidence / backend / suite))
            receipt = json.loads((directory / 'run.json').read_text(encoding='utf-8'))
            if receipt.get('status') != 'PASS' or receipt.get('role') != 'original':
                raise ValueError('successful original execution required: ' + str(directory))
            record = json.loads((directory / 'output/receipt.json').read_text(encoding='utf-8'))
            validate_record(record, record, (directory / 'stdout.log').read_text(encoding='utf-8'),
                            (directory / 'stderr.log').read_text(encoding='utf-8'), receipt['returncode'], 'original')
            screenshots = {}
            for name in captures(suite):
                width, height, pixels = read_bmp(directory / 'output' / (name + '.bmp'))
                rgb = b''.join(value.to_bytes(3, 'big') for value in pixels)
                screenshots[name] = dict(width=width, height=height, rgb=base64.b64encode(zlib.compress(rgb, 9)).decode('ascii'))
            audit_case(record, suite, screenshots)
            verify_captures(directory / 'output', screenshots, captures(suite))
            result['cases'][backend][suite] = dict(record=record, screenshots=screenshots, evidence=str(directory))
    load_expected(result)
    destination.parent.mkdir(parents=True, exist_ok=True)
    destination.write_text(json.dumps(result, ensure_ascii=False, indent=2) + '\n', encoding='utf-8')
    return dict(status='FROZEN_ORIGINAL', cases=2*len(SUITES), output=str(destination))


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    sub = parser.add_subparsers(dest='action', required=True)
    run = sub.add_parser('run')
    for name in ('probe', 'dll', 'fixtures', 'evidence-dir'): run.add_argument('--' + name, type=Path, required=True)
    run.add_argument('--expected', type=Path)
    run.add_argument('--fresh-run', action='store_true', help='append a unique run directory for repeatable CTest use')
    run.add_argument('--backend', choices=('gdi', 'wic'), required=True)
    run.add_argument('--suite', choices=SUITES, required=True)
    run.add_argument('--role', choices=('original', 'rebuilt', 'linked'), required=True)
    freeze = sub.add_parser('freeze')
    freeze.add_argument('--evidence-dir', type=Path, required=True); freeze.add_argument('--output', type=Path, required=True)
    freeze.add_argument('--overrides', type=Path)
    args = parser.parse_args()
    if args.action == 'freeze':
        overrides = json.loads(args.overrides.read_text(encoding='utf-8')) if args.overrides else None
        print(json.dumps(freeze_original(args.evidence_dir, args.output, overrides), ensure_ascii=False)); return 0
    if args.role != 'original' and args.expected is None:
        parser.error('rebuilt and linked runs require --expected frozen original')
    expected = load_expected(args.expected)['cases'][args.backend][args.suite] if args.expected else None
    directory = args.evidence_dir
    if args.fresh_run:
        directory = directory / (datetime.now(timezone.utc).strftime('%Y%m%dT%H%M%S%f') + '-' + str(os.getpid()))
    row = run_case(args.probe, args.dll, args.fixtures, directory, args.backend, args.suite, args.role, expected)
    print(json.dumps(row, ensure_ascii=False)); return int(row['status'] != 'PASS')


if __name__ == '__main__': raise SystemExit(main())
