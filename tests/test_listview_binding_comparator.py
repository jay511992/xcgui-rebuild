import copy
import json
from pathlib import Path
import sys
import unittest

ROOT=Path(__file__).resolve().parents[1]
sys.path.insert(0,str(ROOT/'tools'))
from compare_listview_binding_oracle import validate


class BindingComparatorTests(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        cls.cases=json.loads((ROOT/'tests/fixtures/listview_binding_expected.json').read_text(encoding='utf-8'))['cases']

    def transcript(self, fixture):
        return '\n'.join(['LOADED|candidate']+fixture['ordinals']+fixture['records']+
                         [f'CALL|{n}|1' for n in fixture['calls']]+['UNLOADED|1','RESULT=PASS checks=1'])

    def reject(self,text,fixture,**kwargs):
        with self.assertRaises(ValueError):
            validate(text,kwargs.get('stderr',''),kwargs.get('code',0),fixture)

    def test_all_original_sequences_accepted(self):
        for f in self.cases.values():
            self.assertGreater(validate(self.transcript(f),'',0,f)['records'],0)

    def test_each_call_missing_zero_negative_duplicate_unknown(self):
        for f in self.cases.values():
            text=self.transcript(f)
            for name in f['calls']:
                line=f'CALL|{name}|1'
                for replacement in ['',f'CALL|{name}|0',f'CALL|{name}|-1',f'CALL|{name}|01',line+'\n'+line]:
                    self.reject(text.replace(line+'\n',replacement+'\n',1),f)
            self.reject(text.replace('UNLOADED|','CALL|XAdTable_Sort|1\nUNLOADED|'),f)

    def test_each_record_missing_changed_or_duplicated(self):
        for f in self.cases.values():
            text=self.transcript(f)
            for line in f['records']+f['ordinals']:
                self.reject(text.replace(line+'\n','',1),f)
                self.reject(text.replace(line,line+' altered',1),f)
                self.reject(text.replace(line,line+'\n'+line,1),f)

    def test_empty_checks_process_unload_or_fixture_rejected(self):
        for f in self.cases.values():
            text=self.transcript(f)
            for replacement in ['checks=0','checks=-1','checks=01']:
                self.reject(text.replace('checks=1',replacement),f)
            self.reject(text.replace('UNLOADED|1','UNLOADED|0'),f)
            self.reject(text,f,stderr='error')
            self.reject(text,f,code=1)
            self.reject('',f)
            for key in ('records','ordinals','calls'):
                empty=copy.deepcopy(f);empty[key]=[];self.reject(text,empty)

if __name__=='__main__':
    unittest.main()
