"""Reject forged PASS, shrunken geometry, stale native state and single RGB changes."""
import base64
import copy
import json
import os
from pathlib import Path
import struct
import sys
import tempfile
import unittest

from recorded_fixture import require_recording
import zlib

sys.path.insert(0,str(Path(__file__).resolve().parents[1]/'tools'))
from compare_image_draw_modes import ORDINALS, validate, verify_captures


class ImageDrawModesOracleTests(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        cls.fixture = json.loads(require_recording(Path(__file__).with_name('image_draw_modes_expected.json')).read_text(encoding='utf-8'))

    def setUp(self):
        self.case = self.fixture['cases']['gdi']['supplement']
        self.receipt = dict(status='PASS',role='rebuilt',backend='gdi',checks=self.case['checks'],
                            failures=0,unloaded=True,observations=copy.deepcopy(self.case['observations']),
                            calls=copy.deepcopy(self.case['calls']))
        self.lines = ['ROLE|rebuilt', *[f'ORDINAL|{n}|{v}' for n,v in ORDINALS.items()],
                      *[f'OBS|{k}|{v}' for k,v in self.receipt['observations'].items()],
                      'UNLOAD|1', *[f'CALL|{k}|{v}' for k,v in self.receipt['calls'].items()],
                      f'RESULT=PASS|checks={self.case["checks"]}|failures=0']

    def validate(self,lines=None,receipt=None,fixture=None):
        return validate('\n'.join(lines or self.lines),'',0,fixture or self.fixture,
                        receipt or self.receipt,'gdi','supplement')

    def test_complete_original_record(self):
        self.assertEqual(self.validate()['actual_unloads'],1)

    def test_rejects_missing_duplicate_or_wrong_ordinal(self):
        for replacement in ([],[self.lines[1],self.lines[1]],['ORDINAL|XImage_SetDrawType|982']):
            with self.subTest(replacement=replacement), self.assertRaises(ValueError):
                self.validate(self.lines[:1]+replacement+self.lines[2:])

    def test_rejects_zero_call_and_forged_pass_and_unload(self):
        for old,new in (('CALL|XImage_SetDrawType|172','CALL|XImage_SetDrawType|0'),
                        ('UNLOAD|1','UNLOAD|0'),('RESULT=PASS','RESULT=FAIL'),
                        ('native-unchanged|1','native-unchanged|0'),('reject5-6.return|0','reject5-6.return|1')):
            changed=[line.replace(old,new) for line in self.lines]
            self.assertNotEqual(changed,self.lines)
            with self.subTest(change=old),self.assertRaises(ValueError): self.validate(changed)

    def test_rejects_geometry_shrink_even_if_receipt_agrees(self):
        r=copy.deepcopy(self.receipt); r['observations']['alpha96-2.sample']='18,47,80,93'
        lines=[line.replace('alpha96-2.sample|17,46,81,94','alpha96-2.sample|18,47,80,93') for line in self.lines]
        with self.assertRaises(ValueError): self.validate(lines,r)

    def test_rejects_missing_scenario_and_fallback_fixture(self):
        fixture=copy.deepcopy(self.fixture)
        del fixture['cases']['gdi']['supplement']['screenshots']['alpha144-2']
        with self.assertRaises(ValueError): self.validate(fixture=fixture)

    def test_complete_rgb_and_picture_overflow_are_exact(self):
        with tempfile.TemporaryDirectory(dir=os.environ.get('PI_SCRATCH_DIR')) as temp:
            directory=Path(temp)
            for name,screen in self.case['screenshots'].items():
                rgb=zlib.decompress(base64.b64decode(screen['rgb']))
                bgra=b''.join(rgb[i:i+3][::-1]+b'\xff' for i in range(0,len(rgb),3))
                width,height=screen['width'],screen['height']
                header=struct.pack('<2sIHHI',b'BM',54+len(bgra),0,0,54)
                header+=struct.pack('<IiiHHIIiiII',40,width,-height,1,32,0,0,0,0,0,0)
                (directory/(name+'.bmp')).write_bytes(header+bgra)
            self.assertEqual(verify_captures(directory,self.fixture,self.receipt,'gdi','supplement')['captures'],47)
            # Changing one mixed channel is not caught by the pure-palette
            # counts; the full RGB comparator must independently reject it.
            path=directory/'asymmetric144.bmp'; original=path.read_bytes(); data=bytearray(original)
            index=54+(74*360+117)*4
            data[index]^=1; path.write_bytes(data)
            with self.assertRaises(ValueError): verify_captures(directory,self.fixture,self.receipt,'gdi','supplement')
            path.write_bytes(original)
            path=directory/'alpha144-3.bmp'; data=bytearray(path.read_bytes())
            # Global colored overflow outside picture must also be included.
            index=54+(150*360+180)*4; data[index:index+4]=bytes((1,2,250,255)); path.write_bytes(data)
            with self.assertRaises(ValueError): verify_captures(directory,self.fixture,self.receipt,'gdi','supplement')

    def test_rejects_achromatic_overflow(self):
        with tempfile.TemporaryDirectory(dir=os.environ.get('PI_SCRATCH_DIR')) as temp:
            directory=Path(temp)
            for name,screen in self.case['screenshots'].items():
                rgb=zlib.decompress(base64.b64decode(screen['rgb']))
                bgra=b''.join(rgb[i:i+3][::-1]+b'\xff' for i in range(0,len(rgb),3))
                header=struct.pack('<2sIHHI',b'BM',54+len(bgra),0,0,54)
                header+=struct.pack('<IiiHHIIiiII',40,screen['width'],-screen['height'],1,32,0,0,0,0,0,0)
                (directory/(name+'.bmp')).write_bytes(header+bgra)
            path=directory/'alpha144-3.bmp'; original=path.read_bytes()
            # Reviewer R1: this white content pixel is outside the entire picture.
            index=54+(150*360+180)*4
            self.assertEqual(original[index:index+3],b'\xff\xff\xff')
            for value in (0,128):
                data=bytearray(original); data[index:index+4]=bytes((value,value,value,255)); path.write_bytes(data)
                with self.subTest(overflow=value),self.assertRaises(ValueError):
                    verify_captures(directory,self.fixture,self.receipt,'gdi','supplement')
            path.write_bytes(original)
            # Erasing an existing antialiased overflow pixel to white must fail too.
            sample=tuple(map(int,self.case['observations']['alpha144-3.sample'].split(',')))
            l,t,r,b=sample
            from compare_image_center import PALETTE
            outside=[i for i in range(360*260) if not (l<=i%360<r and t<=i//360<b)
                     and 30<=i%360<160 and 69<=i//360<150
                     and int.from_bytes(original[54+i*4:57+i*4],'little') not in (*PALETTE,0xffffff)]
            self.assertTrue(outside)
            index=54+outside[0]*4; data=bytearray(original); data[index:index+4]=b'\xff'*4; path.write_bytes(data)
            with self.assertRaises(ValueError): verify_captures(directory,self.fixture,self.receipt,'gdi','supplement')


if __name__=='__main__': unittest.main()
