"""The animal's barrier in a split frame's two pictures, src/animal/animal.c, under a game of the test's own."""
import shutil
import subprocess
import tempfile
import unittest
from pathlib import Path

from support import REGION_CPP

# engine/engine.mk's flags for build/engine/tests/animal, less -g and the dependency file it writes
FLAGS = ['-std=gnu17', '-Wall', '-Wextra', '-Werror', '-Wno-pointer-to-int-cast', '-Wno-unused-variable',
         '-Wno-unused-parameter', '-DNONMATCHING', *REGION_CPP, '-include', 'engine/native/prelude.h',
         '-Iengine/include', '-Isrc', '-I.', '-idirafter', 'sdk/include']


class Animal(unittest.TestCase):
    @unittest.skipUnless(shutil.which('clang'), 'the test compiles with clang, as the native slice does')
    def test_barrier(self):
        root = Path(__file__).resolve().parents[1]
        with tempfile.TemporaryDirectory() as directory:
            binary = Path(directory) / 'animal'
            subprocess.run(['clang', *FLAGS, 'engine/tests/animal.c', '-o', binary, '-lm'], cwd=root, check=True)
            subprocess.run([binary], check=True)
