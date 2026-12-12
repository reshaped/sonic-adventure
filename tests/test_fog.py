"""Ninja's fog cutoff on SH-4 at each table depth and its adjacent floats."""
import unittest

import sh4
import test_ld
from support import REGION_CPP, ROOT, tree
from test_sh4 import STACK, bits
from test_zam import fetched

TABLE = 0x8ce00000
DENSITY, ENTRIES = 0xa05f80b8, 0xa05f8200


class Generator(sh4.Machine):
    divisions = 0

    def do_fdiv(self, *operands):
        self.divisions += 1
        super().do_fdiv(*operands)


class Fog(unittest.TestCase):
    def test_last_entry_beyond_the_near_plane(self):
        test_ld.toolchain(('bin/sh-elf-gcc', 'bin/sh-elf-objdump'))
        fetched(self)
        with tree({'errno.c': 'volatile int _errno;\n'}) as root:
            path = root / 'fog.elf'
            test_ld.run('bin/sh-elf-gcc', *test_ld.flags(), *REGION_CPP, '-Isdk/include', '-I.', '-Os',
                        '-ffunction-sections', '-fdata-sections', '-nostdlib',
                        '-Wl,--gc-sections,-e,_njGenerateFogTable3,-u,_njSetFogTable', '-o', str(path),
                        'sdk/ninja/njGenerateFogTable3.c', 'sdk/ninja/njSetFogTable.c', 'sdk/ninja/kmglobal_kamui_lib.c',
                        'sdk/ninja/kmimem_kamui_lib.c', 'sdk/runtime/frexp.c', str(root / 'errno.c'), '-lgcc', root=ROOT)
            image = sh4.Image.linked(test_ld.TOOLCHAIN / 'bin/sh-elf-objdump', path)
            # Windy Valley sets the far plane at 1200. One entry falls exactly on its near plane at 10.
            far = bits(1200)
            depths = [sh4.fdiv(far, bits((1 << row) * step / 16)) for row in range(8) for step in range(16, 32)]
            limit = bits(1200 / 256)
            for edge in [*depths, limit]:
                for near in (edge - 1, edge, edge + 1):
                    with self.subTest(edge=hex(edge), near=hex(near)):
                        run = Generator(image)
                        run.r[15] = STACK
                        run.front[4:6] = [near | sh4.SIGN, far | sh4.SIGN]
                        run.call(image.symbols['njGenerateFogTable3'], TABLE)
                        # Seven probes and the depth where the ramp reaches zero.
                        self.assertLessEqual(run.divisions, 8)
                        fog = run.words(TABLE, 128)
                        # At or inside the limit Ninja uses the full reciprocal table. In the ramp a tie is zero.
                        self.assertEqual([word != 0 for word in fog], [near <= limit or z > near for z in depths])
                        # All 128 entries can be nonzero on either side of the limit. Only the full table
                        # ends at 1/248, above 1/256.
                        self.assertEqual(fog[-1] > bits(1 / 256), near <= limit)
                        self.assertEqual(run.load(DENSITY, 4), 0x960a)
                        run.call(image.symbols['njSetFogTable'], TABLE)
                        packed = [sh4.ftrc(sh4.fmul(word, bits(255))) for word in fog]
                        self.assertEqual(run.words(ENTRIES, 128),
                                         [a << 8 | b for a, b in zip(packed, packed[1:] + packed[-1:])])
