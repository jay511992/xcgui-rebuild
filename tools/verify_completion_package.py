"""Exercise the delivered image and grouped-binding consumers and retain their evidence."""
import argparse
import json
from pathlib import Path
import re
import subprocess

from compare_adapter_images import validate as validate_images
from compare_grouped_data_oracle import validate as validate_grouped
from compare_listview_binding_oracle import validate as validate_binding
from compare_listview_image_binding import validate as validate_image_binding, verify_captures


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--package', type=Path, required=True)
    parser.add_argument('--evidence', type=Path, required=True)
    args = parser.parse_args()
    package, evidence = args.package.resolve(), args.evidence.resolve()
    evidence.mkdir(parents=True, exist_ok=True)
    dll = package / 'XCGUI_rebuilt.dll'
    records = {}

    def run(label, arguments):
        directory = evidence / label
        directory.mkdir(exist_ok=True)
        command = [str(value) for value in arguments]
        try:
            process = subprocess.run(command, cwd=package, capture_output=True, timeout=90)
        except subprocess.TimeoutExpired as error:
            (directory / 'stdout.log').write_bytes(error.stdout or b'')
            (directory / 'stderr.log').write_bytes(error.stderr or b'')
            (directory / 'process.json').write_text(json.dumps(dict(command=command, timed_out=True), indent=2), encoding='utf-8')
            raise
        (directory / 'stdout.log').write_bytes(process.stdout)
        (directory / 'stderr.log').write_bytes(process.stderr)
        (directory / 'process.json').write_text(json.dumps(dict(command=command, exit_code=process.returncode), indent=2), encoding='utf-8')
        stdout, stderr = process.stdout.decode('utf-8-sig'), process.stderr.decode('utf-8-sig')
        if process.returncode or stderr.strip():
            raise ValueError(f'{label}: exit={process.returncode}, stderr={stderr[:200]}')
        return stdout

    try:
        fixture_root = package / 'fixtures'
        image_fixture = json.loads((fixture_root / 'adapter_images_expected.json').read_text(encoding='utf-8'))
        for backend in ('gdi', 'd2d'):
            expected = image_fixture['ready-' + backend]
            for mode in ('dynamic', 'linked', 'unload'):
                name = {'dynamic':'test', 'linked':'package_test', 'unload':'unload_test'}[mode]
                command = [package / f'xcgui_adapter_image_{name}.exe']
                if mode != 'linked':
                    command += ['--rebuilt', dll]
                command += [backend]
                stdout = run(f'adapter-images-{backend}-{mode}', command)
                if mode == 'unload':
                    lines = stdout.replace('\r\n', '\n')
                    if not lines.endswith('UNLOAD_RESULT|cycles=9|passed=9\n'):
                        raise ValueError('nine actual image-cell unloads required')
                    cycles = lines.split('CYCLE|')[1:]
                    if len(cycles) != 9:
                        raise ValueError('missing unload cycle')
                    for number, cycle in enumerate(cycles):
                        index, output = cycle.split('\n', 1)
                        if index != str(number):
                            raise ValueError('reordered unload cycle')
                        validate_images(output.split('UNLOAD_RESULT|')[0], '', 0, expected)
                    records[f'adapter-images-{backend}-{mode}'] = dict(actual_unloads=9)
                else:
                    records[f'adapter-images-{backend}-{mode}'] = validate_images(stdout, '', 0, expected, linked=mode=='linked')
        grouped_fixture = json.loads((fixture_root / 'grouped_data_expected.json').read_text(encoding='utf-8'))
        stdout = run('grouped-data', [package / 'xcgui_grouped_data_test.exe', '--dll', dll])
        records['grouped-data'] = validate_grouped(stdout, '', 0, grouped_fixture, 'rebuilt')
        binding_fixture = json.loads((fixture_root / 'listview_binding_expected.json').read_text(encoding='utf-8'))
        for case, expected in binding_fixture['cases'].items():
            label = 'listview-' + case
            stdout = run(label, [package / 'xcgui_listview_binding_probe.exe', dll, evidence / label, case])
            records[label] = validate_binding(stdout, '', 0, expected)
        image_binding_fixture = json.loads((fixture_root / 'listview_image_binding_expected.json').read_text(encoding='utf-8'))
        image_cases = image_binding_fixture['cases']
        if set(image_cases) != {'gdi', 'wic', 'default-gdi', 'default-wic'}:
            raise ValueError('all four custom/default GDI/WIC image-template cases required')
        for case, expected in image_cases.items():
            label = 'listview-image-binding-' + case
            directory = evidence / label
            stdout = run(label, [package / 'xcgui_listview_image_binding_probe.exe', dll, directory, case])
            receipt = json.loads((directory / 'receipt.json').read_text(encoding='utf-8'))
            if receipt.get('case') != case:
                raise ValueError('image-template receipt case differs')
            records[label] = validate_image_binding(stdout, '', 0, expected, receipt)
            records[label]['captures'] = verify_captures(directory, expected, case=case)
        listview_completion = package / 'xcgui_listview_completion_probe.exe'
        for case in ('create-delete', 'end-delete', 'draw-delete', 'group-create-delete',
                     'group-end-delete', 'group-draw-delete', 'create-destroy',
                     'create-destroy-window', 'group-create-destroy-window'):
            label = 'listview-completion-' + case
            stdout = run(label, [listview_completion, dll, evidence / label, case])
            lines = stdout.splitlines()
            if not any(line.startswith('ACTION|callback=') for line in lines):
                raise ValueError(f'{case}: mutation callback was not exercised')
            if 'OBS|cleanup=0' not in lines or 'UNLOADED|1' not in lines:
                raise ValueError(f'{case}: cleanup or actual DLL unload missing')
            if not lines[-1].startswith('RESULT=PASS checks='):
                raise ValueError(f'{case}: missing PASS verdict')
            records[label] = dict(result=lines[-1], callback=True, actual_unload=True)
        label = 'listview-completion-growth'
        stdout = run(label, [listview_completion, dll, evidence / label, 'growth'])
        lines = stdout.splitlines()
        if 'OBS|growth=1105|cleanup=0' not in lines or 'UNLOADED|1' not in lines or not lines[-1].startswith('RESULT=PASS checks='):
            raise ValueError('1105-control growth did not preserve old handles and release every object')
        records[label] = dict(result=lines[-1], controls=1105, actual_unload=True)
        image_copy = package / 'xcgui_image_copy_package_test.exe'
        for backend, source_created, frame_created in (('gdi', 1, 1), ('d2d', 0, 0)):
            label = 'image-copy-failed-native-' + backend
            stdout = run(label, [image_copy, dll, backend, package / 'fixtures/image-inputs/pixels.png',
                                 'failed-native', 'rebuilt'])
            expected = [
                f'OBS|failed-native|frame=0|created={source_created}' +
                ('|size=0,0|bitmap=0|wic=0|refs=0|file=0' if source_created else ''),
                f'OBS|failed-native|frame=1|created={frame_created}' +
                ('|size=0,0|bitmap=0|wic=0|refs=1|file=0' if frame_created else ''),
            ]
            if [line for line in stdout.splitlines() if line.startswith('OBS|failed-native|')] != expected:
                raise ValueError(f'{backend}: failed-state native Bitmap differs in linked package')
            if not stdout.rstrip().splitlines()[-1].startswith('RESULT=PASS checks='):
                raise ValueError(f'{backend}: missing linked package PASS verdict')
            records[label] = dict(result=stdout.rstrip().splitlines()[-1], linked=True)
        for name in ('xcgui_listview_package_test', 'xcgui_listview_unload_test'):
            stdout = run(name, [package / (name + '.exe'), dll])
            ending = 'cycles=12 unloads=' + ('12' if name.endswith('unload_test') else '0')
            lines = stdout.splitlines()
            if not lines or not re.fullmatch(r'RESULT=PASS checks=[1-9][0-9]* ' + ending, lines[-1]):
                raise ValueError('complete ListView package cycle verdict required')
            if [line for line in lines if line.startswith('CYCLE|')] != [f'CYCLE|{n}|cleanup=0' for n in range(12)]:
                raise ValueError('all ListView package cycles must clean their handles')
            records[name] = dict(result=stdout.strip().splitlines()[-1])
        status, error = 'PASS', None
    except (OSError, ValueError, KeyError, subprocess.TimeoutExpired) as exc:
        status, error = 'FAIL', str(exc)
    (evidence / 'receipt.json').write_text(json.dumps(dict(status=status, error=error, records=records), ensure_ascii=False, indent=2), encoding='utf-8')
    print(json.dumps(dict(status=status, error=error, cases=len(records)), ensure_ascii=False))
    return status != 'PASS'


if __name__ == '__main__':
    raise SystemExit(main())
