"""Mutate complete evidence to test the ListView image oracle's rejection gates."""
import copy
import json
from pathlib import Path
import sys
import unittest

from recorded_fixture import require_recording

ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT / 'tools'))
from compare_listview_images_oracle import ORIGINAL_SHA256, validate


class ListViewImagesComparatorTests(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        cls.expected = json.loads((ROOT / 'tests/listview_image_expected.json').read_text(encoding='utf-8'))

    def transcript(self, role='rebuilt'):
        e = self.expected
        return '\n'.join(
            ([f'ORIGINAL_LOAD|sha256={ORIGINAL_SHA256}'] if role == 'original' else []) +
            e['ordinals'] + e['observations'] + e['steps'] +
            [f'CALL|{name}|{count}' for name, count in e['calls'].items()] +
            [f"RESULT=PASS|checks={e['checks'][role]}|unloaded=1"])

    def reject(self, output, **kwargs):
        with self.assertRaises(ValueError):
            validate(output, kwargs.get('stderr', ''), kwargs.get('returncode', 0),
                     kwargs.get('expected', self.expected), kwargs.get('role', 'rebuilt'))

    def test_complete_original_and_rebuilt(self):
        for role in ('original', 'rebuilt'):
            result = validate(self.transcript(role), '', 0, self.expected, role)
            self.assertEqual(result['apis'], 13)
            self.assertEqual(result['actual_unloads'], 1)

    def test_frozen_real_original_records_pass(self):
        output = require_recording(ROOT / 'tests/fixtures/listview_images_original.log').read_text(encoding='utf-8')
        lines = output.splitlines()
        observed = {
            'ordinals': [line for line in lines if line.startswith('ORDINAL|')],
            'observations': [line for line in lines if line.startswith('OBS|')],
            'steps': [line for line in lines if line.startswith('STEP|')],
            'calls': {line.split('|')[1]: int(line.split('|')[2]) for line in lines if line.startswith('CALL|')},
            'checks': {'original': int(lines[-1].split('|')[1].split('=')[1])},
        }
        self.assertEqual(validate(output, '', 0, observed, 'original')['apis'], 13)

    def test_linked_consumer_requires_a_linked_verdict(self):
        expected = copy.deepcopy(self.expected)
        expected['checks']['linked'] = expected['checks']['rebuilt']
        output = self.transcript().replace('unloaded=1', 'linked=1')
        self.assertEqual(validate(output, '', 0, expected, linked=True)['actual_unloads'], 0)
        self.reject(output)
        with self.assertRaises(ValueError):
            validate(self.transcript(), '', 0, expected, linked=True)

    def test_each_observation_required_exactly_once(self):
        for row in self.expected['observations']:
            with self.subTest(row=row):
                self.reject(self.transcript().replace(row + '\n', ''))
                self.reject(self.transcript().replace(row, row + '\n' + row))
                self.reject(self.transcript().replace(row, row + '0'))

    def test_unknown_observation_and_unchecked_step(self):
        self.reject(self.transcript().replace('RESULT=', 'OBS|unknown|1\nRESULT='))
        self.reject(self.transcript().replace('RESULT=', 'STEP|unknown\nRESULT='))

    def test_every_call_requires_exact_positive_count(self):
        for name, count in self.expected['calls'].items():
            row = f'CALL|{name}|{count}'
            with self.subTest(name=name):
                self.reject(self.transcript().replace(row + '\n', ''))
                self.reject(self.transcript().replace(row, row + '\n' + row))
                for value in ('0', '-1', '+1', '01', '1.0', '', str(count + 1)):
                    self.reject(self.transcript().replace(row, f'CALL|{name}|{value}'))
        self.reject(self.transcript().replace('RESULT=', 'CALL|XAdUnknown|1\nRESULT='))

    def test_ordinals_are_exact_and_complete(self):
        for row in self.expected['ordinals']:
            self.reject(self.transcript().replace(row + '\n', ''))
            self.reject(self.transcript().replace(row, row + '\n' + row))
            self.reject(self.transcript().replace(row, row + '0'))

    def test_checks_verdict_and_unload(self):
        out = self.transcript()
        count = self.expected['checks']['rebuilt']
        for value in ('0', '-1', '1', '', str(count - 1), str(count + 1)):
            self.reject(out.replace(f'checks={count}', 'checks=' + value))
        for value in ('0', '2', ''):
            self.reject(out.replace('unloaded=1', 'unloaded=' + value))
        self.reject(out.replace('|unloaded=1', ''))
        self.reject(out.replace('RESULT=PASS', 'RESULT=FAIL'))
        self.reject(out.rsplit('\n', 1)[0])
        self.reject(out + '\n' + out.splitlines()[-1])
        self.reject(out + '\nOBS|after-result|1')
        self.reject('RESULT=PASS|checks=1|unloaded=1')
        self.reject('')

    def test_process_and_isolation(self):
        self.reject(self.transcript(), returncode=1)
        self.reject(self.transcript(), returncode=0xc0000005)
        self.reject(self.transcript(), stderr='native error')
        self.reject('unrecognized\n' + self.transcript())
        self.reject('\n' + self.transcript())
        self.reject(self.transcript(), role='original')
        self.reject(self.transcript('original'))
        self.reject(self.transcript('original').replace(ORIGINAL_SHA256, '0' * 64), role='original')
        self.reject(self.transcript(), role='unknown')

    def test_fixture_cannot_weaken_the_contract(self):
        for field in ('observations', 'calls', 'ordinals', 'checks'):
            expected = copy.deepcopy(self.expected)
            expected[field] = type(expected[field])()
            self.reject(self.transcript(), expected=expected)
        expected = copy.deepcopy(self.expected)
        expected['observations'].append(expected['observations'][0])
        self.reject(self.transcript(), expected=expected)
        expected = copy.deepcopy(self.expected)
        name = next(iter(expected['calls']))
        expected['calls'][name] = True
        self.reject(self.transcript(), expected=expected)


if __name__ == '__main__':
    unittest.main()
