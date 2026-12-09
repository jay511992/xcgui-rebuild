"""Behavior tests for the fail-closed pending ABI gate.

Fixtures are hand-written x64 test data, not evidence for an actual XCGUI API.
Negative tests name guarantees whose removal would allow unsupported ABI claims.
"""
from __future__ import annotations

import copy
import hashlib
import json
import os
from pathlib import Path
import subprocess
import struct
import sys
import tempfile
import unittest

sys.path.insert(0, str(Path(__file__).resolve().parents[1] / 'tools'))
from check_pending_abi import validate_contract


class PendingAbiTests(unittest.TestCase):
    def setUp(self):
        self.temp = tempfile.TemporaryDirectory(prefix='pending-abi-', dir=os.environ.get('TASK6_TEST_TMP'))
        self.addCleanup(self.temp.cleanup)
        self.root = Path(self.temp.name)
        entry_bytes = '8b416089028b4164418900c3'
        caller_bytes = 'e8fbefffff4863c0'
        binary = self.root / 'sample.bin'
        self.binary_data = bytearray(0x600)
        self.binary_data[:2] = b'MZ'
        struct.pack_into('<I', self.binary_data, 0x3C, 0x80)
        self.binary_data[0x80:0x84] = b'PE\0\0'
        struct.pack_into('<HH', self.binary_data, 0x84, 0x8664, 2)
        struct.pack_into('<H', self.binary_data, 0x94, 0xF0)
        struct.pack_into('<H', self.binary_data, 0x98, 0x20B)
        struct.pack_into('<Q', self.binary_data, 0xB0, 0x180000000)
        struct.pack_into('<IIII', self.binary_data, 0x190, 0x200, 0x1000, 0x200, 0x200)
        struct.pack_into('<IIII', self.binary_data, 0x1B8, 0x200, 0x2000, 0x200, 0x400)
        self.binary_data[0x200:0x20C] = bytes.fromhex(entry_bytes)
        self.binary_data[0x400:0x408] = bytes.fromhex(caller_bytes)
        binary.write_bytes(self.binary_data)
        binary_hash = hashlib.sha256(binary.read_bytes()).hexdigest()
        entry = self.root / 'entry.txt'
        entry.write_text(
            '0000000180001000: 8B 41 60 mov eax,dword ptr [rcx+60h]\n'
            '0000000180001003: 89 02 mov dword ptr [rdx],eax\n'
            '0000000180001005: 8B 41 64 mov eax,dword ptr [rcx+64h]\n'
            '0000000180001008: 41 89 00 mov dword ptr [r8],eax\n'
            '000000018000100B: C3 ret\n', encoding='utf-8')
        caller = self.root / 'caller.txt'
        caller.write_text(
            '0000000180002000: E8 FB EF FF FF call 0000000180001000\n'
            '0000000180002005: 48 63 C0 movsxd rax,eax\n', encoding='utf-8')
        self.record = {
            'name': 'Example_ReadOffset', 'status': 'verified',
            'architecture': 'windows-x64', 'calling_convention': 'WINAPI',
            'entry_rva': '0x1000',
            'return_type': 'int',
            'return': {
                'abi_class': 'integer', 'width_bits': 32, 'location': 'EAX',
                'ownership': 'not_applicable', 'nullable': False,
                'evidence': ['entry', 'caller'],
                'rationale': 'Callee produces EAX; caller sign extends the result.',
            },
            'parameters': [
                {'name': 'canvas', 'type': 'void*', 'position': 0, 'role': 'argument',
                 'abi_class': 'pointer', 'width_bits': 64, 'location': 'RCX',
                 'direction': 'in', 'ownership': 'borrowed', 'nullable': False,
                 'output': None, 'evidence': ['entry'], 'rationale': 'Input handle.'},
                {'name': 'x', 'type': 'int*', 'position': 1, 'role': 'argument',
                 'abi_class': 'pointer', 'width_bits': 64, 'location': 'RDX',
                 'direction': 'out', 'ownership': 'caller_owned', 'nullable': False,
                 'pointee_width_bits': 32,
                 'output': {'width_bits': 32, 'initialization': 'Written on valid handle.'},
                 'evidence': ['entry', 'caller'], 'rationale': '32-bit store through RDX.'},
                {'name': 'y', 'type': 'int*', 'position': 2, 'role': 'argument',
                 'abi_class': 'pointer', 'width_bits': 64, 'location': 'R8',
                 'direction': 'out', 'ownership': 'caller_owned', 'nullable': False,
                 'pointee_width_bits': 32,
                 'output': {'width_bits': 32, 'initialization': 'Written on valid handle.'},
                 'evidence': ['entry', 'caller'], 'rationale': '32-bit store through R8.'},
            ],
            'parameter_inventory': {
                'complete': True, 'variadic': False, 'floating_point_parameters': [],
                'stack_parameters': [], 'hidden_parameters': [],
                'evidence': ['entry', 'caller'],
                'rationale': 'Full entry and actual caller reviewed for all argument classes.',
            },
            'safety': {
                'preconditions': ['Valid live canvas; two writable int slots.'],
                'failure_behavior': 'Invalid handles or null output pointers may fault.',
                'evidence': ['entry'],
            },
            'semantics': {'description': 'Read canvas window offsets.', 'evidence': ['entry']},
            'unresolved': [],
            'evidence': [
                {'id': 'entry', 'kind': 'instruction', 'artifact_path': 'entry.txt',
                 'sha256': hashlib.sha256(entry.read_bytes()).hexdigest(),
                 'location': {'rva': '0x1000', 'line_start': 1, 'line_end': 5},
                 'quote': entry.read_text(encoding='utf-8').strip(),
                 'binary': {'artifact_path': 'sample.bin', 'sha256': binary_hash,
                            'image_base': '0x180000000', 'file_offset': 0x200, 'bytes_hex': entry_bytes}},
                {'id': 'caller', 'kind': 'caller', 'artifact_path': 'caller.txt',
                 'callee_rva': '0x1000',
                 'sha256': hashlib.sha256(caller.read_bytes()).hexdigest(),
                 'location': {'rva': '0x2000', 'line_start': 1, 'line_end': 2},
                 'quote': caller.read_text(encoding='utf-8').strip(),
                 'binary': {'artifact_path': 'sample.bin', 'sha256': binary_hash,
                            'image_base': '0x180000000', 'file_offset': 0x400, 'bytes_hex': caller_bytes}},
            ],
        }

    def reject(self, record):
        with self.assertRaises(ValueError):
            validate_contract(record, self.root)

    def test_missing_return_evidence_rejected(self):
        # Removing the per-return proof check would accept a guess.
        self.record['return']['evidence'] = []
        self.reject(self.record)

    def test_bad_artifact_hash_rejected(self):
        # Trusting an unverified hash would admit stale evidence.
        self.record['evidence'][0]['sha256'] = '0' * 64
        self.reject(self.record)

    def test_complete_x64_contract_accepted(self):
        self.assertIsNone(validate_contract(self.record, self.root))

    def test_hex_rays_only_record_rejected(self):
        for evidence in self.record['evidence']:
            evidence['kind'] = 'decompiler'
        self.reject(self.record)

    def test_return_needs_actual_caller_evidence(self):
        self.record['return']['evidence'] = ['entry']
        self.reject(self.record)

    def test_required_fields_and_winapi_enforced(self):
        for field in ('name', 'return_type', 'parameters', 'return', 'safety',
                      'semantics', 'parameter_inventory', 'architecture', 'status', 'unresolved', 'entry_rva'):
            with self.subTest(field=field):
                damaged = copy.deepcopy(self.record)
                del damaged[field]
                self.reject(damaged)
        for convention in ('__fastcall', 'cdecl', '', None):
            with self.subTest(convention=convention):
                damaged = copy.deepcopy(self.record)
                damaged['calling_convention'] = convention
                self.reject(damaged)

    def test_unresolved_contract_cannot_pass(self):
        self.record['status'] = 'unresolved'
        self.reject(self.record)
        self.record['status'] = 'verified'
        self.record['unresolved'] = ['Return signedness unknown.']
        self.reject(self.record)

    def test_each_parameter_needs_its_own_machine_reference(self):
        for value in ([], ['not-an-evidence-id']):
            with self.subTest(value=value):
                damaged = copy.deepcopy(self.record)
                damaged['parameters'][1]['evidence'] = value
                self.reject(damaged)

    def test_missing_and_changed_evidence_files_rejected(self):
        (self.root / 'entry.txt').unlink()
        self.reject(self.record)
        (self.root / 'entry.txt').write_text('modified\n', encoding='utf-8')
        self.reject(self.record)

    def test_evidence_requires_real_instruction_location(self):
        for location in ({}, {'rva': 'somewhere', 'line_start': 1, 'line_end': 5},
                         {'rva': '0x1000', 'line_start': 0, 'line_end': 5},
                         {'rva': '0x1000', 'line_start': 1, 'line_end': 99}):
            with self.subTest(location=location):
                damaged = copy.deepcopy(self.record)
                damaged['evidence'][0]['location'] = location
                self.reject(damaged)
        self.record['evidence'][0]['quote'] = 'not present in the cited lines'
        self.reject(self.record)

    def test_hash_format_and_duplicate_evidence_ids_rejected(self):
        for value in ('', 'not-a-hash', 'F' * 64):
            with self.subTest(value=value):
                damaged = copy.deepcopy(self.record)
                damaged['evidence'][0]['sha256'] = value
                self.reject(damaged)
        self.record['evidence'].append(copy.deepcopy(self.record['evidence'][0]))
        self.reject(self.record)

    def test_machine_evidence_requires_matching_binary_bytes(self):
        for value in (None, {}, {'artifact_path': 'sample.bin'}):
            with self.subTest(value=value):
                damaged = copy.deepcopy(self.record)
                damaged['evidence'][0]['binary'] = value
                self.reject(damaged)
        for field, value in [('bytes_hex', '90'), ('bytes_hex', 'xyz'),
                             ('file_offset', -1), ('file_offset', 999),
                             ('sha256', '0' * 64), ('artifact_path', 'missing.bin')]:
            with self.subTest(field=field, value=value):
                damaged = copy.deepcopy(self.record)
                damaged['evidence'][0]['binary'][field] = value
                self.reject(damaged)

    def test_safety_ownership_nullability_and_outputs_are_explicit(self):
        for field in ('ownership', 'nullable', 'direction', 'output', 'width_bits',
                      'abi_class', 'location', 'rationale'):
            with self.subTest(parameter_field=field):
                damaged = copy.deepcopy(self.record)
                del damaged['parameters'][1][field]
                self.reject(damaged)
        for field in ('ownership', 'nullable', 'width_bits', 'abi_class', 'location', 'rationale'):
            with self.subTest(return_field=field):
                damaged = copy.deepcopy(self.record)
                del damaged['return'][field]
                self.reject(damaged)
        self.record['parameters'][1]['nullable'] = 'unknown'
        self.reject(self.record)

    def test_output_width_cannot_be_inferred_from_pointer_width(self):
        del self.record['parameters'][1]['pointee_width_bits']
        self.reject(self.record)
        self.record['parameters'][1]['pointee_width_bits'] = 32
        self.record['parameters'][1]['output']['width_bits'] = 64
        self.reject(self.record)
        self.record['parameters'][1]['output'] = None
        self.reject(self.record)

    def test_bad_parameter_slots_and_register_widths_rejected(self):
        for field, value in [('position', 3), ('name', 'canvas'), ('location', 'R8'),
                             ('width_bits', 32), ('direction', 'unknown'),
                             ('ownership', 'unknown'), ('type', '')]:
            with self.subTest(field=field, value=value):
                damaged = copy.deepcopy(self.record)
                damaged['parameters'][1][field] = value
                self.reject(damaged)

    def test_inventory_cannot_silently_omit_float_stack_or_hidden_arguments(self):
        for field in ('floating_point_parameters', 'stack_parameters', 'hidden_parameters'):
            with self.subTest(field=field):
                damaged = copy.deepcopy(self.record)
                damaged['parameter_inventory'][field] = ['omitted']
                self.reject(damaged)
                del damaged['parameter_inventory'][field]
                self.reject(damaged)
        self.record['parameter_inventory']['complete'] = False
        self.reject(self.record)

    def test_float_stack_and_this_parameters_can_be_evidenced(self):
        self.record['parameters'][0].update(
            type='void*', role='this', abi_class='pointer', width_bits=64, location='RCX')
        self.record['parameters'].extend([
            {'name': 'opacity', 'type': 'float', 'position': 3, 'role': 'argument',
             'abi_class': 'float', 'width_bits': 32, 'location': 'XMM3',
             'direction': 'in', 'ownership': 'not_applicable', 'nullable': False,
             'output': None, 'evidence': ['entry'], 'rationale': 'Fourth slot in XMM3.'},
            {'name': 'count', 'type': 'int', 'position': 4, 'role': 'argument',
             'abi_class': 'integer', 'width_bits': 32, 'location': 'stack+0x28',
             'direction': 'in', 'ownership': 'not_applicable', 'nullable': False,
             'output': None, 'evidence': ['caller'], 'rationale': 'Fifth slot at entry RSP+0x28.'},
        ])
        self.record['parameter_inventory'].update(
            floating_point_parameters=['opacity'], stack_parameters=['count'], hidden_parameters=['canvas'])
        self.assertIsNone(validate_contract(self.record, self.root))
        self.record['parameter_inventory']['floating_point_parameters'] = []
        self.reject(self.record)

    def test_float_pointer_and_void_return_locations_checked(self):
        for return_type, abi_class, width, location in [
                ('float', 'float', 32, 'XMM0'), ('void*', 'pointer', 64, 'RAX'),
                ('void', 'void', 0, 'none')]:
            with self.subTest(return_type=return_type):
                record = copy.deepcopy(self.record)
                record['return_type'] = return_type
                record['return'].update(abi_class=abi_class, width_bits=width, location=location)
                self.assertIsNone(validate_contract(record, self.root))
                record['return']['location'] = 'RDX'
                self.reject(record)

    def run_cli(self, records=None, names='Example_ReadOffset\n', target=None):
        contracts = self.root / 'contracts.json'
        document = {'schema_version': 1, 'contracts': records or [self.record]}
        if target is not None:
            document['target'] = target
        contracts.write_text(json.dumps(document), encoding='utf-8')
        selection = self.root / 'names.txt'
        selection.write_text(names, encoding='utf-8-sig')
        return subprocess.run(
            [sys.executable, '-B', '-X', 'utf8', str(Path(__file__).resolve().parents[1] / 'tools/check_pending_abi.py'),
             '--contracts', str(contracts), '--names', str(selection), '--project-root', str(self.root)],
            capture_output=True, text=True, encoding='utf-8', check=False)

    def test_cli_checks_only_selected_batch_and_emits_machine_report(self):
        unselected = {'name': 'NotInBatch', 'status': 'unresolved'}
        result = self.run_cli([self.record, unselected])
        self.assertEqual(result.returncode, 0, result.stderr)
        self.assertIn('PASS Example_ReadOffset', result.stdout)
        report = json.loads(result.stdout.split('REPORT ', 1)[1])
        self.assertEqual(report['passed'], ['Example_ReadOffset'])
        self.assertEqual(report['failed'], [])

    def test_cli_missing_selected_name_fails_closed(self):
        result = self.run_cli(names='Example_ReadOffset\nNotInCatalog\n')
        self.assertEqual(result.returncode, 1)
        self.assertIn('PASS Example_ReadOffset', result.stdout)
        report = json.loads(result.stdout.split('REPORT ', 1)[1])
        self.assertEqual([row['name'] for row in report['failed']], ['NotInCatalog'])

    def test_cli_reports_invalid_selected_contract(self):
        self.record['return']['evidence'] = []
        result = self.run_cli()
        self.assertEqual(result.returncode, 1)
        self.assertIn('FAIL Example_ReadOffset', result.stdout)

    def test_cli_empty_duplicate_and_malformed_names_rejected(self):
        for names in ('', 'Example_ReadOffset\nExample_ReadOffset\n', 'not a name\n', '名字\n'):
            with self.subTest(names=names):
                result = self.run_cli(names=names)
                self.assertEqual(result.returncode, 1)

    def test_cli_duplicate_contract_names_rejected(self):
        result = self.run_cli([self.record, copy.deepcopy(self.record)])
        self.assertEqual(result.returncode, 1)

    def test_malformed_json_values_fail_as_value_error(self):
        # JSON arrays/objects in scalar fields must not crash with TypeError.
        for field in ('abi_class', 'ownership'):
            with self.subTest(field=field):
                record = copy.deepcopy(self.record)
                record['return'][field] = []
                self.reject(record)
        for field in ('kind', 'id'):
            with self.subTest(field=field):
                record = copy.deepcopy(self.record)
                record['evidence'][0][field] = []
                self.reject(record)

    def test_mislabeled_hex_rays_transcript_rejected(self):
        # Hashing pseudocode and labeling it instruction must not turn it into proof.
        entry = self.root / 'entry.txt'
        entry.write_text('// Generated by Hex-Rays\nint guess() { return y; }\n', encoding='utf-8')
        self.record['evidence'][0].update(
            sha256=hashlib.sha256(entry.read_bytes()).hexdigest(),
            location={'rva': '0x1000', 'line_start': 1, 'line_end': 2},
            quote=entry.read_text(encoding='utf-8').strip())
        self.reject(self.record)

    def test_transcript_machine_bytes_must_match_bound_binary(self):
        # An arbitrary transcript plus unrelated real binary bytes is not proof.
        entry = self.root / 'entry.txt'
        entry.write_text('0000000180001000: 90 nop\n', encoding='utf-8')
        self.record['evidence'][0].update(
            sha256=hashlib.sha256(entry.read_bytes()).hexdigest(),
            location={'rva': '0x1000', 'line_start': 1, 'line_end': 1},
            quote=entry.read_text(encoding='utf-8').strip())
        self.reject(self.record)

    def test_cli_malformed_selected_record_reports_failure_without_traceback(self):
        self.record['return']['abi_class'] = []
        result = self.run_cli()
        self.assertEqual(result.returncode, 1)
        self.assertNotIn('Traceback', result.stderr)
        self.assertIn('FAIL Example_ReadOffset', result.stdout)

    def test_transcript_location_must_match_claimed_rva(self):
        self.record['evidence'][0]['location']['rva'] = '0x1010'
        self.reject(self.record)
        self.record['evidence'][0]['location']['rva'] = '0x1000'
        del self.record['evidence'][0]['binary']['image_base']
        self.reject(self.record)

    def test_caller_evidence_must_include_actual_call_or_tail_jump(self):
        self.record['evidence'][1] = copy.deepcopy(self.record['evidence'][0])
        self.record['evidence'][1].update(id='caller', kind='caller')
        self.reject(self.record)

    def test_rva_and_file_offset_must_map_in_original_amd64_pe(self):
        # Copying valid instruction bytes elsewhere must not prove the cited RVA.
        binary = self.root / 'sample.bin'
        self.binary_data[0x300:0x30C] = self.binary_data[0x200:0x20C]
        binary.write_bytes(self.binary_data)
        for item in self.record['evidence']:
            item['binary']['sha256'] = hashlib.sha256(binary.read_bytes()).hexdigest()
        self.record['evidence'][0]['binary']['file_offset'] = 0x300
        self.reject(self.record)

    def test_machine_artifact_must_be_amd64_pe32_plus(self):
        for offset, value in [(0, b'XX'), (0x84, b'\x4c\x01'), (0x98, b'\x0b\x01')]:
            with self.subTest(offset=offset):
                binary = self.root / 'sample.bin'
                data = self.binary_data.copy()
                data[offset:offset + len(value)] = value
                binary.write_bytes(data)
                record = copy.deepcopy(self.record)
                for item in record['evidence']:
                    item['binary']['sha256'] = hashlib.sha256(data).hexdigest()
                self.reject(record)

    def test_dumpbin_wrapped_instruction_bytes_are_accepted(self):
        # VS wraps a seven-byte RIP-relative instruction after its first six bytes.
        transcript = ('0000000180001000: 4C 63 15 5A 30 2C movsxd r10,dword ptr [00000001802C4061h]\n'
                      '                  00\n'
                      '0000000180001007: C3 ret\n')
        path = self.root / 'entry.txt'
        path.write_text(transcript, encoding='utf-8')
        self.binary_data[0x200:0x208] = bytes.fromhex('4c63155a302c00c3')
        binary = self.root / 'sample.bin'
        binary.write_bytes(self.binary_data)
        for item in self.record['evidence']:
            item['binary']['sha256'] = hashlib.sha256(self.binary_data).hexdigest()
        self.record['evidence'][0].update(
            sha256=hashlib.sha256(path.read_bytes()).hexdigest(),
            location={'rva': '0x1000', 'line_start': 1, 'line_end': 3}, quote=transcript.strip())
        self.record['evidence'][0]['binary']['bytes_hex'] = '4c63155a302c00c3'
        self.assertIsNone(validate_contract(self.record, self.root))

    def test_return_cannot_use_a_caller_of_another_function(self):
        # A setter's caller must never prove a getter's return ABI.
        path = self.root / 'caller.txt'
        path.write_text('0000000180002000: E8 0B F0 FF FF call 0000000180001010\n'
                        '0000000180002005: 48 63 C0 movsxd rax,eax\n', encoding='utf-8')
        self.binary_data[0x400:0x408] = bytes.fromhex('e80bf0ffff4863c0')
        (self.root / 'sample.bin').write_bytes(self.binary_data)
        for item in self.record['evidence']:
            item['binary']['sha256'] = hashlib.sha256(self.binary_data).hexdigest()
        caller = self.record['evidence'][1]
        caller.update(sha256=hashlib.sha256(path.read_bytes()).hexdigest(),
                      quote=path.read_text(encoding='utf-8').strip(), callee_rva='0x1010')
        caller['binary']['bytes_hex'] = 'e80bf0ffff4863c0'
        self.reject(self.record)
        caller['callee_rva'] = '0x1000'  # False label cannot override the rel32 bytes.
        self.reject(self.record)

    def test_caller_must_identify_its_target(self):
        del self.record['evidence'][1]['callee_rva']
        self.reject(self.record)

    def test_declaration_return_type_cannot_contradict_eax(self):
        # A double declaration returns in XMM0, never the fixture's integer EAX.
        self.record['return_type'] = 'double'
        self.reject(self.record)

    def test_declaration_parameter_type_cannot_contradict_rcx(self):
        self.record['parameters'][0]['type'] = 'double'
        self.reject(self.record)

    def test_declared_output_pointee_cannot_contradict_store_width(self):
        self.record['parameters'][1]['type'] = '__int64*'
        self.reject(self.record)

    def test_unknown_type_requires_explicit_canonical_alias(self):
        self.record['parameters'][0]['type'] = 'CanvasHandle'
        self.reject(self.record)
        self.record['type_aliases'] = {'CanvasHandle': 'void*'}
        self.assertIsNone(validate_contract(self.record, self.root))
        self.record['type_aliases']['CanvasHandle'] = 'CanvasHandle'
        self.reject(self.record)

    def test_type_alias_cannot_redefine_a_builtin(self):
        self.record['return_type'] = 'double'
        self.record['type_aliases'] = {'double': 'int'}
        self.reject(self.record)

    def test_actual_caller_in_another_image_cannot_prove_same_rva(self):
        # Correct rel32 bytes target a different PE, despite equal image base/RVA.
        other = self.binary_data.copy()
        other[0x200:0x20C] = b'\xc3' + b'\x90' * 11
        (self.root / 'different.bin').write_bytes(other)
        self.record['evidence'][1]['binary'].update(
            artifact_path='different.bin', sha256=hashlib.sha256(other).hexdigest())
        self.reject(self.record)

    def exported_target(self):
        # A complete on-disk PE export table, separate from the caller claim.
        self.binary_data.extend(b'\0' * 0x200)
        struct.pack_into('<H', self.binary_data, 0x86, 3)
        struct.pack_into('<I', self.binary_data, 0x104, 16)
        struct.pack_into('<II', self.binary_data, 0x108, 0x3000, 0x100)
        struct.pack_into('<IIII', self.binary_data, 0x1E0, 0x200, 0x3000, 0x200, 0x600)
        struct.pack_into('<6I', self.binary_data, 0x610, 578, 1, 1, 0x3040, 0x3044, 0x3048)
        struct.pack_into('<IIH', self.binary_data, 0x640, 0x1000, 0x3050, 0)
        self.binary_data[0x650:0x663] = b'Example_ReadOffset\0'
        (self.root / 'sample.bin').write_bytes(self.binary_data)
        digest = hashlib.sha256(self.binary_data).hexdigest()
        for item in self.record['evidence']:
            item['binary']['sha256'] = digest
        self.record['original_ordinal'] = 578
        return {'architecture': 'windows-x64', 'original_dll_path': 'sample.bin',
                'original_dll_sha256': digest}

    def test_cli_target_accepts_matching_export_and_original_image(self):
        result = self.run_cli(target=self.exported_target())
        self.assertEqual(result.returncode, 0, result.stdout + result.stderr)
        self.assertIn('PASS Example_ReadOffset', result.stdout)

    def test_cli_target_rejects_relabelled_export_and_wrong_ordinal(self):
        # Without PE name/ordinal binding, a valid proof can be relabelled as another API.
        target = self.exported_target()
        original = copy.deepcopy(self.record)
        for field, value, names in [('name', 'Other_Getter', 'Other_Getter\n'),
                                     ('original_ordinal', 579, 'Example_ReadOffset\n'),
                                     ('original_ordinal', None, 'Example_ReadOffset\n')]:
            with self.subTest(field=field, value=value):
                self.record = copy.deepcopy(original)
                self.record[field] = value
                result = self.run_cli(names=names, target=target)
                self.assertEqual(result.returncode, 1, result.stdout)
                self.assertNotIn('PASS ', result.stdout)

    def test_cli_target_rejects_other_image_even_with_matching_export(self):
        # Same name/RVA/ordinal in a second PE must not substitute for the target DLL.
        target = self.exported_target()
        other = self.binary_data.copy()
        other[0x700] = 1
        (self.root / 'other.bin').write_bytes(other)
        target.update(original_dll_path='other.bin', original_dll_sha256=hashlib.sha256(other).hexdigest())
        result = self.run_cli(target=target)
        self.assertEqual(result.returncode, 1, result.stdout)
        self.assertNotIn('PASS ', result.stdout)

    def test_cli_target_rejects_stale_hash_and_wrong_entry(self):
        target = self.exported_target()
        for field, value in [('original_dll_sha256', '0' * 64), ('original_dll_path', 'missing.bin')]:
            with self.subTest(field=field):
                damaged = dict(target, **{field: value})
                result = self.run_cli(target=damaged)
                self.assertEqual(result.returncode, 1, result.stdout)
                self.assertNotIn('Traceback', result.stderr)
        # Machine caller evidence remains valid, but the named export points elsewhere.
        struct.pack_into('<I', self.binary_data, 0x640, 0x1010)
        (self.root / 'sample.bin').write_bytes(self.binary_data)
        digest = hashlib.sha256(self.binary_data).hexdigest()
        target['original_dll_sha256'] = digest
        for item in self.record['evidence']:
            item['binary']['sha256'] = digest
        result = self.run_cli(target=target)
        self.assertEqual(result.returncode, 1, result.stdout)
        self.assertNotIn('PASS ', result.stdout)


if __name__ == '__main__':
    unittest.main()
