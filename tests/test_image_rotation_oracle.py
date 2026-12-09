import base64
import copy
import json
import math
from pathlib import Path
import struct
import sys
import tempfile
import unittest

from recorded_fixture import require_recording
import zlib

sys.path.insert(0, str(Path(__file__).resolve().parents[1]/'tools'))
from compare_image_rotation import ORDINALS, stages, validate, verify_captures


class RotationOracleTests(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        cls.fixture = json.loads(require_recording(Path(__file__).parent / 'fixtures/image_rotation_expected.json').read_text(encoding='utf-8'))
        cls.backend, cls.suite = 'gdi', 'mode2'
        cls.case = cls.fixture['cases'][cls.backend][cls.suite]
        cls.temp = tempfile.TemporaryDirectory(prefix='rotation-comparator-')
        cls.directory = Path(cls.temp.name)
        cls.bmp = {}
        for name, screen in cls.case['screenshots'].items():
            raw = zlib.decompress(base64.b64decode(screen['rgb']))
            pixels = bytearray()
            for i in range(0,len(raw),3): pixels.extend((raw[i+2],raw[i+1],raw[i],255))
            data = struct.pack('<2sIHHI',b'BM',54+len(pixels),0,0,54)
            data += struct.pack('<IiiHHIIiiII',40,screen['width'],-screen['height'],1,32,0,len(pixels),0,0,0,0)
            cls.bmp[name] = data+pixels
            (cls.directory/(name+'.bmp')).write_bytes(cls.bmp[name])

    @classmethod
    def tearDownClass(cls): cls.temp.cleanup()

    def setUp(self):
        self.receipt = dict(status='PASS',role='rebuilt',backend=self.backend,suite=self.suite,
            checks=self.case['checks'],failures=0,unloaded=True,observations=copy.deepcopy(self.case['observations']),
            calls=copy.deepcopy(self.case['calls']))

    def stdout(self, receipt=None):
        value = receipt or self.receipt
        lines = ['ROLE|'+value['role']]+[f'ORDINAL|{name}|{ordinal}' for name,ordinal in ORDINALS.items()]
        lines += [f'OBS|{key}|{item}' for key,item in value['observations'].items()]
        lines += ['UNLOAD|'+str(int(value['unloaded']))]
        lines += [f'CALL|{key}|{item}' for key,item in value['calls'].items()]
        return '\n'.join(lines+[f'RESULT=PASS|checks={value["checks"]}|failures=0'])+'\n'

    def validate(self, stdout=None, **kwargs):
        return validate(self.stdout() if stdout is None else stdout,'',0,self.fixture,self.receipt,
            self.backend,self.suite,**kwargs)

    def test_original_fixture_accepts_complete_client(self):
        self.validate()
        result=verify_captures(self.directory,self.fixture,self.receipt,self.backend,self.suite)
        self.assertEqual(result['compared_rgb_pixels'],len(stages(self.suite))*360*260)
        self.assertTrue(all(r['exclusions']==[] for r in result['comparisons']))

    def test_missing_rotation_call(self):
        del self.receipt['calls']['XImage_SetRotateAngle']
        with self.assertRaises(ValueError): self.validate()

    def test_missing_scene(self):
        self.receipt['observations'].pop('angle-m2-negative.input')
        with self.assertRaises(ValueError): self.validate()

    def test_wrong_ordinal(self):
        with self.assertRaises(ValueError): self.validate(self.stdout().replace('|983','|984'))

    def test_residual_handle(self):
        self.receipt['observations']['cleanup.registry-delta']='1'
        with self.assertRaises(ValueError): self.validate()

    def test_dynamic_missing_unload(self):
        self.receipt['unloaded']=False
        with self.assertRaises(ValueError): self.validate()

    def test_linked_is_not_a_dynamic_unload(self):
        self.receipt.update(role='linked',unloaded=False)
        self.validate(role='linked')
        self.receipt['unloaded']=True
        with self.assertRaises(ValueError): self.validate(role='linked')

    def test_native_source_change(self):
        self.receipt['observations']['angle-m2-negative.native-pixels']='00000000'
        with self.assertRaises(ValueError): self.validate()

    def test_wrong_old_float_bits(self):
        self.receipt['observations']['angle-m2-negative.set-angle']='1,3258187776'
        with self.assertRaises(ValueError): self.validate()

    def test_reduced_picture_geometry(self):
        self.receipt['observations']['angle-m2-negative.picture-rect']='0,0,64,48'
        with self.assertRaises(ValueError): self.validate()
        with self.assertRaises(ValueError): verify_captures(self.directory,self.fixture,self.receipt,self.backend,self.suite)

    def test_missing_and_truncated_bmp(self):
        name=stages(self.suite)[0]; path=self.directory/(name+'.bmp')
        try:
            path.unlink()
            with self.assertRaises(ValueError): verify_captures(self.directory,self.fixture,self.receipt,self.backend,self.suite)
            path.write_bytes(self.bmp[name][:-4])
            with self.assertRaises(ValueError): verify_captures(self.directory,self.fixture,self.receipt,self.backend,self.suite)
        finally: path.write_bytes(self.bmp[name])

    def test_rotation_aabb_former_header_exclusion_rejects_all_channels(self):
        # Fixed input: picture [17,46,82,95], -45 degrees, group header y17..41.
        # The conservative rotation AABB intersects that former exclusion above
        # the unrotated picture. The complete-client contract includes it even
        # where the native picture clip leaves background unchanged.
        name='angle-m2-negative'; x,y=49,36
        extent=(65+49)*math.sqrt(0.5)/2
        self.assertLess(70.5-extent,y); self.assertLess(y,41); self.assertLess(y,46)
        self.assertLess(abs(x-49.5),extent)
        self.mutate_rgb(name,x,y,[0x000000,0x808080,0xffffff,0xf5f5f4])

    def test_full_picture_clip_edge_and_far_background_reject_rgb(self):
        for x,y in ((17,46),(81,94),(180,150),(359,259)):
            with self.subTest(x=x,y=y):
                self.mutate_rgb('angle-m2-negative',x,y,[0x000000,0x808080,0xabcdef,0xffffff])

    def mutate_rgb(self,name,x,y,colors):
        path=self.directory/(name+'.bmp'); original=self.bmp[name]; offset=54+(y*360+x)*4
        old=int.from_bytes(original[offset:offset+3],'little')
        try:
            for color in colors:
                if color==old: color ^= 1
                changed=bytearray(original);changed[offset:offset+3]=color.to_bytes(3,'little')
                path.write_bytes(changed)
                with self.assertRaisesRegex(ValueError,'complete client RGB differs'):
                    verify_captures(self.directory,self.fixture,self.receipt,self.backend,self.suite)
        finally: path.write_bytes(original)


if __name__=='__main__': unittest.main()
