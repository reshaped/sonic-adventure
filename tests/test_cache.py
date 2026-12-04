import re
import tempfile
import unittest
from pathlib import Path

import elf
import sh4
import test_ld
from support import tree

ROOT = Path(__file__).resolve().parents[1]
# the bytes that take each set of the SH-4's operand cache once, and the bytes of one of its lines
SIZE, LINE = 0x4000, 32
# batch.h's lighting kernel, called as shade_points calls it, with the light at light and a palette of 256 entries. it
# leaves the normals and colors past the pairs at stepped
LIGHTS = '''\
#include "engine/dc/batch.h"

float light[3];
const void *stepped[2];

void light_pairs(const float *normals, uint32_t *colors, int pairs, const uint32_t *palette)
{
    zam_vec4_dot_palette_pairs(shz_vec4_init(light[0], light[1], light[2], 0.0F), &normals, &colors, pairs,
                               palette, palette + 1, 256);
    stepped[0] = normals;
    stepped[1] = colors;
}
'''
# where the runs put the normals, the colors and the palette, each on 32
NORMALS, COLORS, PALETTE = 0x8C800000, 0x8C801000, 0x8C802000


class Prefetching(sh4.Machine):
    """A Machine that keeps the address of each PREF it runs."""

    def __init__(self, image):
        super().__init__(image)
        self.prefetched = []

    def do_pref(self, target):
        self.prefetched.append(self.r[self.number(target)])
        return super().do_pref(target)


def probed(text):
    """Compile the C text with the toolchain's GCC, for its static assertions alone. A message from GCC fails it."""
    with tempfile.TemporaryDirectory() as root:
        Path(root, 'probe.c').write_text(text)
        test_ld.run('bin/sh-elf-gcc', '-ml', '-m4-single-only', '-std=gnu17', '-Wall', '-Werror', '-fsyntax-only',
                    'probe.c', root=root)


