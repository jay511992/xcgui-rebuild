"""Run isolated original/candidate scenes and retain raw evidence before comparison.

This invokes native programs. The owner may run it only after the parent hands
over the official Release/GUI gate; compilation and offline checks do not call it.
"""
import argparse
import json
from pathlib import Path
import subprocess
import ctypes
import time

from compare_private_font import REQUIRED_CASES, compare_suite
from private_font_cases import case_output, scene_cases


def exclusive_after_process(path):
    """Bound the observed FontCache service's asynchronous file-lock release."""
    kernel = ctypes.WinDLL('kernel32', use_last_error=True)
    kernel.CreateFileW.argtypes = [ctypes.c_wchar_p, ctypes.c_uint32, ctypes.c_uint32, ctypes.c_void_p,
                                  ctypes.c_uint32, ctypes.c_uint32, ctypes.c_void_p]
    kernel.CreateFileW.restype = ctypes.c_void_p
    kernel.CloseHandle.argtypes = [ctypes.c_void_p]
    # Win32 font mappings can be released asynchronously after the child has
    # signalled. Bound the condition check and preserve the initial error.
    first_error = None
    started = time.monotonic()
    for attempt in range(31):
        handle = kernel.CreateFileW(str(path), 0xc0000000, 0, None, 3, 0, None)
        if handle != ctypes.c_void_p(-1).value:
            return dict(released=bool(kernel.CloseHandle(handle)), attempts=attempt + 1, initial_error=first_error,
                        elapsed_seconds=round(time.monotonic() - started, 3))
        error = ctypes.get_last_error()
        if first_error is None: first_error = error
        if error != 32 or attempt == 30:
            return dict(released=False, error=error, attempts=attempt + 1, initial_error=first_error,
                        elapsed_seconds=round(time.monotonic() - started, 3))
        time.sleep(0.1)


def run_native(command, log, timeout=60):
    """Retain raw output and the direct child's terminal state, including timeout."""
    command = [str(value) for value in command]
    log.parent.mkdir(parents=True, exist_ok=True)
    record = dict(log=str(log), command=command, exit_code=None, process_started=False,
                  process_ended=False, timed_out=False)
    try:
        with log.open('wb') as stream:
            with subprocess.Popen(command, stdout=stream, stderr=subprocess.STDOUT) as process:
                record.update(pid=process.pid, process_started=True)
                try:
                    record['exit_code'] = process.wait(timeout=timeout)
                except subprocess.TimeoutExpired:
                    record['timed_out'] = True
                    process.kill()
                    record['exit_code'] = process.wait()
                record['process_ended'] = process.poll() is not None
    except OSError as error:
        record['error'] = str(error)
    return record


def run_probe(executable, dll, fixtures, resource, output, backend, source, lifetime, size=12, style=0, query_mask=None):
    output.parent.mkdir(parents=True, exist_ok=True)
    command = [executable, dll, fixtures, resource, output, backend, source, size, style, lifetime]
    if query_mask is not None:
        command.append(query_mask)
    log = output.parent / (output.name + '.log')
    record = dict(run_native(command, log), output=str(output))
    font_file = output / 'private-witness.ttf'
    if record['process_ended'] and font_file.is_file():
        record['file_after_process'] = exclusive_after_process(font_file)
    return record


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    for name in ('reference-module', 'original-probe', 'candidate-probe', 'candidate-dll', 'fixtures', 'resource-module', 'evidence-dir'):
        parser.add_argument('--' + name, required=True, type=Path)
    args = parser.parse_args()
    evidence = args.evidence_dir.resolve()
    if evidence.exists(): raise ValueError('fresh scene evidence directory required')
    evidence.mkdir(parents=True)
    receipt = dict(stage='NATIVE_PAIRED_RUN', status='FAIL', cases=[])
    original = args.reference_module.resolve(strict=True)
    try:
        for case in scene_cases():
            backend, source, lifetime = (case[key] for key in ('backend', 'source', 'lifetime'))
            row = dict(id=case['id'], source=source, number=case['number'])
            receipt['cases'].append(row)
            # The original C++ probe enforces the fixed path and integrity gate.
            row['original'] = run_probe(args.original_probe, original, args.fixtures, args.resource_module,
                                        case_output(evidence, case, 'o'), backend, source, lifetime)
            if row['original']['exit_code'] != 0 or row['original']['timed_out']:
                raise ValueError('original scene failed: ' + case['id'] + '; preserve cleanup failure and stop')
            row['candidate'] = run_probe(args.candidate_probe, args.candidate_dll, args.fixtures, args.resource_module,
                                         case_output(evidence, case, 'c'), backend, source, lifetime)
            if row['candidate']['exit_code'] != 0 or row['candidate']['timed_out']:
                raise ValueError('candidate scene failed: ' + case['id'])
        path = evidence / 'scene-receipt.json'
        path.write_text(json.dumps(receipt, ensure_ascii=False, indent=2) + '\n', encoding='utf-8')
        receipt['comparison'] = compare_suite(path)
        receipt['status'] = 'PASS'
    except (OSError, ValueError, KeyError, subprocess.TimeoutExpired) as error:
        receipt['error'] = str(error)
    (evidence / 'scene-receipt.json').write_text(json.dumps(receipt, ensure_ascii=False, indent=2) + '\n', encoding='utf-8')
    print(json.dumps({key: value for key, value in receipt.items() if key != 'cases'}, ensure_ascii=False))
    return int(receipt['status'] != 'PASS')


if __name__ == '__main__': raise SystemExit(main())
