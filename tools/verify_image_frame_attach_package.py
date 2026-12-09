"""Compile fresh public-header/LIB consumers and verify every attach package case."""
import argparse
import json
from pathlib import Path
import shutil
import subprocess

from compare_image_frame_attach import load_expected, run_case
from image_frame_attach_inventory import CASES

SOURCES = ('image_frame_attach_public_probe.cpp', 'image_frame_attach_cases.h',
           'image_file_inputs_native.cpp', 'image_file_inputs_native.h', 'oracle_support.h')
INPUTS = ('XCGUI_rebuilt.dll', 'XCGUI_rebuilt.lib', 'xcgui_rebuild.h', 'xcgui_temp.h', 'xcgui_undocumented.h')


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    for name in ('package', 'build-dir', 'evidence-dir', 'cmake'):
        parser.add_argument('--' + name, type=Path, required=True)
    mode = parser.add_mutually_exclusive_group()
    mode.add_argument('--compile-only', action='store_true')
    mode.add_argument('--run-only', action='store_true')
    args = parser.parse_args()
    package, build, evidence = (path.resolve() for path in (args.package, args.build_dir, args.evidence_dir))
    root = Path(__file__).resolve().parents[1]
    if evidence.exists(): raise ValueError('fresh evidence directory required')
    evidence.mkdir(parents=True)
    result = dict(schema=1, status='FAIL', package=str(package), records=[], cases=[])

    def command(label, values):
        values = [str(value) for value in values]
        process = subprocess.run(values, capture_output=True, timeout=180)
        (evidence / (label + '.stdout.log')).write_bytes(process.stdout)
        (evidence / (label + '.stderr.log')).write_bytes(process.stderr)
        result['records'].append(dict(step=label, command=values, returncode=process.returncode))
        if process.returncode: raise ValueError(label + ' failed; see logs')

    try:
        for name in INPUTS:
            if not (package / name).is_file(): raise ValueError('missing package input: ' + name)
        source = build / 'source'; captured = build / 'package-inputs'
        if not args.run_only:
            if build.exists(): raise ValueError('fresh consumer build directory required')
            source.mkdir(parents=True); captured.mkdir()
            for name in SOURCES: shutil.copy2(root / 'tests' / name, source / name)
            for name in INPUTS: shutil.copy2(package / name, captured / name)
            (source / 'CMakeLists.txt').write_text('''cmake_minimum_required(VERSION 3.20)
project(ImageFrameAttachPublicConsumers LANGUAGES CXX)
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
foreach(role IN ITEMS dynamic linked)
    set(target xcgui_attach_public_${role})
    add_executable(${target} image_frame_attach_public_probe.cpp image_file_inputs_native.cpp)
    target_include_directories(${target} PRIVATE "${PACKAGE}")
    target_compile_definitions(${target} PRIVATE UNICODE _UNICODE WIN32_LEAN_AND_MEAN NOMINMAX)
    target_compile_options(${target} PRIVATE /W4 /WX /permissive- /EHsc /utf-8)
    target_link_libraries(${target} PRIVATE user32 gdi32 imm32 psapi bcrypt gdiplus windowscodecs ole32)
endforeach()
target_compile_definitions(xcgui_attach_public_linked PRIVATE IMAGE_FRAME_ATTACH_LINKED)
target_link_libraries(xcgui_attach_public_linked PRIVATE "${PACKAGE}/XCGUI_rebuilt.lib")
''', encoding='utf-8')
            command('configure', [args.cmake, '-S', source, '-B', build / 'cmake', '-G', 'Visual Studio 17 2022', '-A', 'x64',
                                  '-DPACKAGE:PATH=' + package.as_posix()])
            command('compile', [args.cmake, '--build', build / 'cmake', '--config', 'Release', '--parallel', '2'])
        # Resuming runtime must use the exact sources and package that compiled.
        for name in SOURCES:
            if (source / name).read_bytes() != (root / 'tests' / name).read_bytes():
                raise ValueError('consumer source changed; fresh build required: ' + name)
        for name in INPUTS:
            if (captured / name).read_bytes() != (package / name).read_bytes():
                raise ValueError('package changed; fresh build required: ' + name)
        for role in ('dynamic', 'linked'):
            name = 'xcgui_attach_public_' + role + '.exe'
            shutil.copy2(build / 'cmake/Release' / name, package / name)
        if args.compile_only:
            result.update(status='COMPILED_RUNTIME_PENDING', fresh_public_consumers=2, native_executions=0)
        else:
            expected = load_expected(package / 'fixtures/image_frame_attach_expected.json')
            for role in ('dynamic', 'linked'):
                for backend in ('gdi', 'wic'):
                    for case in CASES:
                        row = run_case(package / ('xcgui_attach_public_' + role + '.exe'), package / 'XCGUI_rebuilt.dll',
                                       evidence / role / backend / case, backend, case,
                                       'rebuilt' if role == 'dynamic' else 'linked', expected['cases'][backend][case])
                        result['cases'].append(row)
                        print(json.dumps({key: row.get(key) for key in ('status', 'role', 'backend', 'case', 'error')}), flush=True)
                        if row['status'] != 'PASS': raise ValueError('package case failed; preserve evidence: ' + backend + '/' + case)
            result.update(status='PASS', fresh_public_consumers=2, backend_processes=len(result['cases']),
                          actual_dynamic_unloads=sum(row['actual_dynamic_unloads'] for row in result['cases']),
                          observations=sum(row['observations'] for row in result['cases']))
    except (OSError, ValueError, KeyError, subprocess.TimeoutExpired) as error:
        result['error'] = str(error)
    (evidence / 'package-receipt.json').write_text(json.dumps(result, ensure_ascii=False, indent=2) + '\n', encoding='utf-8')
    print(json.dumps({key: value for key, value in result.items() if key not in ('records', 'cases')}, ensure_ascii=False))
    return int(result['status'] not in ('PASS', 'COMPILED_RUNTIME_PENDING'))


if __name__ == '__main__': raise SystemExit(main())
