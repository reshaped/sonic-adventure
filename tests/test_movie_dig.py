"""The chances of a dig a movie list takes away, src/progress/movie.c, under a game of the test's own."""
import shutil
import subprocess
import tempfile
import unittest
from pathlib import Path

from support import REGION_CPP

# engine/engine.mk's flags for build/engine/tests/movie_dig, less -g and the dependency file it writes
FLAGS = ['-std=gnu17', '-Wall', '-Wextra', '-Werror', '-DNONMATCHING', *REGION_CPP, '-include', 'engine/native/prelude.h',
         '-Iengine/include', '-Isrc', '-Imodules', '-I.', '-idirafter', 'sdk/include']


class MovieDig(unittest.TestCase):
    @unittest.skipUnless(shutil.which('clang'), 'the test compiles with clang, as the native slice does')
    def test_list_7_takes_the_rings_but_for_knuckles_and_big(self):
        root = Path(__file__).resolve().parents[1]
        with tempfile.TemporaryDirectory() as directory:
            binary = Path(directory) / 'movie_dig'
            subprocess.run(['clang', *FLAGS, 'engine/tests/movie_dig.c', '-o', binary], cwd=root, check=True)
            subprocess.run([binary], check=True)
