import copy
import importlib.util
from pathlib import Path
import unittest

ROOT=Path(__file__).resolve().parents[1]
spec=importlib.util.spec_from_file_location('window_ops_comparator',ROOT/'tools/compare_window_ops_oracle.py')
comparator=importlib.util.module_from_spec(spec)
spec.loader.exec_module(comparator)


class WindowOpsComparatorTests(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        cls.original=(ROOT/'tests/fixtures/window_ops_original.txt').read_text(encoding='utf-8')
        cls.rebuilt='\n'.join(line for line in cls.original.splitlines() if not line.startswith('ORIGINAL_LOAD|'))+'\nSAFETY|invalid=null,forged,stale|noop=1|buffers=1|cursor=1\n'

    def test_recorded_original_and_rebuilt_contract(self):
        a=comparator.validate_output(self.original,'',0,'original')
        b=comparator.validate_output(self.rebuilt,'',0,'rebuilt')
        comparator.compare_outputs(a,b)
        self.assertEqual(len(a['observations']),103)
        self.assertEqual(len(a['calls']),11)

    def test_missing_duplicate_reordered_observations_rejected(self):
        lines=self.rebuilt.splitlines()
        index=next(i for i,s in enumerate(lines) if s.startswith('OBS|'))
        for mutated in (lines[:index]+lines[index+1:],lines[:index]+[lines[index]]+lines[index:],
                        lines[:index]+[lines[index+1],lines[index]]+lines[index+2:]):
            with self.subTest(mutation=mutated[index:index+2]),self.assertRaises(ValueError):
                comparator.validate_output('\n'.join(mutated),'',0,'rebuilt')

    def test_ordinals_calls_failure_and_load_gates(self):
        for text,stderr,code in (
            (self.rebuilt.replace('ORDINAL|XWnd_Center|1860','ORDINAL|XWnd_Center|1'),'',0),
            (self.rebuilt.replace('CALL|XWnd_Center|14','CALL|XWnd_Center|1'),'',0),
            (self.rebuilt,'error',0),(self.rebuilt,'',1),
            (self.rebuilt.replace('RESULT=PASS','RESULT=FAIL'),'',0),
            (self.original,'',0),
            (self.rebuilt.replace('OBS|cleanup|balanced=1','OBS|cleanup|balanced=0'),'',0),
            (self.rebuilt+'RESULT=PASS checks=1 failures=0\n','',0),
        ):
            with self.subTest(code=code,stderr=stderr),self.assertRaises(ValueError):
                comparator.validate_output(text,stderr,code,'rebuilt')

    def test_original_requires_identity_gate(self):
        for text in (self.rebuilt,self.original.replace(comparator.ORIGINAL_SHA256,'0'*64)):
            with self.assertRaises(ValueError): comparator.validate_output(text,'',0,'original')

    def test_complete_geometry_and_environment_compared(self):
        a=comparator.validate_output(self.original,'',0,'original')
        for key in ('observations','environment'):
            b=copy.deepcopy(a); b[key][0]+='-changed'
            with self.assertRaises(ValueError): comparator.compare_outputs(a,b)


if __name__=='__main__': unittest.main()
