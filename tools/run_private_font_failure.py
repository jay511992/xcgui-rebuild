"""Fault/recovery child plus independent post-exit font-file release check."""
import argparse
import json
from pathlib import Path
from run_private_font_scenes import run_native, exclusive_after_process


def main():
    p = argparse.ArgumentParser(description=__doc__)
    for name in ('probe', 'fixtures', 'evidence-dir'):
        p.add_argument('--' + name, required=True, type=Path)
    p.add_argument('--backend', required=True, choices=('gdi', 'dwrite'))
    a = p.parse_args()
    out = a.evidence_dir.resolve()
    if out.exists(): raise ValueError('fresh fault evidence directory required')
    out.mkdir(parents=True)
    process = run_native([a.probe, a.fixtures, out / 'w', a.backend], out / 'probe.log', timeout=180)
    result = dict(status='FAIL', process=process)
    if process['exit_code'] == 0 and not process['timed_out']:
        result['files_after_process'] = {name: exclusive_after_process(out / 'w' / name)
                                        for name in ('private-witness.ttf', 'bad-font.bin')}
        if all(row['released'] for row in result['files_after_process'].values()): result['status'] = 'PASS'
    (out / 'receipt.json').write_text(json.dumps(result, ensure_ascii=False, indent=2), encoding='utf-8')
    print(json.dumps(result, ensure_ascii=False))
    return int(result['status'] != 'PASS')


if __name__ == '__main__': raise SystemExit(main())
