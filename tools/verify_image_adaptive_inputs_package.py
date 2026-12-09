"""Build fresh public-header/LIB consumers and validate both adaptive loaders in the package."""
import argparse
import json
from pathlib import Path
import shutil
import subprocess
from compare_image_adaptive_inputs import SUITES, validate, verify_captures


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    for name in ('package','build-dir','evidence-dir','cmake'):
        parser.add_argument('--'+name,type=Path,required=True)
    args = parser.parse_args()
    package,build,evidence = (p.resolve() for p in (args.package,args.build_dir,args.evidence_dir))
    evidence.mkdir(parents=True,exist_ok=True)
    source = build/'source'; source.mkdir(parents=True,exist_ok=True)
    root = Path(__file__).resolve().parents[1]
    records = []
    def run(label,command):
        command = [str(c) for c in command]
        process = subprocess.run(command,capture_output=True,timeout=180)
        (evidence/(label+'.stdout.log')).write_bytes(process.stdout)
        (evidence/(label+'.stderr.log')).write_bytes(process.stderr)
        records.append(dict(step=label,command=command,returncode=process.returncode))
        if process.returncode: raise ValueError(f'{label} exit={process.returncode}; see logs')
        return process
    result = dict(status='FAIL',package=str(package),records=records)
    try:
        for name in ('XCGUI_rebuilt.dll','XCGUI_rebuilt.lib','xcgui_rebuild.h','xcgui_temp.h','xcgui_undocumented.h',
                     'xcgui_image_inputs_resources.dll','fixtures/image_adaptive_inputs_expected.json',
                     'fixtures/image_adaptive_inputs_clip_expected.json','fixtures/image-inputs/exe.rc'):
            if not (package/name).is_file(): raise ValueError('missing package input: '+name)
        for name in ('image_adaptive_inputs_test.cpp','image_adaptive_inputs_cases.h','image_adaptive_inputs_main.h',
                     'image_inputs_native.cpp','image_native_test.h','oracle_support.h'):
            shutil.copy2(root/'tests'/name,source/name)
        (source/'CMakeLists.txt').write_text('''cmake_minimum_required(VERSION 3.20)
project(ImageAdaptiveInputsPublicConsumers LANGUAGES CXX RC)
set(CMAKE_CXX_STANDARD 17)
foreach(role IN ITEMS dynamic linked)
    set(target xcgui_image_adaptive_inputs_public_${role})
    add_executable(${target} image_adaptive_inputs_test.cpp image_inputs_native.cpp "${PACKAGE}/fixtures/image-inputs/exe.rc")
    target_include_directories(${target} PRIVATE "${PACKAGE}" "${PACKAGE}/fixtures/image-inputs")
    target_compile_definitions(${target} PRIVATE UNICODE _UNICODE WIN32_LEAN_AND_MEAN NOMINMAX)
    target_compile_options(${target} PRIVATE /W4 /WX /permissive- /EHsc /utf-8)
    target_link_libraries(${target} PRIVATE user32 gdi32 imm32 psapi bcrypt gdiplus windowscodecs ole32)
endforeach()
target_compile_definitions(xcgui_image_adaptive_inputs_public_linked PRIVATE IMAGE_ADAPTIVE_INPUTS_LINKED)
target_link_libraries(xcgui_image_adaptive_inputs_public_linked PRIVATE "${PACKAGE}/XCGUI_rebuilt.lib")
''',encoding='utf-8')
        run('configure',[args.cmake,'-S',source,'-B',build/'cmake','-G','Visual Studio 17 2022','-A','x64',
                         '-DPACKAGE='+package.as_posix()])
        run('compile',[args.cmake,'--build',build/'cmake','--config','Release','--parallel','2'])
        for role in ('dynamic','linked'):
            exe = package/f'xcgui_image_adaptive_inputs_public_{role}.exe'
            shutil.copy2(build/'cmake/Release'/exe.name,exe)
            for backend in ('gdi','wic'):
                for suite in SUITES:
                    label = f'{role}-{backend}-{suite}'; directory = evidence/label; directory.mkdir(exist_ok=True)
                    fixture_name = 'image_adaptive_inputs_clip_expected.json' if suite.startswith('clip') else 'image_adaptive_inputs_expected.json'
                    fixture = json.loads((package/'fixtures'/fixture_name).read_text(encoding='utf-8'))
                    process = run(label,[exe,package/'XCGUI_rebuilt.dll',directory,backend,
                        package/'fixtures/image-inputs',package/'xcgui_image_inputs_resources.dll',suite])
                    receipt = json.loads((directory/'receipt.json').read_text(encoding='utf-8'))
                    process_role = 'linked' if role == 'linked' else 'rebuilt'
                    checks = validate(process.stdout.decode('utf-8-sig'),process.stderr.decode('utf-8-sig'),
                                      process.returncode,fixture,receipt,backend,process_role,suite)
                    checks.update(verify_captures(directory,fixture,receipt,backend,suite))
                    records[-1]['validation'] = checks
        validations = [r['validation'] for r in records if 'validation' in r]
        result.update(status='PASS',fresh_public_consumers=2,backend_processes=len(validations),
                      actual_dynamic_unloads=sum(r['actual_unloads'] for r in validations),
                      captures=sum(r['captures'] for r in validations),
                      compared_rgb_pixels=sum(r['compared_rgb_pixels'] for r in validations))
    except (OSError,ValueError,KeyError,subprocess.TimeoutExpired) as error:
        result['error'] = str(error)
    (evidence/'package-receipt.json').write_text(json.dumps(result,ensure_ascii=False,indent=2)+'\n',encoding='utf-8')
    print(json.dumps({k:v for k,v in result.items() if k!='records'},ensure_ascii=False))
    return int(result['status'] != 'PASS')


if __name__ == '__main__': raise SystemExit(main())
