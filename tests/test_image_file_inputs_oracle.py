"""Comparator unit inputs are synthetic; they are never frozen original evidence."""
import base64
import copy
import json
from pathlib import Path
import struct
import sys
import tempfile
import unittest
import zlib

from recorded_fixture import require_recording

sys.path.insert(0, str(Path(__file__).resolve().parents[1] / 'tools'))
import compare_image_file_inputs as subject


def original_record():
    return dict(schema=1, status='PASS', role='original', suite='search-default', backend='gdi',
                checks=4, failures=0, unloaded=True, lifecycle_unloads=0,
                original_gate=subject.ORIGINAL_SHA256, ordinals=subject.ORDINALS,
                observations={'backend.is-d2d': '0', 'cleanup.registry-delta': '0',
                              'choice.native': 'gdi;pixels=ff123456ff654321', 'choice.path': '<exe>\\choice.png'},
                callbacks=['load;primary;choice.png;action=1;result=1;error=0',
                           'width;secondary;<exe>\\choice.png;action=1;result=1;error=0'],
                calls={'XInitXCGUI': 1, 'XExitXCGUI': 1, 'XC_IsEnableD2D': 2, 'XC_GetHandleCount': 3,
                       'XImgSrc_LoadFile': 1, 'XImgSrc_LoadFileRect': 1, 'XImage_LoadFileAdaptive': 1,
                       'XImage_LoadFileRect': 1, 'XC_AddFileSearchPath': 2})


class RecordChecks(unittest.TestCase):
    def setUp(self):
        self.expected = original_record()
        self.actual = copy.deepcopy(self.expected)
        self.actual.update(role='rebuilt', original_gate=None)
        self.stdout = 'RESULT=PASS|checks=4|failures=0|callbacks=2\n'

    def validate(self):
        return subject.validate_record(self.expected, self.actual, self.stdout, '', 0, 'rebuilt')

    def test_identical_behavior_and_true_unload_are_accepted(self):
        self.assertEqual(self.validate()['actual_dynamic_unloads'], 1)

    def test_wrong_selected_file_is_rejected(self):
        self.actual['observations']['choice.path'] = '<search-b>\\choice.png'
        with self.assertRaisesRegex(ValueError, 'observation'): self.validate()

    def test_wrong_selected_pixels_are_rejected(self):
        self.actual['observations']['choice.native'] = 'gdi;pixels=ff123457ff654321'
        with self.assertRaisesRegex(ValueError, 'observation'): self.validate()

    def test_missing_callback_is_rejected(self):
        self.actual['callbacks'].pop()
        with self.assertRaises(ValueError): self.validate()

    def test_callback_order_is_rejected(self):
        self.actual['callbacks'].reverse()
        with self.assertRaisesRegex(ValueError, 'callback'): self.validate()

    def test_missing_public_call_is_rejected(self):
        del self.actual['calls']['XImgSrc_LoadFile']
        with self.assertRaisesRegex(ValueError, 'call'): self.validate()

    def test_unload_cannot_be_omitted(self):
        self.actual['unloaded'] = False
        with self.assertRaisesRegex(ValueError, 'unload'): self.validate()

    def test_registry_leak_is_rejected(self):
        self.actual['observations']['cleanup.registry-delta'] = '1'
        with self.assertRaises(ValueError): self.validate()

    def test_nonzero_exit_and_stderr_are_rejected(self):
        for stderr, code in (('', 1), ('failure', 0)):
            with self.assertRaises(ValueError):
                subject.validate_record(self.expected, self.actual, self.stdout, stderr, code, 'rebuilt')

    def test_missing_or_wrong_ordinal_is_rejected(self):
        self.actual['ordinals'] = dict(subject.ORDINALS, XImgSrc_LoadFile=955)
        with self.assertRaisesRegex(ValueError, 'ordinal'): self.validate()

    def test_fabricated_original_without_pin_is_rejected(self):
        self.expected['original_gate'] = None
        with self.assertRaisesRegex(ValueError, 'original'): self.validate()

    def test_linked_role_keeps_import_mapped(self):
        self.actual.update(role='linked', unloaded=False)
        self.assertEqual(subject.validate_record(self.expected, self.actual, self.stdout, '', 0, 'linked')['actual_dynamic_unloads'], 0)

    def test_early_load_and_file_lock_changes_are_rejected(self):
        for key, old, new in (('native-first.native-events', '0,0', '0,1'),
                              ('lock.load0.op0.released', '1,0', '0,32')):
            self.expected['observations'][key] = old
            self.actual['observations'][key] = new
            with self.assertRaisesRegex(ValueError, 'observation'): self.validate()
            del self.expected['observations'][key]
            del self.actual['observations'][key]