class Scratch(unittest.TestCase):
    def test_the_draws_scratch_follows_a_line_on_its_code_s_set_and_starts_past_the_palettes_sets(self):
        # model.c's SCRATCH_LINE, as GCC reads it with live.h's numbers for the cache, for a buffer on each of four
        # lines and code on each of nine: the line it gives lies under 16 KB into the buffer, on the code's set where
        # that is one of sets 256 to 510, on set 256 where it is one of the palettes' 256, and on set 510 where it
        # is the cache's last. draw_model_init starts the scratch on the next line, which so takes one of sets 257 to
        # 511, and none of the palettes', from the sweep's first whole line
        test_ld.toolchain(('bin/sh-elf-gcc',))
        cache = re.findall(r'(?m)^#define OC_(?:LINE|SETS|SIZE) .*$', (ROOT / 'engine/dc/sa1/live.h').read_text())
        model = (ROOT / 'src/draw/model.c').read_text()
        macros = re.findall(r'(?m)^#define SCRATCH_(?:SET|LINE)\(.*\\\n(?:.*\\\n)*.*$', model)
        self.assertEqual((len(cache), len(macros)), (3, 2))
        asserts = []
        for buffer in (0x8C300000, 0x8C300020, 0x8C302000, 0x8C303FE0):
            for line in (0, 1, 127, 255, 256, 310, 509, 510, 511):
                code = 0x8C010000 + line * LINE
                followed = min(max(line, SIZE // LINE // 2), SIZE // LINE - 2)
                wanted = (followed * LINE - buffer) % SIZE
                asserts.append(f'_Static_assert(SCRATCH_LINE({buffer:#x}U, {code:#x}U) == {wanted:#x}, '
                               f'"a buffer at {buffer:#x} and code on line {line}");')
                # the scratch, as draw_model_init starts it, and its set
                scratch = f'({buffer:#x}U + SCRATCH_LINE({buffer:#x}U, {code:#x}U) + OC_LINE)'
                asserts.append(f'_Static_assert(({scratch} & (OC_SIZE - 1)) / OC_LINE == {followed + 1}, '
                               f'"the scratch of a buffer at {buffer:#x} and code on line {line}");')
        probed('\n'.join([*cache, *macros, *asserts, '']))
        self.assertRegex(model, r'Uint32 sweep = \(\(Uint32\)polygon_sweep \+ OC_LINE - 1\) & ~\(OC_LINE - 1\);')
        self.assertIn('void *scratch = (void *)(buffer + SCRATCH_LINE(buffer, sweep) + OC_LINE);', model)
        # and draw_model_init hands the walk that scratch
        self.assertIn('sa1_live_screen(port_draw_aspect, scratch);', model)

    def test_the_palettes_take_a_section_on_the_bytes_that_take_each_set_of_the_operand_cache_once(self):
        # model.c's GCC object, compiled under the GCCFLAGS make dc gives it: draw_colors takes a section of its own
        # that lies on 16 KB, so palettes 0 to 3 take sets 0 to 255, which the scratch stays off
        test_ld.toolchain(('bin/sh-elf-gcc', 'bin/sh-elf-as'))
        if not (ROOT / 'tools/sh4zam/fetched.txt').is_file():
            self.skipTest('tools/sh4zam lacks the fetch make dc makes')
        with tempfile.TemporaryDirectory() as out:
            test_ld.run('bin/sh-elf-gcc', *test_ld.flags(target='build/dc/src/draw/model.o'), '-Isdk/include', '-Isrc',
                        '-I.', '-c', '-o', f'{out}/model.o', 'src/draw/model.c', root=ROOT)
            found = elf.read(Path(out, 'model.o').read_bytes(), 'model.o')
        colors = next(symbol for symbol in found.symbols if symbol.name == '_draw_colors')
        section = found.sections[colors.section]
        self.assertEqual((section.name, section.align, colors.value % SIZE), ('.bss.draw_colors', SIZE, 0))


class Heap(unittest.TestCase):
    def test_the_heap_s_arena_starts_on_the_bytes_that_take_each_set_of_the_operand_cache_once(self):
        # task.c's GCC object, compiled under GCCFLAGS as make dc compiles it: the arena opens its .bss, which lies on
        # 16 KB, so the link starts the heap on set 0 whatever .bss it lays ahead. ninja.h takes SH4ZAM's headers
        test_ld.toolchain(('bin/sh-elf-gcc', 'bin/sh-elf-as'))
        if not (ROOT / 'tools/sh4zam/fetched.txt').is_file():
            self.skipTest('tools/sh4zam lacks the fetch make dc makes')
        with tempfile.TemporaryDirectory() as out:
            test_ld.run('bin/sh-elf-gcc', *test_ld.flags(), '-Isdk/include', '-Isrc', '-c', '-o', f'{out}/task.o',
                        'src/system/task.c', root=ROOT)
            found = elf.read(Path(out, 'task.o').read_bytes(), 'task.o')
        arena = next(symbol for symbol in found.symbols if symbol.name == '_heap_arena')
        section = found.sections[arena.section]
        self.assertEqual((section.name, section.align, arena.value % SIZE), ('.bss', SIZE, 0))


class Prefetch(unittest.TestCase):
    def test_the_lighting_kernel_prefs_no_line_past_two_lines_ahead_of_the_normals_it_reads(self):
        # batch.h's zam_vec4_dot_palette_pairs, compiled under GCCFLAGS as make dc compiles it and run in tests/sh4.py,
        # for one to four pairs of normals starting at each word of a line: each PREF lies on a line from the first
        # normal's to the line ZAM_PREFETCH_AHEAD bytes past the last byte of the normals, as batch.h asks its callers
        # to keep DMA from. a single pair is begun twice, and its second PREF too
        test_ld.toolchain(('bin/sh-elf-gcc', 'bin/sh-elf-objdump'))
        if not (ROOT / 'tools/sh4zam/fetched.txt').is_file():
            self.skipTest('tools/sh4zam lacks the fetch make dc makes')
        with tree({'lights.c': LIGHTS}) as root:
            test_ld.run('bin/sh-elf-gcc', *test_ld.flags(), '-Isdk/include', '-I.', '-nostdlib',
                        '-Wl,-e,_light_pairs', '-o', str(root / 'lights.elf'), str(root / 'lights.c'), root=ROOT)
            image = sh4.Image.linked(test_ld.TOOLCHAIN / 'bin/sh-elf-objdump', root / 'lights.elf')
            found = []
            for pairs in range(1, 5):
                for offset in range(0, LINE, 4):
                    normals = NORMALS + offset
                    run = Prefetching(image)
                    run.r[15] = 0x8CF10000
                    run.fpscr = sh4.GAME
                    run.put(image.symbols['light'], [0x3F800000, 0, 0])
                    run.put(normals, [0x3F000000, 0, 0] * 2 * pairs)
                    run.put(PALETTE, list(range(512)))
                    run.call(image.symbols['light_pairs'], normals, COLORS, pairs, PALETTE)
                    # a dot of 0.5 picks entry 191, whose colors are words 382 and 383. the kernel steps the
                    # normals and colors past the pairs, where shade_points' odd point takes its own
                    if run.words(COLORS, 4 * pairs) != [382, 383] * 2 * pairs:
                        found.append(f'{pairs} pairs at {normals:#x}: colors {run.words(COLORS, 4 * pairs)}')
                    stepped = run.words(image.symbols['stepped'], 2)
                    if stepped != [normals + 24 * pairs, COLORS + 16 * pairs]:
                        found.append(f'{pairs} pairs at {normals:#x}: steps to {[hex(at) for at in stepped]}')
                    last = (normals + 24 * pairs - 1 + 64) & -LINE
                    stray = [hex(at) for at in run.prefetched if not normals & -LINE <= at & -LINE <= last]
                    if stray:
                        found.append(f'{pairs} pairs at {normals:#x}: PREFs at {stray}, past {last + LINE - 1:#x}')
        self.assertEqual(found, [])


if __name__ == '__main__':
    unittest.main()
