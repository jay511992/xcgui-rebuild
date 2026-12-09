"""Reject plausible false passes using the frozen original inputs and exact logs."""
import base64
import copy
import json
from pathlib import Path
import struct
import sys
import tempfile
import unittest

from recorded_fixture import require_recording
import zlib

ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT/'tools'))
from compare_image_size_split import GROUPS, ORDINALS, SUITES, validate, verify_captures


class SizeSplitOracleTests(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        cls.fixture = json.loads(require_recording(ROOT / 'tests/fixtures/image_size_split_expected.json').read_text(encoding='utf-8'))

    def setUp(self):
        self.suite = 'visible-tile-d144-o17-clip'
        self.case = self.fixture['cases']['gdi'][self.suite]
        self.receipt = dict(status='PASS', role='rebuilt', suite='render', backend='gdi', failures=0,
                            unloaded=True, **{k: copy.deepcopy(self.case[k]) for k in ('checks', 'calls', 'observations')})

    def text(self, receipt=None):
        r = receipt or self.receipt
        return '\n'.join(['ROLE|'+r['role'], *[f'ORDINAL|{n}|{o}' for n, o in ORDINALS.items()],
            *[f'OBS|{k}|{v}' for k, v in r['observations'].items()],
            'UNLOAD|'+str(int(r['unloaded'])), *[f'CALL|{k}|{v}' for k, v in r['calls'].items()],
            f'RESULT=PASS|checks={r["checks"]}|failures=0'])

    def validate(self, text=None, receipt=None, fixture=None, role='rebuilt'):
        return validate(text or self.text(), '', 0, fixture or self.fixture,
                        receipt or self.receipt, 'gdi', self.suite, role)

    def capture(self, directory, mutate=None):
        screen = self.case['screenshots'][self.suite]
        width, height = screen['width'], screen['height']
        rgb = zlib.decompress(base64.b64decode(screen['rgb']))
        data = bytearray(b''.join(rgb[i:i+3][::-1]+b'\xff' for i in range(0, len(rgb), 3)))
        if mutate: mutate(data, width, height)
        header = struct.pack('<HIHHI', 0x4d42, 54+len(data), 0, 0, 54)
        header += struct.pack('<IiiHHIIiiII', 40, width, -height, 1, 32, 0, len(data), 0, 0, 0, 0)
        (directory/(self.suite+'.bmp')).write_bytes(header+data)

    def test_valid_dynamic_and_linked(self):
        self.validate()
        self.receipt.update(role='linked', unloaded=False)
        self.validate(role='linked')

    def test_ctest_groups_cover_each_frozen_suite_once(self):
        grouped = [suite for group in GROUPS.values() for suite in group]
        self.assertEqual(len(grouped), len(set(grouped)))
        self.assertEqual(set(grouped), set(SUITES))
        for backend in ('gdi', 'wic'):
            self.assertEqual(set(grouped), set(self.fixture['cases'][backend]))

    def test_missing_setter_call(self):
        del self.receipt['calls']['XImage_SetSplitEqual']
        with self.assertRaises(ValueError): self.validate()

    def test_missing_scale_call(self):
        del self.receipt['calls']['XImage_SetScaleSize']
        with self.assertRaises(ValueError): self.validate()

    def test_missing_scenario(self):
        fixture = copy.deepcopy(self.fixture)
        del fixture['cases']['wic']['zero-m3']
        with self.assertRaises(ValueError): self.validate(fixture=fixture)

    def test_missing_ordinal(self):
        text = self.text().replace('ORDINAL|XImage_SetScaleSize|984\n', '')
        with self.assertRaises(ValueError): self.validate(text=text)

    def test_duplicate_call(self):
        text = self.text().replace('UNLOAD|1', 'CALL|XImage_SetScaleSize|1\nUNLOAD|1')
        with self.assertRaises(ValueError): self.validate(text=text)

    def test_retained_handles(self):
        self.receipt['observations']['cleanup.registry-delta'] = '1'
        with self.assertRaises(ValueError): self.validate()

    def test_missing_unload(self):
        self.receipt['unloaded'] = False
        with self.assertRaises(ValueError): self.validate()

    def test_native_pixel_change(self):
        key = next(k for k in self.receipt['observations'] if k.endswith('.native-pixels'))
        self.receipt['observations'][key] = 'ff000000'
        with self.assertRaises(ValueError): self.validate()

    def test_changed_picture_size(self):
        self.receipt['observations'][self.suite+'.picture-rect'] = '0,0,32,24'
        with tempfile.TemporaryDirectory() as temp:
            directory = Path(temp); self.capture(directory)
            with self.assertRaises(ValueError): verify_captures(directory, self.fixture, self.receipt, 'gdi', self.suite)

    def test_missing_bmp(self):
        with tempfile.TemporaryDirectory() as temp:
            with self.assertRaises(ValueError): verify_captures(Path(temp), self.fixture, self.receipt, 'gdi', self.suite)

    def test_complete_reference_and_rgb_mutations(self):
        with tempfile.TemporaryDirectory() as temp:
            directory = Path(temp); self.capture(directory)
            result = verify_captures(directory, self.fixture, self.receipt, 'gdi', self.suite)
            self.assertGreater(result['compared_rgb_pixels'], 80000)
            for color in (0x000000, 0x808080, 0xff00ff):
                with self.subTest(outside_color=color):
                    def change(data, width, height):
                        offset = (150*width+180)*4
                        data[offset:offset+3] = color.to_bytes(3, 'little')
                    self.capture(directory, change)
                    with self.assertRaises(ValueError): verify_captures(directory, self.fixture, self.receipt, 'gdi', self.suite)
            for color in (0xffffff, None):
                with self.subTest(inside_color=color):
                    def change(data, width, height):
                        # Alter a frozen colored pixel inside the complete picture.
                        offsets = [(y*width+x)*4 for y in range(70, 110) for x in range(27, 80)]
                        offset = next(i for i in offsets if len(set(data[i:i+3])) > 1)
                        if color is None: data[offset] ^= 1
                        else: data[offset:offset+3] = b'\xff\xff\xff'
                    self.capture(directory, change)
                    with self.assertRaises(ValueError): verify_captures(directory, self.fixture, self.receipt, 'gdi', self.suite)


if __name__ == '__main__': unittest.main()
