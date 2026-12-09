"""Compare isolated coordinate/color-fill calls, guards and complete caller BGRA buffers."""
from __future__ import annotations

import argparse
from datetime import datetime, timezone
import hashlib
import json
import os
from pathlib import Path
import re
import struct
import subprocess
import sys

sys.dont_write_bytecode = True
ORIGINAL_SHA256 = 'fd3e5d32244633d77342265b7e210486678219a06d3fc630049f6dab0e1f880d'
APIS = ('XDraw_ConvRect', 'XDraw_ConvXY')
CASES = ('positive', 'zero', 'negative', 'mixed', 'coordinate-extremes', 'offset-extremes',
         'both-min', 'both-max', 'inverted', 'degenerate')
BACKGROUND = bytes((0x11, 0x22, 0x33, 0xa7)) * (64 * 64)
GUARDS = (0x0123456789abcdef, 0xfedcba9876543210)
COLOR_APIS = ('XDraw_FillRectColor', 'XDraw_FillRectColorF')
COLOR_CASES = ('red255', 'red128', 'red0', 'offset', 'transparent', 'transparent-half',
               'channels', 'reverse-x', 'reverse-y', 'zero-width', 'zero-height', 'quarter', 'three-quarter')
GRAY = bytes((128, 128, 128, 255))

def sha256(path: Path) -> str:
    return hashlib.sha256(path.read_bytes()).hexdigest()

def artifacts(directory: Path) -> dict[str, Path]:
    result = {p.name: p for p in directory.iterdir() if p.is_file()}
    expected = {f'coords.{stage}.bgra' for stage in ('before', 'destroy', 'caller-owned')}
    expected |= {f'{case}.{stage}.bgra' for case in CASES for stage in ('rect', 'xy')}
    expected |= {f'{case}.{stage}.{kind}' for case in CASES for stage in ('before', 'after') for kind in ('rect', 'xy')}
    if result.keys() != expected:
        raise ValueError(f'{directory}: artifact set differs; missing={sorted(expected-result.keys())}, extra={sorted(result.keys()-expected)}')
    for name, path in result.items():
        data = path.read_bytes()
        if name.endswith('.bgra'):
            if data != BACKGROUND:
                raise ValueError(f'{name}: complete 16384-byte literal caller BGRA changed')
        else:
            fmt = '<QiiiiQ' if name.endswith('.rect') else '<QiiQ'
            if len(data) != struct.calcsize(fmt):
                raise ValueError(f'{name}: guard/backing size differs')
            fields = struct.unpack(fmt, data)
            if (fields[0], fields[-1]) != GUARDS:
                raise ValueError(f'{name}: 64-bit guard corruption')
    for case in CASES:
        if result[f'{case}.before.xy'].read_bytes() != result[f'{case}.after.xy'].read_bytes():
            raise ValueError(f'{case}: by-value XY caller backing changed')
    return result

