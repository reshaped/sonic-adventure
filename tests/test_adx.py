"""ADX input and PCM output across a partial decode, ring wrap and loop boundary."""
import os
import shlex
import subprocess
import sys
import tempfile
import unittest
from pathlib import Path

from support import REGION_CPP, ROOT


class Audio(unittest.TestCase):
    def test_adx_steps_across_a_trap(self):
        cc = shlex.split(os.environ.get('CC', 'cc'))
        with tempfile.TemporaryDirectory() as directory:
            program = Path(directory) / 'adx_steps'
            subprocess.run([*cc, '-std=gnu17', '-O2', '-DNONMATCHING', *REGION_CPP, '-UNDEBUG',
                            '-ffunction-sections', '-fdata-sections', '-I.', '-idirafter', 'sdk/include',
                            'tests/sofdec/adx_steps.c', 'sdk/sofdec/adx_dcd2.c', 'sdk/sofdec/adx_dcda.c',
                            'sdk/sofdec/adx_qtbl.c', 'sdk/sofdec/sj_utl.c',
                            '-Wl,-dead_strip' if sys.platform == 'darwin' else '-Wl,--gc-sections',
                            '-o', program], cwd=ROOT, check=True)
            subprocess.run([program], check=True)
