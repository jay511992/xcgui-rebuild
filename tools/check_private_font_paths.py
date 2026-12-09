"""Offline Windows path budget for every newly wired private-font process/case."""
import argparse
import json
from pathlib import Path

from private_font_cases import CLONE_CANVASES, CLONE_LIFETIMES, FIXTURES, PROBES, PUBLIC_PROBES, case_output, collection_cases, contract_cases, scene_cases


def audit_paths(project, session, build, package, fresh_build=None):
    paths = []
    fresh_build = fresh_build if fresh_build is not None else session / 'fb'

    def add(kind, path):
        text = str(path)
        # MAX_PATH includes the trailing NUL; count Windows UTF-16 code units.
        units = len(text.encode('utf-16-le')) // 2
        parent_units = len(str(path.parent).encode('utf-16-le')) // 2
        paths.append(dict(kind=kind, path=text, characters=units, directory_characters=parent_units,
                          pass_limit=units <= 259 and parent_units <= 247))

    executables = tuple(PROBES.values()) + ('fpc.exe', 'fpa.exe', 'fpf.exe', 'fpw.exe', 'fcu.exe', 'fgd.exe', 'fgo.exe', 'fft.exe', 'ffo.exe')
    for name in executables:
        add('build-exe', build / 'Release' / name)
        if name not in ('fpo.exe', 'fgo.exe', 'fgd.exe', 'fcu.exe', 'fft.exe', 'ffo.exe'): add('package-exe', package / name)
    for name in PUBLIC_PROBES.values():
        add('fresh-exe', fresh_build / 'b/Release' / name)
    for name in ('XCGUI_rebuilt.dll', 'XCGUI_rebuilt.lib', 'xcgui_font_private_resources.dll'):
        add('build-input', build / 'Release' / name)
        add('package-input', package / name)
        add('fresh-capture', fresh_build / 'i' / name)
    for name in FIXTURES:
        add('fixture', build / 'font-private-fixtures' / name)
        add('fixture', package / 'fixtures/font-private' / name)
    for name in ('sfnt.ttf', 'ttc1.ttc', 'ttc2.ttc', 'cff.otf', 'bad.bin', 'fixture.rc', 'formats.json'):
        add('format-fixture', build / 'font-format-fixtures' / name)
    for name in ('font_private_inputs_probe.cpp', 'oracle_support.h', 'fixture.rc', 'CMakeLists.txt'):
        add('fresh-source', fresh_build / 's' / name)
    # Public build and CTest use the same short layout under different roots.
    for evidence in (session / 'font', build / 'font'):
        for case in collection_cases():
            add('collection-log', evidence / '0' / str(case['number']) / 'c.log')
            add('collection-canvas', evidence / '0' / str(case['number']) / 'c/canvas.bgra')
        for suite, cases in (('1', contract_cases()), ('2', scene_cases())):
            for case in cases:
                for side in ('o', 'c'):
                    output = case_output(evidence / suite, case, side)
                    add('case-log', output.with_name(output.name + '.log'))
                    for name in ('private-witness.ttf', 'before-private.bgra', 'private.bgra'):
                        add('case-output', output / name)
                    if case['lifetime'] in CLONE_LIFETIMES:
                        for name in CLONE_CANVASES: add('bridge-canvas', output / name)
        for role in ('d', 'l'):
            for case in scene_cases():
                for name in ('private-witness.ttf', 'before-private.bgra', 'private.bgra'):
                    add('public-case', case_output(evidence / '4' / role, case, 'c') / name)
            for case in contract_cases():
                add('public-contract', case_output(evidence / '4/k' / role, case, 'c') / 'private-witness.ttf')
                if case['lifetime'] in CLONE_LIFETIMES:
                    for name in (*CLONE_CANVASES, 'before-private.bgra', 'private.bgra'):
                        add('public-bridge', case_output(evidence / '4/k' / role, case, 'c') / name)
        for backend in ('g', 'd'):
            for name in ('private-witness.ttf', 'bad-font.bin'):
                add('failure-output', evidence / '5' / backend / 'w' / name)
            for name in ('probe.log', 'receipt.json'):
                add('failure-record', evidence / '5' / backend / name)
    violations = [row for row in paths if not row['pass_limit']]
    kinds = {row['kind'] for row in paths}
    longest = {kind: max((row for row in paths if row['kind'] == kind), key=lambda row: row['characters']) for kind in sorted(kinds)}
    return dict(status='PASS' if not violations else 'FAIL', stage='OFFLINE_PATH_BUDGET', project=str(project),
                session=str(session), build=str(build), package=str(package), fresh_build=str(fresh_build), file_limit=259, directory_limit=247,
                checked_paths=len(paths), longest=max(paths, key=lambda row: row['characters']),
                longest_by_kind=longest, violations=violations, paths=paths, native_executions=0)


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    for name in ('project-root', 'session', 'receipt'):
        parser.add_argument('--' + name, type=Path, required=True)
    parser.add_argument('--build', type=Path)
    parser.add_argument('--package', type=Path)
    parser.add_argument('--fresh-build', type=Path)
    args = parser.parse_args()
    project, session = args.project_root.resolve(), args.session.resolve()
    result = audit_paths(project, session, args.build.resolve() if args.build else session / 'xcgui-rebuild-build/cmake-release',
                         args.package.resolve() if args.package else project / 'dist/x64',
                         args.fresh_build.resolve() if args.fresh_build else None)
    args.receipt.parent.mkdir(parents=True, exist_ok=True)
    args.receipt.write_text(json.dumps(result, ensure_ascii=False, indent=2) + '\n', encoding='utf-8')
    print(json.dumps({key: value for key, value in result.items() if key not in ('paths', 'longest_by_kind')}, ensure_ascii=False))
    return int(result['status'] != 'PASS')


if __name__ == '__main__': raise SystemExit(main())
