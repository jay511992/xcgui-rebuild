"""Build fresh public-header/LIB consumers and verify the actual file-input package."""
import argparse
import json
from pathlib import Path
import shutil
import subprocess

from compare_image_file_inputs import load_expected, run_case
from image_file_inputs_inventory import SUITES


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    for name in ('package', 'build-dir', 'evidence-dir', 'cmake'):
        parser.add_argument('--' + name, type=Path, required=True)
    args = parser.parse_args()
    package, build, evidence = (p.resolve() for p in (args.package, args.build_dir, args.evidence_dir))
    if build.exists() or evidence.exists():
        raise ValueError('fresh build/evidence directories required; preserve previous results')
    source = build / 'source'; source.mkdir(parents=True); evidence.mkdir(parents=True)
    root = Path(__file__).resolve().parents[1]
    result = dict(schema=1, status='FAIL', package=str(package), records=[], cases=[])

    def command(label, values):
        values = [str(v) for v in values]
        process = subprocess.run(values, capture_output=True, timeout=180)
        (evidence / (label + '.stdout.log')).write_bytes(process.stdout)
        (evidence / (label + '.stderr.log')).write_bytes(process.stderr)
        result['records'].append(dict(step=label, command=values, returncode=process.returncode))
        if process.returncode:
            raise ValueError(label + ' failed; see raw logs')

    try:
        for name in ('XCGUI_rebuilt.dll', 'XCGUI_rebuilt.lib', 'xcgui_rebuild.h', 'xcgui_temp.h', 'xcgui_undocumented.h',
                     'fixtures/image_file_inputs_expected.json'):
            if not (package / name).is_file(): raise ValueError('missing package input: ' + name)
        for name in ('image_file_inputs_public_probe.cpp', 'image_file_inputs_render.cpp', 'image_file_inputs_probe.h',
                     'image_file_inputs_cases.h', 'image_file_inputs_native.cpp', 'image_file_inputs_native.h', 'oracle_support.h'):
            shutil.copy2(root / 'tests' / name, source / name)
        (source / 'CMakeLists.txt').write_text('''cmake_minimum_required(VERSION 3.20)
project(ImageFileInputsPublicConsumers LANGUAGES CXX)
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
foreach(role IN ITEMS dynamic linked)
    set(target xcgui_file_public_${role})
    add_executable(${target} image_file_inputs_public_probe.cpp image_file_inputs_render.cpp image_file_inputs_native.cpp)
    target_include_directories(${target} PRIVATE "${PACKAGE}")
    target_compile_definitions(${target} PRIVATE UNICODE _UNICODE WIN32_LEAN_AND_MEAN NOMINMAX)
    target_compile_options(${target} PRIVATE /W4 /WX /permissive- /EHsc /utf-8)
    target_link_libraries(${target} PRIVATE user32 gdi32 imm32 psapi bcrypt gdiplus windowscodecs ole32)
endforeach()
target_compile_definitions(xcgui_file_public_linked PRIVATE IMAGE_FILE_INPUTS_LINKED)
target_link_libraries(xcgui_file_public_linked PRIVATE "${PACKAGE}/XCGUI_rebuilt.lib")
''', encoding='utf-8')
        command('configure', [args.cmake, '-S', source, '-B', build / 'cmake', '-G', 'Visual Studio 17 2022', '-A', 'x64',
                              '-DPACKAGE:PATH=' + package.as_posix()])
        command('compile', [args.cmake, '--build', build / 'cmake', '--config', 'Release', '--parallel', '2'])
        expected = load_expected(package / 'fixtures/image_file_inputs_expected.json')
        for role in ('dynamic', 'linked'):
            executable = package / ('xcgui_file_public_' + role + '.exe')
            shutil.copy2(build / 'cmake/Release' / executable.name, executable)
            for backend in ('gdi', 'wic'):
                for suite in SUITES:
                    if role == 'linked' and suite == 'reload': continue
                    row = run_case(executable, package / 'XCGUI_rebuilt.dll', package / 'fixtures/image-file-inputs',
                                   evidence / role / backend / suite, backend, suite,
                                   'linked' if role == 'linked' else 'rebuilt', expected['cases'][backend][suite])
                    result['cases'].append(row)
                    print(json.dumps({key: row.get(key) for key in ('status', 'role', 'backend', 'suite', 'error')}), flush=True)
        cases = result['cases']; failed = [row for row in cases if row['status'] != 'PASS']
        result.update(status='FAIL' if failed else 'PASS', fresh_public_consumers=2, backend_processes=len(cases),
                      failed_cases=len(failed), actual_dynamic_unloads=sum(row.get('actual_dynamic_unloads', 0) for row in cases),
                      captures=sum(row.get('captures', 0) for row in cases),
                      compared_rgb_pixels=sum(row.get('compared_rgb_pixels', 0) for row in cases),
                      retained_contract={'templates.preinit-relative': 'legacy rebuilt succeeds; original fails; absolute fixture contents required'})
        if failed: result['error'] = '; '.join(row['backend'] + '/' + row['suite'] + ': ' + row['error'] for row in failed)
    except (OSError, ValueError, KeyError, subprocess.TimeoutExpired) as error:
        result['error'] = str(error)
    (evidence / 'package-receipt.json').write_text(json.dumps(result, ensure_ascii=False, indent=2) + '\n', encoding='utf-8')
    print(json.dumps({key: value for key, value in result.items() if key not in ('records', 'cases')}, ensure_ascii=False))
    return int(result['status'] != 'PASS')


if __name__ == '__main__': raise SystemExit(main())
