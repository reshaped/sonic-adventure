"""The Dreamcast's model walk, engine/dc/sa1/model.c, as make dc links it in src/draw/model.c's object, run in
tests/sh4.py where make dc's link is present. The host also checks the header left by a rejected model.

The alpha a translucent meshset gives its points: set_point_alpha takes model.src's, whose constant material's alpha
times 255 keeps its low byte, so that an alpha below 0 or past 1 wraps. set_point_alpha_unlit, model.h's Ninja forms,
takes njDrawModel's, which holds the alpha between 0 and 1 first, as sdk/ninja/njModel.c's pack_argb_body does, and
gives a NaN alpha 0, as its FTRC of a NaN does."""

import os
import shlex
import struct
import subprocess
import tempfile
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


# A host texture name indexes records here. Names 1 and 3 share an ID but carry different texture words.
HEADER = r'''
#include <assert.h>
#include "sdk/ninja/njkamui.h"

static NJS_TEXMEMLIST records[5];
static NJS_TEXNAME names[5];
static NJS_TEXLIST list = {names, 5};
static NJS_TEXLIST *sa1_live_texlist = &list;
static struct nj_parameterkm sa1_live_header;
static Uint32 sa1_live_texture;
static Bool constant_attr;
static Uint32 attr_and, attr_or;

#define TEXTURE_RECORD(index) (&records[index])
#define OUT_OF_LINE static
#include "engine/sa1/rules.h"
#include "walk.h"

static NJS_MATERIAL materials[5];
static NJS_MESHSET meshes[7];
static NJS_MODEL model = {.meshsets = meshes, .mats = materials, .nbMat = 5};

static void compare(Uint32 incoming)
{
    /* Seed the words independently of the ID. If B followed by A never reloads A, the stale words survive. */
    struct nj_parameterkm seed = {0xbaadbeef, 0x87654321, 0x54321abc, 0xcafebabe};
    struct nj_parameterkm expected;
    Uint32 current;

    sa1_live_header = seed;
    sa1_live_texture = incoming;
    for (int i = 0; i < model.nbMeshset; i++) {
        NJS_MATERIAL *material = &materials[meshes[i].type_matId & MATERIAL_ID];
        Uint32 drawn = drawn_flags(material);
        set_header(material, drawn, drawn_mode(drawn));
    }
    expected = sa1_live_header;
    current = sa1_live_texture;
    sa1_live_header = seed;
    sa1_live_texture = incoming;
    set_meshes_header(&model);
    assert(sa1_live_texture == current);
    assert(sa1_live_header.GLOBALPARAMBUFFER == expected.GLOBALPARAMBUFFER);
    assert(sa1_live_header.ISPPARAMBUFFER == expected.ISPPARAMBUFFER);
    assert(sa1_live_header.TSPPARAMBUFFER == expected.TSPPARAMBUFFER);
    assert(sa1_live_header.TexturePARAMBUFFER == expected.TexturePARAMBUFFER);
}

int main(void)
{
    const Uint32 texture = NJD_FLAG_USE_TEXTURE;
    const Uint32 flags[] = {0, texture, texture | NJD_FLAG_USE_ALPHA, texture | NJD_FLAG_IGNORE_LIGHT,
                            NJD_FLAG_USE_ALPHA | TSP_FILTER};
    int sequences = 1;

    for (int i = 0; i < 5; i++) {
        names[i].texaddr = i;
        records[i].globalIndex = i == 3 ? 1 : i;
        records[i].tspparambuffer = 0xffffffc0U | i;
        records[i].texparambuffer = 0xabcdef00U | i;
        materials[i].attr_texId = 0xc0000000U | i;
        materials[i].attrflags = flags[i];
    }
    for (int length = 0; length <= 7; length++, sequences *= 5) {
        model.nbMeshset = length;
        for (int sequence = 0; sequence < sequences; sequence++) {
            int rest = sequence;
            for (int i = 0; i < length; i++, rest /= 5) {
                meshes[i].type_matId = NJD_MESHSET_TRIMESH | (rest % 5);
            }
            for (int policy = 0; policy < 3; policy++) {
                constant_attr = policy != 0;
                attr_and = policy == 1 ? ~texture : ~0U;
                attr_or = policy == 2 ? texture : 0;
                for (int id = 0; id < 3; id++) {
                    compare(id);
                }
            }
        }
    }
    return 0;
}
'''


class Rejected(unittest.TestCase):
    def test_rejected_meshsets_leave_the_same_words_as_drawing_each_in_turn(self):
        # Pull just the two C functions out of the walk. The point and strip loops around them use SH-4 asm.
        walk = (ROOT / 'engine/dc/sa1/model.c').read_text()
        with tempfile.TemporaryDirectory() as directory:
            work = Path(directory)
            with (work / 'walk.h').open('w') as header:
                for signature in ('static inline Uint32 drawn_flags(', 'OUT_OF_LINE void set_meshes_header('):
                    start = walk.index(signature)
                    header.write(walk[start:walk.index('\n}', start) + 2] + '\n')
            (work / 'compare.c').write_text(HEADER)
            cc = shlex.split(os.environ.get('CC', 'cc'))
            subprocess.run([*cc, '-std=c17', '-O2', '-UNDEBUG', '-DNONMATCHING', '-I.', '-idirafter', 'sdk/include',
                            work / 'compare.c', '-o', work / 'compare'], check=True, cwd=ROOT)
            subprocess.run([work / 'compare'], check=True)


if __name__ == '__main__':
    unittest.main()
