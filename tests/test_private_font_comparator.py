"""Offline parser/comparator rejection checks, not native font evidence.

Each input is deliberately malformed or a one-channel perturbation. These
tests prove the acceptance tool rejects omissions without running a DLL.
"""
import json
import copy
from pathlib import Path
import tempfile
import unittest
import sys

sys.path.insert(0, str(Path(__file__).resolve().parents[1] / 'tools'))

from compare_private_font import EvidenceError, check_clone_bridge, check_format_order, compare_pair, compare_pixels, compare_suite, read_record
from run_private_font_contract import compare_contract, read_reference

ROOT = Path(__file__).resolve().parent.parent


class ComparatorRejections(unittest.TestCase):
    def setUp(self):
        self.scratch = tempfile.TemporaryDirectory(prefix='font-comparator-')
        self.addCleanup(self.scratch.cleanup)
        self.root = Path(self.scratch.name)

    def log(self, text):
        path = self.root / 'record.log'
        path.write_text(text, encoding='utf-8')
        return path

    def negative_record(self):
        case = dict(backend='dwrite', source='bad-memory', lifetime='destroy', size=12, style=0)
        text = ''.join(f'OBS|input.{k}|{v}\n' for k, v in case.items())
        text += 'OBS|fixture.installed|0\nSTAGE|create-private\nNATIVE_EXCEPTION|stage=create-private|code=0xC0000005\n'
        return dict(log=str(self.log(text)), exit_code=0xc0000005, process_ended=True, timed_out=False), case

    def test_original_negative_prefix_is_separate_from_candidate_pass(self):
        process, case = self.negative_record()
        original = read_reference(process, case)
        self.assertEqual(original['reference_failure']['status'], 'ORIGINAL_NATIVE_FAILURE')
        candidate = dict(observations=dict(original['observations'], **{'create.present': '0', 'unload.absent': '1'}))
        compare_contract(original, candidate)
        candidate['observations']['create.present'] = '1'
        with self.assertRaisesRegex(EvidenceError, 'without publication'):
            compare_contract(original, candidate)

    def test_unknown_exception_is_not_an_original_boundary(self):
        process, case = self.negative_record()
        process['exit_code'] = 0xc0000002
        with self.assertRaisesRegex(EvidenceError, 'exception code differs'):
            read_reference(process, case)

    def test_timeout_is_not_an_original_boundary(self):
        process, case = self.negative_record()
        process['timed_out'] = True
        with self.assertRaisesRegex(EvidenceError, 'non-timeout'):
            read_reference(process, case)

    def test_original_failure_stage_cannot_change(self):
        process, case = self.negative_record()
        path = Path(process['log'])
        path.write_text(path.read_text().replace('stage=create-private', 'stage=true-library-unload'))
        with self.assertRaisesRegex(EvidenceError, 'stage differs'):
            read_reference(process, case)

    def test_probe_failure_is_not_an_original_native_boundary(self):
        process, case = self.negative_record()
        with Path(process['log']).open('a') as stream: stream.write('FAIL|wrong scene\n')
        with self.assertRaisesRegex(EvidenceError, 'cannot replace'):
            read_reference(process, case)

    def test_successful_prefix_mismatch_is_rejected(self):
        process, case = self.negative_record()
        original = read_reference(process, case)
        candidate = dict(observations=dict(original['observations'], **{'fixture.installed': '1', 'create.present': '0'}))
        with self.assertRaisesRegex(EvidenceError, 'observations differ'):
            compare_contract(original, candidate)

    def test_cleanup_exit_cannot_be_marked_pass(self):
        with self.assertRaisesRegex(EvidenceError, 'native exit=3221225474'):
            read_record(self.log('RESULT=PASS\n'), 0xc0000002)

    def test_missing_entry_cannot_be_marked_pass(self):
        with self.assertRaisesRegex(EvidenceError, 'MISSING'):
            read_record(self.log('MISSING|XFont_CreateFromRes\nRESULT=PASS\n'), 0)

    def test_missing_true_unload_cannot_be_marked_pass(self):
        with self.assertRaisesRegex(EvidenceError, 'missing lifecycle stage'):
            read_record(self.log('RESULT=PASS\n'), 0)

    def test_duplicate_values_cannot_hide_wrong_family(self):
        with self.assertRaisesRegex(EvidenceError, 'duplicate observation'):
            read_record(self.log('OBS|initial.info|12,0,Arial\nOBS|initial.info|12,0,XCPriv_20261207_A\nRESULT=PASS\n'), 0)

    def test_wrong_family_is_rejected(self):
        stages = ''.join('STAGE|' + stage + '\n' for stage in (
            'last-private-access', 'destroy-font', 'xexit', 'true-library-unload', 'normal-process-exit'))
        with self.assertRaisesRegex(EvidenceError, 'wrong private family'):
            read_record(self.log(stages + 'OBS|create.present|1\nOBS|initial.info|12,0,Arial\nRESULT=PASS\n'), 0)

    def test_installed_native_font_is_rejected(self):
        record = dict(observations={'initial.getfont': '1', 'initial.native': 'Arial,16,0,2'},
                      calls={'XFont_CreateFromFile': 1})
        with self.assertRaisesRegex(EvidenceError, 'fell back to installed font'):
            compare_pair(record, record, 'file')

    def test_missing_destroy_is_rejected(self):
        stages = ''.join('STAGE|' + stage + '\n' for stage in (
            'last-private-access', 'xexit', 'true-library-unload', 'normal-process-exit'))
        with self.assertRaisesRegex(EvidenceError, 'missing lifecycle stage destroy-font'):
            read_record(self.log(stages + 'RESULT=PASS\n'), 0)

    def test_linked_retention_cannot_replace_dynamic_unload(self):
        stages = ''.join('STAGE|' + stage + '\n' for stage in (
            'last-private-access', 'destroy-font', 'xexit', 'linked-process-module-retained', 'normal-process-exit'))
        with self.assertRaisesRegex(EvidenceError, 'missing lifecycle stage true-library-unload'):
            read_record(self.log(stages + 'RESULT=PASS\n'), 0)

    def test_one_rgb_channel_is_a_failure(self):
        original, candidate = self.root / 'original.bgra', self.root / 'candidate.bgra'
        original.write_bytes(bytes((255, 255, 255, 0, 0, 0, 0, 0)))
        candidate.write_bytes(bytes((255, 255, 255, 0, 0, 1, 0, 0)))
        with self.assertRaisesRegex(EvidenceError, 'pixel=1, channel=1'):
            compare_pixels(original, candidate, 2, 1)

    def test_truncated_canvas_is_a_failure(self):
        original, candidate = self.root / 'original.bgra', self.root / 'candidate.bgra'
        original.write_bytes(bytes((255, 255, 255, 0)))
        candidate.write_bytes(bytes((255, 255, 255)))
        with self.assertRaisesRegex(EvidenceError, 'incomplete full client canvas'):
            compare_pixels(original, candidate, 1, 1)

    def test_offline_receipt_cannot_claim_native_pass(self):
        receipt = self.root / 'receipt.json'
        receipt.write_text(json.dumps({'stage': 'OFFLINE_PREPARATION', 'cases': []}), encoding='utf-8')
        with self.assertRaisesRegex(EvidenceError, 'offline preparation'):
            compare_suite(receipt)

    def test_missing_backend_source_dpi_cannot_pass(self):
        receipt = self.root / 'receipt.json'
        receipt.write_text(json.dumps({'stage': 'NATIVE_PAIRED_RUN', 'cases': []}), encoding='utf-8')
        with self.assertRaisesRegex(EvidenceError, 'missing backend/source/DPI'):
            compare_suite(receipt)

    def order_record(self):
        case = dict(backend='dwrite', source='file', lifetime='order-aligned-plain-nowrap', size=12, style=0)
        observations = {'order.spec': 'aligned,plain,42,10000'}
        for label in ('fresh-before', 'reuse', 'fresh-after'):
            observations[f'order.{label}.info'] = '12,0,XCPriv_20261207_A'
        for text, length in (('short', 11), ('words', 3000), ('unbroken', 2400)):
            observations[f'order.text.{text}.length'] = str(length)
            for label in ('fresh-before', 'reuse-before', 'prime', 'reuse-after', 'fresh-after'):
                observations[f'order.{label}.{text}'] = '20,14'
        record = dict(observations=observations, calls={'XC_GetTextSize': 12, 'XC_GetTextShowSizeEx': 3},
                      stages=['format-fresh-before', 'format-reuse-before', 'format-prime-reuse-after',
                              'format-fresh-after', 'destroy-font'])
        return record, case

    def test_missing_order_observation_is_rejected(self):
        record, case = self.order_record()
        del record['observations']['order.reuse-after.unbroken']
        with self.assertRaisesRegex(EvidenceError, 'missing format-order measurement'):
            check_format_order(record, case)

    def test_order_flags_must_match_the_executed_input(self):
        record, case = self.order_record()
        record['observations']['order.spec'] = 'aligned,plain,0,10000'
        with self.assertRaisesRegex(EvidenceError, 'format-order specification'):
            check_format_order(record, case)

    def test_shared_state_is_recorded_without_forcing_fresh_equality(self):
        record, case = self.order_record()
        record['observations']['order.reuse-after.words'] = '21000,14'
        result = check_format_order(record, case)
        self.assertTrue(result['words']['reuse_changed'])
        self.assertFalse(result['words']['fresh_after_changed'])

    def test_local_state_is_recorded_without_forcing_shared_state(self):
        record, case = self.order_record()
        self.assertFalse(check_format_order(record, case)['words']['reuse_changed'])

    def test_reset_candidate_cannot_replace_original_shared_state(self):
        original, _ = self.order_record()
        candidate = copy.deepcopy(original)
        original['observations']['order.reuse-after.words'] = '21000,14'
        with self.assertRaisesRegex(EvidenceError, 'contract observations differ'):
            compare_contract(original, candidate)

    def test_shared_candidate_cannot_replace_original_local_state(self):
        original, _ = self.order_record()
        candidate = copy.deepcopy(original)
        candidate['observations']['order.reuse-after.words'] = '21000,14'
        with self.assertRaisesRegex(EvidenceError, 'contract observations differ'):
            compare_contract(original, candidate)

    def test_invalid_native_plain_result_is_deterministic(self):
        original = dict(observations={'initial.measure.0.4.0': '0,0'}, invalid_native_size=True)
        compare_contract(original, dict(observations={'initial.measure.0.4.0': '1,0'}))
        with self.assertRaisesRegex(EvidenceError, 'deterministic failure padding'):
            compare_contract(original, dict(observations={'initial.measure.0.4.0': '0,0'}))

    def test_valid_native_plain_failure_still_requires_exact_value(self):
        original = dict(observations={'initial.measure.0.4.0': '0,0'})
        with self.assertRaisesRegex(EvidenceError, 'observations differ'):
            compare_contract(original, dict(observations={'initial.measure.0.4.0': '1,0'}))

    def test_linked_has_no_post_freelibrary_file_observation(self):
        original=dict(observations={'file.exclusive-after-xexit':'0','file.exclusive-after-unload':'0','unload.absent':'1'})
        candidate=dict(observations={'file.exclusive-after-xexit':'0','linked.module-present':'1'})
        compare_contract(original,candidate,linked=True)
        with self.assertRaisesRegex(EvidenceError,'observations differ'):
            compare_contract(original,candidate)

    def bridge_record(self):
        case = dict(backend='gdi', source='memory', lifetime='clone-source-first', size=12, style=0)
        obs = {'bridge.source.getfont': '1', 'bridge.clone.present': '1', 'bridge.clone.distinct': '1',
               'bridge.outcome': 'cloned', 'bridge.canvas': '256,96', 'bridge.scene': '96', 'scene.canvas': '2,1',
               'bridge.images': 'source.bgra,clone-before.bgra,clone-after.bgra'}
        for label in ('source', 'clone-before', 'clone-after'):
            obs[f'bridge.{label}.info'] = '12,0,XCPriv_20261207_A'
            obs[f'bridge.{label}.native'] = 'XCPriv_20261207_A,16.000000,0,2'
            for text, length in enumerate((4, 9, 5, 3, 6)):
                for span in (length, -1, 0):
                    for kind in range(4):
                        obs[f'bridge.{label}.measure.{text}.{span}.{kind}'] = '20,14'
        record = dict(observations=obs, calls={'XFont_CreateFromFont': 1, 'XShapeText_Create': 1, 'XWnd_DestroyWindow': 1}, stages=[
            'bridge-source-access', 'bridge-clone-create', 'bridge-clone-access', 'bridge-source-destroy',
            'bridge-after-source-destroy', 'bridge-type62-clone', 'bridge-clone-destroy', 'destroy-font'])
        return record, case

    def test_clone_after_collection_release_cannot_be_omitted(self):
        record, case = self.bridge_record()
        del record['observations']['bridge.clone-after.measure.0.4.0']
        with self.assertRaisesRegex(EvidenceError, 'missing bridge measurement'):
            check_clone_bridge(record, case)

    def test_clone_lifetime_must_use_the_requested_release_order(self):
        record, case = self.bridge_record()
        case['lifetime'] = 'clone-copy-first'
        with self.assertRaisesRegex(EvidenceError, 'bridge lifecycle'):
            check_clone_bridge(record, case)

    def test_clone_system_fallback_is_rejected(self):
        record, case = self.bridge_record()
        record['observations']['bridge.clone-before.info'] = '16,0,Arial'
        with self.assertRaisesRegex(EvidenceError, 'private bridge family'):
            check_clone_bridge(record, case)

    def test_clone_receipt_requires_real_canvas_outputs(self):
        record, _ = self.bridge_record()
        with self.assertRaisesRegex(EvidenceError, 'bridge output directories required'):
            compare_contract(record, record)

    def test_null_native_bridge_records_a_limit(self):
        record, case = self.bridge_record()
        record['observations'] = {key: value for key, value in record['observations'].items() if key.startswith('bridge.source.')}
        record['observations'].update({'bridge.source.getfont': '0', 'bridge.clone.present': '0',
                                       'bridge.outcome': 'no-native', 'bridge.images': '', 'bridge.scene': '0'})
        record['stages'] = ['bridge-source-access', 'bridge-clone-create', 'bridge-source-destroy', 'destroy-font']
        self.assertEqual(check_clone_bridge(record, case)['outcome'], 'no-native')

    def test_clone_metrics_must_match_the_source(self):
        record, case = self.bridge_record()
        record['observations']['bridge.clone-before.measure.0.4.0'] = '30,14'
        with self.assertRaisesRegex(EvidenceError, 'bridge clone metrics'):
            check_clone_bridge(record, case)

    def test_native_clone_cannot_omit_type62_consumption(self):
        record, case = self.bridge_record()
        record['calls']['XShapeText_Create'] = 0
        with self.assertRaisesRegex(EvidenceError, 'actual type62 consumers'):
            check_clone_bridge(record, case)


if __name__ == '__main__':
    unittest.main(verbosity=2)
