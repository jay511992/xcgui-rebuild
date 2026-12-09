"""Mutations of real DLL logs prove strict acceptance fails closed."""
from pathlib import Path
import sys
import unittest

from recorded_fixture import require_recording

sys.path.insert(0, str(Path(__file__).resolve().parents[1] / 'tools'))
from compare_adapter_images import expected, validate

class AdapterImageOracleTests(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        cls.log = require_recording(Path(__file__).parent / 'fixtures/adapter_images_ready_gdi.log').read_text(encoding='utf-8')
        cls.reference = expected('gdi')

    def reject(self, text, stderr='', code=0):
        with self.assertRaises(ValueError):
            validate(text, stderr, code, self.reference)

    def test_real_trace_passes(self):
        self.assertEqual(validate(self.log, '', 0, self.reference)['api_count'], 7)

    def test_failed_process_and_verdict(self):
        self.reject(self.log, code=1)
        self.reject(self.log, stderr='failure')
        self.reject(self.log.replace('RESULT=PASS', 'RESULT=FAIL'))
        self.reject(self.log.replace('unloaded=1', 'unloaded=0'))

    def test_all_missing_observations(self):
        for line in self.reference['observations']:
            with self.subTest(line=line):
                self.reject(self.log.replace(line + '\n', '', 1))

    def test_every_call_is_positive_unique_and_required(self):
        for name, count in self.reference['calls'].items():
            line = f'CALL|{name}|{count}'
            with self.subTest(api=name):
                self.reject(self.log.replace(line + '\n', ''))
                self.reject(self.log.replace(line, f'CALL|{name}|0'))
                self.reject(self.log.replace(line, line + '\n' + line))

    def test_ordinal_and_observation_values(self):
        self.reject(self.log.replace('ORDINAL|XAdMap_AddItemImage|120', 'ORDINAL|XAdMap_AddItemImage|121'))
        self.reject(self.log.replace('OBS|final-handle-delta|0', 'OBS|final-handle-delta|1'))
        self.reject(self.log + 'OBS|unexpected|1\n')

    def test_isolation_and_duplicate_verdict(self):
        self.reject('ORIGINAL_LOAD|sha256=wrong\n' + self.log)
        verdict = next(s for s in self.log.splitlines() if s.startswith('RESULT='))
        self.reject(self.log + verdict + '\n')

if __name__ == '__main__':
    unittest.main()
