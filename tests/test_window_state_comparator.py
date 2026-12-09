"""Reject omitted evidence, changed native geometry, hidden failures and unsafe packages."""
from pathlib import Path
import sys
import unittest

sys.path.insert(0,str(Path(__file__).resolve().parents[1]/'tools'))
from compare_window_state_oracle import validate_output, compare_outputs
from reference_identity import RECORDED_REFERENCE


class WindowStateComparatorTests(unittest.TestCase):
    def setUp(self):
        # Captured original Windows10/1920x1080/work1920x1040 before implementation.
        self.original=(Path(__file__).parent/'fixtures/window_state_original.txt').read_text(encoding='utf-8')
        self.normal='\n'.join(s for s in self.original.splitlines() if not s.startswith('ORIGINAL_LOAD|'))+'\n'
        self.normal+='SAFETY|invalid=null,forged,stale|max=noop|top=noop|query=0\n'
        self.normal+='BOUNDARY|CreateEx|native-client=1|nccalc=1\n'

    def test_accepts_complete_three_processes(self):
        original=validate_output(self.original,'',0,'oracle')
        self.assertEqual(len(original['observations']),66)
        for role in ('rebuilt','package'):
            compare_outputs(original,validate_output(self.normal,'',0,role))

    def test_rejects_incomplete_duplicate_reordered_observations(self):
        lines=[s for s in self.normal.splitlines() if s.startswith('OBS|')]
        for changed in ('',self.normal.replace(lines[0]+'\n',''),self.normal+lines[0]+'\n',
                        self.normal.replace(lines[0]+'\n'+lines[1],lines[1]+'\n'+lines[0])):
            with self.subTest(changed=changed[:80]),self.assertRaises(ValueError):
                validate_output(changed,'',0,'rebuilt')

    def test_rejects_real_old_maximum_and_minimized_geometry_errors(self):
        for old,new in [('outer=0,0,1920,1040','outer=0,0,1920,1080'),('client=1920,1040','client=1920,1080'),
                        ('1:160,28','1:0,0'),('min=125,125','min=100,100'),('OBS|numeric-1073741824|min=0,0','OBS|numeric-1073741824|min=1118481066,1118481066'),('style-delta=11000000','style-delta=01000000'),
                        ('owner=1','owner=0'),('active=1','active=0'),('zoom=1','zoom=0'),('process=1','process=0')]:
            with self.subTest(old=old),self.assertRaises(ValueError):
                validate_output(self.normal.replace(old,new),'',0,'rebuilt')

    def test_rejects_wrong_calls_ordinals_and_missing_safety(self):
        for old,new in [('count=23','count=0'),('count=33','count=32'),('|1926|','|1923|'),('equal=1','equal=0'),
                        ('CALL|XWnd_SetTop|count=17\n',''),
                        ('SAFETY|invalid=null,forged,stale|max=noop|top=noop|query=0\n','')]:
            with self.subTest(old=old),self.assertRaises(ValueError):
                validate_output(self.normal.replace(old,new),'',0,'rebuilt')

    def test_rejects_false_pass_and_wrong_original_loading(self):
        for output,error,code,role in [(self.normal,'',1,'rebuilt'),(self.normal,'failure',0,'rebuilt'),
            (self.normal.replace('RESULT=PASS','RESULT=FAIL'),'',0,'rebuilt'),(self.original,'',0,'rebuilt'),
            (self.original.replace(RECORDED_REFERENCE,'wrong-recording'),'',0,'oracle'),(self.normal+'unexpected\n','',0,'rebuilt')]:
            with self.subTest(code=code,role=role),self.assertRaises(ValueError):
                validate_output(output,error,code,role)

    def test_rejects_unrestored_raw_resources_and_missing_environment(self):
        for old,new in [('process=140,140','process=140,148'),('user=7,7','user=7,8'),
                        ('ENV|minimized=160,28|ime=disabled-thread\n',''),('ENV|dpi=96','ENV|dpi=144')]:
            with self.subTest(old=old),self.assertRaises(ValueError):
                validate_output(self.normal.replace(old,new),'',0,'rebuilt')

    def test_comparison_rejects_distinct_environments(self):
        first=validate_output(self.original,'',0,'oracle')
        second=validate_output(self.normal,'',0,'rebuilt')
        second['environment'][0]='different monitor'
        with self.assertRaises(ValueError):compare_outputs(first,second)


if __name__=='__main__':unittest.main()
