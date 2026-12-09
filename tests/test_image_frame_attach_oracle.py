"""Comparator corruption tests; synthetic records are never behavior evidence."""
import copy
from pathlib import Path
import sys
import unittest

sys.path.insert(0, str(Path(__file__).resolve().parents[1] / 'tools'))
from compare_image_frame_attach import ORIGINAL_SHA256, audit, validate_record
from image_frame_attach_inventory import HANDLES, PHASES, REQUIRED_CALLS


def synthetic_input():
    record = dict(schema=1, status='PASS', role='original', case='base-alias-lastref', backend='gdi',
                  ordinal=22, checks=5, failures=0, unloaded=True, original_gate=ORIGINAL_SHA256,
                  observations={'backend.is-d2d': '0', 'cleanup.registry-delta': '0',
                                'cleanup.gdi-delta': '0', 'cleanup.user-delta': '0'},
                  fixture_runtime={'premise': 'caller-sync-notifications-v1', 'startup': '1', 'hook': '1',
                                   'unhook': '1', 'shutdown': '1', 'remaining-hook-windows': '0'},
                  raw={f'handle.{name}': f'{i:016x}' for i, name in enumerate(HANDLES, 1)},
                  calls={name: 1 for name in REQUIRED_CALLS})
    obs, raw = record['observations'], record['raw']
    raw['main.input'] = '0000000100000001'; raw['clear.input'] = '0000000000000000'
    for phase in PHASES:
        raw[phase + '.slot'] = '0000000000000001' if phase == 'before' else '0000000000000000'
        raw[phase + '.guard-before'] = '1248ace0d159bf37'
        raw[phase + '.guard-after'] = 'fedcba9876543210'
        obs[phase + '.slot'] = 'a:0000000000000000' if phase == 'before' else 'zero'
        obs[phase + '.slot-type'] = '88' if phase == 'before' else '-1'
        obs[phase + '.guards'] = '1,1'
        for name in HANDLES:
            dead = phase != 'before' and name in ('a', 'source_a')
            obs[f'{phase}.{name}.type'] = '-1' if dead else ('88' if name in ('a', 'b') else '82')
            obs[f'{phase}.{name}.refs'] = 'dead' if dead else '1'
    obs.update({'before.slot-source': 'source_a:0000000000000000', 'before.size': '3,2',
                'before.native-id': '1', 'before.native-source-identity': '1',
                'before.pixels': 'gdi;format=2498570;size=3,2;pixels=' + 'ff112233' * 6})
    raw['before.native-gdi'] = '0000000000100000'; raw['before.native-wic'] = '0000000000000000'
    return record


class AttachComparatorTests(unittest.TestCase):
    def setUp(self):
        self.expected = synthetic_input()
        self.actual = copy.deepcopy(self.expected)
        self.actual.update(role='rebuilt', original_gate=None)

    def validate(self):
        return validate_record(self.expected, self.actual, 'RESULT=PASS|checks=5|failures=0\n', '', 0, 'rebuilt')

    def test_accepts_complete_record_with_original_binding(self):
        self.assertEqual(self.validate()['actual_dynamic_unloads'], 1)

    def test_rejects_addref_before_release_survival(self):
        self.actual['observations']['after.a.type'] = '88'
        self.actual['observations']['after.a.refs'] = '1'
        with self.assertRaises(ValueError): self.validate()

    def test_rejects_lost_high_bits_hidden_by_token(self):
        self.actual['raw']['main.input'] = '0000000000000001'
        with self.assertRaisesRegex(ValueError, 'raw inputs'): self.validate()

    def test_rejects_unbound_slot_alias(self):
        self.actual['raw']['before.slot'] = '0000000100000001'
        with self.assertRaises(ValueError): self.validate()

    def test_rejects_guard_overwrite_even_if_summary_claims_intact(self):
        self.actual['raw']['after.guard-after'] = '0000000000000000'
        with self.assertRaisesRegex(ValueError, 'guards'): self.validate()

    def test_rejects_missing_call_in_both_records(self):
        for record in (self.expected, self.actual): del record['calls']['ImgFrame_Attach@22']
        with self.assertRaisesRegex(ValueError, 'inventory'): self.validate()

    def test_rejects_missing_reference_observation_in_both(self):
        for record in (self.expected, self.actual): del record['observations']['after.source_a.refs']
        with self.assertRaisesRegex(ValueError, 'reference observations'): self.validate()

    def test_rejects_reference_drift(self):
        self.actual['observations']['after.b.refs'] = '2'
        with self.assertRaisesRegex(ValueError, 'comparison differs'): self.validate()

    def test_rejects_pixel_corruption(self):
        self.actual['observations']['before.pixels'] = self.actual['observations']['before.pixels'][:-1] + '4'
        with self.assertRaisesRegex(ValueError, 'comparison differs'): self.validate()

    def test_rejects_truncated_pixels_in_both(self):
        for record in (self.expected, self.actual): record['observations']['before.pixels'] = 'gdi;size=3,2;pixels=00'
        with self.assertRaisesRegex(ValueError, 'six native pixels'): self.validate()

    def test_rejects_fabricated_native_identity(self):
        self.actual['observations']['before.native-id'] = '2'
        with self.assertRaisesRegex(ValueError, 'actual pointers'): self.validate()

    def test_rejects_missing_unload_and_resource_leaks(self):
        for change in ('unload', 'registry', 'gdi', 'user'):
            with self.subTest(change=change):
                self.setUp()
                if change == 'unload': self.actual['unloaded'] = False
                else: self.actual['observations']['cleanup.' + change + '-delta'] = '1'
                with self.assertRaises(ValueError): self.validate()

    def test_rejects_failed_process_wrong_gate_and_ordinal(self):
        for field, value in (('ordinal', 23), ('original_gate', None), ('status', 'FAIL')):
            with self.subTest(field=field):
                record = copy.deepcopy(self.expected); record[field] = value
                with self.assertRaises(ValueError): audit(record)
        with self.assertRaises(ValueError):
            validate_record(self.expected, self.actual, '', '', 1, 'rebuilt')

    def test_rejects_missing_fixture_runtime_cleanup(self):
        for field in ('premise', 'startup', 'hook', 'unhook', 'shutdown', 'remaining-hook-windows'):
            with self.subTest(field=field):
                record = copy.deepcopy(self.expected)
                del record['fixture_runtime'][field]
                with self.assertRaisesRegex(ValueError, 'fixture runtime'): audit(record)

    def test_rejects_fixture_hook_window_leak(self):
        record = copy.deepcopy(self.expected)
        record['fixture_runtime']['remaining-hook-windows'] = '1'
        with self.assertRaisesRegex(ValueError, 'fixture runtime'): audit(record)


if __name__ == '__main__': unittest.main()
