"""Reject damaged saved real transcripts; live DLL acceptance runs separately."""
import contextlib
import importlib.util
import io
import os
from pathlib import Path
import re
import sys
import tempfile
from types import SimpleNamespace
import unittest
from unittest.mock import patch

from recorded_fixture import require_recording

ROOT = Path(__file__).resolve().parents[1]
spec = importlib.util.spec_from_file_location('image_oracle', ROOT / 'tools/compare_image_data_oracle.py')
oracle = importlib.util.module_from_spec(spec)
spec.loader.exec_module(oracle)
RECORDS = ROOT / 'tests/fixtures/image_oracle_records'


class ImageComparatorTests(unittest.TestCase):
    def run_records(self, mutate=lambda text, backend, mode: text, returncode=0, stderr=b''):
        def recorded_run(command, **kwargs):
            role, backend, mode = command[1][2:], command[3], command[4]
            stdout = require_recording(RECORDS / f'{role}-{backend}-{mode}.stdout.log').read_text(encoding='utf-8-sig')
            return SimpleNamespace(stdout=mutate(stdout, backend, mode).encode('utf-8'), stderr=stderr, returncode=returncode)

        with tempfile.TemporaryDirectory(dir=os.environ.get('PI_SCRATCH_DIR')) as evidence:
            arguments = ['compare_image_data_oracle.py', '--probe', 'recorded-probe', '--original-dll', 'recorded-original',
                         '--rebuilt-dll', 'recorded-rebuilt', '--evidence-dir', evidence]
            with patch.object(oracle.subprocess, 'run', side_effect=recorded_run), patch.object(sys, 'argv', arguments), contextlib.redirect_stdout(io.StringIO()):
                try:
                    status = oracle.main()
                    return 0 if status is None else status
                except (AssertionError, ValueError):
                    return 1

    def reject_data(self, change):
        self.assertNotEqual(self.run_records(lambda text, backend, mode: change(text) if mode == 'data' else text), 0)

    def test_accept_complete_real_records_including_fatal_contract(self):
        self.assertEqual(self.run_records(), 0)

    def test_reject_nonpositive_or_malformed_check_counts(self):
        for count in ('0', '-1', '1.5'):
            with self.subTest(count=count):
                self.reject_data(lambda text: re.sub(r'checks=\d+', 'checks=' + count, text))

    def test_reject_failed_or_incomplete_verdict(self):
        for change in (lambda text: text.replace('failures=0', 'failures=1'),
                       lambda text: re.sub(r'RESULT=.*', 'RESULT=PASS', text),
                       lambda text: text + 'RESULT=PASS checks=1 failures=0\n'):
            with self.subTest(change=change):
                self.reject_data(change)

    def test_reject_identical_missing_pixel_record(self):
        self.reject_data(lambda text: re.sub(r'^OBS\|copied_3x2=.*\n', '', text, flags=re.M))

    def test_reject_all_normal_observations_missing(self):
        self.assertNotEqual(self.run_records(lambda text, backend, mode: re.sub(r'^OBS\|.*\n', '', text, flags=re.M)
                                            if mode != 'destroyed-source' else text), 0)

    def test_reject_duplicate_unknown_and_wrong_value_observations(self):
        for change in (lambda text: text + 'OBS|backend=0\n',
                       lambda text: text + 'OBS|unmeasured=1\n',
                       lambda text: text.replace('ff123456', 'ff123457')):
            with self.subTest(change=change):
                self.reject_data(change)

    def test_reject_wrong_backend_and_missing_exports(self):
        self.assertNotEqual(self.run_records(lambda text, backend, mode: text.replace('OBS|backend=1', 'OBS|backend=0')), 0)
        self.reject_data(lambda text: text.replace('EXPORTS|present=24|missing=0\n', ''))

    def test_reject_unknown_output_and_process_failure(self):
        self.reject_data(lambda text: text + 'UNEXPECTED|record\n')
        self.assertNotEqual(self.run_records(returncode=1), 0)
        self.assertNotEqual(self.run_records(stderr=b'FAIL native operation'), 0)

    def test_fatal_requires_exact_before_checkpoint_without_verdict(self):
        for change in (lambda text: text.replace('CHECKPOINT|before-dangling-frame-destroy\n', ''),
                       lambda text: text + 'CHECKPOINT|before-dangling-frame-destroy\n',
                       lambda text: text + 'CHECKPOINT|after-dangling-frame-destroy\n',
                       lambda text: text + 'RESULT=PASS checks=1 failures=0\n',
                       lambda text: text + 'RESULT=FAIL checks=1 failures=1\n',
                       lambda text: text.replace('OBS|surviving_frame_type=88\n', '')):
            with self.subTest(change=change):
                self.assertNotEqual(self.run_records(lambda text, backend, mode: change(text) if mode == 'destroyed-source' else text), 0)


if __name__ == '__main__':
    unittest.main()
