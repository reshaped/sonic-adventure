"""Host tests for a scaled motion's blend, an overseas save's languages and
the tasks an overwritten module leaves."""
import os
import re
import shlex
import subprocess
import sys
import unittest

from support import REGION_CPP, ROOT, tree

OVERSEAS = [re.sub(r'^-DREGION=.*', '-DREGION=REGION_US', flag) for flag in REGION_CPP]


class Leftovers(unittest.TestCase):
    def run_c(self, region, *sources):
        with tree({}) as root:
            program = root / 'program'
            build = subprocess.run(
                [*shlex.split(os.environ.get('CC', 'cc')), '-std=gnu17', '-O1', '-DNONMATCHING', *region,
                 '-Isrc', '-Imodules', '-idirafter', 'sdk/include', '-ffunction-sections', '-fdata-sections',
                 '-Wl,-dead_strip' if sys.platform == 'darwin' else '-Wl,--gc-sections',
                 *sources, '-lm', '-o', program],
                cwd=ROOT, stdout=subprocess.PIPE, stderr=subprocess.STDOUT, text=True)
            self.assertEqual(build.returncode, 0, build.stdout[-2000:])
            run = subprocess.run([program], stdout=subprocess.PIPE, text=True, timeout=10)
            self.assertEqual(run.returncode, 0, run.stdout)

    def test_blend_leaves_a_scaled_motion_at_its_frame(self):
        self.run_c(REGION_CPP, 'tests/draw/blend.c', 'src/draw/motion.c')

    def test_toggles_leave_an_overseas_save_its_languages(self):
        self.run_c(OVERSEAS, 'tests/save/language.c', 'modules/advertise/records.c')

    def test_no_task_runs_from_an_overwritten_module(self):
        self.run_c(REGION_CPP, 'tests/system/retire.c', 'src/system/task.c')


if __name__ == '__main__':
    unittest.main()