class PixelChecks(unittest.TestCase):
    def setUp(self):
        self.temp = tempfile.TemporaryDirectory()
        self.addCleanup(self.temp.cleanup)
        self.directory = Path(self.temp.name)
        self.rgb = bytes((17, 51, 119)) * (360 * 260)
        self.screen = {'width': 360, 'height': 260, 'rgb': base64.b64encode(zlib.compress(self.rgb)).decode('ascii')}
        self.write(self.rgb)

    def write(self, rgb, width=360, height=260):
        body = b''.join(bytes((rgb[i+2], rgb[i+1], rgb[i], 255)) for i in range(0, len(rgb), 3))
        header = struct.pack('<2sIHHI', b'BM', 54 + len(body), 0, 0, 54)
        dib = struct.pack('<IiiHHIIiiII', 40, width, -height, 1, 32, 0, len(body), 0, 0, 0, 0)
        (self.directory / 'first.bmp').write_bytes(header + dib + body)

    def verify(self):
        return subject.verify_captures(self.directory, {'first': self.screen}, {'first'})

    def test_entire_rgb_is_accepted(self):
        self.assertEqual(self.verify()['compared_rgb_pixels'], 93600)

    def test_each_single_channel_difference_is_rejected(self):
        for channel in range(3):
            data = bytearray(self.rgb); data[channel] += 1; self.write(data)
            with self.assertRaisesRegex(ValueError, 'RGB'): self.verify()

    def test_same_gray_value_with_different_chroma_is_rejected(self):
        data = bytearray(self.rgb); data[0] += 1; data[1] -= 1; self.write(data)
        with self.assertRaisesRegex(ValueError, 'RGB'): self.verify()

    def test_shrunk_client_is_rejected(self):
        self.write(self.rgb[:359*260*3], 359, 260)
        with self.assertRaisesRegex(ValueError, 'client'): self.verify()

    def test_missing_capture_is_rejected(self):
        with self.assertRaisesRegex(ValueError, 'capture'):
            subject.verify_captures(self.directory, {'first': self.screen, 'retry': self.screen}, {'first', 'retry'})

    def test_extra_capture_is_rejected(self):
        (self.directory / 'extra.bmp').write_bytes((self.directory / 'first.bmp').read_bytes())
        with self.assertRaisesRegex(ValueError, 'capture'): self.verify()

    def test_truncated_rgb_is_rejected(self):
        self.screen['rgb'] = base64.b64encode(zlib.compress(self.rgb[:-3])).decode('ascii')
        with self.assertRaisesRegex(ValueError, 'RGB'): self.verify()


class InventoryChecks(unittest.TestCase):
    def test_each_s1_consumer_field_is_required(self):
        document = json.loads(require_recording(Path(__file__).with_name('image_file_inputs_expected.json')).read_text(encoding='utf-8'))
        row = document['cases']['gdi']['s1']
        fields = [f's1.first{i}.{suffix}' for i in range(5) for suffix in
                  ('load.source-file', 'after.native-present', 'after.native', 'after.native-identity', 'consume.events-before')]
        fields += [f's1.first{i}.value' for i in range(1, 5)]
        fields += ['s1.first0.consume.native', 's1.first0.consume.native-present', 's1.first0.consume.native-events']
        for key in fields:
            with self.subTest(key=key):
                broken = copy.deepcopy(row['record']); del broken['observations'][key]
                with self.assertRaisesRegex(ValueError, 'inventory'): subject.audit_case(broken, 's1', {})

    def test_preserved_preinit_relative_contract_is_exactly_scoped(self):
        record = dict(suite='templates', checks=16, calls={'XTemp_Destroy':12, 'XTemp_List_GetCount':12, 'XTemp_List_GetNode':59},
                      observations={'template.preinit-absolute.ordinary.present':'1', 'template.preinit-absolute.ordinary.columns':'4',
                                    'template.preinit-absolute.item.columns':'4', 'template.preinit-absolute.header.columns':'3',
                                    'template.preinit-relative.ordinary.present':'0', 'template.search.ordinary.columns':'3'})
        updated = subject.preserved_template_contract(record)
        self.assertEqual(updated['checks'],19)
        self.assertEqual(updated['calls']['XTemp_List_GetNode'],70)
        self.assertEqual(updated['observations']['template.preinit-relative.ordinary.columns'],'4')
        self.assertEqual(updated['observations']['template.search.ordinary.columns'],'3')
        self.assertEqual(record['checks'],16)

    def test_unmeasured_fixture_never_counts_as_frozen(self):
        with self.assertRaisesRegex(ValueError, 'frozen original'):
            subject.load_expected({'schema': 1, 'status': 'UNMEASURED', 'cases': {}})

    def test_missing_backend_or_suite_is_rejected(self):
        document = {'schema': 1, 'status': 'FROZEN_ORIGINAL', 'original_sha256': subject.ORIGINAL_SHA256,
                    'ordinals': subject.ORDINALS, 'cases': {'gdi': {}, 'wic': {}}}
        with self.assertRaisesRegex(ValueError, 'inventory'): subject.load_expected(document)


