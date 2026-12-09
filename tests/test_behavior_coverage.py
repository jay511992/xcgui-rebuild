"""Exported but incomplete behavior must not inflate the completion ledger."""
from contextlib import redirect_stdout, redirect_stderr
import csv
import io
import os
from pathlib import Path
import sys
import tempfile
import unittest
from unittest.mock import patch

TOOLS = Path(__file__).resolve().parents[1] / 'tools'
sys.path.insert(0, str(TOOLS))
import api_catalog
import check_coverage
import generate_coverage


class BehaviorCoverageTests(unittest.TestCase):
    def setUp(self):
        self.temp = tempfile.TemporaryDirectory(dir=os.environ.get('PI_SCRATCH_DIR'))
        self.addCleanup(self.temp.cleanup)
        self.project = Path(self.temp.name)
        self.docs = self.project / 'docs'
        self.docs.mkdir()
        self.csv_path = self.project / 'api_coverage.csv'
        with patch.object(generate_coverage, 'DOCS', self.docs), patch.object(
                generate_coverage, 'COVERAGE_CSV', self.csv_path), redirect_stdout(io.StringIO()):
            self.assertEqual(generate_coverage.main(), 0)
        with self.csv_path.open(encoding='utf-8-sig', newline='') as stream:
            self.rows = list(csv.DictReader(stream))
        self.by_name = {row['name']: row for row in self.rows}

    def test_old_table_entry_points_stay_exported_but_require_binding_repair(self):
        for name in ('XAdTable_AddRowText', 'XAdTable_DeleteRow', 'XAdTable_SetColumn', 'XAd_Destroy', 'XAd_Release'):
            with self.subTest(name=name):
                self.assertIn(name, api_catalog.ALL_APIS)
                self.assertEqual(self.by_name[name]['status'], 'not_implemented')
                self.assertIn('binding', self.by_name[name]['dependency_or_blocker'])
        self.assertEqual(self.by_name['XAdTable_GetCountRow']['status'], 'implemented')

    def test_listview_support_is_not_counted_as_complete_from_binding_scenarios(self):
        self.assertIn('XEle_Create', api_catalog.ALL_APIS)
        self.assertEqual(self.by_name['XEle_Create']['status'], 'not_implemented')
        self.assertFalse(self.by_name['XEle_Create']['dependency_or_blocker'].startswith('implemented:'))

    def test_extract_icon_entries_have_complete_native_and_package_evidence(self):
        for name in ('XImgSrc_LoadFromExtractIcon', 'XImage_LoadFromExtractIcon'):
            with self.subTest(name=name):
                self.assertEqual(self.by_name[name]['status'], 'implemented')
                self.assertIn(name, api_catalog.ORACLE_COMPARED_APIS)
                self.assertIn('isolated reference', self.by_name[name]['dependency_or_blocker'])
                self.assertIn('EVIDENCE-XIMAGE-EXTRACT-ICON.md', self.by_name[name]['dependency_or_blocker'])

    def test_size_split_entries_have_frame_renderer_and_package_evidence(self):
        for name in ('XImage_SetScaleSize', 'XImage_SetSplitEqual'):
            with self.subTest(name=name):
                self.assertEqual(self.by_name[name]['status'], 'implemented')
                self.assertIn(name, api_catalog.ORACLE_COMPARED_APIS)
                self.assertIn('isolated reference', self.by_name[name]['dependency_or_blocker'])
                self.assertIn('ModifyData', self.by_name[name]['dependency_or_blocker'])
                self.assertIn('EVIDENCE-XIMAGE-SIZE-SPLIT.md', self.by_name[name]['dependency_or_blocker'])

    def test_rotation_entry_retains_installed_d2d_boundary(self):
        row = self.by_name['XImage_SetRotateAngle']
        self.assertEqual(row['status'], 'implemented')
        self.assertIn('XImage_SetRotateAngle', api_catalog.ORACLE_COMPARED_APIS)
        self.assertIn('old-float', row['dependency_or_blocker'])
        self.assertIn('angle non-consumption', row['dependency_or_blocker'])
        self.assertIn('nonfinite angles are state-only', row['dependency_or_blocker'])
        self.assertIn('EVIDENCE-XIMAGE-ROTATION.md', row['dependency_or_blocker'])

    def test_transparent_color_entries_require_real_filter_and_backend_boundary(self):
        for name in ('XImage_EnableTranColor', 'XImage_SetTranColor', 'XImage_SetTranColorEx'):
            with self.subTest(name=name):
                row = self.by_name[name]
                self.assertEqual(row['status'], 'implemented')
                self.assertIn(name, api_catalog.ORACLE_COMPARED_APIS)
                self.assertIn('source ARGB matching', row['dependency_or_blocker'])
                self.assertIn('setters do not enable', row['dependency_or_blocker'])
                self.assertIn('D2D retains no-filter', row['dependency_or_blocker'])
                self.assertIn('EVIDENCE-XIMAGE-TRANSPARENT-COLOR.md', row['dependency_or_blocker'])

    def test_current_generated_ledger_passes_independent_checker(self):
        with patch.object(check_coverage, 'PROJECT', self.project), patch.object(
                check_coverage, 'COVERAGE_CSV', self.csv_path), redirect_stdout(io.StringIO()), redirect_stderr(io.StringIO()):
            self.assertEqual(check_coverage.main(), 0)

    def test_checker_rejects_counting_exported_pending_entry_as_complete(self):
        self.by_name['XEle_Create']['status'] = 'implemented'
        with self.csv_path.open('w', encoding='utf-8-sig', newline='') as stream:
            writer = csv.DictWriter(stream, fieldnames=list(self.rows[0]))
            writer.writeheader()
            writer.writerows(self.rows)
        errors = io.StringIO()
        with patch.object(check_coverage, 'PROJECT', self.project), patch.object(
                check_coverage, 'COVERAGE_CSV', self.csv_path), redirect_stdout(io.StringIO()), redirect_stderr(errors):
            self.assertEqual(check_coverage.main(), 1)
        self.assertIn('incorrect status counts', errors.getvalue())


if __name__ == '__main__':
    unittest.main()
