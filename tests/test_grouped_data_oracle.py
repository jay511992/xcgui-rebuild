"""Corrupt complete evidence to prove no API can pass via empty coverage."""
import copy
import json
from pathlib import Path
import sys
import unittest

ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT / 'tools'))
from compare_grouped_data_oracle import ORIGINAL_SHA256, validate


class GroupedComparatorTests(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        cls.expected = json.loads((ROOT / 'tests/fixtures/grouped_data_expected.json').read_text(encoding='utf-8'))

    def transcript(self, role='rebuilt'):
        expected = self.expected
        observations = expected['observations']
        if role == 'linked':
            observations = [row for row in observations if not any(f'|reference-cycle-{i}|' in row for i in range(1, 9))]
        calls = expected['linked_calls' if role == 'linked' else 'calls']
        return '\n'.join(([f'ORIGINAL_LOAD|sha256={ORIGINAL_SHA256}'] if role == 'original' else []) +
                         expected['ordinals'] + observations + [f'CALL|{name}|{count}' for name, count in calls.items()] +
                         ['RESULT=PASS|checks=4431|' + ('linked=1' if role == 'linked' else 'unloaded=9')])

    def reject(self, output, **kwargs):
        with self.assertRaises(ValueError):
            validate(output, kwargs.get('stderr', ''), kwargs.get('returncode', 0),
                     kwargs.get('expected', self.expected), kwargs.get('role', 'rebuilt'))

    def test_complete_original_rebuilt_and_linked(self):
        for role in ('original', 'rebuilt', 'linked'):
            self.assertEqual(validate(self.transcript(role), '', 0, self.expected, role)['apis'], 24)

    def test_missing_each_call(self):
        for name, count in self.expected['calls'].items():
            with self.subTest(name=name):
                self.reject(self.transcript().replace(f'CALL|{name}|{count}\n', ''))

    def test_zero_negative_and_non_integer_calls(self):
        for name, count in self.expected['calls'].items():
            for invalid in ('0', '-1', '+1', '1.5', '01', ''):
                with self.subTest(name=name, invalid=invalid):
                    self.reject(self.transcript().replace(f'CALL|{name}|{count}', f'CALL|{name}|{invalid}'))

    def test_duplicate_each_call(self):
        for name, count in self.expected['calls'].items():
            with self.subTest(name=name):
                row = f'CALL|{name}|{count}'
                self.reject(self.transcript().replace(row, row + '\n' + row))

    def test_unknown_call(self):
        self.reject(self.transcript().replace('RESULT=', 'CALL|XAdTable_Sort|1\nRESULT='))

    def test_changed_positive_call_count(self):
        for name, count in self.expected['calls'].items():
            with self.subTest(name=name):
                self.reject(self.transcript().replace(f'CALL|{name}|{count}', f'CALL|{name}|{count + 1}'))

    def test_missing_every_observation(self):
        for row in self.expected['observations']:
            with self.subTest(row=row):
                self.reject(self.transcript().replace(row + '\n', ''))

    def test_changed_and_duplicate_observation(self):
        row = self.expected['observations'][0]
        self.reject(self.transcript().replace(row, row + '0'))
        self.reject(self.transcript().replace(row, row + '\n' + row))

    def test_missing_and_wrong_every_ordinal(self):
        for row in self.expected['ordinals']:
            with self.subTest(row=row):
                self.reject(self.transcript().replace(row + '\n', ''))
                self.reject(self.transcript().replace(row, row + '0'))

    def test_zero_negative_checks_missing_verdict_or_unload(self):
        output = self.transcript()
        for checks in ('0', '-1', ''):
            self.reject(output.replace('checks=4431', 'checks=' + checks))
        self.reject(output.replace('unloaded=9', 'unloaded=0'))
        self.reject(output.replace('RESULT=PASS', 'RESULT=FAIL'))
        self.reject(output.rsplit('\n', 1)[0])
        self.reject(output + '\nRESULT=PASS|checks=4431|unloaded=9')

    def test_no_blanket_pass(self):
        self.reject('RESULT=PASS|checks=1|unloaded=9')
        self.reject('')

    def test_process_failure_and_unknown_output(self):
        self.reject(self.transcript(), stderr='error')
        self.reject(self.transcript(), returncode=1)
        self.reject('unrecognized\n' + self.transcript())

    def test_original_hash_and_isolation(self):
        self.reject(self.transcript('original'), role='rebuilt')
        self.reject(self.transcript(), role='original')
        self.reject(self.transcript('original').replace(ORIGINAL_SHA256, '0' * 64), role='original')

    def test_fixture_cannot_drop_an_api_or_all_observations(self):
        for field in ('ordinals', 'observations'):
            expected = copy.deepcopy(self.expected)
            expected[field] = []
            self.reject(self.transcript(), expected=expected)
        expected = copy.deepcopy(self.expected)
        expected['observations'] = [row for row in expected['observations'] if not row.startswith('OBS|XAdListView_Create|')]
        self.reject(self.transcript(), expected=expected)


if __name__ == '__main__':
    unittest.main()
