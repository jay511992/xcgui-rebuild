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

sys.path.insert(0, str(Path(__file__).resolve().parents[1]/'tools'))
from compare_image_transparent_color import ORDINALS, stages, validate, verify_captures, audit_clip_guards


class TransparentColorOracleTests(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        cls.fixture = json.loads(require_recording(Path(__file__).parent / 'fixtures/image_transparent_color_expected.json').read_text(encoding='utf-8'))
        cls.backend, cls.suite = 'gdi', 'mode2'
        cls.case = cls.fixture['cases'][cls.backend][cls.suite]
        cls.temp = tempfile.TemporaryDirectory(prefix='transparent_color-comparator-')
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

    def test_missing_each_transparent_color_call(self):
        for name in ORDINALS:
            value = self.receipt['calls'].pop(name)
            with self.assertRaises(ValueError): self.validate()
            self.receipt['calls'][name] = value

    def test_missing_scene(self):
        self.receipt['observations'].pop('toggle-m2-d96-o17.input')
        with self.assertRaises(ValueError): self.validate()

    def test_wrong_ordinal(self):
        with self.assertRaises(ValueError): self.validate(self.stdout().replace('|942','|943'))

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
        self.receipt['observations']['toggle-m2-d96-o17-plain-enabled1.native-pixels']='00000000'
        with self.assertRaises(ValueError): self.validate()

    def test_wrong_key_or_enable_order(self):
        self.receipt['observations']['toggle-m2-d96-o17-plain-disabled.action-0']='0,0,0,0'
        with self.assertRaises(ValueError): self.validate()

    def test_wrong_actual_backend(self):
        self.receipt['observations']['backend.is-d2d']='1'
        with self.assertRaises(ValueError): self.validate()

    def test_state_only_filter_rejects_actual_unfiltered_pixels(self):
        name='toggle-m2-d96-o17-plain-enabled1'; path=self.directory/(name+'.bmp')
        try:
            path.write_bytes(self.bmp['toggle-m2-d96-o17-baseline'])
            with self.assertRaisesRegex(ValueError,'complete client RGB differs'):
                verify_captures(self.directory,self.fixture,self.receipt,self.backend,self.suite)
        finally: path.write_bytes(self.bmp[name])

    def test_wrong_matching_alpha_rejects_actual_ex128_pixels(self):
        name='toggle-m2-d96-o17-plain-enabled1'; path=self.directory/(name+'.bmp')
        try:
            path.write_bytes(self.bmp['toggle-m2-d96-o17-ex128-enabled1'])
            with self.assertRaisesRegex(ValueError,'complete client RGB differs'):
                verify_captures(self.directory,self.fixture,self.receipt,self.backend,self.suite)
        finally: path.write_bytes(self.bmp[name])

    def test_reduced_picture_geometry(self):
        self.receipt['observations']['toggle-m2-d96-o17-plain-enabled1.picture-rect']='0,0,64,48'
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

    def test_header_background_rejects_all_channels(self):
        self.mutate_rgb('toggle-m2-d96-o17-plain-enabled1',49,36,[0x000000,0x808080,0xffffff,0xf5f5f4])

    def test_full_picture_clip_edge_and_far_background_reject_rgb(self):
        for x,y in ((17,46),(81,94),(180,150),(359,259)):
            with self.subTest(x=x,y=y):
                self.mutate_rgb('toggle-m2-d96-o17-plain-enabled1',x,y,[0x000000,0x808080,0xabcdef,0xffffff])

    def test_t1_all_modes_backends_and_dpis_have_visible_later_guards(self):
        rows = [row for case in self.fixture['clip_cases'].values() for row in audit_clip_guards(case)]
        self.assertEqual(len(rows), 24)
        self.assertTrue(all(r['visible_guard_pixels'] >= 20 for r in rows))
        self.assertTrue(all(r['main_clip_witnesses'][phase]['pixels'] > 0
                            for r in rows for phase in ('baseline', 'filtered')))

    def test_t1_old_horizontal_cut_guard_is_rejected(self):
        for backend in ('gdi', 'wic'):
            for dpi in (96, 144):
                case = copy.deepcopy(self.fixture['cases'][backend]['mode2'])
                stage = f'clip-m2-d{dpi}-o17-cut-baseline'
                case['observations'][stage+'.neighbor-103'] = '100,0,119,23'
                with self.assertRaisesRegex(ValueError, 'T1 cut guard not visible'):
                    audit_clip_guards(case)

    @staticmethod
    def overwrite_fixture_rect(case, stage, rectangle, color):
        screen = case['screenshots'][stage]
        raw = bytearray(zlib.decompress(base64.b64decode(screen['rgb'])))
        for y in range(rectangle[1], rectangle[3]):
            for x in range(rectangle[0], rectangle[2]):
                offset = (y*360+x)*3
                raw[offset:offset+3] = color.to_bytes(3, 'big')
        screen['rgb'] = base64.b64encode(zlib.compress(raw)).decode('ascii')

    def test_t1_geometry_without_visible_guard_pixels_is_rejected(self):
        case = copy.deepcopy(self.case)
        row = audit_clip_guards(case)[0]
        self.overwrite_fixture_rect(case, row['stage'], row['guard_rectangle'], 0xffffff)
        with self.assertRaisesRegex(ValueError, 'no distinctive visible pixels'):
            audit_clip_guards(case)

    def test_t1_later_guard_pollution_is_rejected(self):
        for color in (0x000000, 0x808080, 0xffffff):
            case = copy.deepcopy(self.case)
            row = audit_clip_guards(case)[0]
            self.overwrite_fixture_rect(case, row['stage'].replace('-baseline', '-filtered'),
                                        row['guard_rectangle'], color)
            with self.assertRaisesRegex(ValueError, 'later opaque guard changed'):
                audit_clip_guards(case)

    def test_t1_picture_outside_without_actual_clipped_pixels_is_rejected(self):
        case = copy.deepcopy(self.case)
        for phase in ('baseline', 'filtered'):
            case['screenshots']['clip-m2-d96-o17-full-'+phase] = copy.deepcopy(
                case['screenshots']['clip-m2-d96-o17-cut-'+phase])
        with self.assertRaisesRegex(ValueError, 'no actual image pixels clipped'):
            audit_clip_guards(case)

    def test_t1_guard_without_matching_key_is_rejected(self):
        case = copy.deepcopy(self.case)
        stage = 'clip-m2-d96-o17-cut-baseline'
        case['observations'][stage+'.guard-native'] = case['observations'][stage+'.guard-native'].replace('ff123456','ff133456')
        with self.assertRaisesRegex(ValueError, '27 exact-key pixels'):
            audit_clip_guards(case)

    def test_t1_guard_positive_control_must_show_filtering(self):
        case = copy.deepcopy(self.case)
        stage='clip-m2-d96-o17-cut'
        case['screenshots'][stage+'-guard-filter-positive'] = copy.deepcopy(case['screenshots'][stage+'-filtered'])
        with self.assertRaisesRegex(ValueError, 'positive control is not discriminating'):
            audit_clip_guards(case)

    def test_t1_cut_guard_rgb_rejects_black_gray_white_and_one_channel(self):
        for row in audit_clip_guards(self.case):
            x, y = row['guard_rectangle'][:2]
            self.mutate_rgb(row['stage'].replace('-baseline', '-filtered'), x+5, y+8,
                            [0x000000, 0x808080, 0xffffff, 0x1f354e])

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
