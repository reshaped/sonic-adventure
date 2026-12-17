"""Run the port against a controllable clock and backend with the real driver headers."""
import os
import shlex
import subprocess
import sys
import tempfile
import unittest
from pathlib import Path

from support import REGION_CPP, ROOT


@unittest.skipUnless(os.environ.get('AICAFLOW'), 'set AICAFLOW to test the port')
class Audio(unittest.TestCase):
    def fixture(self, name, region='REGION_JAPAN'):
        driver = Path(os.environ['AICAFLOW']).resolve() / 'driver'
        includes = ['-I' + str(driver / sub) for sub in ('host/shim', 'sh4/include', 'include', 'format/include', '.')]
        with tempfile.TemporaryDirectory() as temp:
            binary = Path(temp) / name
            cc = shlex.split(os.environ.get('CC', 'cc'))
            subprocess.run([*cc, '-O2', '-std=gnu17', '-DNONMATCHING', '-DAICAFLOW_REPORT', *REGION_CPP,
                            '-UREGION', '-DREGION=' + region, '-I.', '-Iengine/tests/host', *includes,
                            '-idirafter', 'sdk/include', '-ffunction-sections', '-fdata-sections',
                            '-Wl,-dead_strip' if sys.platform == 'darwin' else '-Wl,--gc-sections',
                            f'tests/aicaflow/{name}.c', '-o', binary], cwd=ROOT, check=True)
            subprocess.run([binary], check=True, timeout=10)

    def test_streams(self):
        for region in ('REGION_JAPAN', 'REGION_US', 'REGION_EUROPE'):
            self.fixture('stream', region)

    def test_driver(self):
        self.fixture('driver')

    def test_effects(self):
        self.fixture('effects')