class ClipAndGuardChecks(unittest.TestCase):
    def setUp(self):
        self.full, self.cut = {}, {}
        for target, cut in ((self.full, False), (self.cut, True)):
            obs, screens = {}, {}
            for phase in subject.PHASES:
                for suffix, value in {'dpi': '96', 'list-rect': '17,17,65,157' if cut else '17,17,257,197',
                                      'root-rect': '1,30,151,130', 'picture-rect': '0,0,65,35',
                                      'neighbor-102': '0,35,35,62',
                                      'neighbor-103': '0,62,19,85'}.items():
                    obs[phase + '.' + suffix] = value
                rgb = bytearray(b'\xff' * (360*260*3))
                for y in range(47,82):
                    for x in range(18,65 if cut else 83):
                        rgb[(y*360+x)*3:(y*360+x+1)*3] = bytes((x % 255, y % 255, 47))
                for y in range(109,132):
                    for x in range(18,37):
                        rgb[(y*360+x)*3:(y*360+x+1)*3] = bytes((17, x, y))
                screens[phase] = dict(width=360, height=260, rgb=base64.b64encode(zlib.compress(rgb)).decode())
            target.update(record={'observations': obs}, screenshots=screens)

    def test_unchanged_modifydata_images_are_rejected(self):
        with self.assertRaisesRegex(ValueError, 'ModifyData'): subject.audit_modifications(self.full)

    def test_main_and_peer_change_but_guard_does_not(self):
        for index, phase in enumerate(('source-modified', 'frame-modified'), 1):
            screen = self.full['screenshots'][phase]
            rgb = bytearray(zlib.decompress(base64.b64decode(screen['rgb'])))
            for y in range(50, 106):
                for x in range(21, 49): rgb[(y*360+x)*3:(y*360+x+1)*3] = bytes((index*35, x, y))
            screen['rgb'] = base64.b64encode(zlib.compress(rgb)).decode()
        self.assertGreater(subject.audit_modifications(self.full)['frame-modified.peer'], 0)
        self.full['screenshots']['frame-modified'] = copy.deepcopy(self.full['screenshots']['source-modified'])
        with self.assertRaisesRegex(ValueError, 'ModifyData'): subject.audit_modifications(self.full)

    def test_actual_clipping_and_visible_unchanged_guard(self):
        self.assertGreater(subject.audit_render_pair(self.full, self.cut)['clipped_rgb_pixels'], 0)

    def test_parent_clip_cannot_be_only_geometry(self):
        self.cut['screenshots'] = copy.deepcopy(self.full['screenshots'])
        with self.assertRaisesRegex(ValueError, 'clip'): subject.audit_render_pair(self.full, self.cut)

    def test_guard_cannot_disappear_or_be_blank(self):
        for row in (self.full, self.cut):
            for screen in row['screenshots'].values():
                rgb = bytearray(zlib.decompress(base64.b64decode(screen['rgb'])))
                for y in range(109,132):
                    rgb[(y*360+18)*3:(y*360+37)*3] = b'\xff' * (19*3)
                screen['rgb'] = base64.b64encode(zlib.compress(rgb)).decode()
        with self.assertRaisesRegex(ValueError, 'guard'): subject.audit_render_pair(self.full, self.cut)

    def test_later_guard_must_survive_peer_changes(self):
        screen = self.cut['screenshots']['peer-properties']
        rgb = bytearray(zlib.decompress(base64.b64decode(screen['rgb']))); rgb[(115*360+25)*3] += 1
        screen['rgb'] = base64.b64encode(zlib.compress(rgb)).decode()
        with self.assertRaisesRegex(ValueError, 'guard'): subject.audit_render_pair(self.full, self.cut)


if __name__ == '__main__': unittest.main()
