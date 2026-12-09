import importlib.util
import json
from pathlib import Path
import unittest

ROOT = Path(__file__).resolve().parents[1]
SPEC = importlib.util.spec_from_file_location('copy_oracle', ROOT/'tools/compare_image_copy_oracle.py')
oracle = importlib.util.module_from_spec(SPEC)
SPEC.loader.exec_module(oracle)
EXPECTED = ROOT/'tests/image_copy_expected.json'


class CopyOracleTests(unittest.TestCase):
    def good(self, backend='gdi'):
        fixed = json.loads(EXPECTED.read_text(encoding='utf-8'))[backend]
        return '\n'.join(['EXPORTS|present=4|missing=0']+fixed['rect']+fixed['clone']+['OBS|cleanup|delta=0']+
            [f'CALL|{name}|ordinal={ordinal}|count=1' for name,ordinal in oracle.APIS.items()]+
            ['RESULT=PASS checks=1 failures=0'])+'\n'

    def test_complete_originals(self):
        for backend in ('gdi','d2d'):
            self.assertEqual(len(oracle.validate(self.good(backend),'',0,backend,EXPECTED)),27)

    def test_bad_records_rejected(self):
        good = self.good()
        first_obs = next(line for line in good.splitlines() if line.startswith('OBS|'))
        first_call = next(line for line in good.splitlines() if line.startswith('CALL|'))
        malformed = [good.replace('checks=1','checks=0'),good.replace('failures=0','failures=1'),
            good.replace('count=1','count=0'),good.replace('ordinal=1005','ordinal=1004'),
            good.replace(first_obs+'\n',''),good.replace(first_call+'\n',''),
            good.replace(first_obs,first_obs+'\n'+first_obs),good.replace(first_call,first_call+'\n'+first_call),
            good.replace('present=4|missing=0','present=3|missing=1'),
            good.replace('ff123456','ff123455'),good.replace('OBS|cleanup|delta=0','OBS|cleanup|delta=1'),
            good+'RESULT=PASS checks=1 failures=0\n',good+'unexpected\n',
            '\n'.join(line for line in good.splitlines() if not line.startswith('OBS|'))+'\n']
        for value in malformed:
            with self.subTest(value=value[-120:]):
                with self.assertRaises(ValueError): oracle.validate(value,'',0,'gdi',EXPECTED)
        with self.assertRaises(ValueError): oracle.validate(good,'native failure',0,'gdi',EXPECTED)
        with self.assertRaises(ValueError): oracle.validate(good,'',1,'gdi',EXPECTED)


if __name__ == '__main__':
    unittest.main()
