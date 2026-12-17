"""A failed vertex allocation must stop display setup before it can draw."""
import os
import shlex
import subprocess
import sys
import unittest

from support import REGION_CPP, ROOT, tree


class VertexBuffer(unittest.TestCase):
    def test_no_buffer_at_boot_or_movie_return(self):
        files = {'ninja/njSystem/_nj_version.inc': '0', 'ninja/njSystem/text.inc': '#define TEXT_1 ""'}
        with tree(files) as root:
            cc = shlex.split(os.environ.get('CC', 'cc'))
            for region in ('REGION_JAPAN', 'REGION_US', 'REGION_EUROPE'):
                with self.subTest(region=region):
                    program = root / 'vertex'
                    subprocess.run([*cc, '-std=gnu17', '-O2', '-DNONMATCHING', *REGION_CPP, '-UNDEBUG',
                                    '-UREGION', '-DREGION=' + region, '-I' + str(root), '-Isdk', '-Isrc',
                                    '-Iengine/tests/host', '-DIMASK_ALL=15',
                                    '-idirafter', 'sdk/include', '-ffunction-sections', '-fdata-sections',
                                    '-Wno-pointer-to-int-cast', '-Wno-int-to-pointer-cast',
                                    '-Wl,-dead_strip' if sys.platform == 'darwin' else '-Wl,--gc-sections',
                                    'tests/vertex_buffer.c', 'sdk/ninja/njSystem.c', '-o', program],
                                   cwd=ROOT, check=True)
                    subprocess.run([program], check=True, timeout=5)
