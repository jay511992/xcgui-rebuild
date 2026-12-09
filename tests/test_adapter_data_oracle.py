import importlib.util
import json
from pathlib import Path
import sys
import unittest

ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT / 'tools'))
spec = importlib.util.spec_from_file_location('adapter_oracle', ROOT / 'tools/compare_adapter_data_oracle.py')
oracle = importlib.util.module_from_spec(spec)
spec.loader.exec_module(oracle)


class AdapterComparatorTests(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        cls.expected = json.loads((ROOT / 'tests/fixtures/adapter_data_expected.json').read_text(encoding='utf-8'))

    def transcript(self, role='rebuilt'):
        calls = ['CALL|' + s.split('|')[1] + '|1' for s in self.expected['ordinals']]
        gate = ['ORIGINAL_LOAD|sha256=' + oracle.ORIGINAL_SHA256] if role == 'oracle' else []
        return '\n'.join(gate + self.expected['ordinals'] + self.expected['data'] + calls + ['RESULT=PASS|checks=74|unloaded=1'])

    def test_complete_records(self):
        for role in ('oracle', 'rebuilt'):
            with self.subTest(role=role):
                self.assertEqual(oracle.validate(self.transcript(role), '', 0, self.expected, role, 'data')['observations'], len(self.expected['data']))

    def test_rejects_nonpositive_checks(self):
        for role in ('oracle', 'rebuilt'):
            for count in ('0', '-1'):
                with self.subTest(role=role, count=count), self.assertRaises(ValueError):
                    oracle.validate(self.transcript(role).replace('checks=74', 'checks=' + count), '', 0, self.expected, role, 'data')

    def test_rejects_nonpositive_required_calls(self):
        for role in ('oracle', 'rebuilt'):
            for count in ('0', '-1'):
                with self.subTest(role=role, count=count), self.assertRaises(ValueError):
                    oracle.validate(self.transcript(role).replace('CALL|XAd_Release|1', 'CALL|XAd_Release|' + count), '', 0, self.expected, role, 'data')

    def test_rejects_absent_call_record(self):
        with self.assertRaises(ValueError):
            oracle.validate(self.transcript().replace('CALL|XAd_Release|1\n', ''), '', 0, self.expected, 'rebuilt', 'data')

    def test_rejects_duplicate_call_record(self):
        with self.assertRaises(ValueError):
            oracle.validate(self.transcript() + '\nCALL|XAd_Release|1', '', 0, self.expected, 'rebuilt', 'data')

    def test_rejects_unknown_call_name(self):
        with self.assertRaises(ValueError):
            oracle.validate(self.transcript() + '\nCALL|XAd_Unknown|1', '', 0, self.expected, 'rebuilt', 'data')

    def test_rejects_pass_without_observations_or_calls(self):
        with self.assertRaises(ValueError):
            oracle.validate('RESULT=PASS|checks=74|unloaded=1', '', 0, self.expected, 'rebuilt', 'data')

    def test_rejects_noninteger_counts(self):
        for field, value in (('checks=74', 'checks=1.5'), ('CALL|XAd_Release|1', 'CALL|XAd_Release|1.5')):
            with self.subTest(field=field), self.assertRaises(ValueError):
                oracle.validate(self.transcript().replace(field, value), '', 0, self.expected, 'rebuilt', 'data')

    def test_rejects_value_drift(self):
        with self.assertRaises(ValueError):
            oracle.validate(self.transcript().replace('OBS|map-count|2', 'OBS|map-count|3'), '', 0, self.expected, 'rebuilt', 'data')

    def test_rejects_missing_api_call(self):
        with self.assertRaises(ValueError):
            oracle.validate(self.transcript().replace('CALL|XAd_Release|1', 'CALL|XAd_Release|0'), '', 0, self.expected, 'rebuilt', 'data')

    def test_rejects_missing_ordinal(self):
        with self.assertRaises(ValueError):
            oracle.validate(self.transcript().replace('ORDINAL|XAd_Release|201\n', ''), '', 0, self.expected, 'rebuilt', 'data')

    def test_rejects_missing_unload(self):
        with self.assertRaises(ValueError):
            oracle.validate(self.transcript().replace('unloaded=1', 'unloaded=0'), '', 0, self.expected, 'rebuilt', 'data')

    def test_rejects_original_load_in_rebuilt(self):
        with self.assertRaises(ValueError):
            oracle.validate('ORIGINAL_LOAD|sha256=' + oracle.ORIGINAL_SHA256 + '\n' + self.transcript(), '', 0, self.expected, 'rebuilt', 'data')


if __name__ == '__main__':
    unittest.main()
