import copy
import base64
import json
from pathlib import Path
import struct
import sys
import tempfile
import unittest
import zlib

sys.path.insert(0, str(Path(__file__).resolve().parents[1] / 'tools'))
from compare_image_center import ORDINALS, ORIGINAL_SHA256, PALETTE, STAGES, validate, verify_captures


class CenterComparatorTests(unittest.TestCase):
    def setUp(self):
        self.fixture = json.loads(Path(__file__).with_name('image_center_expected.json').read_text(encoding='utf-8'))
        self.receipt = copy.deepcopy(self.fixture['cases']['gdi'])
        self.receipt.update(role='original', backend='gdi', unloaded=True, status='PASS', failures=0)
        self.lines = [f'ORIGINAL_LOAD|sha256={ORIGINAL_SHA256}', 'ROLE|original']
        self.lines += [f'ORDINAL|{name}|{ordinal}' for name, ordinal in ORDINALS.items()]
        self.lines += [f'OBS|{key}|{value}' for key, value in self.receipt['observations'].items()]
        self.lines += ['UNLOAD|1']
        self.lines += [f'CALL|{key}|{value}' for key, value in self.receipt['calls'].items()]
        self.lines += [f'RESULT=PASS|checks={self.receipt["checks"]}|failures=0']

    def run_validation(self, lines=None, returncode=0, stderr=''):
        return validate('\n'.join(self.lines if lines is None else lines), stderr, returncode,
                        self.fixture, self.receipt, 'gdi', 'original')

    def replace(self, prefix, value):
        self.lines = [value if line.startswith(prefix) else line for line in self.lines]

    def test_complete_pinned_original_record(self):
        self.assertEqual(self.run_validation()['actual_unloads'], 1)

    def test_nonzero_exit_cannot_hide_behind_pass(self):
        with self.assertRaises(ValueError): self.run_validation(returncode=1)

    def test_stderr_is_rejected(self):
        with self.assertRaises(ValueError): self.run_validation(stderr='native error')

    def test_fake_or_early_pass(self):
        with self.assertRaises(ValueError): self.run_validation(['RESULT=PASS'])
        with self.assertRaises(ValueError): self.run_validation(self.lines + ['OBS|extra|1'])
        with self.assertRaises(ValueError): self.run_validation(self.lines + [self.lines[-1]])

    def test_missing_duplicate_and_wrong_ordinal(self):
        for changed in (self.lines[:2] + self.lines[3:], self.lines[:2] + [self.lines[2]] + self.lines[2:],
                        [line.replace('XImage_IsCenter|952', 'XImage_IsCenter|953') for line in self.lines]):
            with self.subTest(changed=changed[:5]), self.assertRaises(ValueError): self.run_validation(changed)

    def test_missing_duplicate_observation(self):
        index = next(i for i, line in enumerate(self.lines) if line.startswith('OBS|'))
        with self.assertRaises(ValueError): self.run_validation(self.lines[:index] + self.lines[index + 1:])
        with self.assertRaises(ValueError): self.run_validation(self.lines[:index] + [self.lines[index]] + self.lines[index:])

    def test_bool_two_must_not_be_normalized(self):
        self.replace('OBS|small-raw2-96.center|', 'OBS|small-raw2-96.center|1')
        self.receipt['observations']['small-raw2-96.center'] = '1'
        with self.assertRaises(ValueError): self.run_validation()

    def test_wrong_full_rectangle_and_position(self):
        for suffix in ('root-rect', 'picture-rect', 'list-rect', 'sample', 'bounds'):
            with self.subTest(suffix=suffix):
                changed = [f'OBS|small-off96.{suffix}|0,0,1,1' if line.startswith(f'OBS|small-off96.{suffix}|') else line for line in self.lines]
                with self.assertRaises(ValueError): self.run_validation(changed)

    def test_missing_duplicate_zero_and_wrong_calls(self):
        index = next(i for i, line in enumerate(self.lines) if line.startswith('CALL|XImage_EnableCenter|'))
        for replacement in ([], [self.lines[index], self.lines[index]], ['CALL|XImage_EnableCenter|0'], ['CALL|XImage_EnableCenter|1']):
            with self.subTest(replacement=replacement), self.assertRaises(ValueError):
                self.run_validation(self.lines[:index] + replacement + self.lines[index + 1:])

    def test_unload_and_gate_required(self):
        for prefix in ('UNLOAD|', 'ORIGINAL_LOAD|'):
            with self.subTest(prefix=prefix), self.assertRaises(ValueError):
                self.run_validation([line for line in self.lines if not line.startswith(prefix)])

    def test_failure_and_unknown_record_rejected(self):
        for record in ('FAIL|draw', 'ERROR|load', 'UNRECOGNIZED|1'):
            with self.subTest(record=record), self.assertRaises(ValueError):
                self.run_validation(self.lines[:-1] + [record, self.lines[-1]])

    def test_receipt_must_match(self):
        self.receipt['checks'] += 1
        with self.assertRaises(ValueError): self.run_validation()

    def test_fixture_cannot_drop_required_calls_or_geometry(self):
        del self.fixture['cases']['gdi']['observations']['matrix144-1-1-2.picture-rect']
        with self.assertRaises(ValueError): self.run_validation()

    def test_pending_cannot_override_any_original_pixels_or_geometry(self):
        self.fixture['cases']['gdi']['pending_raster'] = {
            'matrix144-1-1-2': {'reason': 'test', 'observations': {'root-rect': '0,0,1,1'}}}
        with self.assertRaises(ValueError): self.run_validation()
        self.fixture['cases']['gdi']['pending_raster'] = {
            'matrix96-1-1-2': {'reason': 'test', 'observations': {'bounds': '0,0,1,1', 'palette': '0', 'nonwhite': '0'}}}
        with self.assertRaises(ValueError): self.run_validation()

    def test_one_channel_difference_in_full_144dpi_rgb_is_rejected(self):
        stage = sorted(STAGES)[0]
        expected = self.fixture['cases']['gdi']
        obs = expected['observations']
        left, top, right, bottom = map(int, obs[stage + '.sample'].split(','))
        rgb = bytearray(zlib.decompress(base64.b64decode(expected['sample_rgb'][stage])))
        # Change an interpolated color; the palette, bounds and nonwhite count
        # still agree, so only the complete RGB comparison can reject it.
        offset = next(i for i in range(0, len(rgb), 3)
                      if int.from_bytes(rgb[i:i+3], 'big') not in (*PALETTE, 0xffffff))
        rgb[offset] ^= 1
        pixels = bytearray(b'\xff' * (right * bottom * 4))
        for y in range(top, bottom):
            for x in range(left, right):
                source = ((y-top) * (right-left) + x-left) * 3
                destination = (y * right + x) * 4
                pixels[destination:destination+3] = rgb[source:source+3][::-1]
        header = struct.pack('<2sIHHI', b'BM', 54+len(pixels), 0, 0, 54)
        header += struct.pack('<IiiHHIIIIII', 40, right, -bottom, 1, 32, 0, 0, 0, 0, 0, 0)
        with tempfile.TemporaryDirectory() as directory:
            path = Path(directory)
            (path / (stage + '.bmp')).write_bytes(header + pixels)
            with self.assertRaisesRegex(ValueError, 'complete rendered RGB differs'):
                verify_captures(path, self.fixture, self.receipt, 'gdi', 'rebuilt')


if __name__ == '__main__':
    unittest.main()
