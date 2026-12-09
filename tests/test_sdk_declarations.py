"""Prevent public SDK declarations without WINAPI from becoming ABI unknowns."""
from pathlib import Path
import os
import sys
import tempfile
import unittest

PROJECT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(PROJECT / 'tools'))
import check_abi
import build_full_inventory


class SdkDeclarationTests(unittest.TestCase):
    def test_real_sdk_declarations_without_winapi_are_known(self):
        official = PROJECT.parent.parent / 'module_xcgui.h'
        declarations = check_abi.extract(official, 'XC_API')
        expected = {
            'XListView_Group_GetTextEx': ('const wchar_t*', 'HELE hEle, int iGroup, const wchar_t* pName'),
            'XTable_GetItemText': ('const wchar_t*', 'HXCGUI hShape, int iRow, int iCol'),
            'XAdListView_Group_GetTextEx': ('const wchar_t*', 'HXCGUI hAdapter, int iGroup, const wchar_t* pName'),
        }
        for name, signature in expected.items():
            with self.subTest(name=name):
                self.assertEqual(declarations.get(name), signature)
        inventory_names = {m.group(2) for m in build_full_inventory.DECLARATION.finditer(official.read_text(encoding='utf-8-sig'))}
        self.assertEqual(inventory_names, set(declarations))
        self.assertEqual(len(declarations), 1763)  # Includes two SDK-only declarations.

    def test_explicit_and_implicit_x64_declarations_preserve_types(self):
        source = ('XC_API int WINAPI WithMacro(HXCGUI handle, const wchar_t* name);\n'
                  'XC_API const wchar_t* WithoutMacro(HXCGUI handle);\n'
                  '// XC_API void CommentedOut();\n')
        with tempfile.TemporaryDirectory(dir=os.environ['PI_SCRATCH_DIR']) as directory:
            path = Path(directory) / 'sample.h'
            path.write_text(source, encoding='utf-8')
            self.assertEqual(check_abi.extract(path, 'XC_API'), {
                'WithMacro': ('int', 'HXCGUI handle, const wchar_t* name'),
                'WithoutMacro': ('const wchar_t*', 'HXCGUI handle'),
            })

    def test_duplicate_implicit_declaration_is_rejected(self):
        with tempfile.TemporaryDirectory(dir=os.environ['PI_SCRATCH_DIR']) as directory:
            path = Path(directory) / 'duplicate.h'
            path.write_text('XC_API int Same();\nXC_API int Same();\n', encoding='utf-8')
            with self.assertRaisesRegex(ValueError, 'duplicate declaration: Same'):
                check_abi.extract(path, 'XC_API')


if __name__ == '__main__':
    unittest.main()
