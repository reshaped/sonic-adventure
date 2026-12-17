"""Run the traffic group with each car and world reservation missing in turn."""
import os
import shlex
import subprocess
import sys
import unittest

from support import REGION_CPP, ROOT, tree


class Traffic(unittest.TestCase):
    def test_partial_groups(self):
        # Stop at the first child step. The group has to be complete before any car moves.
        source = (ROOT / 'modules/adv00/traffic.c').read_text().split('static void car_init(struct task *task)\n{')[0]
        with tree({'group.c': source}) as root:
            cc = shlex.split(os.environ.get('CC', 'cc'))
            subprocess.run([*cc, '-O2', '-std=gnu17', '-DNONMATCHING', *REGION_CPP, '-Isrc', '-Imodules',
                            '-I' + str(root), '-idirafter', 'sdk/include', '-ffunction-sections', '-fdata-sections',
                            '-Wl,-dead_strip' if sys.platform == 'darwin' else '-Wl,--gc-sections',
                            'tests/traffic.c', '-o', root / 'traffic'], cwd=ROOT, check=True)
            subprocess.run([root / 'traffic'], check=True, timeout=10)
