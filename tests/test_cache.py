import re
import tempfile
import unittest
from pathlib import Path

import elf
import sh4
import test_ld
from support import tree

ROOT = Path(__file__).resolve().parents[1]
# the bytes that take each set of the SH-4's operand cache once, the bytes of one of its lines, its set count and
# _nj_parameterkm_'s byte size on the SH-4
SIZE, LINE, SETS, HEADER = 0x4000, 32, 512, 36
# 32-byte-aligned _nj_vertex_buf_ starts, including Japan's texture_buffer (0x8c72f1e0), and lead-line sets
BUFFERS = (0x8C300000, 0x8C300020, 0x8C300060, 0x8C302000, 0x8C303FE0, 0x8C72F1E0)
LEADS = (0, 1, 2, 127, 511)
# _nj_parameterkm_ starts and the (PAST_HEADER, SCRATCH_LEAD) sets they give: Japan's linked 0x8c64c000 (sets 0..1),
# 0x8c64c01c (exact end of set 1), 0x8c64c01e (sets 0..2), 0x8c64c024 (mid-line in set 1, sets 1..2), wrap-arounds
# across set 511 (509..510, 510..511, 511..0), the OC_SETS / 4 threshold (sets 125..126 -> past 127, sets 126..127 ->
# past 128 -> fallback 511) and placements in or bordering the palette half (sets 254..255, 256..257, 508..509)
HEADERS = (
    (0x8C64C000, 2, 2),
    (0x8C64C01C, 2, 2),
    (0x8C64C01E, 3, 3),
    (0x8C64C024, 3, 3),
    (0x8C64FFA0, 511, 511),
    (0x8C64FFC0, 0, 0),
    (0x8C64FFE0, 1, 1),
    (0x8C64C000 + 125 * LINE, 127, 127),
    (0x8C64C000 + 126 * LINE, 128, 511),
    (0x8C64C000 + 254 * LINE, 256, 511),
    (0x8C64E000, 258, 511),
    (0x8C64FF80, 510, 511),
)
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
    def test_the_draws_scratch_starts_past_a_low_header_or_on_set_0_disjoint_from_the_palettes_sets(self):
        # model.c's LEAD_LINE, PAST_HEADER and SCRATCH_LEAD, as GCC reads them with live.h's cache numbers and
        # njkamui.h's struct nj_parameterkm: the lead line lies under 16 KB into an OC_LINE-aligned buffer on set lead,
        # and the scratch starts on the next line, past _nj_parameterkm_ while PAST_HEADER stays under OC_SETS / 4 and
        # on set 0 (after lead set 511) otherwise, never in palettes 0 to 3's sets 256 to 511
        test_ld.toolchain(('bin/sh-elf-gcc',))
        cache = re.findall(r'(?m)^#define OC_(?:LINE|SETS|SIZE) .*$', (ROOT / 'engine/dc/sa1/live.h').read_text())
        header_decl = re.findall(r'(?ms)^struct nj_parameterkm \{.*?\};', (ROOT / 'sdk/ninja/njkamui.h').read_text())
        model = (ROOT / 'src/draw/model.c').read_text()
        macros = re.findall(r'(?m)^#define (?:LEAD_LINE|PAST_HEADER|SCRATCH_LEAD)\([^\n\\]*(?:\\\n[^\n\\]*)*$', model)
        self.assertEqual((len(cache), len(header_decl), len(macros)), (3, 1, 3))
        asserts = [
            'typedef __UINT32_TYPE__ Uint32;',
            *header_decl,
            f'_Static_assert(sizeof(struct nj_parameterkm) == {HEADER} && _Alignof(struct nj_parameterkm) == 4, '
            '"nj_parameterkm layout");',
        ]
        for buffer in BUFFERS:
            for lead in LEADS:
                wanted = (lead * LINE - buffer) % SIZE
                lead_off = f'LEAD_LINE({buffer:#x}U, {lead}U)'
                lead_at = f'({buffer:#x}U + {lead_off})'
                scratch = f'({lead_at} + OC_LINE)'
                asserts.extend((
                    f'_Static_assert({lead_off} == {wanted:#x}U, "offset for {buffer:#x} lead {lead}");',
                    f'_Static_assert({lead_off} < OC_SIZE && {lead_off} + OC_LINE <= OC_SIZE, '
                    f'"bounds for {buffer:#x} lead {lead}");',
                    f'_Static_assert((({lead_at} & (OC_SIZE - 1)) / OC_LINE) == {lead}U, '
                    f'"lead set for {buffer:#x} lead {lead}");',
                    f'_Static_assert((({scratch} & (OC_SIZE - 1)) / OC_LINE) == {(lead + 1) % SETS}U, '
                    f'"scratch set for {buffer:#x} lead {lead}");',
                ))
        for header, past, lead in HEADERS:
            end = f'({header:#x}U + sizeof(struct nj_parameterkm))'
            scratch_set = (lead + 1) % SETS
            asserts.extend((
                f'_Static_assert(PAST_HEADER({end}) == {past}U, "past header at {header:#x}");',
                f'_Static_assert(SCRATCH_LEAD({end}) == {lead}U, "scratch lead at {header:#x}");',
                f'_Static_assert(((SCRATCH_LEAD({end}) + 1) % OC_SETS) == {scratch_set}U && '
                f'((SCRATCH_LEAD({end}) + 1) % OC_SETS) <= OC_SETS / 4, '
                f'"scratch avoids palette sets at {header:#x}");',
            ))
            for buffer in (0x8C300000, 0x8C72F1E0):
                scratch = f'({buffer:#x}U + LEAD_LINE({buffer:#x}U, SCRATCH_LEAD({end})) + OC_LINE)'
                asserts.append(f'_Static_assert((({scratch} & (OC_SIZE - 1)) / OC_LINE) == {scratch_set}U, '
                               f'"placed scratch at {buffer:#x} for header {header:#x}");')
        probed('\n'.join([*cache, *macros, *asserts, '']))
        self.assertIn('Uint32 lead = SCRATCH_LEAD(&_nj_parameterkm_ + 1);', model)
        self.assertIn('void *scratch = (void *)(buffer + LEAD_LINE(buffer, lead) + OC_LINE);', model)
        # and draw_model_init hands the Dreamcast walk that scratch
        self.assertIn('sa1_live_screen(port_draw_aspect, scratch);', model)

    def test_draw_model_init_hands_a_host_null_with_no_dreamcast_scratch(self):
        # model.c under -DNONMATCHING -UDREAMCAST, without tools/sh4zam: the host side parses cleanly with no OC_*
        # macros from engine/sa1/live.h, and draw_model_init passes NULL to sa1_live_screen without reading
        # _nj_vertex_buf_ or _nj_parameterkm_ or narrowing a pointer to Uint32
        test_ld.toolchain(('bin/sh-elf-gcc',))
        flags = ('-ml', '-m4-single-only', '-std=gnu17', '-ffreestanding', '-DNONMATCHING', '-UDREAMCAST',
                 '-DSA_DC_ENGINE=((sa_engine *)0)', '-Iengine', '-Iengine/include', '-Iengine/sa1', '-Isrc',
                 '-Isdk/include', '-I.')
        with tempfile.TemporaryDirectory() as out:
            preprocessed = Path(out, 'model.i')
            test_ld.run('bin/sh-elf-gcc', *flags, '-Wall', '-Werror', '-fsyntax-only', 'src/draw/model.c', root=ROOT)
            test_ld.run('bin/sh-elf-gcc', *flags, '-E', '-P', '-o', str(preprocessed), 'src/draw/model.c', root=ROOT)
            text = preprocessed.read_text()
        bodies = re.findall(r'(?ms)^void draw_model_init\(void\)\n\{.*?\n\}', text)
        self.assertEqual(len(bodies), 1)
        body = bodies[0]
        self.assertIn('sa1_live_screen(port_draw_aspect, ((void *)0));', body)
        for forbidden in ('_nj_vertex_buf_', '_nj_parameterkm_', 'Uint32'):
            self.assertNotIn(forbidden, body)
        self.assertEqual([line.strip() for line in body.splitlines() if line.strip()], [
            'void draw_model_init(void)',
            '{',
            'sa1_live_screen(port_draw_aspect, ((void *)0));',
            'sa1_live_palette = draw_colors.words;',
            '}',
        ])

    def test_draw_model_init_places_the_walk_s_scratch_in_compiled_sh4_code(self):
        # model.c's compiled _draw_model_init, linked against _nj_parameterkm_ across HEADERS and run in tests/sh4.py:
        # view.scratch lands on set (lead + 1) % 512, at most DRAW_SCRATCH_START bytes into _nj_vertex_buf_, and
        # sa1_live_palette points at draw_colors
        test_ld.toolchain(('bin/sh-elf-gcc', 'bin/sh-elf-as', 'bin/sh-elf-ld', 'bin/sh-elf-objdump'))
        if not (ROOT / 'tools/sh4zam/fetched.txt').is_file():
            self.skipTest('tools/sh4zam lacks the fetch make dc makes')
        with tempfile.TemporaryDirectory() as out:
            obj = Path(out, 'model.o')
            test_ld.run('bin/sh-elf-gcc', *test_ld.flags(target='build/dc/src/draw/model.o'), '-Isdk/include', '-Isrc',
                        '-I.', '-c', '-o', str(obj), 'src/draw/model.c', root=ROOT)
            globals_at = 0x8C800000
            defsyms = [
                f'--defsym=__nj_vertex_buf_={globals_at:#x}',
                f'--defsym=__nj_near_clip_={globals_at + 4:#x}',
                f'--defsym=_port_draw_aspect={globals_at + 8:#x}',
                f'--defsym=__nj_scr_aspect_y_={globals_at + 12:#x}',
                f'--defsym=__nj_screen_={globals_at + 16:#x}',
            ]
            found = []
            for header, _, lead in HEADERS:
                linked = Path(out, f'init_{header:x}.elf')
                test_ld.run('bin/sh-elf-ld', '-EL', '--gc-sections', '-e', '_draw_model_init', '-Ttext=0x8c010000',
                            '-Tdata=0x8c600000', f'--defsym=__nj_parameterkm_={header:#x}', *defsyms, str(obj),
                            '-o', str(linked), root=ROOT)
                image = sh4.Image.linked(test_ld.TOOLCHAIN / 'bin/sh-elf-objdump', linked)
                for buffer in BUFFERS:
                    run = sh4.Machine(image)
                    run.r[15] = 0x8CF10000
                    run.fpscr = sh4.GAME
                    run.put(globals_at, [buffer, 0x3F800000, 0x3F400000, 0x3F800000,
                                         0x43960000, 0x44200000, 0x43F00000, 0x43A00000, 0x43700000])
                    run.call(image.symbols['draw_model_init'])
                    scratch, = run.words(image.symbols['view'], 1)
                    palette, = run.words(image.symbols['sa1_live_palette'], 1)
                    self.assertTrue(LINE <= scratch - buffer <= SIZE)
                    wanted = buffer + ((lead * LINE - buffer) % SIZE) + LINE
                    if (scratch, palette) != (wanted, image.symbols['draw_colors']):
                        found.append(f'header {header:#x} buffer {buffer:#x}: got ({scratch:#x}, {palette:#x}), '
                                     f'wanted ({wanted:#x}, {image.symbols["draw_colors"]:#x})')
            self.assertEqual(found, [])

    def test_the_palettes_take_a_section_on_the_bytes_that_take_each_set_of_the_operand_cache_once(self):
        # model.c's GCC object, compiled under the GCCFLAGS make dc gives it: draw_colors lies at OC_SIZE / 2 inside
        # 16 KB-aligned .bss.sa1_live_colors (after bake_entries), so palettes 0 to 3 and unlit_offsets take sets 256
        # to 511, disjoint from the primary draw kernels' literal pools (sets 5 to 254) and from scratch up to set 255
        test_ld.toolchain(('bin/sh-elf-gcc', 'bin/sh-elf-as'))
        if not (ROOT / 'tools/sh4zam/fetched.txt').is_file():
            self.skipTest('tools/sh4zam lacks the fetch make dc makes')
        with tempfile.TemporaryDirectory() as out:
            test_ld.run('bin/sh-elf-gcc', *test_ld.flags(target='build/dc/src/draw/model.o'), '-Isdk/include', '-Isrc',
                        '-I.', '-c', '-o', f'{out}/model.o', 'src/draw/model.c', root=ROOT)
            found = elf.read(Path(out, 'model.o').read_bytes(), 'model.o')
        colors = next(symbol for symbol in found.symbols if symbol.name == '_draw_colors')
        section = found.sections[colors.section]
        self.assertEqual((section.name, section.align, colors.value % SIZE), ('.bss.sa1_live_colors', SIZE, SIZE // 2))


class Heap(unittest.TestCase):
    def test_the_heap_s_arena_starts_on_the_bytes_that_take_each_set_of_the_operand_cache_once(self):
        # task.c's GCC object, compiled under the GCCFLAGS make dc gives it: the arena takes a section of its own
        # that lies on 16 KB, so the link starts the heap on set 0 whatever .bss it lays ahead. ninja.h takes
        # SH4ZAM's headers
        test_ld.toolchain(('bin/sh-elf-gcc', 'bin/sh-elf-as'))
        if not (ROOT / 'tools/sh4zam/fetched.txt').is_file():
            self.skipTest('tools/sh4zam lacks the fetch make dc makes')
        with tempfile.TemporaryDirectory() as out:
            test_ld.run('bin/sh-elf-gcc', *test_ld.flags(target='build/dc/src/system/task.o'), '-Isdk/include', '-Isrc',
                        '-c', '-o', f'{out}/task.o', 'src/system/task.c', root=ROOT)
            found = elf.read(Path(out, 'task.o').read_bytes(), 'task.o')
        arena = next(symbol for symbol in found.symbols if symbol.name == '_heap_arena')
        section = found.sections[arena.section]
        self.assertEqual((section.name, section.align, arena.value % SIZE), ('.bss.heap_arena', SIZE, 0))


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
