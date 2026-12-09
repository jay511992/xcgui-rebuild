"""Reject forged extraction contracts, incomplete consumers and every included RGB error."""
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

sys.path.insert(0, str(Path(__file__).resolve().parents[1] / 'tools'))
from compare_image_extract_icon import ORDINALS, SUITES, stages, validate, verify_capture, verify_captures
from compare_image_center import ORIGINAL_SHA256


class ExtractIconOracleTests(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        cls.fixture = json.loads(require_recording(Path(__file__).with_name('image_extract_icon_expected.json')).read_text(encoding='utf-8'))

    def record(self, backend='gdi', suite='window', role='rebuilt'):
        case = self.fixture['cases'][backend][suite]
        receipt = dict(status='PASS', role=role, backend=backend, checks=case['checks'], failures=0,
                       unloaded=role != 'linked', observations=copy.deepcopy(case['observations']), calls=copy.deepcopy(case['calls']))
        lines = ([f'ORIGINAL_LOAD|sha256={ORIGINAL_SHA256}'] if role == 'original' else [])
        lines += ['ROLE|'+role, *[f'ORDINAL|{k}|{v}' for k,v in ORDINALS.items()],
                  *[f'OBS|{k}|{v}' for k,v in receipt['observations'].items()],
                  'UNLOAD|'+str(int(role != 'linked')), *[f'CALL|{k}|{v}' for k,v in receipt['calls'].items()],
                  f'RESULT=PASS|checks={case["checks"]}|failures=0']
        return lines,receipt

    def test_complete_roles_backends_suites(self):
        self.assertEqual([len(stages(s)) for s in SUITES], [0,32,4])
        for backend in ('gdi','wic'):
            for suite in SUITES:
                for role in ('rebuilt','linked','original'):
                    lines,receipt = self.record(backend,suite,role)
                    result = validate('\n'.join(lines),'',0,self.fixture,receipt,backend,suite,role)
                    self.assertEqual(result['actual_unloads'], int(role != 'linked'))

    def test_wrong_ordinal_missing_or_duplicate_entry(self):
        lines,receipt = self.record()
        for changed in (lines[:1]+lines[2:], lines[:1]+[lines[1]]+lines[1:],
                        [s.replace('ExtractIcon|1000','ExtractIcon|959') for s in lines]):
            with self.assertRaises(ValueError): validate('\n'.join(changed),'',0,self.fixture,receipt,'gdi','window')

    def test_calls_checks_unload_failures_and_unknown_output(self):
        lines,receipt = self.record()
        for old,new in (('CALL|XImgSrc_LoadFromExtractIcon|14','CALL|XImgSrc_LoadFromExtractIcon|0'),
                        ('CALL|XImage_LoadFromExtractIcon|14','CALL|XImage_LoadFromExtractIcon|13'),
                        ('RESULT=PASS','RESULT=FAIL'), ('checks=259','checks=0'),
                        ('UNLOAD|1','UNLOAD|0'), ('native-unchanged|1','native-unchanged|0'),
                        ('source-file|NULL','source-file|EMPTY'), ('failure-null|0','failure-null|1')):
            changed = [s.replace(old,new) for s in lines]
            self.assertNotEqual(changed,lines)
            with self.subTest(change=old),self.assertRaises(ValueError):
                validate('\n'.join(changed),'',0,self.fixture,receipt,'gdi','window')
        for changed in (lines+[lines[-1]],lines[:-1]+['FAIL|bad',lines[-1]],lines[:-1]+[lines[3],lines[-1]]):
            with self.assertRaises(ValueError): validate('\n'.join(changed),'',0,self.fixture,receipt,'gdi','window')

    def test_receipt_process_and_gate_must_agree(self):
        lines,receipt = self.record()
        for field,value in (('checks',True),('unloaded',False),('failures',1),('role','linked'),('calls',{}),('observations',{})):
            changed = copy.deepcopy(receipt); changed[field] = value
            with self.subTest(field=field),self.assertRaises(ValueError):
                validate('\n'.join(lines),'',0,self.fixture,changed,'gdi','window')
        for stderr,code in (('diagnostic',0),('',1)):
            with self.assertRaises(ValueError): validate('\n'.join(lines),stderr,code,self.fixture,receipt,'gdi','window')
        for field,value in (('original_sha256','other'),('cases',{}),('ordinals',{})):
            fixture = copy.deepcopy(self.fixture); fixture[field] = value
            with self.assertRaises(ValueError): validate('\n'.join(lines),'',0,fixture,receipt,'gdi','window')

    def test_native_pixels_refs_file_lifetime_and_both_wic_holds(self):
        lines,receipt = self.record('wic')
        for key in ('source-group-first.native-pixels','frame-group-first.native-pixels',
                    'source-group-first.initial-source-refs','frame-group-first.initial-source-refs',
                    'frame-mask-only.file-deleted','cleanup.source.wic-readable','cleanup.frame.wic-release'):
            changed = copy.deepcopy(receipt); before = changed['observations'][key]
            changed['observations'][key] = 'wrong'
            text = '\n'.join(lines).replace(f'OBS|{key}|{before}',f'OBS|{key}|wrong')
            with self.subTest(key=key),self.assertRaises(ValueError):
                validate(text,'',0,self.fixture,changed,'wic','window')

    def test_real_parent_clip_and_immutable_picture_geometry(self):
        lines,receipt = self.record(suite='clip')
        for old,new in (('CALL|XEle_SetRect|2','CALL|XEle_SetRect|0'),
                        ('picture-rect|0,0,64,48','picture-rect|0,0,48,30'),
                        ('list-rect|16,16,64,71','list-rect|16,16,256,196')):
            changed = [s.replace(old,new) for s in lines]
            self.assertNotEqual(changed,lines)
            with self.assertRaises(ValueError): validate('\n'.join(changed),'',0,self.fixture,receipt,'gdi','clip')
        key = 'source-group-first-clip-144.sample'
        changed = copy.deepcopy(receipt); before = changed['observations'][key]
        l,t,r,b = map(int,before.split(',')); after = f'{l+1},{t+1},{r-1},{b-1}'
        changed['observations'][key] = after
        with self.assertRaises(ValueError):
            validate('\n'.join(lines).replace(f'OBS|{key}|{before}',f'OBS|{key}|{after}'),'',0,self.fixture,changed,'gdi','clip')

    def test_rgb_overflow_grayscale_single_channel_and_scrollbar_overlap(self):
        for suite,name,points in (
            ('window','source-group-first-144',((180,150),(45,85))),
            ('clip','source-group-first-clip-144',((80,80),(110,80),(80,120))),
            ('clip','frame-group-first-clip-96',((55,55),(75,55),(55,80)))):
            case = self.fixture['cases']['gdi'][suite]; _,receipt = self.record(suite=suite)
            screen = case['screenshots'][name]; w,h = screen['width'],screen['height']
            rgb = zlib.decompress(base64.b64decode(screen['rgb']))
            bgra = b''.join(rgb[i:i+3][::-1]+b'\xff' for i in range(0,len(rgb),3))
            header = struct.pack('<2sIHHI',b'BM',54+len(bgra),0,0,54)
            header += struct.pack('<IiiHHIIiiII',40,w,-h,1,32,0,0,0,0,0,0)
            original = header+bgra
            with tempfile.TemporaryDirectory(dir=os.environ.get('PI_SCRATCH_DIR')) as tmp:
                path = Path(tmp)/(name+'.bmp'); path.write_bytes(original)
                self.assertGreater(verify_capture(path,case,receipt,name)['pixels'],96*72)
                for x,y in points:
                    pos = 54+(y*w+x)*4
                    colors = (b'\0\0\0',b'\x80\x80\x80',b'\xff\xff\xff',b'\x01\x02\xfa',
                              bytes([original[pos]^1])+original[pos+1:pos+3])
                    for color in colors:
                        if original[pos:pos+3] == color: continue
                        changed = bytearray(original); changed[pos:pos+3] = color; path.write_bytes(changed)
                        with self.subTest(stage=name,point=(x,y),color=color),self.assertRaises(ValueError):
                            verify_capture(path,case,receipt,name)
                path.write_bytes(original)
                with self.assertRaises(ValueError): verify_captures(Path(tmp),self.fixture,receipt,'gdi',suite)

    def test_missing_extra_capture_and_shrunken_fixture_inventory(self):
        lines,receipt = self.record()
        fixture = copy.deepcopy(self.fixture); fixture['cases']['gdi']['window']['screenshots'].pop('source-group-first-96')
        with self.assertRaises(ValueError): validate('\n'.join(lines),'',0,fixture,receipt,'gdi','window')
        with tempfile.TemporaryDirectory(dir=os.environ.get('PI_SCRATCH_DIR')) as tmp:
            _,empty_receipt = self.record(suite='contract')
            self.assertEqual(verify_captures(Path(tmp),self.fixture,empty_receipt,'gdi','contract')['captures'],0)
            (Path(tmp)/'extra.bmp').write_bytes(b'wrong')
            with self.assertRaises(ValueError): verify_captures(Path(tmp),self.fixture,empty_receipt,'gdi','contract')


if __name__ == '__main__': unittest.main()
