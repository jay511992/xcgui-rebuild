"""Compile fresh consumers against a real package's public headers and LIB, then run both backends."""
import argparse
import json
from pathlib import Path
import shutil
import subprocess

from compare_image_center import validate, verify_captures
from compare_image_renderer import RENDERER_STAGES


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--package', type=Path, required=True)
    parser.add_argument('--build-dir', type=Path, required=True)
    parser.add_argument('--evidence-dir', type=Path, required=True)
    parser.add_argument('--cmake', type=Path, required=True)
    args = parser.parse_args()
    package, build, evidence = (p.resolve() for p in (args.package, args.build_dir, args.evidence_dir))
    evidence.mkdir(parents=True, exist_ok=True)
    source = build / 'source'
    source.mkdir(parents=True, exist_ok=True)
    root = Path(__file__).resolve().parents[1]
    records = []

    def run(label, command):
        command = [str(x) for x in command]
        process = subprocess.run(command, capture_output=True, timeout=180)
        (evidence / (label + '.stdout.log')).write_bytes(process.stdout)
        (evidence / (label + '.stderr.log')).write_bytes(process.stderr)
        records.append(dict(step=label, command=command, returncode=process.returncode))
        if process.returncode:
            raise ValueError(f'{label} exit={process.returncode}; see {evidence}')
        return process

    result = dict(status='FAIL', package=str(package), records=records)
    try:
        for name in ('XCGUI_rebuilt.dll', 'XCGUI_rebuilt.lib', 'xcgui_rebuild.h', 'xcgui_temp.h', 'xcgui_undocumented.h'):
            if not (package / name).is_file():
                raise ValueError('missing package input: ' + name)
        for name in ('image_center_test.cpp', 'image_renderer_test.cpp', 'image_native_test.cpp', 'image_native_test.h', 'oracle_support.h'):
            shutil.copy2(root / 'tests' / name, source / name)
        cmake = '''cmake_minimum_required(VERSION 3.20)
project(ImageCenterPublicConsumer LANGUAGES CXX)
set(CMAKE_CXX_STANDARD 17)
foreach(role IN ITEMS dynamic linked renderer)
    set(target xcgui_image_center_public_${role})
    set(consumer_source image_center_test.cpp)
    if(role STREQUAL "renderer")
        set(consumer_source image_renderer_test.cpp)
    endif()
    add_executable(${target} ${consumer_source} image_native_test.cpp)
    target_include_directories(${target} PRIVATE "${PACKAGE}")
    target_compile_definitions(${target} PRIVATE UNICODE _UNICODE WIN32_LEAN_AND_MEAN NOMINMAX)
    target_compile_options(${target} PRIVATE /W4 /WX /permissive- /EHsc /utf-8)
    target_link_libraries(${target} PRIVATE user32 gdi32 imm32 psapi bcrypt gdiplus windowscodecs ole32)
endforeach()
target_compile_definitions(xcgui_image_center_public_linked PRIVATE IMAGE_CENTER_LINKED)
target_link_libraries(xcgui_image_center_public_linked PRIVATE "${PACKAGE}/XCGUI_rebuilt.lib")
'''
        (source / 'CMakeLists.txt').write_text(cmake, encoding='utf-8')
        run('configure', [args.cmake, '-S', source, '-B', build / 'cmake', '-G', 'Visual Studio 17 2022', '-A', 'x64',
                          '-DPACKAGE=' + package.as_posix()])
        run('compile', [args.cmake, '--build', build / 'cmake', '--config', 'Release', '--parallel', '4'])
        fixture = json.loads((package / 'fixtures/image_center_expected.json').read_text(encoding='utf-8'))
        for role in ('dynamic', 'linked'):
            exe = package / f'xcgui_image_center_public_{role}.exe'
            shutil.copy2(build / 'cmake/Release' / exe.name, exe)
            for backend in ('gdi', 'wic'):
                label = role + '-' + backend
                directory = evidence / label
                directory.mkdir(exist_ok=True)
                process = run(label, [exe, package / 'XCGUI_rebuilt.dll', directory, backend])
                receipt = json.loads((directory / 'receipt.json').read_text(encoding='utf-8'))
                mode = 'linked' if role == 'linked' else 'rebuilt'
                validation = validate(process.stdout.decode('utf-8-sig'), process.stderr.decode('utf-8-sig'),
                                      process.returncode, fixture, receipt, backend, mode)
                validation.update(verify_captures(directory, fixture, receipt, backend, mode))
                records[-1]['validation'] = validation
        renderer_fixture = json.loads((package / 'fixtures/image_renderer_expected.json').read_text(encoding='utf-8'))
        exe = package / 'xcgui_image_center_public_renderer.exe'
        shutil.copy2(build / 'cmake/Release' / exe.name, exe)
        for backend in ('gdi', 'wic'):
            label = 'renderer-' + backend
            directory = evidence / label
            directory.mkdir(exist_ok=True)
            process = run(label, [exe, package / 'XCGUI_rebuilt.dll', directory, backend])
            receipt = json.loads((directory / 'receipt.json').read_text(encoding='utf-8'))
            validation = validate(process.stdout.decode('utf-8-sig'), process.stderr.decode('utf-8-sig'),
                                  process.returncode, renderer_fixture, receipt, backend, 'rebuilt', RENDERER_STAGES)
            validation.update(verify_captures(directory, renderer_fixture, receipt, backend, 'rebuilt', RENDERER_STAGES))
            records[-1]['validation'] = validation
        result.update(status='PASS', dynamic_actual_unloads=4,
                      freshly_compiled_public_consumers=3, backend_processes=6,
                      center_processes=4, renderer_processes=2)
    except (OSError, ValueError, KeyError, subprocess.TimeoutExpired) as error:
        result['error'] = str(error)
    (evidence / 'package-receipt.json').write_text(json.dumps(result, ensure_ascii=False, indent=2) + '\n', encoding='utf-8')
    print(json.dumps({key: value for key, value in result.items() if key != 'records'}, ensure_ascii=False))
    return int(result['status'] == 'FAIL')


if __name__ == '__main__':
    raise SystemExit(main())
