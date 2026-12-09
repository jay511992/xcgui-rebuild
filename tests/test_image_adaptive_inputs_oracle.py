"""Adaptive input acceptance rejects altered state, geometry and any RGB error."""
import base64
import copy
import json
import os
from pathlib import Path
import struct
import sys
import tempfile
import unittest
import zlib

sys.path.insert(0, str(Path(__file__).resolve().parents[1] / 'tools'))
from compare_image_adaptive_inputs import ORDINALS, STAGES, validate, verify_capture, verify_captures


class AdaptiveInputsOracleTests(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        cls.fixture = json.loads(Path(__file__).with_name('image_adaptive_inputs_expected.json').read_text(encoding='utf-8'))

    def setUp(self):
        self.case = self.fixture['cases']['gdi']
        self.receipt = dict(status='PASS', role='rebuilt', backend='gdi', checks=self.case['checks'],
                            failures=0, unloaded=True, observations=copy.deepcopy(self.case['observations']),
                            calls=copy.deepcopy(self.case['calls']))
        self.lines = ['ROLE|rebuilt', *[f'ORDINAL|{k}|{v}' for k,v in ORDINALS.items()],
                      *[f'OBS|{k}|{v}' for k,v in self.receipt['observations'].items()], 'UNLOAD|1',
                      *[f'CALL|{k}|{v}' for k,v in self.receipt['calls'].items()],
                      f'RESULT=PASS|checks={self.case["checks"]}|failures=0']

    def validate(self, lines=None, receipt=None, fixture=None, suite='window'):
        return validate('\n'.join(self.lines if lines is None else lines), '', 0,
                        self.fixture if fixture is None else fixture,
                        self.receipt if receipt is None else receipt, 'gdi', suite=suite)

    def test_parent_clip_requires_real_resize_and_frozen_complete_geometry(self):
        self.fixture = json.loads(Path(__file__).with_name('image_adaptive_inputs_clip_expected.json').read_text(encoding='utf-8'))
        self.setUp()
        self.assertEqual(self.validate(suite='clip')['actual_unloads'], 1)
        for old,new in (('CALL|XEle_SetRect|4','CALL|XEle_SetRect|0'),
                        ('picture-rect|0,0,64,48','picture-rect|0,0,48,30'),
                        ('list-rect|16,16,64,71','list-rect|16,16,256,196')):
            lines = [line.replace(old,new) for line in self.lines]
            self.assertNotEqual(lines,self.lines)
            with self.subTest(change=old), self.assertRaises(ValueError):
                self.validate(lines,suite='clip')

    def test_parent_clip_preserves_scrollbar_overlap_and_outside_parent_pixels(self):
        self.fixture = json.loads(Path(__file__).with_name('image_adaptive_inputs_clip_expected.json').read_text(encoding='utf-8'))
        self.setUp()
        name = 'parent-clip-memory-144'; screen = self.case['screenshots'][name]
        rgb = zlib.decompress(base64.b64decode(screen['rgb']))
        bgra = b''.join(rgb[i:i+3][::-1]+b'\xff' for i in range(0,len(rgb),3))
        width,height = screen['width'],screen['height']
        header = struct.pack('<2sIHHI',b'BM',54+len(bgra),0,0,54)
        header += struct.pack('<IiiHHIIiiII',40,width,-height,1,32,0,0,0,0,0,0)
        original = header + bgra
        with tempfile.TemporaryDirectory(dir=os.environ['PI_SCRATCH_DIR']) as temp:
            path = Path(temp)/(name+'.bmp'); path.write_bytes(original)
            self.assertGreater(verify_capture(path,self.case,self.receipt,name)['pixels'],96*72)
            # All three points are in the immutable complete picture: scrollbar,
            # right of the parent, and below the parent. Gray errors count too.
            for x,y in ((80,80),(110,80),(80,120)):
                index = 54+(y*width+x)*4
                for color in (b'\0\0\0',b'\x80\x80\x80',b'\xf5\xf5\xf5',b'\xff\xff\xff'):
                    if original[index:index+3] == color: continue
                    changed = bytearray(original); changed[index:index+3] = color; path.write_bytes(changed)
                    with self.subTest(point=(x,y),color=color),self.assertRaises(ValueError):
                        verify_capture(path,self.case,self.receipt,name)

    def test_complete_fixed_original_record(self):
        self.assertEqual(self.validate()['actual_unloads'], 1)
        self.assertEqual(len(STAGES), 51)

    def test_rejects_missing_duplicate_and_wrong_ordinals(self):
        for entries in ([], [self.lines[1],self.lines[1]], ['ORDINAL|XImage_LoadMemoryAdaptive|967']):
            with self.subTest(entries=entries), self.assertRaises(ValueError):
                self.validate(self.lines[:1] + entries + self.lines[2:])

    def test_rejects_forged_calls_verdict_unload_and_native(self):
        for old,new in (('CALL|XImage_LoadMemoryAdaptive|16','CALL|XImage_LoadMemoryAdaptive|0'),
                        ('UNLOAD|1','UNLOAD|0'), ('RESULT=PASS','RESULT=FAIL'),
                        ('native-unchanged|1','native-unchanged|0'), ('initial0.refs|0,1','initial0.refs|0,0'),
                        ('failure.corrupt|0','failure.corrupt|1')):
            lines = [line.replace(old,new) for line in self.lines]
            self.assertNotEqual(lines, self.lines)
            with self.subTest(change=old), self.assertRaises(ValueError): self.validate(lines)

    def test_rejects_missing_or_extra_observation_and_receipt_disagreement(self):
        for lines in (self.lines[:3]+self.lines[4:], self.lines[:-1]+[self.lines[3],self.lines[-1]]):
            with self.assertRaises(ValueError): self.validate(lines)
        receipt = copy.deepcopy(self.receipt); receipt['checks'] += 1
        with self.assertRaises(ValueError): self.validate(receipt=receipt)

    def test_rejects_shrunken_geometry_even_if_receipt_agrees(self):
        key = 'memory-png-asymmetric-144-normal.sample'
        receipt = copy.deepcopy(self.receipt)
        before = receipt['observations'][key]; l,t,r,b = map(int,before.split(','))
        after = f'{l+1},{t+1},{r-1},{b-1}'; receipt['observations'][key] = after
        lines = [line.replace(f'OBS|{key}|{before}',f'OBS|{key}|{after}') for line in self.lines]
        with self.assertRaises(ValueError): self.validate(lines,receipt)

    def test_rejects_missing_scenario_and_original_gate(self):
        fixture = copy.deepcopy(self.fixture); fixture['cases']['gdi']['screenshots'].pop(next(iter(STAGES)))
        with self.assertRaises(ValueError): self.validate(fixture=fixture)
        fixture = copy.deepcopy(self.fixture); fixture['original_sha256'] = 'other'
        with self.assertRaises(ValueError): self.validate(fixture=fixture)

    def test_complete_rgb_mask_rejects_gray_black_white_colored_and_single_channel(self):
        name = 'memory-png-negative-144-normal'
        screen = self.case['screenshots'][name]
        rgb = zlib.decompress(base64.b64decode(screen['rgb']))
        bgra = b''.join(rgb[i:i+3][::-1]+b'\xff' for i in range(0,len(rgb),3))
        width,height = screen['width'],screen['height']
        header = struct.pack('<2sIHHI',b'BM',54+len(bgra),0,0,54)
        header += struct.pack('<IiiHHIIiiII',40,width,-height,1,32,0,0,0,0,0,0)
        with tempfile.TemporaryDirectory(dir=os.environ['PI_SCRATCH_DIR']) as temp:
            path = Path(temp)/(name+'.bmp'); original = header+bgra; path.write_bytes(original)
            self.assertGreater(verify_capture(path,self.case,self.receipt,name)['pixels'], 64*48)
            # Fixed ListView content point outside the complete picture.
            index = 54+(150*width+180)*4
            self.assertEqual(original[index:index+3], b'\xff\xff\xff')
            for value in (b'\0\0\0', b'\x80\x80\x80', b'\x01\x02\xfa', b'\xfe\xff\xff'):
                changed = bytearray(original); changed[index:index+3] = value; path.write_bytes(changed)
                with self.subTest(value=value),self.assertRaises(ValueError):
                    verify_capture(path,self.case,self.receipt,name)
            # Erasing one included nonwhite pixel to white must also fail.
            from compare_image_draw_modes import comparison_mask
            mask,_ = comparison_mask(width,height,self.case['observations'],name)
            pixel = next(i for i,include in enumerate(mask) if include and original[54+i*4:57+i*4] != b'\xff'*3)
            changed = bytearray(original); changed[54+pixel*4:57+pixel*4] = b'\xff'*3; path.write_bytes(changed)
            with self.assertRaises(ValueError): verify_capture(path,self.case,self.receipt,name)
            with self.assertRaises(ValueError): verify_captures(Path(temp),self.fixture,self.receipt,'gdi')


if __name__ == '__main__': unittest.main()
