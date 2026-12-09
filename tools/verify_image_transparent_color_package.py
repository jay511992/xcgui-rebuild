"""Build public-header/LIB consumers and check every transparent_color case in the actual package."""
import argparse
import json
from pathlib import Path
import shutil
import subprocess
from compare_image_transparent_color import SUITES, run_case


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    for name in ('package', 'build-dir', 'evidence-dir', 'cmake'):
        parser.add_argument('--'+name, type=Path, required=True)
    parser.add_argument('--clip-only', action='store_true', help='T1 repair: run only the affected clip family')
    args = parser.parse_args()
    package, build, evidence = (p.resolve() for p in (args.package,args.build_dir,args.evidence_dir))
    evidence.mkdir(parents=True,exist_ok=True)
    source = build/'source'; source.mkdir(parents=True,exist_ok=True)
    root = Path(__file__).resolve().parents[1]
    records, cases = [], []
    result = dict(status='FAIL', package=str(package), records=records, cases=cases)
    def run(label, command):
        command = [str(v) for v in command]
        process = subprocess.run(command,capture_output=True,timeout=180)
        (evidence/(label+'.stdout.log')).write_bytes(process.stdout)
        (evidence/(label+'.stderr.log')).write_bytes(process.stderr)
        records.append(dict(step=label,command=command,returncode=process.returncode))
        if process.returncode: raise ValueError(f'{label} exit={process.returncode}; see logs')
    try:
        for name in ('XCGUI_rebuilt.dll','XCGUI_rebuilt.lib','xcgui_rebuild.h','xcgui_temp.h','xcgui_undocumented.h',
                     'fixtures/image_transparent_color_expected.json'):
            if not (package/name).is_file(): raise ValueError('missing package input: '+name)
        for name in ('image_transparent_color_public_probe.cpp','image_transparent_color_cases.h','image_native_test.cpp',
                     'image_native_test.h','oracle_support.h'):
            shutil.copy2(root/'tests'/name,source/name)
        (source/'CMakeLists.txt').write_text('''cmake_minimum_required(VERSION 3.20)
project(ImageTransparentColorPublicConsumers LANGUAGES CXX)
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
foreach(role IN ITEMS dynamic linked)
    set(target xcgui_trancolor_public_${role})
    add_executable(${target} image_transparent_color_public_probe.cpp image_native_test.cpp)
    target_include_directories(${target} PRIVATE "${PACKAGE}")
    target_compile_definitions(${target} PRIVATE UNICODE _UNICODE WIN32_LEAN_AND_MEAN NOMINMAX)
    target_compile_options(${target} PRIVATE /W4 /WX /permissive- /EHsc /utf-8)
    target_link_libraries(${target} PRIVATE user32 gdi32 imm32 psapi bcrypt gdiplus windowscodecs ole32)
endforeach()
target_compile_definitions(xcgui_trancolor_public_linked PRIVATE IMAGE_TRANSPARENT_COLOR_LINKED)
target_link_libraries(xcgui_trancolor_public_linked PRIVATE "${PACKAGE}/XCGUI_rebuilt.lib")
''', encoding='utf-8')
        run('configure',[args.cmake,'-S',source,'-B',build/'cmake','-G','Visual Studio 17 2022','-A','x64',
                         '-DPACKAGE:PATH='+package.as_posix()])
        run('compile',[args.cmake,'--build',build/'cmake','--config','Release','--parallel','2'])
        fixture=json.loads((package/'fixtures/image_transparent_color_expected.json').read_text(encoding='utf-8'))
        for role in ('dynamic','linked'):
            exe=package/f'xcgui_trancolor_public_{role}.exe'
            shutil.copy2(build/'cmake/Release'/exe.name,exe)
            for backend in ('gdi','wic'):
                for suite in (['clip'] if args.clip_only else SUITES):
                    row=run_case(exe,package/'XCGUI_rebuilt.dll',package/'fixtures/image-transparent-color',
                        evidence/f'{role}-{backend}'/suite,fixture,backend,suite,'linked' if role=='linked' else 'rebuilt')
                    cases.append(row)
        failures = [r for r in cases if r['status'] != 'PASS']
        result.update(status='FAIL' if failures else 'PASS',fresh_public_consumers=2,backend_processes=len(cases),
            suite_selection='clip' if args.clip_only else 'all-six-modes',
            failed_cases=len(failures),actual_dynamic_unloads=sum(r.get('actual_unloads',0) for r in cases),
            captures=sum(r.get('captures',0) for r in cases),compared_rgb_pixels=sum(r.get('compared_rgb_pixels',0) for r in cases))
        if failures: result['error'] = '; '.join(f'{r["role"]}/{r["backend"]}/{r["suite"]}: {r["error"]}' for r in failures)
    except (OSError,ValueError,KeyError,subprocess.TimeoutExpired) as error:
        result['error']=str(error)
    (evidence/'package-receipt.json').write_text(json.dumps(result,ensure_ascii=False,indent=2)+'\n',encoding='utf-8')
    print(json.dumps({k:v for k,v in result.items() if k not in ('cases','records')},ensure_ascii=False))
    return int(result['status']!='PASS')


if __name__=='__main__': raise SystemExit(main())
