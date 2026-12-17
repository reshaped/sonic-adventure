"""Check the segment the search keeps, its projected point and the distance that path_sample takes back."""
import os
import shlex
import struct
import subprocess
import sys
import unittest

import sh4
import test_ld
from support import REGION_CPP, ROOT, tree
from test_zam import fetched


def word(x):
    return struct.unpack('<I', struct.pack('<f', x))[0]


class Paths(unittest.TestCase):
    def test_native_search_and_sample(self):
        files = {f'path/steps/path_draw_{name}.inc': '' for name in ('lines', 'colors')}
        files.update({f'player/player/{name}.inc': '' for name in ('idle_voices', 'idle_voice_lists')})
        with tree(files) as directory:
            program = directory / 'paths'
            cc = shlex.split(os.environ.get('CC', 'cc'))
            flags = [*cc, '-std=gnu17', '-O2', '-DNONMATCHING', *REGION_CPP, '-UNDEBUG',
                     '-Isrc', '-Imodules', '-I' + str(directory), '-idirafter', 'sdk/include',
                     '-ffunction-sections', '-fdata-sections',
                     '-Wl,-dead_strip' if sys.platform == 'darwin' else '-Wl,--gc-sections']
            build = subprocess.run([*flags, 'tests/path/nearest.c', 'src/path/path.c', 'src/path/steps.c',
                                    'modules/stg06/path.c', 'src/player/player.c', '-lm', '-o', program],
                                   cwd=ROOT, stdout=subprocess.PIPE, stderr=subprocess.STDOUT, text=True)
            self.assertEqual(build.returncode, 0, build.stdout[-2000:])
            subprocess.run([program], check=True)

    def test_sh4_search(self):
        test_ld.toolchain(('bin/sh-elf-gcc', 'bin/sh-elf-objdump'))
        fetched(self)
        with tree({}) as root:
            path = root / 'path.elf'
            for level in ('-Os', '-O2'):
                test_ld.run('bin/sh-elf-gcc', *test_ld.flags(), *REGION_CPP, '-Isdk/include', '-Isrc', '-I.', level,
                            '-ffunction-sections', '-fdata-sections', '-nostdlib', '-Wl,--gc-sections,-e,_path_find_nearest',
                            '-o', str(path), 'src/path/path.c', root=ROOT)
                image = sh4.Image.linked(test_ld.TOOLCHAIN / 'bin/sh-elf-objdump', path)
                # An empty path must leave both outputs untouched, even with -ffast-math.
                self.search(image, [], (0, 0, 0), float('inf'), (-1, -1, -1), -1)
                # At 2^-12 the first square is one float above 1. Its root still rounds to 1.
                for d in (0, 2 ** -12, 2 ** -11):
                    first = d < 2 ** -11
                    points = [(1, d, d, 1), (1, d, d, 2), (0, 0, 0, 1)]
                    self.search(image, points, (0, 0, 0), 1, (d, d, 1) if first else (0, 0, 1), 0 if first else 2)
                # A repeated point advances the travel coordinate by one. A loop also tests the closing edge.
                self.search(image, [(0, 0, 0, 0), (8, 0, 0, 0), (0, 8, 0, 0)], (4, 1, 0), 1, (4, 0, 0), 5)
                self.search(image, [(8, 0, 0, 0), (11, 8, 0, 0), (8, 0, 8, 0)], (-1, 4, 0), 1, (0, 4, 0), 23, True)

    def search(self, image, points, query, distance, nearest, along, loop=False):
        run = sh4.Machine(image)
        run.r[15] = 0x8000
        path, base, pos, result, travel = 0x20000, 0x20100, 0x20200, 0x20300, 0x20400
        run.put(path, [len(points) << 16 | int(loop), word(sum(p[0] for p in points)), base, 0])
        for i, point in enumerate(points):
            run.put(base + 20 * i, [0, *map(word, point)])
        run.put(pos, map(word, query))
        run.put(result, [word(-1)] * 3)
        run.put(travel, [word(-1)])
        run.call(image.symbols['path_find_nearest'], path, pos, result, travel)
        self.assertEqual(run.banks[0][0], word(distance))
        self.assertEqual([run.load(result + 4 * i, 4) for i in range(3)], list(map(word, nearest)))
        self.assertEqual(run.load(travel, 4), word(along))
