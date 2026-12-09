"""Breaks caught: empty/skeletal oracle evidence, skipped APIs, altered timer semantics."""
import sys
from pathlib import Path
import unittest

sys.path.insert(0, str(Path(__file__).resolve().parents[1] / 'tools'))
from compare_window_timers_oracle import validate_output, compare_outputs
from reference_identity import RECORDED_REFERENCE


class WindowTimersComparatorTests(unittest.TestCase):
    # Literal first original run, before the implementation existed.
    observations = '''OBS|id-0000002a|return=0000002a|delivered=1|kill=1|new=0|owner=1|hwnd=1|id32=1
OBS|id-00000000|return=00000001|delivered=1|kill=1|new=0|owner=1|hwnd=1|id32=1
OBS|id-80000001|return=80000001|delivered=1|kill=1|new=0|owner=1|hwnd=1|id32=1
OBS|id-ffffffff|return=ffffffff|delivered=1|kill=1|new=0|owner=1|hwnd=1|id32=1
OBS|absent|missing=0|second=0
OBS|replace|long=77|short=77|delivered=1|kill=1|new=0
OBS|parallel|a=101|b=101|c=102|all-delivered=1
OBS|independence|stopped=1|other-window=1|other-id=1|kills=1,1,1
OBS|queued|return=201|kill=1|retained=1|dispatched=1
OBS|cancel-new|new=0
OBS|callback-cancel|return=202|kill=1|new=0
OBS|callback-destroy|return=203|pending=204|live=0|new=0
OBS|cleanup|xc=1|user=1|process=1|thread-timers=0
'''
    common = '''ORDINAL|XWnd_SetTimer|1958|equal=1
ORDINAL|XWnd_KillTimer|1924|equal=1
CALL|XWnd_SetTimer|count=13
CALL|XWnd_KillTimer|count=12
RESULT=PASS checks=45 failures=0
'''
    safety = 'SAFETY|invalid=null,forged,stale|set=0|kill=0|thread-timers=0\n'
    load = 'ORIGINAL_LOAD|sha256=recorded-reference|path=recorded-test-input\n'

    def setUp(self):
        self.normal = self.observations + self.common + self.safety
        self.original = self.load + self.observations + self.common

    def test_accepts_complete_original_rebuilt_package(self):
        original = validate_output(self.original, '', 0, 'oracle')
        for role in ('rebuilt', 'package'):
            compare_outputs(original, validate_output(self.normal, '', 0, role))
        self.assertEqual(len(original['observations']), 13)

    def test_rejects_empty_missing_duplicate_and_skeletal_observations(self):
        first = self.observations.splitlines()[0] + '\n'
        for output in ('', self.common + self.safety, self.normal.replace(first, ''),
                       self.normal + first, self.normal.replace(first, 'OBS|id-0000002a|x=1\n')):
            with self.subTest(output=output[:80]), self.assertRaises(ValueError):
                validate_output(output, '', 0, 'rebuilt')

    def test_rejects_missing_zero_duplicate_wrong_api_counts(self):
        for old, new in [('CALL|XWnd_SetTimer|count=13\n', ''),
                         ('count=12', 'count=0'), ('count=13', 'count=12'),
                         ('CALL|XWnd_KillTimer|count=12', 'CALL|XWnd_KillTimer|count=12\nCALL|XWnd_KillTimer|count=12'),
                         ('CALL|XWnd_SetTimer', 'CALL|Other')]:
            with self.subTest(new=new), self.assertRaises(ValueError):
                validate_output(self.normal.replace(old, new), '', 0, 'rebuilt')

    def test_rejects_wrong_ordinals_verdict_exit_stderr_safety(self):
        for output, stderr, code in [(self.normal.replace('|1958|', '|1924|'), '', 0),
                                     (self.normal.replace('equal=1', 'equal=0'), '', 0),
                                     (self.normal.replace('RESULT=PASS', 'RESULT=FAIL'), '', 0),
                                     (self.normal + 'RESULT=PASS checks=1 failures=0\n', '', 0),
                                     (self.normal, '', 1), (self.normal, 'failure', 0),
                                     (self.normal.replace(self.safety, ''), '', 0)]:
            with self.subTest(code=code, stderr=stderr), self.assertRaises(ValueError):
                validate_output(output, stderr, code, 'rebuilt')

    def test_rejects_changed_zero_id_high_id_queue_owner_and_cleanup(self):
        for old, new in [('return=00000001', 'return=00000000'), ('return=80000001', 'return=00000001'),
                         ('retained=1', 'retained=0'), ('owner=1', 'owner=0'), ('xc=1', 'xc=0')]:
            with self.subTest(old=old), self.assertRaises(ValueError):
                validate_output(self.normal.replace(old, new), '', 0, 'rebuilt')

    def test_rejects_wrong_original_gate_and_unexpected_output(self):
        for output, role in [(self.observations + self.common, 'oracle'), (self.original, 'rebuilt'),
                             (self.original.replace(RECORDED_REFERENCE, 'wrong-recording'), 'oracle'),
                             (self.normal + 'garbage\n', 'rebuilt'), (self.original, 'typo')]:
            with self.subTest(role=role), self.assertRaises(ValueError):
                validate_output(output, '', 0, role)

    def test_rejects_changed_order_and_comparison_mismatch(self):
        lines = self.observations.splitlines(keepends=True)
        with self.assertRaises(ValueError):
            validate_output(self.normal.replace(lines[0] + lines[1], lines[1] + lines[0]), '', 0, 'rebuilt')
        original = validate_output(self.original, '', 0, 'oracle')
        rebuilt = validate_output(self.normal, '', 0, 'rebuilt')
        rebuilt['observations'] = rebuilt['observations'][:-1]
        with self.assertRaises(ValueError):
            compare_outputs(original, rebuilt)


if __name__ == '__main__':
    unittest.main()