def color_artifacts(directory: Path) -> dict[str, Path]:
    result = {p.name: p for p in directory.iterdir() if p.is_file()}
    cases = [f'{kind}-{case}' for kind in ('I', 'F') for case in COLOR_CASES]
    stages = ('baseline', 'draw', 'flush', 'brush', 'destroy')
    expected = {f'{case}.{stage}.bgra' for case in cases for stage in stages}
    expected |= {f'{case}.{stage}.rect' for case in cases for stage in ('before', 'after')}
    if result.keys() != expected:
        raise ValueError(f'{directory}: color artifact set differs; missing={sorted(expected-result.keys())}, extra={sorted(result.keys()-expected)}')
    for case in cases:
        kind, name = case.split('-', 1)
        before = result[f'{case}.before.rect'].read_bytes()
        after = result[f'{case}.after.rect'].read_bytes()
        if len(before) != 32 or before != after or (struct.unpack_from('<Q', before)[0], struct.unpack_from('<Q', before, 24)[0]) != GUARDS:
            raise ValueError(f'{case}: complete input/guards changed')
        coords = {'reverse-x': (28,16,12,30), 'reverse-y': (12,30,28,16),
                  'zero-width': (12,16,12,30), 'zero-height': (12,16,28,16)}.get(name, (12,16,28,30))
        fraction = {'quarter': .25, 'three-quarter': .75}.get(name, 0) if kind == 'F' else 0
        expected_input = struct.pack('<Q' + ('ffff' if kind == 'F' else 'iiii') + 'Q',
                                     GUARDS[0], *(v + fraction if kind == 'F' else v for v in coords), GUARDS[1])
        if before != expected_input:
            raise ValueError(f'{case}: wrong literal guarded input')
        color = {'red128': bytes((64,64,192,255)), 'red0': GRAY,
                 'transparent': bytes((1,1,255,255)), 'transparent-half': bytes((64,64,192,255)),
                 'channels': bytes((86,52,18,255))}.get(name, bytes((0,0,255,255)))
        reverse = name.startswith('reverse-')
        empty = reverse or name.startswith('zero-')
        for stage in stages:
            data = result[f'{case}.{stage}.bgra'].read_bytes()
            if len(data) != 16384:
                raise ValueError(f'{case}.{stage}: incomplete BGRA buffer')
            if stage == 'baseline' or (stage in ('draw', 'flush') and empty):
                wanted = GRAY * 4096
            else:
                brush = stage in ('brush', 'destroy')
                pixel = bytes((0,255,0,255)) if brush and reverse else color
                # Literal original observations: both positive fractions ceil;
                # the subsequent plain FillRect uses the integral input.
                bounds = (9,12,25,26) if name == 'offset' else (
                    (13,17,29,31) if fraction and not brush else (12,16,28,30))
                left, top, right, bottom = bounds
                wanted = b''.join(pixel if left <= x < right and top <= y < bottom else GRAY
                                  for y in range(64) for x in range(64))
            if data != wanted:
                raise ValueError(f'{case}.{stage}: full literal pixels/bounds/brush state differ')
    return result


def compare_artifacts(left: Path, right: Path, case: str = 'coords') -> list[dict]:
    inspect = artifacts if case == 'coords' else color_artifacts
    a, b = inspect(left), inspect(right)
    comparisons = []
    for name in sorted(a):
        first, second = a[name].read_bytes(), b[name].read_bytes()
        if first != second:
            raise ValueError(f'{name}: original/rebuilt caller bytes differ')
        row = dict(name=name, bytes=len(first), equal=True)
        if case == 'coords':
            row.update(leftSha256=sha256(a[name]), rightSha256=sha256(b[name]))
        comparisons.append(row)
    return comparisons

def run(role: str, exe: Path, root: Path, original_dll: Path, case: str = 'coords') -> dict:
    directory = root / role
    directory.mkdir()
    command = [str(exe), '--case', case, '--evidence-dir', str(directory / 'artifacts')]
    if role == 'original':
        command += ['--original-dll', str(original_dll)]
    stdout, stderr = directory / 'stdout.log', directory / 'stderr.log'
    env = dict(os.environ, PYTHONUTF8='1', PYTHONIOENCODING='utf-8', PYTHONDONTWRITEBYTECODE='1')
    with stdout.open('wb') as out, stderr.open('wb') as err:
        process = subprocess.Popen(command, cwd=exe.parent, env=env, stdout=out, stderr=err)
        try:
            code = process.wait(timeout=45)
        except subprocess.TimeoutExpired:
            process.kill()
            process.wait(timeout=5)
            code = 124
    text = stdout.read_text(encoding='utf-8', errors='replace')
    return dict(role=role, executable=str(exe), executableSha256=sha256(exe), command=command,
                pid=process.pid, exitCode=code, stdout=str(stdout), stderr=str(stderr),
                stdoutSha256=sha256(stdout), stderrSha256=sha256(stderr),
                observations=[line for line in text.splitlines() if line.startswith(('OBS|', 'OWNERSHIP|', 'ABI|'))],
                imageRecords=[line for line in text.splitlines() if line.startswith(('IMAGE|', 'ORIGINAL_LOAD|'))],
                calls={name:int(count) for name,count in re.findall(r'^CALL\|(\w+)\|count=(\d+)$',text,re.M)},
                verdicts=[line for line in text.splitlines() if line.startswith('RESULT=')],
                artifacts=str(directory / 'artifacts'))

