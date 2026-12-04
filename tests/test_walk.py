"""The Dreamcast's model walk, engine/dc/sa1/model.c, as make dc links it in src/draw/model.c's object, run in
tests/sh4.py's reading of the SH-4. A run skips where make dc's link is missing.

The alpha a translucent meshset gives its points: set_point_alpha takes model.src's, whose constant material's alpha
times 255 keeps its low byte, so that an alpha below 0 or past 1 wraps. set_point_alpha_unlit, model.h's Ninja forms,
takes njDrawModel's, which holds the alpha between 0 and 1 first, as sdk/ninja/njModel.c's pack_argb_body does, and
gives a NaN alpha 0, as its FTRC of a NaN does."""

import struct
import unittest
from pathlib import Path

import sh4
import test_ld

ROOT = Path(__file__).resolve().parents[1]
LINKED = ROOT / 'build/dc/link/1st_read/final.elf'
STACK = 0x8CF10000
# where the runs put the points' colors and the material, each on 32
COLORS, MATERIAL = 0x8C800000, 0x8C801000
# the walk's alpha_mode for Ninja's constant material, and ninja.h's flags
ALPHA_CONSTANT = 1
IGNORE_LIGHT, USE_ALPHA = 0x02000000, 0x00100000
# the color set_point_alpha gives an unlit point, less its alpha, and the one the runs give set_point_alpha_unlit
UNLIT_WHITE, UNLIT = 0x00FFFFFF, 0x00123456
POINTS = 3


def bits(value):
    return struct.unpack('<I', struct.pack('<f', value))[0]


def linked():
    """make dc's link, or a skip where it is missing."""
    test_ld.toolchain(('bin/sh-elf-objdump',))
    if not LINKED.is_file():
        raise unittest.SkipTest(f'{LINKED.relative_to(ROOT)} is missing, which make dc provides')
    return sh4.Image.linked(test_ld.TOOLCHAIN / 'bin/sh-elf-objdump', LINKED)


class Alpha(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        cls.image = linked()

    def alphas(self, function, alpha, flags, *unlit):
        """The base colors function leaves POINTS points, where Ninja's constant material holds alpha under its
        constant material mode, for a material of flags whose own alpha is 0x40. The points start black with alpha
        0x10, and share no alpha."""
        symbols = self.image.symbols
        run = sh4.Machine(self.image)
        run.r[15] = STACK
        run.put(symbols['alpha_mode'], [ALPHA_CONSTANT])
        run.put(symbols['_nj_constant_material_'], [bits(alpha), 0, 0, 0])
        run.put(MATERIAL, [0x40000000, 0, 0, 0, flags])
        run.put(COLORS, [0x10000000, 0] * POINTS)
        run.put(STACK, [0xFFFFFFFF, *unlit])
        run.call(symbols[function], COLORS, POINTS, MATERIAL, flags)
        return run.words(COLORS, 2 * POINTS)[::2]

    def test_the_ninja_forms_hold_the_constant_alpha_between_0_and_1_as_njdrawmodel_does(self):
        for alpha, byte in ((0.5, 0x7F), (-0.5, 0x00), (1.25, 0xFF), (2.0, 0xFF), (float('nan'), 0x00)):
            with self.subTest(alpha=alpha):
                self.assertEqual(self.alphas('set_point_alpha_unlit', alpha, USE_ALPHA | IGNORE_LIGHT, UNLIT),
                                 [byte << 24 | UNLIT] * POINTS)
                self.assertEqual(self.alphas('set_point_alpha_unlit', alpha, USE_ALPHA, UNLIT),
                                 [byte << 24] * POINTS)

    def test_model_src_s_draws_keep_the_low_byte_of_the_constant_alpha_times_255(self):
        for alpha, byte in ((0.5, 0x7F), (-0.5, 0x81), (1.25, 0x3E), (2.0, 0xFE)):
            with self.subTest(alpha=alpha):
                self.assertEqual(self.alphas('set_point_alpha', alpha, USE_ALPHA | IGNORE_LIGHT),
                                 [byte << 24 | UNLIT_WHITE] * POINTS)
                self.assertEqual(self.alphas('set_point_alpha', alpha, USE_ALPHA), [byte << 24] * POINTS)


if __name__ == '__main__':
    unittest.main()
