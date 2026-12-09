import importlib.util
from pathlib import Path
import unittest

spec = importlib.util.spec_from_file_location('inputs_oracle', Path(__file__).resolve().parents[1] / 'tools/compare_image_inputs_oracle.py')
oracle = importlib.util.module_from_spec(spec)
spec.loader.exec_module(oracle)


def valid(backend):
    return '\n'.join(['EXPORTS|present=9|missing=0'] +
        [f'OBS|{k}={v}' for k, v in oracle.expected_observations(backend).items()] +
        [f'CALL|{k}|ordinal={v}|count=1' for k, v in oracle.APIS.items()] +
        ['RESULT=PASS checks=500 failures=0'])


class ImageInputsOracleTests(unittest.TestCase):
    def test_valid_complete_records(self):
        for backend in ('gdi', 'd2d'):
            self.assertEqual(oracle.validate(valid(backend), '', 0, backend), oracle.expected_observations(backend))

    def test_reject_corrupted_evidence(self):
        for backend in ('gdi', 'd2d'):
            good = valid(backend)
            call = 'CALL|XImgSrc_LoadMemory|ordinal=1004|count=1'
            obs = 'OBS|cleanup=0'
            mutations = {
                'zero_checks': good.replace('checks=500', 'checks=0'),
                'negative_checks': good.replace('checks=500', 'checks=-2'),
                'zero_call': good.replace(call, call[:-1] + '0'),
                'all_zero_calls': good.replace('count=1', 'count=0'),
                'negative_call': good.replace(call, call[:-1] + '-1'),
                'missing_call': good.replace(call + '\n', ''),
                'duplicate_call': good.replace(call, call + '\n' + call),
                'unknown_call': good.replace('CALL|XImgSrc_LoadMemory', 'CALL|Unknown'),
                'wrong_ordinal': good.replace('ordinal=1004', 'ordinal=1003'),
                'missing_obs': good.replace(obs + '\n', ''),
                'duplicate_obs': good.replace(obs, obs + '\n' + obs),
                'unknown_obs': good.replace(obs, 'OBS|unknown=0'),
                'bad_pixel': good.replace('ff123456', 'ff123457'),
                'bad_label': good.replace('file=NULL', 'file=EMPTY'),
                'bad_refs': good.replace('refs=1', 'refs=0'),
                'bad_format': good.replace(';format=', ';format=99'),
                'missing_result': good.rsplit('\n', 1)[0],
                'duplicate_result': good + '\nRESULT=PASS checks=500 failures=0',
                'trailing': good + '\nOBS|cleanup=0',
                'missing_exports': good.replace('EXPORTS|present=9|missing=0\n', ''),
                'unknown_line': 'noise\n' + good,
            }
            for name, bad in mutations.items():
                with self.subTest(backend=backend, mutation=name), self.assertRaises(ValueError):
                    oracle.validate(bad, '', 0, backend)
            for stderr, rc in [('unexpected error', 0), ('', 1)]:
                with self.subTest(backend=backend, stderr=stderr, rc=rc), self.assertRaises(ValueError):
                    oracle.validate(good, stderr, rc, backend)


if __name__ == '__main__':
    unittest.main()
