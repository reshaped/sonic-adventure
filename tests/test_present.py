"""The split frame's two pictures, src/system/present.c, under a game of the test's own."""
import re
import shutil
import subprocess
import tempfile
import unittest
from pathlib import Path

from support import REGION_CPP

# engine/engine.mk's flags for build/engine/tests/present, less -g and the dependency file it writes, and less
# build/stub/src, where make stub-bodies writes the zero bodies of src/draw/fade.c's tables: the test writes them,
# as that rule does, in a directory of its own
FLAGS = ['-std=gnu17', '-Wall', '-Wextra', '-Werror', '-Wno-pointer-to-int-cast', '-Wno-int-to-pointer-cast',
         '-Wno-missing-field-initializers', '-Wno-unused-variable', '-DNONMATCHING', *REGION_CPP,
         '-include', 'engine/native/prelude.h', '-Iengine/include', '-Isrc', '-I.', '-idirafter', 'sdk/include']


class Present(unittest.TestCase):
    @unittest.skipUnless(shutil.which('clang'), 'the test compiles with clang, as the native slice does')
    def test_pictures(self):
        root = Path(__file__).resolve().parents[1]
        with tempfile.TemporaryDirectory() as directory:
            stub = Path(directory) / 'stub'
            fade = (root / 'src/draw/fade.c').read_text()
            for body in re.findall(r'^#include "(.*\.inc)"$', fade, re.MULTILINE):
                (stub / body).parent.mkdir(parents=True, exist_ok=True)
                (stub / body).write_text('0\n')
            binary = Path(directory) / 'present'
            subprocess.run(['clang', *FLAGS, f'-I{stub}', 'engine/tests/present.c', '-o', binary], cwd=root,
                           check=True)
            subprocess.run([binary], check=True)
