"""Reject incomplete, stale or unsuccessful real image-template evidence."""
import copy
import base64
import json
from pathlib import Path
import struct
import sys
import tempfile
import unittest
import zlib

ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT / 'tools'))
from compare_listview_image_binding import picture_rgb, validate, verify_captures


class ImageTemplateOracleTests(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        cls.cases = json.loads((ROOT / 'tests/listview_image_binding_expected.json').read_text(encoding='utf-8'))['cases']

    def records(self, expected, role='rebuilt'):
        checks = expected['checks']
        if isinstance(checks, dict):
            checks = checks[role]
        receipt = dict(status='PASS', checks=checks, failures=0, unloaded=True,
                       observations=copy.deepcopy(expected['observations']), calls=copy.deepcopy(expected['calls']))
        text = '\n'.join([
            *[f'OBS|{name}|{value}' for name, value in expected['observations'].items()],
            'UNLOAD|1',
            *[f'CALL|{name}|{value}' for name, value in expected['calls'].items()],
            f'RESULT=PASS|checks={checks}|failures=0',
        ]) + '\n'
        return text, receipt

    def reject(self, text, expected, receipt, **kwargs):
        with self.assertRaises(ValueError):
            validate(text, kwargs.get('stderr', ''), kwargs.get('code', 0), expected, receipt)

    def test_all_four_template_backend_cases_require_complete_success(self):
        self.assertEqual(set(self.cases), {'gdi', 'wic', 'default-gdi', 'default-wic'})
        for case, expected in self.cases.items():
            for role in ('original', 'rebuilt'):
                with self.subTest(case=case, role=role):
                    text, receipt = self.records(expected, role)
                    self.assertEqual(validate(text, '', 0, expected, receipt, role)['actual_unloads'], 1)

    def test_every_image_text_index_and_reference_observation_is_exact(self):
        expected = self.cases['gdi']
        text, receipt = self.records(expected)
        for name, value in expected['observations'].items():
            line = f'OBS|{name}|{value}'
            with self.subTest(observation=name):
                self.reject(text.replace(line + '\n', '', 1), expected, receipt)
                self.reject(text.replace(line, line + '\n' + line, 1), expected, receipt)
                self.reject(text.replace(line, line + 'changed', 1), expected, receipt)
        self.reject(text.replace('UNLOAD|', 'OBS|unknown|1\nUNLOAD|'), expected, receipt)

    def test_every_bound_api_call_is_required_positive_and_unique(self):
        expected = self.cases['gdi']
        text, receipt = self.records(expected)
        for name, count in expected['calls'].items():
            line = f'CALL|{name}|{count}'
            with self.subTest(api=name):
                self.reject(text.replace(line + '\n', '', 1), expected, receipt)
                self.reject(text.replace(line, line + '\n' + line, 1), expected, receipt)
                self.reject(text.replace(line, f'CALL|{name}|0', 1), expected, receipt)
                self.reject(text.replace(line, f'CALL|{name}|{count + 1}', 1), expected, receipt)

    def test_failed_process_missing_unload_or_false_pass_is_rejected(self):
        expected = self.cases['gdi']
        text, receipt = self.records(expected)
        self.reject(text, expected, receipt, code=1)
        self.reject(text, expected, receipt, stderr='native failure')
        for before, after in (('UNLOAD|1', 'UNLOAD|0'), ('UNLOAD|1\n', ''),
                              ('RESULT=PASS', 'RESULT=FAIL'), ('failures=0', 'failures=1')):
            self.reject(text.replace(before, after), expected, receipt)
        self.reject(text + 'OBS|after-verdict|0\n', expected, receipt)
        self.reject('garbage\n' + text, expected, receipt)

    def test_receipt_must_match_actual_calls_values_and_verdict(self):
        expected = self.cases['gdi']
        text, receipt = self.records(expected)
        for field, value in (('status', 'FAIL'), ('checks', 0), ('failures', 1), ('unloaded', False),
                              ('observations', {}), ('calls', {})):
            altered = copy.deepcopy(receipt)
            altered[field] = value
            self.reject(text, expected, altered)

    def test_diagnostics_belong_in_receipt_and_cannot_extend_process_records(self):
        expected = self.cases['gdi']
        text, receipt = self.records(expected)
        step = next(name.rsplit('.', 1)[0] for name in expected['observations'] if name.endswith('.instance'))
        receipt['diagnostics'] = {step + '.raster0': '100'}
        self.assertEqual(validate(text, '', 0, expected, receipt)['actual_unloads'], 1)
        for diagnostic in (f'PIXEL-RASTER|{step}|color=0|count=100',
                           f'NATIVE-RECT|{step}|root=1,1,467,37|picture=0,0,32,32',
                           f'NATIVE-TEXT-RECT|{step}|0,0,150,40',
                           'STEP|bound-adapter-destroy-1'):
            with self.subTest(diagnostic=diagnostic):
                self.reject(diagnostic + '\n' + text, expected, receipt)

    def test_fixture_cannot_accept_empty_render_or_handle_leak(self):
        expected = self.cases['gdi']
        for field, value in (('observations', {}), ('calls', {}), ('checks', 0)):
            altered = copy.deepcopy(expected)
            altered[field] = value
            text, receipt = self.records(altered)
            self.reject(text, altered, receipt)
        altered = copy.deepcopy(expected)
        altered['observations']['handles.delta'] = '1'
        text, receipt = self.records(altered)
        self.reject(text, altered, receipt)
        altered = copy.deepcopy(expected)
        for key in altered['observations']:
            if '.pixels' in key:
                altered['observations'][key] = '0'
        text, receipt = self.records(altered)
        self.reject(text, altered, receipt)

    def test_public_instance_rectangles_cannot_be_replaced_by_origins_or_diagnostics(self):
        expected = copy.deepcopy(self.cases['gdi'])
        steps = [key.removesuffix('.instance') for key in expected['observations'] if key.endswith('.instance')]
        for step in steps:
            expected['observations'].setdefault(step + '.rect', '1,1,151,41')
        for step in steps:
            with self.subTest(step=step):
                altered = copy.deepcopy(expected)
                rectangle = altered['observations'].pop(step + '.rect')
                altered['observations'][step + '.origin'] = ','.join(rectangle.split(',')[:2])
                text, receipt = self.records(altered)
                receipt['diagnostics'] = {step + '.root_rect': rectangle}
                self.reject(text, altered, receipt)

    def test_full_picture_rgb_rejects_a_changed_nonpalette_pixel(self):
        expected = self.cases['gdi']
        stage = sorted(expected['image_rasters'])[0]
        entry = expected['image_rasters'][stage]
        left, top, right, bottom = entry['rect']
        rgb = bytearray(zlib.decompress(base64.b64decode(entry['rgb'])))
        # Preserve all three pure-color counts and the core observations.
        offset = next(i for i in range(0,len(rgb),3) if rgb[i:i+3] == b'\xff\xff\xff')
        rgb[offset] = 254
        pixels = bytearray(b'\xff'*(right*bottom*4))
        for y in range(top,bottom):
            for x in range(left,right):
                i = ((y-top)*(right-left)+x-left)*3
                j = (y*right+x)*4
                pixels[j:j+3] = rgb[i:i+3][::-1]
        header = struct.pack('<2sIHHI',b'BM',54+len(pixels),0,0,54)
        header += struct.pack('<IiiHHIIIIII',40,right,-bottom,1,32,0,0,0,0,0,0)
        with tempfile.TemporaryDirectory() as directory:
            path = Path(directory)
            (path/(stage+'.bmp')).write_bytes(header+pixels)
            with self.assertRaisesRegex(ValueError,'complete picture RGB differs'):
                verify_captures(path,expected)

    def test_complete_picture_rgb_and_geometry_cannot_be_omitted_or_truncated(self):
        pixels = b'\xff' * 16
        header = struct.pack('<2sIHHI', b'BM', 70, 0, 0, 54)
        header += struct.pack('<IiiHHIIIIII', 40, 2, -2, 1, 32, 0, 0, 0, 0, 0, 0)
        entry = dict(sample=[0, 0, 2, 2], counts=[0, 0, 0], picture_rect=[0, 0, 2, 2],
                     rect=[0, 0, 2, 2], rgb=base64.b64encode(zlib.compress(b'\xff' * 12)).decode('ascii'))
        expected = dict(observations={'picture.instance': '1'}, image_rasters={'picture': entry})
        with tempfile.TemporaryDirectory() as directory:
            path = Path(directory)
            (path / 'picture.bmp').write_bytes(header + pixels)
            self.assertEqual(verify_captures(path, expected), 1)
            for field in ('rect', 'rgb', 'picture_rect'):
                altered = copy.deepcopy(expected)
                altered['image_rasters']['picture'].pop(field)
                with self.subTest(field=field), self.assertRaises(ValueError):
                    verify_captures(path, altered)
            altered = copy.deepcopy(expected)
            altered['image_rasters']['picture']['rect'] = [0, 0, 2, 1]
            altered['image_rasters']['picture']['rgb'] = base64.b64encode(zlib.compress(b'\xff' * 6)).decode('ascii')
            with self.assertRaises(ValueError):
                verify_captures(path, altered)

    def test_pixel_below_the_old_default_sample_is_checked(self):
        # The original sample stopped above the bottom of the picture shape.
        # Preserve that sample and its palette counts while changing the image.
        pixels = bytearray(b'\xff' * 16)
        pixels[10] = 254
        header = struct.pack('<2sIHHI', b'BM', 70, 0, 0, 54)
        header += struct.pack('<IiiHHIIIIII', 40, 2, -2, 1, 32, 0, 0, 0, 0, 0, 0)
        expected = dict(observations={'picture.instance': '1'}, image_rasters={
            'picture': dict(sample=[0, 0, 2, 1], counts=[0, 0, 0], picture_rect=[0, 0, 2, 2],
                            rect=[0, 0, 2, 2], rgb=base64.b64encode(zlib.compress(b'\xff' * 12)).decode('ascii'))})
        with tempfile.TemporaryDirectory() as directory:
            path = Path(directory)
            (path / 'picture.bmp').write_bytes(header + pixels)
            with self.assertRaisesRegex(ValueError, 'complete picture RGB differs'):
                verify_captures(path, expected)

    def test_pending_background_cannot_override_a_custom_picture(self):
        pixels = bytes.fromhex('f6ccb7ff')
        header = struct.pack('<2sIHHI', b'BM', 58, 0, 0, 54)
        header += struct.pack('<IiiHHIIIIII', 40, 1, -1, 1, 32, 0, 0, 0, 0, 0, 0)
        entry = dict(sample=[0, 0, 1, 1], counts=[0, 0, 0], picture_rect=[0, 0, 1, 1], rect=[0, 0, 1, 1],
                     rgb=base64.b64encode(zlib.compress(bytes.fromhex('b6ccf6'))).decode('ascii'),
                     pending_background_rgb=base64.b64encode(zlib.compress(bytes.fromhex('b7ccf6'))).decode('ascii'))
        expected = dict(observations={'picture.instance': '1'}, image_rasters={'picture': entry})
        with tempfile.TemporaryDirectory() as directory:
            path = Path(directory)
            (path / 'picture.bmp').write_bytes(header + pixels)
            with self.assertRaisesRegex(ValueError, 'pending background'):
                verify_captures(path, expected)

    def test_only_reviewed_default_background_differences_are_allowed(self):
        for case in ('default-gdi', 'default-wic'):
            with self.subTest(case=case):
                entry = self.cases[case]['image_rasters']['default-inserted']
                original = zlib.decompress(base64.b64decode(entry['rgb']))
                baseline = zlib.decompress(base64.b64decode(entry['pending_background_rgb']))
                self.assertEqual(picture_rgb(entry, 'default-inserted', case, 'original'), original)
                self.assertEqual(picture_rgb(entry, 'default-inserted', case, 'rebuilt'), baseline)
                for bad_case, bad_stage in (('gdi', 'default-inserted'), (case, 'dpi144-item')):
                    with self.assertRaisesRegex(ValueError, 'pending background'):
                        picture_rgb(entry, bad_stage, bad_case, 'rebuilt')
                altered = copy.deepcopy(entry)
                altered['pending_background_pixels'] += 1
                with self.assertRaisesRegex(ValueError, 'pending background difference count'):
                    picture_rgb(altered, 'default-inserted', case, 'rebuilt')
                # Keep the number of differences unchanged while replacing an
                # accepted grayscale change by a colored change in the image.
                changed = next(i for i in range(0, len(original), 3)
                               if original[i:i+3] != baseline[i:i+3])
                for location, value in ((changed, b'\xf5\xf5\xf4'), (0, b'\xfe\xfe\xfe')):
                    altered = copy.deepcopy(entry)
                    invalid = bytearray(baseline)
                    invalid[changed:changed+3] = original[changed:changed+3]
                    invalid[location:location+3] = value
                    altered['pending_background_rgb'] = base64.b64encode(zlib.compress(invalid)).decode('ascii')
                    with self.assertRaisesRegex(ValueError, 'pending background changes image pixels'):
                        picture_rgb(altered, 'default-inserted', case, 'rebuilt')


if __name__ == '__main__':
    unittest.main()