def main() -> int:
    parser = argparse.ArgumentParser(description=__doc__)
    for name in ('original', 'rebuilt', 'original-dll', 'evidence-dir'):
        parser.add_argument('--' + name, type=Path, required=True)
    parser.add_argument('--case', choices=['coords', 'fill-color'], default='coords')
    args = parser.parse_args()
    if not args.original_dll.is_absolute() or not args.evidence_dir.is_absolute():
        parser.error('--original-dll and --evidence-dir must be absolute')
    root = args.evidence_dir.resolve()
    root.mkdir(parents=True, exist_ok=True)
    execution = root / ('run-' + datetime.now(timezone.utc).strftime('%Y%m%dT%H%M%S%fZ') + f'-{os.getpid()}')
    execution.mkdir()
    problems, results, comparisons, pe_records = [], [], [], []
    original_dll = args.original_dll.resolve()
    apis, calls, observations = (APIS, 10, 13) if args.case == 'coords' else (COLOR_APIS, 13, 29)
    fixture_count = 10 if args.case == 'coords' else 26
    try:
        original_hash = sha256(original_dll)
        if original_hash != ORIGINAL_SHA256:
            raise ValueError(f'approved original SHA256 mismatch: {original_hash}')
        # Same repository-local offline PE reader used by the normal build;
        # the comparison tool itself never loads a DLL.
        from check_binary import PEImage
        for role, path in (('original', args.original), ('rebuilt', args.rebuilt)):
            image = PEImage(path)
            imports = {name.casefold() for name in image.import_dlls()}
            if image.machine != 0x8664 or image.format != 'PE32+' or any(image.directories[13]):
                raise ValueError(f'{role}: wrong architecture or delayed imports')
            if 'xcgui.dll' in imports or (role == 'original' and 'xcgui_rebuilt.dll' in imports):
                raise ValueError(f'{role}: disallowed static XCGUI import')
            if role == 'rebuilt' and 'xcgui_rebuilt.dll' not in imports:
                raise ValueError('normal test lacks actual rebuilt LIB import')
            pe_records.append(dict(role=role, imports=sorted(imports), x64=True, delayImports=False))
        for role, path in (('original', args.original), ('rebuilt', args.rebuilt)):
            result = run(role, path.resolve(), execution, original_dll, args.case)
            results.append(result)
            if result['exitCode'] or len(result['verdicts']) != 1 or not result['verdicts'][0].startswith('RESULT=PASS '):
                raise ValueError(f'{role}: probe failed; see {result["stdout"]} and {result["stderr"]}')
            if result['calls'] != {name:calls for name in apis}:
                raise ValueError(f'{role}: missing/wrong actual helper call counts')
            expected_phase = f'IMAGE|phase=bound|original={int(role=="original")}|rebuilt={int(role=="rebuilt")}'
            if expected_phase not in result['imageRecords']:
                raise ValueError(f'{role}: missing correct live image isolation')
            if role == 'original' and not any(line.startswith('ORIGINAL_LOAD|sha256=' + ORIGINAL_SHA256 + '|') for line in result['imageRecords']):
                raise ValueError('original probe lacks SHA-gated load record')
            if len(result['observations']) != observations or sum(line.startswith('OBS|') for line in result['observations']) != fixture_count:
                raise ValueError(f'{role}: missing fixture/ownership/ABI observations')
        if results[0]['observations'] != results[1]['observations']:
            raise ValueError('original/rebuilt observations differ')
        comparisons = compare_artifacts(Path(results[0]['artifacts']), Path(results[1]['artifacts']), args.case)
        if sha256(original_dll) != original_hash:
            raise ValueError('original DLL changed during execution')
    except (OSError, ValueError, ImportError) as error:
        problems.append(str(error))
    report = dict(schema='xcgui-draw-helpers-v1', case=args.case, originalDll=str(original_dll),
                  expectedOriginalSha256=ORIGINAL_SHA256, isolatedProcesses=True,
                  pe=pe_records, results=results, comparisons=comparisons,
                  observationsCompared=(len(results[0]['observations']) if len(results)==2 else 0),
                  bytesCompared=sum(item['bytes'] for item in comparisons), problems=problems)
    text = json.dumps(report, ensure_ascii=False, indent=2) + '\n'
    (execution / 'comparison.json').write_text(text, encoding='utf-8')
    (root / 'comparison.json').write_text(text, encoding='utf-8')
    if problems:
        print('FAIL ' + '; '.join(problems), file=sys.stderr)
        return 1
    print(f'PASS {args.case}: 2 APIs x {calls} actual calls/side; {observations} observations; {len(comparisons)} complete artifacts; '
          f'{report["bytesCompared"]} bytes; 0 differences; evidence {root / "comparison.json"}')
    return 0

if __name__ == '__main__':
    raise SystemExit(main())
