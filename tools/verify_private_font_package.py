"""Fresh private-font public-header/LIB consumers; compilation can run offline."""
import argparse
import json
from pathlib import Path
import shutil
import subprocess

from compare_private_font import REQUIRED_CASES, compare_suite
from run_private_font_scenes import run_native, run_probe
from private_font_cases import FIXTURES, PUBLIC_PROBES, case_output, contract_cases, scene_cases
from run_private_font_contract import check_contract, compare_contract, read_reference, compare_bridge_scenes

INPUTS = ('XCGUI_rebuilt.dll', 'XCGUI_rebuilt.lib', 'xcgui_rebuild.h', 'xcgui_temp.h', 'xcgui_undocumented.h',
          'xcgui_font_private_resources.dll')
SOURCES = ('font_private_inputs_probe.cpp', 'oracle_support.h')


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    for name in ('package', 'build-dir', 'evidence-dir', 'cmake', 'output-root'):
        parser.add_argument('--' + name, required=True, type=Path)
    parser.add_argument('--expected', type=Path)
    parser.add_argument('--contract-expected', type=Path)
    mode = parser.add_mutually_exclusive_group()
    mode.add_argument('--compile-only', action='store_true')
    mode.add_argument('--run-only', action='store_true')
    args = parser.parse_args()
    package, build, evidence = (value.resolve() for value in (args.package, args.build_dir, args.evidence_dir))
    root = Path(__file__).resolve().parents[1]
    if evidence.exists(): raise ValueError('fresh evidence directory required')
    evidence.mkdir(parents=True)
    result = dict(status='FAIL', package=str(package), records=[], native_executions=0)

    def command(label, values):
        record = dict(step=label, **run_native(values, evidence / (label + '.log'), timeout=180))
        result['records'].append(record)
        if record['exit_code'] != 0 or record['timed_out']:
            raise ValueError(label + ' failed; see saved log')

    try:
        fixtures = package / 'fixtures/font-private'
        for name in INPUTS:
            if not (package / name).is_file(): raise ValueError('missing package input: ' + name)
        source, captured = build / 's', build / 'i'
        if not args.run_only:
            if build.exists(): raise ValueError('fresh public consumer build required')
            source.mkdir(parents=True); captured.mkdir()
            for name in SOURCES: shutil.copy2(root / 'tests' / name, source / name)
            for name in INPUTS: shutil.copy2(package / name, captured / name)
            for name in FIXTURES: shutil.copy2(fixtures / name, captured / name)
            rc = '#pragma code_page(65001)\n#include <windows.h>\n'
            for rid, resource_type, name in ((301, 'RCDATA', 'private-witness.ttf'), (302, 'XCFONT', 'private-witness.ttf'), (303, 'RCDATA', 'bad-font.bin')):
                rc += f'{rid} {resource_type} "{(fixtures / name).as_posix()}"\n'
            (source / 'fixture.rc').write_text(rc, encoding='utf-8')
            (source / 'CMakeLists.txt').write_text('''cmake_minimum_required(VERSION 3.20)
project(PrivateFontPackageConsumers LANGUAGES CXX RC)
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
foreach(role IN ITEMS dynamic linked)
    if(role STREQUAL "dynamic")
        set(target fpd)
    else()
        set(target fpl)
    endif()
    add_executable(${target} font_private_inputs_probe.cpp fixture.rc)
    target_include_directories(${target} PRIVATE "${PACKAGE}")
    target_compile_definitions(${target} PRIVATE UNICODE _UNICODE WIN32_LEAN_AND_MEAN NOMINMAX FONT_PRIVATE_TASK_ROOT="${OUTPUT_ROOT}")
    target_compile_options(${target} PRIVATE /W4 /WX /permissive- /EHsc /utf-8)
    target_link_libraries(${target} PRIVATE user32 gdi32 gdiplus psapi bcrypt)
endforeach()
target_compile_definitions(fpl PRIVATE FONT_PRIVATE_LINKED)
target_link_libraries(fpl PRIVATE "${PACKAGE}/XCGUI_rebuilt.lib")
''', encoding='utf-8')
            command('configure', [args.cmake, '-S', source, '-B', build / 'b', '-G', 'Visual Studio 17 2022', '-A', 'x64',
                                  '-DPACKAGE:PATH=' + package.as_posix(), '-DOUTPUT_ROOT:PATH=' + args.output_root.resolve().as_posix()])
            command('compile', [args.cmake, '--build', build / 'b', '--config', 'Release', '--parallel', '2'])
        for name in SOURCES:
            if (source / name).read_bytes() != (root / 'tests' / name).read_bytes(): raise ValueError('public consumer source changed: ' + name)
        for name in INPUTS:
            if (captured / name).read_bytes() != (package / name).read_bytes(): raise ValueError('package input changed: ' + name)
        for name in FIXTURES:
            if (captured / name).read_bytes() != (fixtures / name).read_bytes(): raise ValueError('fixture changed: ' + name)
        for role in ('dynamic', 'linked'):
            name = PUBLIC_PROBES[role]
            shutil.copy2(build / 'b/Release' / name, package / name)
        if args.compile_only:
            result.update(status='COMPILED_RUNTIME_PENDING', fresh_consumers=2)
        else:
            if args.expected is None or args.contract_expected is None:
                raise ValueError('paired original scene and contract receipts required for runtime acceptance')
            expected = json.loads(args.expected.read_text(encoding='utf-8-sig'))
            if expected.get('status') != 'PASS' or expected.get('stage') != 'NATIVE_PAIRED_RUN':
                raise ValueError('only an accepted native paired receipt can establish package behavior')
            originals = {row['id']: row for row in expected['cases']}
            contracts = json.loads(args.contract_expected.read_text(encoding='utf-8-sig'))
            if contracts.get('status') != 'PASS' or contracts.get('stage') != 'NATIVE_CONTRACT_RUN':
                raise ValueError('accepted native paired contract receipt required')
            contract_originals = {row['input']['id']: row for row in contracts['cases']}
            for role in ('dynamic', 'linked'):
                receipt = dict(stage='NATIVE_PAIRED_RUN', cases=[])
                for case in scene_cases():
                    backend, source_name, lifetime = (case[key] for key in ('backend', 'source', 'lifetime'))
                    record = run_probe(package / PUBLIC_PROBES[role], package / 'XCGUI_rebuilt.dll',
                                       fixtures, package / 'xcgui_font_private_resources.dll', case_output(evidence / role[0], case, 'c'),
                                       backend, source_name, lifetime)
                    record['role'] = role; result['native_executions'] += 1
                    receipt['cases'].append(dict(id=case['id'], source=source_name, original=originals[case['id']]['original'], candidate=record))
                    # Flush every process record before a failure can leave the loop.
                    (evidence / (role + '-scenes.json')).write_text(json.dumps(receipt, ensure_ascii=False, indent=2) + '\n', encoding='utf-8')
                    if record['exit_code'] != 0 or record['timed_out']:
                        raise ValueError('public consumer failed: ' + role + '/' + case['id'])
                path = evidence / (role + '-scenes.json')
                path.write_text(json.dumps(receipt, ensure_ascii=False, indent=2) + '\n', encoding='utf-8')
                result[role] = compare_suite(path)
                contract_receipt = dict(stage='PUBLIC_CONTRACT_RUN', role=role, status='FAIL', cases=[])
                contract_path = evidence / (role + '-contract.json')
                for case in contract_cases():
                    # Linked consumers retain their import until process exit;
                    # the dynamic consumer covers real live-font FreeLibrary.
                    if role == 'linked' and case['lifetime'] == 'unload-live': continue
                    record = run_probe(package / PUBLIC_PROBES[role], package / 'XCGUI_rebuilt.dll', fixtures,
                                       package / 'xcgui_font_private_resources.dll', case_output(evidence / 'k' / role[0], case, 'c'),
                                       case['backend'], case['source'], case['lifetime'], case['size'], case['style'])
                    result['native_executions'] += 1
                    row = dict(input=case, process=record, candidate=record, original=contract_originals[case['id']]['original'])
                    contract_receipt['cases'].append(row)
                    contract_path.write_text(json.dumps(contract_receipt, ensure_ascii=False, indent=2) + '\n', encoding='utf-8')
                    original_record = read_reference(contract_originals[case['id']]['original'], case)
                    actual_record = check_contract(record, case, role == 'linked')
                    compare_contract(original_record, actual_record, role == 'linked',
                                     original_output=contract_originals[case['id']]['original']['output'],
                                     candidate_output=record['output'])
                    if 'reference_failure' in original_record:
                        row['reference_failure'] = original_record['reference_failure']
                    row['status'] = 'PASS'
                compare_bridge_scenes(contract_receipt['cases'])
                contract_receipt['status'] = 'PASS'
                contract_path.write_text(json.dumps(contract_receipt, ensure_ascii=False, indent=2) + '\n', encoding='utf-8')
                result[role + '_contract'] = dict(status='PASS', cases=len(contract_receipt['cases']), receipt=str(contract_path))
            result['status'] = 'PASS'
    except (OSError, ValueError, KeyError, subprocess.TimeoutExpired) as error:
        result['error'] = str(error)
    (evidence / 'package-receipt.json').write_text(json.dumps(result, ensure_ascii=False, indent=2) + '\n', encoding='utf-8')
    print(json.dumps({key: value for key, value in result.items() if key != 'records'}, ensure_ascii=False))
    return int(result['status'] not in ('PASS', 'COMPILED_RUNTIME_PENDING'))


if __name__ == '__main__': raise SystemExit(main())
