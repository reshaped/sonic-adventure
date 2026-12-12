"""Check inclusive player turns against the integer angle that the game uses on SH-4."""
import math
import re
import struct
import unittest

import sh4
import test_ld
from support import REGION_CPP, ROOT, tree
from test_zam import fetched


PROBE = """
#include "player/cone.h"

int faces(NJS_VECTOR *a, NJS_VECTOR *b) { return player_faces(a, b); }
int ring(NJS_VECTOR *a, NJS_VECTOR *b) { return ring_in_cone(a, b); }
"""


def word(value):
    return struct.unpack('<I', struct.pack('<f', value))[0]


class Cones(unittest.TestCase):
    def test_last_angle_unit(self):
        test_ld.toolchain(('bin/sh-elf-gcc', 'bin/sh-elf-objdump'))
        fetched(self)
        # The link drops the font tables along with the rest of the text renderer.
        includes = re.findall(r'#include "(.+\.inc)"', (ROOT / 'src/system/util.c').read_text())
        with tree({'cone.c': PROBE, **dict.fromkeys(includes, '')}) as root:
            path = root / 'cone.elf'
            # Europe moved vector_angle to helpers.c and calls the runtime acosf.
            for region, sources in (('JAPAN', ['src/system/util.c']),
                                    ('EUROPE', ['src/system/helpers.c', 'sdk/runtime/acosf.c'])):
                for level in ('-Os', '-O2'):
                    with self.subTest(region=region, level=level):
                        test_ld.run('bin/sh-elf-gcc', *test_ld.flags(), *REGION_CPP, '-UREGION',
                                    '-DREGION=REGION_' + region, '-Isdk/include', '-Isrc', '-I.', '-I' + str(root),
                                    level, '-ffunction-sections', '-fdata-sections', '-nostdlib',
                                    '-Wl,--gc-sections,-e,_faces,-u,_ring', '-o', str(path), str(root / 'cone.c'),
                                    *sources, root=ROOT)
                        image = sh4.Image.linked(test_ld.TOOLCHAIN / 'bin/sh-elf-objdump', path)
                        self.check_turn(image, 'faces', 0x2c00, 0.471360)
                        self.check_turn(image, 'ring', 0x3000, 0.382650)

    def check_turn(self, image, name, limit, inside):
        run = sh4.Machine(image)
        run.r[15] = 0x8000
        a, b = 0x20000, 0x20100
        run.put(a, [word(1), 0, 0])

        def check(dot):
            run.put(b, [word(dot), word(math.sqrt(1 - dot * dot)), 0])
            angle = run.call(image.symbols['vector_angle'], a, b, 0)
            self.assertEqual(run.call(image.symbols[name], a, b), int(angle <= limit), (name, dot, angle))
            return angle

        # The cosine of limit rejects these two directions. Both truncate to limit.
        self.assertEqual(check(inside), limit)
        edge = math.cos((limit + 1) * math.tau / 65536)
        for step in range(-512, 513, 8):
            check(edge + step * 2 ** -25)
        for i in range(-32, 33):
            check(i / 32)
