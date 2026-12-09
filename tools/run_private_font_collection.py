"""Run the 32 system-only cleanup inputs before private XCGUI probes."""
import argparse
import json
from pathlib import Path

from compare_private_font import need
from private_font_cases import collection_cases
from run_private_font_scenes import run_native


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--probe', type=Path, required=True)
    parser.add_argument('--font', type=Path, required=True)
    parser.add_argument('--evidence-dir', type=Path, required=True)
    parser.add_argument('--diagnostic', action='store_true', help='record all independent inputs after a native failure; never retry an input')
    parser.add_argument('--start-at', type=int, default=0, help='continue independent diagnostic inputs without repeating completed cases')
    args = parser.parse_args()
    evidence = args.evidence_dir.resolve()
    if evidence.exists(): raise ValueError('fresh collection evidence directory required')
    evidence.mkdir(parents=True)
    result = dict(stage='SYSTEM_COLLECTION_LIFETIME', status='FAIL', cases=[], failures=[])
    path = evidence / 'collection-receipt.json'
    for case in collection_cases():
        if case['number'] < args.start_at:
            continue
        output = evidence / str(case['number']) / 'c'
        record = run_native([args.probe, args.font, output, case['mode'], case['source'], case['level'], case['order']], output.parent / 'c.log')
        row = dict(input=case, process=record, status='FAIL')
        result['cases'].append(row)
        try:
            need(record['exit_code'] == 0 and record['process_ended'] and not record['timed_out'], 'system collection child did not exit successfully')
            log = Path(record['log']).read_text(encoding='utf-8-sig')
            for stage in ('destroy-font', 'destroy-family', 'destroy-collection', 'release-borrowed-input', 'shutdown', 'unload-gdiplus', 'normal-process-exit'):
                need('STAGE|' + stage + '\n' in log, 'missing system cleanup stage: ' + stage)
            need(log.count('RESULT=PASS\n') == 1 and 'NATIVE_EXCEPTION|' not in log and 'FAIL|' not in log, 'system cleanup failure marker')
            if case['level'] >= 1: need('FAMILY|XCPriv_20261207_A' in log, 'system private family differs')
            if case['level'] == 3: need((output / 'canvas.bgra').stat().st_size == 320 * 100 * 4, 'incomplete system draw canvas')
            row['status'] = 'PASS'
        except (OSError, ValueError) as error:
            row['error'] = str(error)
            result['failures'].append(case['number'])
        path.write_text(json.dumps(result, ensure_ascii=False, indent=2) + '\n', encoding='utf-8')
        if row['status'] != 'PASS' and not args.diagnostic: break
    if not result['failures'] and len(result['cases']) == len(collection_cases()) - args.start_at: result['status'] = 'PASS'
    path.write_text(json.dumps(result, ensure_ascii=False, indent=2) + '\n', encoding='utf-8')
    print(json.dumps({key: value for key, value in result.items() if key != 'cases'}, ensure_ascii=False))
    return int(result['status'] != 'PASS')


if __name__ == '__main__': raise SystemExit(main())
