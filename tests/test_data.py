import re
import struct
import unittest
from decimal import Context, Decimal, Inexact, localcontext
from pathlib import Path
from unittest import mock

import data
from cdata import EmitError, Items, Writer, quote, spell
from items import KINDS, MDATA, Declared, Image, Item, Laid, Memory, ReadError, f32, window
from layout import LayoutError, Record, Types
from offsets import Offsets, read
from support import LOADER_SECTIONS, MODULE, tree
from test_layout import offsets
from test_shc_listing import assembled_listing, directive, label
from tool import publish

BASE = 0x0C000000
ROOT = Path(__file__).resolve().parents[1]
# the sdk's scalar types, Ninja's types and ninja.h, which Types reads to lay
# out a body's type
SDK = [(ROOT / 'sdk/include' / name).read_text() for name in ('sg_xpt.h', 'njtypes.h', 'ninja.h')]
# the game's headers that type a land and a stage's path
GAME = [(ROOT / 'src' / name).read_text() for name in ('collision/world.h', 'path/path.h')]


def words(*values):
    return struct.pack(f'<{len(values)}I', *values)


def image(payload):
    # the emitter's input: payload at BASE, no code, and main RAM's window
    # for an address
    return Memory('TEST.BIN', payload, BASE, (), (window(BASE),))


def writer(memory, items=(), names=None, constant=False):
    # a Writer of items, each a range of its own, that need start no name
    return Writer(Items(memory, items, [(item.start, item.end) for item in items], {}), names or {}, constant)


class Floats(unittest.TestCase):
    def test_unsupported_floats_raise_emit_errors_naming_them(self):
        # infinities, nans, subnormals and FLT_MAX, which only a decimal above
        # it spells in 9 digits
        for word in (0x7F800000, 0xFF800000, 0x7FC00000, 0x00000001, 0x807FFFFF, 0x7F7FFFFF, 0xFF7FFFFF):
            self.assertIsNone(spell(word))
            with self.assertRaisesRegex(EmitError, f'^TEST.BIN: 0x0c000010: 0x{word:08x} is no float'):
                writer(image(bytes(16) + words(word))).float(BASE + 0x10)

    def test_signed_zero_and_exact_bits(self):
        self.assertEqual(spell(0x00000000), '0.0F')
        self.assertEqual(spell(0x80000000), '-0.0F')
        self.assertEqual(spell(0x3F800000), '1.0F')
        self.assertEqual(spell(0xC0000000), '-2.0F')
        # R32 truncates a float literal toward zero, so each decimal from the
        # word's value up to the next word's reads back as the word
        for word in (0x00800000, 0x3DCCCCCD, 0x3EAAAAAB, 0x4479C000, 0x7F7FFFFE):
            text = spell(word)
            self.assertTrue(Decimal(f32(word)) <= Decimal(text[:-1]) < Decimal(f32(word + 1)), text)
            self.assertEqual(spell(word | 0x80000000), '-' + text)

    def test_a_callers_decimal_context_changes_no_literal(self):
        # a precision too small for the literal's 8 digits, and a trap on a rounding
        for context in (Context(prec=4), Context(traps=[Inexact])):
            with self.subTest(context=context), localcontext(context):
                self.assertEqual(spell(0x3F800001), '1.0000002F')

    def test_writers_name_where_an_unsupported_float_lies(self):
        # a model whose radius is infinite
        model = image(bytes(36) + words(0x7F800000))
        with self.assertRaisesRegex(EmitError, '0x0c000024: 0x7f800000'):
            writer(model, [Item(BASE, BASE + 40, 'model')]).source('a model')


class Truncation(unittest.TestCase):
    def test_an_item_past_the_image_fails_rather_than_coming_up_short(self):
        short = image(words(1, 2, 3, 4))
        for kind in ('words', 'bytes', 'points'):
            with self.subTest(kind=kind), self.assertRaisesRegex(
                    EmitError, '^TEST.BIN: 0x0c000000: 24 bytes to 0x0c000018 lie outside the image$'):
                writer(short, [Item(BASE, BASE + 24, kind)]).source('short')

    def test_an_item_short_of_an_element_fails_before_a_read(self):
        # a word of each kind of record, and two floats of a point, in an image
        # whose bytes run on past them: no read takes the bytes past the item
        held = image(words(*range(16)))
        for item, size, ctype in ((Item(BASE, BASE + 4, 'object'), 52, 'NJS_OBJECT'),
                                  (Item(BASE, BASE + 4, 'motion'), 12, 'NJS_MOTION'),
                                  (Item(BASE, BASE + 4, 'texanim'), 20, 'NJS_TEXANIM'),
                                  (Item(BASE, BASE + 4, 'mdata', 1), 8, 'NJS_MDATA1'),
                                  (Item(BASE, BASE + 8, 'points'), 12, 'NJS_POINT3')):
            with self.subTest(kind=item.kind), self.assertRaisesRegex(
                    EmitError, f'^TEST.BIN: 0x0c000000: dat_0c000000 is {item.end - item.start} bytes, no whole number '
                               f'of {size}-byte {ctype}$'):
                writer(held, [item])

    def test_an_item_in_the_image_is_whole(self):
        whole = image(words(1, 2, 3, 4, 5, 6))
        self.assertIn('0x00000001, 0x00000002, 0x00000003, 0x00000004, 0x00000005, 0x00000006',
                      writer(whole, [Item(BASE, BASE + 24, 'words')]).source('whole').text)


class Handoff(unittest.TestCase):
    def test_a_range_takes_its_items_and_the_fill_that_aligns_one(self):
        # a byte, then three bytes of fill before a word; and a target past the image, as bss holds one
        items = [Item(BASE, BASE + 1, 'bytes'), Item(BASE + 4, BASE + 8, 'words'),
                 Declared(BASE + 0x100, BASE + 0x108, 'Uint32', True, 4)]
        found = Items(image(b'\x07' + bytes(3) + words(9)), items, [(BASE, BASE + 8), (BASE + 0x100, BASE + 0x108)],
                      {BASE + 4: 'word'})
        self.assertEqual(found.items, items)

    def test_an_item_set_that_doesnt_hold_its_ranges_fails_naming_where(self):
        # bytes that no item holds and no alignment pads, or that aren't all the fill, or that end a range; an item
        # past its ranges, one off its alignment, two that overlap, an item past the image that isn't a target, a
        # name inside an item and one that starts none, and an element of no bytes
        held = image(words(1, 7, 2, 0))
        empty = Record(False, (), 0, 1, ())
        for payload, items, ranges, names, problem in (
                (held, [Item(BASE, BASE + 4, 'words'), Item(BASE + 8, BASE + 12, 'words')], [(BASE, BASE + 12)], {},
                 '0x0c000004: 4 bytes before dat_0c000008 that no definition holds, and that are no fill aligning it'),
                (image(b'\x07\x05\x00\x00' + words(9)),
                 [Item(BASE, BASE + 1, 'bytes'), Item(BASE + 4, BASE + 8, 'words')], [(BASE, BASE + 8)], {},
                 '0x0c000001: 3 bytes before dat_0c000004 that no definition holds'),
                (held, [Item(BASE, BASE + 4, 'words')], [(BASE, BASE + 8)], {},
                 '0x0c000004: 4 bytes to 0x0c000008 that no definition holds'),
                (held, [Item(BASE, BASE + 8, 'words')], [(BASE, BASE + 4)], {},
                 '0x0c000000: dat_0c000000, to 0x0c000008, lies outside the ranges'),
                (held, [Item(BASE + 2, BASE + 6, 'words')], [(BASE, BASE + 8)], {},
                 "0x0c000002: dat_0c000002 starts off Uint32's alignment, 4"),
                (held, [Item(BASE, BASE + 8, 'words'), Item(BASE + 4, BASE + 8, 'words')], [(BASE, BASE + 8)], {},
                 '0x0c000004: dat_0c000004 starts before dat_0c000000 ends, at 0x0c000008'),
                (held, [Item(BASE + 16, BASE + 20, 'words')], [(BASE + 16, BASE + 20)], {},
                 '0x0c000010: 4 bytes to 0x0c000014 lie outside the image'),
                (held, [Item(BASE, BASE + 8, 'words')], [(BASE, BASE + 8)], {BASE + 2: 'half'},
                 '0x0c000002: half falls inside Uint32 0x0c000000'),
                (held, [Item(BASE, BASE + 4, 'words')], [(BASE, BASE + 4)], {BASE + 8: 'gone'},
                 '0x0c000008: gone starts no definition'),
                (held, [Laid(BASE, BASE + 4, empty, 'struct empty', False, ())], [(BASE, BASE + 4)], {},
                 '0x0c000000: dat_0c000000 is 4 bytes, no whole number of 0-byte struct empty')):
            with self.subTest(problem=problem), self.assertRaisesRegex(EmitError, f'^TEST.BIN: {re.escape(problem)}'):
                Items(payload, items, ranges, names)


class Pointers(unittest.TestCase):
    def test_a_pointer_into_padding_names_where_it_lies(self):
        # a word, a word no definition holds, a pointer to it, and a word
        padded = image(words(1, 0, BASE + 4, 2))
        items = [Item(BASE, BASE + 4, 'words'), Item(BASE + 8, BASE + 12, 'pointers'),
                 Item(BASE + 12, BASE + 16, 'words')]
        with self.assertRaisesRegex(EmitError, '^TEST.BIN: 0x0c000008: a pointer to 0x0c000004, in the padding '
                                               'between definitions$'):
            writer(padded, items).source('padded')

    def test_a_pointer_into_const_data_casts_its_const_away(self):
        # pointers to their own start and second word, and to a float after them, in D and then in C
        payload = words(BASE, BASE + 4, BASE + 12, 0x3F800000)
        items = [Item(BASE, BASE + 12, 'pointers'), Item(BASE + 12, BASE + 16, 'floats')]
        for constant, definition in ((False, 'void *p[] = {\n    p, &p[1], q,\n};'),
                                     (True, 'void *const p[] = {\n    (void *)p, (void *)&p[1], (void *)q,\n};')):
            with self.subTest(constant=constant):
                self.assertIn(definition, writer(image(payload), items, {BASE: 'p', BASE + 12: 'q'}, constant)
                              .source('pointers').text)

    def test_the_source_gives_each_name_from_outside_with_its_address(self):
        # a pointer to a name past the items, and one to an address no name has
        emitted = writer(image(words(BASE + 0x80, BASE + 0x90)), [Item(BASE, BASE + 8, 'pointers')],
                         {BASE + 0x80: 'later'}).source('outside')
        self.assertIn('extern char dat_0c000090[];\nextern char later[];\n', emitted.text)
        self.assertEqual(emitted.outside, {'later': BASE + 0x80, 'dat_0c000090': BASE + 0x90})


# a loader_read_stage_files that reads mod for STAGE_ONE, two for STAGE_TWO
# and three for STAGE_THREE, which src/stage/stage.h numbers 1 to 3
LOADS = {'src/stage/stage.h': '#define STAGE_ONE 1\n#define STAGE_TWO 2\n#define STAGE_THREE 3\n',
         'src/system/loader.c': ('void loader_read_stage_files(void)\n{\n    switch (stage) {\n'
                                 '    case STAGE_ONE:\n        loader_read_prs("mod.PRS", MODULE_AREA);\n'
                                 '        return;\n    case STAGE_TWO:\n        loader_read_prs("two.PRS", MODULE_AREA);\n'
                                 '        return;\n    case STAGE_THREE:\n'
                                 '        loader_read_prs("three.PRS", MODULE_AREA);\n        return;\n    }\n}\n')}
# MODULE's mod and 1ST_READ.BIN; two and three, which load at mod's
# addresses; and 1ST_READ.BIN's path_lists. Its rows give act 0 of STAGE_ONE
# and of STAGE_TWO the paths at 0x0c900000, and act 0 of STAGE_THREE those
# at 0x0c900010. The end row follows them, and the word past it holds
# 0x0c900000. mod and two each define an a_init at 0x0c900000, which
# 1ST_READ.BIN imports from both, two's as two__a_init
KEYED = {**MODULE, **LOADS,
         'config/jp/1st_read/symbols.txt': MODULE['config/jp/1st_read/symbols.txt'] + '0x8c010000  path_lists\n',
         'config/jp/two/splits.txt': 'D  0x0c900000  0x0c900100\n', 'config/jp/two/symbols.txt': '0x0c900000  a_init\n',
         'config/jp/three/splits.txt': 'D  0x0c900000  0x0c900100\n', 'config/jp/three/symbols.txt': '',
         'config/jp/1st_read/imports.txt': 'a_init  mod\ntwo__a_init  two  a_init\n',
         '1ST_READ.BIN': words(0x100, 0x0C900000, 0x200, 0x0C900000, 0x300, 0x0C900010, 0xFFFF, 0, 0x0C900000)}


class Imports(unittest.TestCase):
    def test_the_generated_data_names_a_word_by_the_first_import_at_its_address(self):
        # KEYED's path_lists, moved into a gen/ range of D. Each word that
        # holds 0x0c900000 is a_init, the first import symbols() gives there,
        # whatever stage its row gives the paths to. The .syms lists no
        # import, as it lists only the names the C makes up. three's row's
        # 0x0c900010, which no import holds, stays a number
        files = {**KEYED,
                 'config/jp/1st_read/symbols.txt': MODULE['config/jp/1st_read/symbols.txt'] + '0x8c1755e0  path_lists\n',
                 'config/jp/1st_read/splits.txt': (MODULE['config/jp/1st_read/splits.txt']
                                                + 'gen/1st_read/d_8c1755e0.c  D  0x8c1755e0  0x8c175604\n'),
                 'config/jp/1st_read/data.txt': '0x8c1755e0  mixed[9]\n',
                 '1ST_READ.BIN': bytes(0x8C1755E0 - data.FIRST_BASE) + KEYED['1ST_READ.BIN']}
        out = Path('build/gen/1st_read/d_8c1755e0.c')
        with tree(files):
            data.generate('1ST_READ.BIN', 'gen/1st_read/d_8c1755e0.c', str(out))
            self.assertIn('(void *)0x00000100, a_init, (void *)0x00000200, a_init,\n'
                          '    (void *)0x00000300, (void *)0x0c900010, (void *)0x0000ffff, 0,\n    a_init,\n',
                          out.read_text())
            self.assertEqual(out.with_suffix('.syms').read_text(), '')

    def test_only_1st_read_bin_takes_a_word_at_an_imports_address_for_one(self):
        # 1ST_READ.BIN imports LOADER.BIN's loader_entry at 0x8ce000a0,
        # outside 1ST_READ.BIN's window. The import still makes 1ST_READ.BIN's
        # word that holds the address loader_entry. mod imports nothing, and
        # the address lies outside its windows, so its own word stays a number
        files = {**KEYED, 'config/jp/loader/splits.txt': ''.join(f'{row}\n' for row in LOADER_SECTIONS),
                 'config/jp/loader/symbols.txt': '0x8ce000a0  loader_entry\n',
                 'config/jp/1st_read/imports.txt': KEYED['config/jp/1st_read/imports.txt'] + 'loader_entry  loader\n',
                 '1ST_READ.BIN': words(0x8CE000A0), 'MOD.BIN': words(0x8CE000A0)}
        for name, path, value in (('1st_read', '1ST_READ.BIN', 'loader_entry'),
                                  ('mod', 'MOD.BIN', '(void *)0x8ce000a0')):
            with self.subTest(name=name), tree(files):
                config = data.Config(name)
                image = config.image(path)
                text = writer(image, [Item(image.base, image.base + 4, 'pointers')], config.names).source(name).text
                self.assertIn(f'[] = {{\n    {value},\n}};', text)


# each type a body takes from declarations, as a source defines it: the type,
# the definitions it needs past ninja.h, one record's bytes, and its
# initializer. 0.1F and 1.2F are SHC's bits, rounded toward zero.
LAID = [
    ('NJS_SPRITE', '', struct.pack('<3f2Ii2I', 1, -2, 0.5, 0x3DCCCCCC, 0x3DCCCCCC, 0x4000, 0, 0),
     '{ { 1.0F, -2.0F, 0.5F }, 0.1F, 0.1F, 16384, 0, 0 }'),
    ('NJS_POINT2', '', struct.pack('<2f', 320, -0.5), '{ 320.0F, -0.5F }'),
    ('NJS_POINT2COL', '', struct.pack('<4I', 0, 0, 0, 4), '{ 0, 0, 0, 0x00000004 }'),
    ('NJS_POINT3COL', '', struct.pack('<4I', 0, 0, 0, 2), '{ 0, 0, 0, 0x00000002 }'),
    ('NJS_TEX', '', struct.pack('<2h', 765, -510), '{ 765, -510 }'),
    ('NJS_BGRA', '', bytes([0xff, 0, 0x80, 0x40]), '{ 0xff, 0x00, 0x80, 0x40 }'),
    ('NJS_FOG_TABLE', '', struct.pack('<128f', *[1] * 127, 0.5), '{ ' + '1.0F, ' * 127 + '0.5F }'),
    ('int', '', struct.pack('<i', -3), '-3'),
    ('Angle', '', struct.pack('<i', 0x4000), '16384'),
    ('struct back_color', 'struct back_color { Uint32 col1; Uint32 col2; Uint32 col3; };',
     struct.pack('<3I', 0xff000000, 0xff808080, 0), '{ 0xff000000, 0xff808080, 0x00000000 }'),
    ('struct beam_texture', 'struct beam_texture { Uint32 texture; Uint32 color[2]; NJS_POINT2 uv[4]; };',
     struct.pack('<3I8f', 5, 0xffffffff, 0x00ffffff, 0, 1, 1, 1, 0, 0.25, 1, 0.25),
     '{ 0x00000005, { 0xffffffff, 0x00ffffff }, { { 0.0F, 1.0F }, { 1.0F, 1.0F }, { 0.0F, 0.25F }, '
     '{ 1.0F, 0.25F } } }'),
    ('struct cycle_entry', 'struct cycle_entry { NJS_OBJECT *object; Uint8 count; Uint8 materials[3]; Uint8 first; '
     'Uint8 unk_09; Sint16 delay; };', struct.pack('<I6Bh', 0, 2, 0, 1, 0, 30, 0, 8),
     '{ 0, 0x02, { 0x00, 0x01, 0x00 }, 0x1e, 0x00, 8 }'),
    ('struct cycle_kind', 'struct cycle_kind { NJS_MATERIAL *material; const Sint16 *textures; Sint16 count; '
     'Sint16 frames; };', struct.pack('<2I2h', 0, 0, 4, 6), '{ 0, 0, 4, 6 }'),
    ('struct frog_key', 'struct frog_key { Sint8 frames; Sint8 shape; };', struct.pack('<2b', 20, -1), '{ 20, -1 }'),
    ('struct lamps_kind', '#define LAMPS 4\nstruct lamp_row;\nstruct lamps_kind { const struct lamp_row *rows; '
     'Sint16 count; const Uint16 (*textures)[LAMPS]; const Uint8 *patterns; Sint16 pattern_count; Sint16 frames; };',
     struct.pack('<Ih2x2I2h', 0, 3, 0, 0, 71, 10), '{ 0, 3, 0, 0, 71, 10 }'),
    ('struct land_anim', 'struct land_anim_part;\nstruct land_anim { struct land_anim_part *parts; Uint8 count; '
     'Uint8 frames; Uint16 first; Uint16 rest; Uint16 delay; };', struct.pack('<I2B3H', 0, 3, 8, 40, 41, 4),
     '{ 0, 0x03, 0x08, 0x0028, 0x0029, 0x0004 }'),
    ('struct light_spec', 'struct light_spec { Sint32 type; Float specular, diffuse, ambient; NJS_ARGB color; '
     'NJS_POINT3 pos; NJS_VECTOR direction; Float near, far; Angle inner, outer; };',
     struct.pack('<i15f2i', 1, 0, 0, 0.25, 1, 0.5, 1, 0.75, 0, 0, 0, 0, -1, 0, 1, 65535, 1820, 5461),
     '{ 1, 0.0F, 0.0F, 0.25F, { 1.0F, 0.5F, 1.0F, 0.75F }, { 0.0F, 0.0F, 0.0F }, { 0.0F, -1.0F, 0.0F }, 1.0F, '
     '65535.0F, 1820, 5461 }'),
    ('struct lockon_strip', 'struct lockon_strip { NJS_POINT3 *points; NJS_COLOR *colors; Sint16 *indices; '
     'Sint16 count; NJS_POINT3COL lines; };', struct.pack('<3Ih2x4I', 0, 0, 0, 12, 0, 0, 0, 0),
     '{ 0, 0, 0, 12, { 0, 0, 0, 0x00000000 } }'),
    ('struct marker', 'struct marker { NJS_POINT3 *points; int count; Uint32 color; };',
     struct.pack('<IiI', 0, 2, 0xffff0000), '{ 0, 2, 0xffff0000 }'),
    ('struct menu_scale', 'struct menu_scale { Float x, y; };', struct.pack('<2f', 0.5, 1.25), '{ 0.5F, 1.25F }'),
    ('struct night_light', 'struct night_light { NJS_OBJECT *object; Uint32 texture; };', struct.pack('<2I', 0, 12),
     '{ 0, 0x0000000c }'),
    ('struct njb_action', 'struct njb_action { Uint32 object; Uint32 motion; };',
     struct.pack('<2I', 0x0c92e400, 0x0c92f000), '{ 0x0c92e400, 0x0c92f000 }'),
    ('struct ruin_water_part', 'struct ruin_water_part { NJS_OBJECT *object; Uint8 count; Uint8 materials[3]; '
     'Uint8 first; Sint16 delay; };', struct.pack('<I5Bxh', 0, 1, 2, 0, 0, 9, 6),
     '{ 0, 0x01, { 0x02, 0x00, 0x00 }, 0x09, 6 }'),
    ('struct signboard_kind', 'struct signboard_kind { const Sint16 *textures; Sint16 count; Sint16 delay; };',
     struct.pack('<I2h', 0, 3, 30), '{ 0, 3, 30 }'),
    ('struct sprite_frame', 'struct sprite_frame { Sint16 texture; Uint8 flags; Uint8 unk_03; Uint32 index; '
     'Float width; Float height; Float center_x; Float center_y; Float age; NJS_ARGB color; };',
     struct.pack('<h2BI2I7f', -2, 6, 0, 0xffffffff, 0x3F999999, 0x3F999999, 0, 0, 4, 1, 1, 0.5, 0.5),
     '{ -2, 0x06, 0x00, 0xffffffff, 1.2F, 1.2F, 0.0F, 0.0F, 4.0F, { 1.0F, 1.0F, 0.5F, 0.5F } }'),
    ('struct sprite_look', 'struct sprite_look { Float sx, sy; Angle ang; NJS_TEXLIST *tlist; NJS_TEXANIM *tanim; };',
     struct.pack('<2fi2I', 0.5, 0.5, -0x8000, 0, 0), '{ 0.5F, 0.5F, -32768, 0, 0 }'),
    ('struct stream_kind', 'struct stream_kind { NJS_OBJECT *object; Sint16 step; };', struct.pack('<Ih2x', 0, -6),
     '{ 0, -6 }'),
    ('struct texture_anim', 'struct texture_swap;\nstruct texture_anim { int period; int count; '
     'struct texture_swap *rows; Sint8 *frames; Sint8 frame; };', struct.pack('<2i2Ib3x', 4, 7, 0, 0, 0),
     '{ 4, 7, 0, 0, 0 }'),
    ('struct texture_cycle', 'struct texture_cycle { NJS_OBJECT *object; Uint8 delay; Uint8 count; '
     'Uint8 materials[2]; Uint16 first; Uint16 frames; Uint16 timer; Uint16 frame; };',
     struct.pack('<I4B4H', 0, 6, 2, 0, 1, 100, 4, 0, 0),
     '{ 0, 0x06, 0x02, { 0x00, 0x01 }, 0x0064, 0x0004, 0x0000, 0x0000 }'),
    ('struct texture_frame', 'struct texture_frame { Uint32 texture; Uint32 index; };', struct.pack('<2I', 17, 0),
     '{ 0x00000011, 0x00000000 }'),
    ('struct texture_swap', 'struct texture_swap { NJS_MATERIAL *material; Uint32 texture; Uint32 own; };',
     struct.pack('<3I', 0, 57, 0), '{ 0, 0x00000039, 0x00000000 }'),
    ('struct time_texture', 'struct time_texture { NJS_OBJECT *object; int material; Uint32 textures[3]; };',
     struct.pack('<Ii3I', 0, 1, 10, 11, 12), '{ 0, 1, { 0x0000000a, 0x0000000b, 0x0000000c } }'),
    ('struct uv_scroll', 'struct uv_scroll { NJS_MODEL *model; int count; Bool backward; };',
     struct.pack('<I2i', 0, 24, 1), '{ 0, 24, 1 }'),
    ('struct uv_scroll', 'struct uv_group;\nstruct uv_scroll { struct uv_group *groups; Sint16 count; Sint16 flags; '
     'Sint16 speed; Sint16 delay; Sint16 timer; Sint16 phase; };', struct.pack('<I6h', 0, 2, 1, -4, 3, 0, 0),
     '{ 0, 2, 1, -4, 3, 0, 0 }'),
    ('struct uv_scroll', 'struct uv_scroll { NJS_MESHSET *meshset; Sint16 count; Sint16 step_u; Sint16 step_v; '
     'Sint16 unk_0a; NJS_TEX *uvs; };', struct.pack('<I4hI', 0, 20, 0, 64, 0, 0), '{ 0, 20, 0, 64, 0, 0 }'),
    ('struct uv_shift', 'struct uv_shift { NJS_MESHSET *meshset; Sint16 count; Sint16 shift_u; Sint16 shift_v; '
     'Sint16 users; NJS_TEX *shifted; NJS_TEX *own; };', struct.pack('<I4h2I', 0, 36, 128, 0, 0, 0, 0),
     '{ 0, 36, 128, 0, 0, 0, 0 }'),
    ('struct vmu_frame', 'struct vmu_frame { const Uint8 *bitmap; Uint32 updates; };', struct.pack('<2I', 0, 2),
     '{ 0, 0x00000002 }'),
]


class Layouts(unittest.TestCase):
    def test_each_type_a_body_takes_from_its_declarations(self):
        for ctype, definitions, record, initializer in LAID:
            with self.subTest(ctype=ctype, definitions=definitions):
                layout = Types([*SDK, definitions]).layout(ctype)
                self.assertEqual(layout.size, len(record))
                self.assertEqual(writer(image(record)).initializer(layout, BASE), initializer)

    def test_a_union_is_its_first_member(self):
        layout = Types(SDK).layout('NJS_COLOR')
        self.assertEqual(writer(image(words(0x80ff0000))).initializer(layout, BASE), '0x80ff0000')

    def test_a_pad_byte_that_isnt_zero_fails(self):
        # a struct's padding, and a union's bytes past its first member
        for definitions, ctype, record, where in (('struct a { NJS_OBJECT *object; Sint16 step; };', 'struct a',
                                                   struct.pack('<Ihbb', 0, -6, 0, 1), '0x0c000007'),
                                                  ('union u { Uint16 h; Uint32 w; };', 'union u',
                                                   bytes([0, 0, 0, 1]), '0x0c000003')):
            layout = Types([*SDK, definitions]).layout(ctype)
            with self.subTest(ctype=ctype), self.assertRaisesRegex(
                    EmitError, f'{where}: a pad byte of 0x01, which no initializer writes'):
                writer(image(record)).initializer(layout, BASE)


class Structures(unittest.TestCase):
    def test_the_table_lays_out_each_kinds_type_as_types_does(self):
        # each kind's type and each mdata's: its size and alignment, and where
        # the table names members, the offset of each of the type's, in
        # order. A union's are one member's own, as a color's u and v are
        found = Types([*SDK, *GAME])
        layouts = {kind.ctype: kind.layout for kind in KINDS.values()}
        layouts.update({f'NJS_MDATA{factors}': layout for factors, layout in MDATA.items()})
        for ctype, layout in layouts.items():
            with self.subTest(ctype=ctype):
                laid = found.layout(ctype)
                self.assertEqual((layout.size, layout.alignment), (laid.size, laid.alignment))
                named = [offset for name, offset in vars(layout).items() if name not in ('size', 'alignment')]
                if not named:
                    continue
                if laid.union:
                    records = [field for _, field, _ in laid.fields if isinstance(field, Record)]
                    self.assertIn(named, [[at for _, at in offsets(record)] for record in records])
                else:
                    self.assertEqual(named, [at for _, at in offsets(laid)])


class Reads(unittest.TestCase):
    def test_a_negative_size_is_rejected(self):
        with self.assertRaisesRegex(ReadError, 'negative'):
            Image('TEST.BIN', bytes(16), BASE).inside(BASE + 8, -4)

    def test_a_read_outside_the_image_is_rejected(self):
        # past its end, and before its start, which a slice would take from the end
        loaded = Image('TEST.BIN', words(1, 2), BASE)
        for address in (BASE + 6, BASE - 4):
            with self.subTest(address=hex(address)), self.assertRaisesRegex(
                    ReadError, f"^TEST.BIN: 0x{address:08x}: can't be a Uint32, whose 4 bytes lie outside the image$"):
                loaded.u32(address)

    def test_inside_is_the_image_and_no_more(self):
        loaded = Image('TEST.BIN', bytes(16), BASE)
        self.assertTrue(loaded.inside(BASE, 16))
        self.assertTrue(loaded.inside(BASE + 16, 0))
        self.assertFalse(loaded.inside(BASE, 17))
        self.assertFalse(loaded.inside(BASE - 1, 1))

def bits(value):
    return struct.unpack('<I', struct.pack('<f', value))[0]


def land(**fields):
    """An act's land and what it holds, 0x140 bytes: three points at 0x00, a
    triangle's strip at 0x24, a material at 0x2c, and a meshset of that
    material at 0x40. The model at 0x58 leaves its material uncounted. An
    object of the model lies at 0x80, and two entries that name it at 0xb4.
    The land lies at 0xfc, and zeros follow it. Each keyword sets the land's
    field of its name, but object sets the first entry's object."""
    table = dict(count=2, motion_count=0, flags=0x4, users=0, clip=bits(1000.0), entries=BASE + 0xB4, motions=0,
                 pvm=0, texlist=0, file=0, data=0)
    first = fields.pop('object', BASE + 0x80)
    table.update(fields)

    def entry(root):
        return words(bits(1.0), bits(2.0), bits(3.0), bits(4.0), 0, 0, root, 0, 0x80000001)

    return (words(bits(1.0), 0, 0, 0, bits(1.0), 0, 0, 0, bits(1.0)) + struct.pack('<3H2x', 0, 1, 2)
            + words(0xFFB2B2B2, 0xFFFFFFFF, bits(11.0), 0, 0x94282400)
            + struct.pack('<HH', 0, 1) + words(BASE + 0x24, 0, 0, 0, 0)
            + words(BASE, 0, 3, BASE + 0x40, BASE + 0x2C) + struct.pack('<HH', 1, 0) + words(0, 0, 0, bits(1.0))
            + words(0x17, BASE + 0x58, 0, 0, 0, 0, 0, 0, bits(1.0), bits(1.0), bits(1.0), 0, 0)
            + entry(first) + entry(BASE + 0x80)
            + struct.pack('<hhHh', *(table[name] for name in ('count', 'motion_count', 'flags', 'users')))
            + words(*(table[name] for name in ('clip', 'entries', 'motions', 'pvm', 'texlist', 'file', 'data')))
            + bytes(0x20))


class CommandLine(unittest.TestCase):
    def test_each_command_line_runs_its_function_on_its_operands(self):
        for line, name in (('IMAGE SOURCE OUT', 'generate'), ('--bodies IMAGE SOURCE TABLE READS OUT CONFIG', 'bodies'),
                           ('--offsets SOURCE LISTING READS OUT', 'record'),
                           ('--texts SOURCE OUT', 'text_stubs'), ('--values SOURCE OUT', 'value_stubs')):
            with self.subTest(line=line), mock.patch.object(data, name) as function:
                data.main(line.split())
                function.assert_called_once_with(*(word for word in line.split() if not word.startswith('--')))

    def test_an_error_a_section_raises_fails_naming_it(self):
        image = Memory('TEST.BIN', b'', BASE)
        for error in (LayoutError('struct a: no layout'), EmitError(image, BASE, 'a float no literal gives back'),
                      ReadError(image, BASE, "can't be a model")):
            with self.subTest(error=error), mock.patch.object(data, 'generate', side_effect=error), \
                    self.assertRaisesRegex(SystemExit, f': {re.escape(str(error))}$'):
                data.main(['IMAGE', 'SOURCE', 'OUT'])

    def test_a_file_it_cant_read_fails_naming_it(self):
        # an image make hasn't decoded, a source, a stub listing and a header the dependency file names, each
        # missing from a tree that holds the rest. --bodies reads the table, and no listing
        tabled = dict(BODIES, **{str(TABLE): table_of(*BODY_ROWS)})
        del tabled[LISTING]
        table_bodies = ['--bodies', 'TEST.BIN', 'src/a.c', str(TABLE), READS, 'out', 'test']
        stub_offsets = ['--offsets', 'src/a.c', LISTING, READS, str(TABLE)]
        for missing, args, files in (
                ('TEST.BIN', ['TEST.BIN', 'gen/test/d_0c000000.c', str(GENERATED)], GENERATE),
                ('src/a.c', ['--values', 'src/a.c', 'values.inc'], {}),
                ('TEST.BIN', table_bodies, tabled),
                ('src/a.c', table_bodies, tabled),
                ('src/a.h', table_bodies, tabled),
                ('src/a.c', stub_offsets, BODIES),
                (LISTING, stub_offsets, BODIES),
                ('src/a.h', stub_offsets, BODIES)):
            with self.subTest(missing=missing), tree({name: text for name, text in files.items() if name != missing}), \
                    self.assertRaisesRegex(SystemExit, f'^[^\\n]*: {re.escape(missing)}: No such file or directory$'):
                data.main(args)


class Texts(unittest.TestCase):
    def test_no_bytes_are_an_empty_string(self):
        self.assertEqual(quote(b''), '""')

    def test_the_stub_takes_a_placeholder_for_each(self):
        with tree({'a.c': '#define TEXT_1_LENGTH 3\n'}):
            data.main(('--texts', 'a.c', 'text.inc'))
            self.assertEqual(Path('text.inc').read_text(), '#define TEXT_1 "\\x01\\0\\0"\n')

    def test_a_text_past_255_takes_the_least_byte_its_length_leaves(self):
        lengths = [1] * 254 + [2, 1, 2]
        source = ''.join(f'#define TEXT_{number}_LENGTH {length}\n' for number, length in enumerate(lengths, 1))
        with tree({'a.c': source}):
            placed = data.texts(Path('a.c'))
        self.assertEqual(placed[254][3], b'\xff\0')
        self.assertEqual([placeholder for *_, placeholder in placed[255:]], [b'\xff', b'\x01\0'])

    def test_a_comment_holds_no_text(self):
        with tree({'a.c': '#define TEXT_1_LENGTH 3\n/*\n#define TEXT_2_LENGTH 4\n*/\n'}):
            self.assertEqual([name for name, *_ in data.texts(Path('a.c'))], ['TEXT_1'])

    def test_more_than_255_of_one_length_fail(self):
        source = ''.join(f'#define TEXT_{number}_LENGTH 1\n' for number in range(1, 257))
        with tree({'a.c': source}), self.assertRaisesRegex(SystemExit, 'more than 255 texts of length 1'):
            data.texts(Path('a.c'))


# a gen/ range of a table that points past it, at a name and at an address with none
GENERATE = {
    'config/jp/1st_read/symbols.txt': '',
    'config/jp/test/splits.txt': 'D  0x0c000000  0x0c000100\ngen/test/d_0c000000.c  D  0x0c000000  0x0c000040\n',
    'config/jp/test/symbols.txt': '0x0c000080  later\n',
    'config/jp/test/data.txt': '0x0c000000  pointers[1]\n0x0c000004  motion\n0x0c000010  words[12]\n',
    'TEST.BIN': words(BASE + 0x80, BASE + 0x90, 2, 3) + bytes(0xF0),
}
GENERATED = Path('build/gen/test/d_0c000000.c')


def generate():
    """data.generate on test's gen/ range."""
    data.generate('TEST.BIN', 'gen/test/d_0c000000.c', str(GENERATED))


class Generate(unittest.TestCase):
    def test_writes_the_c_and_its_placeholders(self):
        with tree(GENERATE):
            generate()
            self.assertIn('later', GENERATED.read_text())
            self.assertEqual(GENERATED.with_suffix('.syms').read_text(), '0x0c000090  dat_0c000090\n')
            self.assertEqual(sorted(path.name for path in GENERATED.parent.iterdir()),
                             ['d_0c000000.c', 'd_0c000000.c.d', 'd_0c000000.syms'])
            # no row of a C type, so no text the C depends on
            self.assertEqual(GENERATED.with_suffix('.c.d').read_text(), 'build/gen/test/d_0c000000.c:\n')

    def test_a_range_past_the_image_fails(self):
        with tree(dict(GENERATE, **{'TEST.BIN': bytes(0x20)})), self.assertRaisesRegex(
                SystemExit, r'gen/test/d_0c000000\.c: 0x0c000000 to 0x0c000040 lies outside TEST\.BIN'):
            generate()

    def test_a_name_inside_a_string_fails(self):
        string = Item(BASE + 0x100, BASE + 0x110, 'string', text='abc')
        with self.assertRaisesRegex(EmitError, r'^TEST\.BIN: 0x0c000104: mid falls inside char 0x0c000100$'):
            Items(image(bytes(0x110)), [string], [(BASE + 0x100, BASE + 0x110)], {BASE + 0x104: 'mid'})

    def test_takes_no_definition_but_data_txt_s(self):
        # a range data.txt gives no row, and one whose rows run past it
        for rows, problem in (('', r'gen/test/d_0c000000\.c: no row of config/jp/test/data\.txt lies in its range$'),
                              ('0x0c000000  words[17]\n', r'dat_0c000000, to 0x0c000044, lies outside the ranges')):
            with self.subTest(rows=rows), tree(dict(GENERATE, **{'config/jp/test/data.txt': rows})):
                with self.assertRaisesRegex(SystemExit, problem):
                    generate()

    def test_a_c_type_row_takes_its_type_and_its_header(self):
        # a.c's header defines struct pair, which lays out the row's 16 words as 8 pairs, a pointer and a count each:
        # the first pair points at later. a.c lies outside the range
        files = dict(GENERATE, **{
            'config/jp/test/splits.txt': (GENERATE['config/jp/test/splits.txt']
                                       + 'modules/test/a.c  D  0x0c000040  0x0c000080\n'),
            'modules/test/a.c': '#include "test/pair.h"\n',
            'modules/test/pair.h': 'struct pair { void *data; long count; };\n',
            'config/jp/test/data.txt': '0x0c000000  struct pair[8]\n'})
        with tree(files):
            generate()
            text = GENERATED.read_text()
            depends = GENERATED.with_suffix('.c.d').read_text()
        self.assertIn('#include <ninja.h>\n#include "test/pair.h"\n', text)
        self.assertEqual(depends, 'build/gen/test/d_0c000000.c: modules/test/a.c modules/test/pair.h\n'
                                  'modules/test/a.c:\nmodules/test/pair.h:\n')
        self.assertIn('struct pair dat_0c000000[] = {\n    { later, 201326736 },\n', text)
        with tree(dict(files, **{'config/jp/test/data.txt': '0x0c000000  struct none[8]\n'})), \
                self.assertRaisesRegex(SystemExit, r"config/jp/test/data\.txt:1: struct none: no kind, and no type the "
                                                   r"image's declarations lay out"):
            generate()

    def test_vouched_changes_no_c_and_marks_pointers_mixed_or_a_c_type_alone(self):
        # the matching build binds a pointer by number, so the mark leaves its C as it was
        with tree(GENERATE):
            generate()
            unmarked = GENERATED.read_text()
        rows = GENERATE['config/jp/test/data.txt'].replace('pointers[1]', 'pointers[1]  vouched')
        with tree(dict(GENERATE, **{'config/jp/test/data.txt': rows})):
            generate()
            self.assertEqual(GENERATED.read_text(), unmarked)
        with tree(dict(GENERATE, **{'config/jp/test/data.txt': rows.replace('motion', 'motion  vouched')})), \
                self.assertRaisesRegex(SystemExit, r'config/jp/test/data\.txt:2: motion: vouched, and only pointers, mixed '
                                                   r'or a C type holds words a row vouches for$'):
            generate()

    def test_the_c_comes_last(self):
        with tree(GENERATE), mock.patch('data.publish', wraps=publish) as published:
            generate()
        self.assertEqual([call.args[0].name for call in published.call_args_list],
                         ['d_0c000000.syms', 'd_0c000000.c.d', 'd_0c000000.c'])

    def test_a_row_in_d_names_no_section(self):
        with tree(GENERATE):
            generate()
            self.assertNotIn('#pragma section', GENERATED.read_text())

    def test_a_row_in_dhead_writes_its_data_under_head(self):
        splits = GENERATE['config/jp/test/splits.txt'].replace('D ', 'DHEAD ')
        with tree(dict(GENERATE, **{'config/jp/test/splits.txt': splits})):
            generate()
            text = GENERATED.read_text()
        before, pragma, after = text.partition('\n#pragma section HEAD\n')
        self.assertTrue(pragma)
        self.assertIn('extern', before)
        self.assertIn('later', after)
        self.assertTrue(after.endswith('\n#pragma section\n'))

    def test_a_row_in_d_defines_nothing_const(self):
        with tree(GENERATE):
            generate()
            self.assertNotIn('const', GENERATED.read_text())

    def test_a_row_in_constants_defines_its_data_const(self):
        splits = GENERATE['config/jp/test/splits.txt'].replace('D ', 'C ')
        with tree(dict(GENERATE, **{'config/jp/test/splits.txt': splits})):
            generate()
            text = GENERATED.read_text()
        self.assertNotIn('#pragma section', text)
        self.assertIn('void *const dat_0c000000[] = {', text)
        self.assertNotIn('extern void *const', text)

    def test_a_string_in_constants_is_const(self):
        files = dict(GENERATE, **{
            'config/jp/test/splits.txt': 'C  0x0c000000  0x0c000100\ngen/test/d_0c000000.c  C  0x0c000000  0x0c000008\n',
            'config/jp/test/data.txt': '0x0c000000  string[8]\n', 'TEST.BIN': b'abcdef\0\0' + words(BASE) + bytes(0xF4)})
        with tree(files):
            generate()
            self.assertIn('char const dat_0c000000[8] = "abcdef";', GENERATED.read_text())

    def test_a_row_that_ends_at_its_last_null_ends_with_a_string(self):
        # its last string is a char array, not words and a byte
        files = dict(GENERATE, **{
            'config/jp/test/splits.txt': 'C  0x0c000000  0x0c000100\ngen/test/d_0c000000.c  C  0x0c000000  0x0c000007\n',
            'config/jp/test/data.txt': '0x0c000000  string[7]\n', 'TEST.BIN': b'abcdef\0\0' + words(BASE) + bytes(0xF4)})
        with tree(files):
            generate()
            text = GENERATED.read_text()
        self.assertIn('char const dat_0c000000[7] = "abcdef";', text)
        self.assertNotIn('Uint8', text)

    def test_a_row_in_bss_fails(self):
        splits = GENERATE['config/jp/test/splits.txt'].replace('D ', 'B ')
        with tree(dict(GENERATE, **{'config/jp/test/splits.txt': splits})), self.assertRaisesRegex(
                SystemExit, r'gen/test/d_0c000000\.c: its row lies in B, and the C it takes defines data for D, DHEAD or C'):
            generate()


def stub(table=False, text=False, headers=('src/a.h',)):
    # a source of bodies, its stub build's listing and its reads
    lines = ['#include "a.h"', 'NJS_TEXLIST texlist = {', '#include "a/texlist.inc"', '};']
    if table:
        lines += ['Uint32 table[2] = {', '#include "a/table.inc"', '};']
    if text:
        lines += ['#define TEXT_1_LENGTH 4', '#include "a/text.inc"']
    listing = [label(0, 'texlist'), directive(0, "H'00000000,H'00000000"), label(8, 'table'),
               directive(8, "H'00000000,H'00000000")]
    if text:
        listing += ['D   00000010              L20:', directive(0x10, "H'01", '.DATA.B'), directive(0x11, '4,0', '.DATAB.B')]
    listing += ['DATA     SECTION (D):                               00000020 Byte(s)']
    return {
        'src/a.c': '\n'.join(lines) + '\n',
        'build/stub/src/a.lis': '\n'.join(listing) + '\n',
        'build/reads/src/a.d': f'build/reads/src/a.d: src/a.c {" ".join(headers)} \\\n'
                               ' build/stub/src/a/texlist.inc\n\nsrc/a.h:\n',
    }


# a texture list of three names elsewhere, two words, and the text abcd
BODIES = {
    'config/jp/1st_read/symbols.txt': '',
    'config/jp/test/splits.txt': 'D  0x0c000000  0x0c000100\nsrc/a.c  D  0x0c000000  0x0c000020\n',
    'config/jp/test/symbols.txt': '0x0c000080  names\n',
    'TEST.BIN': words(BASE + 0x80, 3, 7, 8) + b'abcd\0' + bytes(0xEB),
    'src/a.h': 'extern NJS_TEXNAME names[3];\n',
    # a header the source doesn't include, which declares names another way
    'src/0.h': 'extern NJS_MODEL names;\n',
    **stub(table=True),
}
# the group a former run wrote, with a body the source has since dropped
FORMER = {'build/gen/src/a/texlist.inc': 'old\n', 'build/gen/src/a/dropped.inc': 'old\n',
          'build/gen/src/a/bodies.txt': 'old\n'}
GROUP = Path('build/gen/src/a')
# src/a.c's stub listing, its reads, and its table
LISTING, READS, TABLE = 'build/stub/src/a.lis', 'build/reads/src/a.d', Path('offsets/jp/src/a.txt')
# asmsh's listing of BODIES' two bodies, as a patched source's stub build writes it
ASSEMBLED = [(0, 'L1:                              ; static: texlist'),
             (0, ".DATA.L     H'00000000", '00000000'),
             (4, '.DATAB.B    4,0', '00'),
             (8, 'L9:                              ; static: table'),
             (8, ".DATA.L     H'00000000,H'00000000", '0000000000000000')]


def record():
    # src/a.c's table, as --offsets writes it from its stub build's listing and its reads
    data.main(['--offsets', 'src/a.c', LISTING, READS, str(TABLE)])
    return TABLE.read_text()


def from_table():
    # --bodies' group for src/a.c, from the offsets its table records
    data.bodies('TEST.BIN', 'src/a.c', str(TABLE), READS, str(GROUP), 'test')


def bodies():
    # --bodies' group for src/a.c, from the table --offsets writes for its stub build's listing
    record()
    from_table()


def group():
    return {path.name: path.read_text() for path in GROUP.iterdir()}


def automatic(count):
    # BODIES, and a function whose array of count words takes its template
    # from the 8 bytes at 0x18, past a word it loads too
    files = dict(BODIES)
    files['src/a.c'] += f'static void f(void)\n{{\n    Uint32 pair[{count}] = {{\n#include "a/pair.inc"\n    }};\n}}\n'
    files['TEST.BIN'] = words(BASE + 0x80, 3, 7, 8, 0, 0, 0x11, 0x22) + bytes(0xE0)
    code = ['P   00000000              L1:                              ; function: f',
            f'    00000000 {"D201":10} {"MOV.L":12}L2,R2; L40', f'    00000002 {"D302":10} {"MOV.L":12}L2+4,R3; L41']
    templates = ['D   00000010              L41:', directive(0x10, "H'00000000"),
                 'D   00000018              L40:', directive(0x18, "H'00000000,H'00000000")]
    lines = files['build/stub/src/a.lis'].splitlines()
    files['build/stub/src/a.lis'] = '\n'.join(code + lines[:-1] + templates + lines[-1:]) + '\n'
    return files


class Bodies(unittest.TestCase):
    def test_replaces_the_former_group_with_each_body_and_bodies_txt(self):
        with tree(dict(BODIES, **FORMER)):
            bodies()
            self.assertEqual(group(), {
                'texlist.inc': '    names, 3,\n',
                'table.inc': '    0x00000007, 0x00000008,\n',
                'bodies.txt': 'texlist  0x0c000000  8  NJS_TEXLIST\ntable  0x0c000008  8  Uint32\n',
            })

    def test_takes_a_section_placed_in_rows_that_meet(self):
        # src/a.c's D in rows that meet, with one ending inside texlist, or out of address order: the bodies come
        # out as from one row, texlist at the section's start and the text at its end
        for rows in (('0x0c000000  0x0c000004', '0x0c000004  0x0c000020'),
                     ('0x0c000000  0x0c000008', '0x0c000010  0x0c000020', '0x0c000008  0x0c000010')):
            with self.subTest(rows=rows):
                splits = 'D  0x0c000000  0x0c000100\n' + ''.join(f'src/a.c  D  {row}\n' for row in rows)
                with tree(dict(BODIES, **stub(table=True, text=True), **{'config/jp/test/splits.txt': splits})):
                    bodies()
                    self.assertEqual(group()['texlist.inc'], '    names, 3,\n')
                    self.assertEqual(group()['bodies.txt'].splitlines()[:2],
                                     ['texlist  0x0c000000  8  NJS_TEXLIST', 'table  0x0c000008  8  Uint32'])
                    self.assertEqual(group()['text.inc'], '#define TEXT_1 "abcd"\n')

    def test_writes_texts(self):
        with tree(dict(BODIES, **stub(table=True, text=True))):
            bodies()
            self.assertEqual(group()['text.inc'], '#define TEXT_1 "abcd"\n')

    def test_a_text_after_a_string_starts_where_its_placeholder_does(self):
        # the stub's string is "ab" TEXT_1, and the disc's "abwxyz"
        files = dict(BODIES, **stub(table=True, text=True))
        files['build/stub/src/a.lis'] = files['build/stub/src/a.lis'].replace(
            directive(0x10, "H'01", '.DATA.B') + '\n' + directive(0x11, '4,0', '.DATAB.B'),
            '\n'.join((directive(0x10, '"ab"', '.SDATA'), directive(0x12, "H'01", '.DATA.B'), directive(0x13, '4,0', '.DATAB.B'))))
        files['TEST.BIN'] = words(BASE + 0x80, 3, 7, 8) + b'abwxyz\0' + bytes(0xE9)
        with tree(files):
            bodies()
            self.assertEqual(group()['text.inc'], '#define TEXT_1 "wxyz"\n')
            self.assertEqual(group()['bodies.txt'].splitlines()[-1], 'TEXT_1  0x0c000012  4  text')

    def test_a_body_past_the_image_fails_and_writes_nothing(self):
        with tree(dict(BODIES, **{'TEST.BIN': words(BASE + 0x80, 3, 7)})):
            with self.assertRaisesRegex(SystemExit, r'table, 0x0c000008 to 0x0c000010, lies outside TEST\.BIN'):
                bodies()
            self.assertFalse(GROUP.exists())

    def test_a_text_past_the_image_fails(self):
        files = dict(BODIES, **stub(table=True, text=True))
        with tree(dict(files, **{'TEST.BIN': words(BASE + 0x80, 3, 7, 8) + b'abc'})), self.assertRaisesRegex(
                SystemExit, r'TEXT_1 with its null, 0x0c000010 to 0x0c000015, lies outside TEST\.BIN'):
            bodies()

    def test_a_body_text_or_value_lies_in_its_sources_rows_and_in_no_code(self):
        # table with no bytes, in the hole between src/a.c's rows, or in code;
        # TEXT_1's null past src/a.c's rows; and VALUE_3 past its 4 bytes.
        # The table with no bytes is declared twice, so that the source gives
        # it no one size to hold the listing's to
        hole = 'D  0x0c000000  0x0c000100\nsrc/a.c  D  0x0c000000  0x0c000008\nsrc/a.c  D  0x0c000010  0x0c000020\n'
        short = 'D  0x0c000000  0x0c000100\nsrc/a.c  D  0x0c000000  0x0c000014\n'
        four = 'D  0x0c000000  0x0c000100\nsrc/a.c  D  0x0c000000  0x0c000004\n'
        empty = {LISTING: BODIES[LISTING].replace(directive(8, "H'00000000,H'00000000") + '\n', ''),
                 'src/a.c': 'Uint32 table[2];\n' + BODIES['src/a.c']}
        for files, code, problem in (
                (dict(BODIES, **empty), [], 'its offsets give table no bytes'),
                (dict(BODIES, **{'config/jp/test/splits.txt': hole}), [],
                 r"table, 0x0c000008 to 0x0c000010, lies outside its D's rows in config/jp/test/splits\.txt"),
                (BODIES, [(BASE + 0xC, BASE + 0x10)], r"table, 0x0c000008 to 0x0c000010, lies in TEST\.BIN's code"),
                (dict(BODIES, **stub(table=True, text=True), **{'config/jp/test/splits.txt': short}), [],
                 r"TEXT_1 with its null, 0x0c000010 to 0x0c000015, lies outside its D's rows"),
                (dict(laid(KIND_SOURCE, HELD), **{'config/jp/test/splits.txt': four}), [],
                 r"VALUE_3, 0x0c000004 to 0x0c000008, lies outside its D's rows")):
            with self.subTest(problem=problem), tree(files), \
                    mock.patch.object(data.Config, 'code', return_value=(code, [])), \
                    self.assertRaisesRegex(SystemExit, problem):
                bodies()

    def test_a_late_failure_leaves_the_former_group_whole(self):
        # table as floats, whose first, 0x00000007, is a subnormal no literal spells: the emitter fails on it after
        # it writes texlist's body
        files = dict(BODIES, **FORMER)
        files['src/a.c'] = files['src/a.c'].replace('Uint32 table', 'Float table')
        with tree(files):
            with self.assertRaisesRegex(SystemExit, r'src/a\.c: .*0x00000007 is no float'):
                bodies()
            self.assertEqual(group(), {'texlist.inc': 'old\n', 'dropped.inc': 'old\n', 'bodies.txt': 'old\n'})

    def test_a_failed_write_leaves_no_bodies_txt(self):
        with tree(dict(BODIES, **FORMER)):
            with mock.patch('data.publish', side_effect=OSError('disk full')), self.assertRaisesRegex(OSError, 'disk full'):
                bodies()
            self.assertNotIn('bodies.txt', group())

    def test_a_const_name_from_elsewhere_casts(self):
        with tree(dict(BODIES, **{'src/a.h': 'extern const NJS_TEXNAME names[];\n'})):
            bodies()
            self.assertEqual(group()['texlist.inc'], '    (NJS_TEXNAME *)names, 3,\n')

    def test_a_body_can_point_at_a_struct_typed_extern(self):
        with tree(dict(BODIES, **{'src/a.h': 'extern struct texname names[];\n'})):
            bodies()
            self.assertEqual(group()['texlist.inc'], '    (NJS_TEXNAME *)names, 3,\n')

    def test_names_come_from_the_headers_the_source_includes(self):
        with tree(dict(BODIES, **stub(headers=()))), \
                self.assertRaisesRegex(SystemExit, 'a body points at names, which it doesn\'t declare'):
            bodies()

    def test_conflicting_declarations_fail_naming_both(self):
        files = dict(BODIES, **stub(headers=('src/a.h', 'src/b.h')))
        files['src/b.h'] = '\nextern NJS_MODEL names;\n'
        with tree(files), self.assertRaisesRegex(
                SystemExit, r'src/b\.h:2: extern NJS_MODEL names; conflicts with src/a\.h:1: extern NJS_TEXNAME names\[3\];'):
            bodies()

    def test_missing_reads_fail_and_say_what_writes_them(self):
        files = dict(BODIES, **{str(TABLE): table_of(*BODY_ROWS)})
        del files[READS]
        with tree(files), self.assertRaisesRegex(
                SystemExit, r": build/reads/src/a\.d: missing; make writes a body source's reads, so run make, not "
                            r'this tool alone$'):
            from_table()

    def test_a_missing_table_fails_and_says_what_writes_it(self):
        with tree(BODIES), self.assertRaisesRegex(
                SystemExit, r": offsets/jp/src/a\.txt: missing; it records where src/a\.c's data sits in the original\. "
                            r'make offsets writes it on x86 Linux; a renamed source takes a git mv; see '
                            r'TOOLCHAIN\.md#stub-and-full-builds$'):
            from_table()

    def test_an_automatic_array_takes_the_template_its_function_loads(self):
        with tree(automatic(2)):
            bodies()
            self.assertEqual(group()['pair.inc'], '    0x00000011, 0x00000022,\n')
            self.assertEqual(group()['bodies.txt'].splitlines()[-1], 'pair  0x0c000018  8  Uint32')

    def test_an_automatic_arrays_extent_can_be_a_constant(self):
        files = automatic(2)
        files['src/a.c'] = files['src/a.c'].replace('pair[2]', 'pair[PAIR]') + '#define PAIR (1 + 1)\n'
        with tree(files):
            bodies()
            self.assertEqual(group()['pair.inc'], '    0x00000011, 0x00000022,\n')

    def test_an_assembled_stub_listing_places_the_bodies(self):
        files = dict(BODIES, **FORMER)
        files[LISTING] = assembled_listing(ASSEMBLED)
        with tree(files):
            bodies()
            self.assertEqual(group()['bodies.txt'],
                             'texlist  0x0c000000  8  NJS_TEXLIST\ntable  0x0c000008  8  Uint32\n')

    def test_a_comment_holds_no_body_and_no_include(self):
        for commented in ('NJS_TEXLIST bogus = {\n#include "a/bogus.inc"\n};', '#include "a/stray.inc"'):
            files = dict(BODIES)
            files['src/a.c'] += f'/*\n{commented}\n*/\n'
            with self.subTest(commented=commented), tree(files):
                bodies()
                self.assertEqual(sorted(group()), ['bodies.txt', 'table.inc', 'texlist.inc'])

    def test_a_line_marker_starts_its_section(self):
        # -optimize=0 names P on a line marker ahead of a static function,
        # whose pool's label is then code's, and no template
        files = dict(BODIES)
        code = ['P                         ; File a.c      , Line 3        ; block',
                '    00000000              L1:                              ; function: f',
                f'    00000000 {"D007":10} {"MOV.L":12}L2,R0 ; _table',
                '    00000020              L2:',
                f'    00000020 {"<00000000>":10} {".DATA.L":12}_table']
        files['build/stub/src/a.lis'] = '\n'.join(code) + '\n' + files['build/stub/src/a.lis']
        with tree(files):
            bodies()
            self.assertEqual(group()['table.inc'], '    0x00000007, 0x00000008,\n')


def laid(lines, *held):
    # BODIES's names and headers, a source of lines whose stub listing
    # places each (name, bytes) of held in turn from 0x0c000000, and an
    # image that holds those bytes there
    files = dict(BODIES)
    files['config/jp/test/splits.txt'] = 'D  0x0c000000  0x0c000100\nsrc/a.c  D  0x0c000000  0x0c000080\n'
    files['src/a.c'] = '\n'.join(['#include "a.h"', *lines]) + '\n'
    files['sdk/include/sg_xpt.h'], files['sdk/include/njtypes.h'], files['sdk/include/ninja.h'] = SDK
    # the repository's headers test REGION, which the tree's table of regions resolves
    files['config/regions.txt'] = (ROOT / 'config/regions.txt').read_text()
    files[READS] = ('build/reads/src/a.d: src/a.c sdk/include/sg_xpt.h sdk/include/njtypes.h sdk/include/ninja.h '
                    'src/a.h\n')
    listing, payload = [], b''
    for name, raw in held:
        listing += [label(len(payload), name), directive(len(payload), f'{len(raw)},0', '.DATAB.B')]
        payload += raw
    listing.append('DATA     SECTION (D):                               00000080 Byte(s)')
    files['build/stub/src/a.lis'] = '\n'.join(listing) + '\n'
    files['TEST.BIN'] = payload + bytes(0x100 - len(payload))
    return files


def coded(files):
    # files, with code at 0x0c000100 whose first function the tables name step
    files['config/jp/test/splits.txt'] = files['config/jp/test/splits.txt'].replace(
        'D  0x0c000000  0x0c000100\n', 'D  0x0c000000  0x0c000100\nP  0x0c000100  0x0c000200\n')
    files['config/jp/test/symbols.txt'] += '0x0c000100  step\n'
    files['TEST.BIN'] += bytes(0x100)
    return files


def body(name, lines, *held):
    # what --bodies writes for name
    with tree(laid(lines, *held)):
        bodies()
        return group()[f'{name}.inc']


class Records(unittest.TestCase):
    def test_a_record_the_source_defines_takes_a_body(self):
        lines = ['struct pair { NJS_POINT3 *at; Sint16 count; };',
                 'static NJS_POINT3 points[2] = {', '#include "a/points.inc"', '};',
                 'static struct pair pairs[2] = {', '#include "a/pairs.inc"', '};']
        held = [('points', struct.pack('<6f', 1, 2, 3, 4, 5, 6)),
                ('pairs', struct.pack('<Ih2xIh2x', BASE + 12, 1, BASE, 2))]
        with tree(laid(lines, *held)):
            bodies()
            self.assertEqual(group()['pairs.inc'], '    { &points[1], 1 },\n    { points, 2 },\n')
            self.assertEqual(group()['bodies.txt'].splitlines()[-1], 'pairs  0x0c000018  16  struct pair')

    def test_a_record_names_a_function_its_source_declares(self):
        lines = ['struct path { Sint16 count; void (*step)(void); };', 'void path_step(void);',
                 'static struct path paths[1] = {', '#include "a/paths.inc"', '};']
        files = laid(lines, ('paths', struct.pack('<h2xI', 3, BASE + 0xc0)))
        files['config/jp/test/symbols.txt'] += '0x0c0000c0  path_step\n'
        with tree(files):
            bodies()
            self.assertEqual(group()['paths.inc'], '    { 3, path_step },\n')

    def test_a_record_names_a_function_that_takes_a_function_pointer(self):
        lines = ['struct path { Sint16 count; void (*step)(void); };', 'void path_step(void (*done)(int), int when);',
                 'static struct path paths[1] = {', '#include "a/paths.inc"', '};']
        files = laid(lines, ('paths', struct.pack('<h2xI', 3, BASE + 0xc0)))
        files['config/jp/test/symbols.txt'] += '0x0c0000c0  path_step\n'
        with tree(files):
            bodies()
            self.assertEqual(group()['paths.inc'], '    { 3, path_step },\n')

    def test_a_record_naming_an_undeclared_function_fails(self):
        lines = ['struct path { Sint16 count; void (*step)(void); };',
                 'static struct path paths[1] = {', '#include "a/paths.inc"', '};']
        files = laid(lines, ('paths', struct.pack('<h2xI', 3, BASE + 0xc0)))
        files['config/jp/test/symbols.txt'] += '0x0c0000c0  path_step\n'
        with tree(files), self.assertRaisesRegex(SystemExit, "a body points at path_step, which it doesn't declare"):
            bodies()

    def test_a_string_declares_no_function_a_record_can_name(self):
        # path_step's prototype on a line that a splice continues a string onto
        lines = ['struct path { Sint16 count; void (*step)(void); };', 'const char *note = "\\', 'void path_step(void);";',
                 'static struct path paths[1] = {', '#include "a/paths.inc"', '};']
        files = laid(lines, ('paths', struct.pack('<h2xI', 3, BASE + 0xc0)))
        files['config/jp/test/symbols.txt'] += '0x0c0000c0  path_step\n'
        with tree(files), self.assertRaisesRegex(SystemExit, "a body points at path_step, which it doesn't declare"):
            bodies()

    def test_records_of_a_multidimensional_array_take_its_braces(self):
        lines = ['#define ROW 2', 'struct pair { Sint16 a, b; };',
                 'static struct pair grid[2][ROW] = {', '#include "a/grid.inc"', '};']
        self.assertEqual(body('grid', lines, ('grid', struct.pack('<8h', *range(1, 9)))),
                         '    {\n        { 1, 2 },\n        { 3, 4 },\n    },\n'
                         '    {\n        { 5, 6 },\n        { 7, 8 },\n    },\n')

    def test_a_body_of_no_whole_number_of_its_elements_fails_naming_its_source(self):
        # points is declared on each side of a guard, so the source gives it no one size to hold the listing's to
        lines = ['#ifdef NONMATCHING', 'static NJS_POINT2 points[2];', '#else',
                 'static NJS_POINT2 points[1] = {', '#include "a/points.inc"', '};', '#endif']
        with tree(laid(lines, ('points', bytes(12)))), self.assertRaisesRegex(
                SystemExit, r': src/a\.c: TEST\.BIN: 0x0c000000: points is 12 bytes, no whole number of 8-byte NJS_POINT2$'):
            bodies()

    def test_an_inner_extent_in_octal_is_octal(self):
        lines = ['struct pair { Sint16 a, b; };', 'static struct pair grid[2][010] = {', '#include "a/grid.inc"', '};']
        rows = ('    {\n' + '        { 0, 0 },\n' * 8 + '    },\n') * 2
        self.assertEqual(body('grid', lines, ('grid', bytes(64))), rows)

    def test_records_that_dont_fill_the_inner_extents_fail(self):
        # grid is declared twice, so the source gives it no one size to hold the listing's to
        lines = ['struct pair { Sint16 a, b; };', 'static struct pair grid[2][3];',
                 'static struct pair grid[2][3] = {', '#include "a/grid.inc"', '};']
        with tree(laid(lines, ('grid', bytes(16)))), self.assertRaisesRegex(
                SystemExit, r"grid's 4 elements don't fill its inner extents \[3\]"):
            bodies()

    def test_an_array_types_body_is_its_elements(self):
        lines = ['typedef Float TABLE[8];', 'static TABLE fog = {', '#include "a/fog.inc"', '};']
        self.assertEqual(body('fog', lines, ('fog', struct.pack('<8f', *range(8)))),
                         '    0.0F, 1.0F, 2.0F, 3.0F, 4.0F, 5.0F,\n    6.0F, 7.0F,\n')

    def test_a_functions_static_takes_a_body(self):
        lines = ['void f(void)', '{', '    static NJS_POINT2 at = {', '#include "a/at.inc"', '    };', '}']
        self.assertEqual(body('at', lines, ('at', struct.pack('<2f', 1.5, -2))), '    1.5F, -2.0F,\n')

    def test_two_functions_statics_of_one_name_take_no_body(self):
        lines = ['void f(void)', '{', '    static NJS_POINT2 at = {', '#include "a/at.inc"', '    };', '}',
                 'void g(void)', '{', '    static int at = 0;', '}']
        with tree(laid(lines, ('at', bytes(8)), ('at', bytes(4)))), self.assertRaisesRegex(
                SystemExit, 'at names two statics, and a body needs one'):
            bodies()

    def test_a_datum_takes_its_body_on_each_side_of_a_guard_as_one_type(self):
        # a conditional's branches are read alike, and each gives pair its body: declared the same way, or with
        # its qualifiers in another order; then as another type, with another qualifier, and with another extent
        first = ['#ifdef NONMATCHING', 'static const volatile Uint32 pair[2] = {', '#include "a/pair.inc"', '};',
                 '#else']
        rest = ['#include "a/pair.inc"', '};', '#endif']
        for second in ('static const volatile Uint32 pair[2] = {', 'static volatile const Uint32 pair[2] = {'):
            with self.subTest(second=second):
                self.assertEqual(body('pair', [*first, second, *rest], ('pair', words(7, 8))),
                                 '    0x00000007, 0x00000008,\n')
        for second, other in (('static const volatile Sint32 pair[2] = {', r'const volatile Sint32\[2\]'),
                              ('static const Uint32 pair[2] = {', r'const Uint32\[2\]'),
                              ('static const volatile Uint32 pair[1] = {', r'const volatile Uint32\[1\]')):
            with self.subTest(second=second), tree(laid([*first, second, *rest], ('pair', words(7, 8)))):
                with self.assertRaisesRegex(
                        SystemExit, rf'src/a\.c: pair takes its body as const volatile Uint32\[2\] and as {other}, and '
                                    r'a body needs one type$'):
                    bodies()
                self.assertFalse(GROUP.exists())

    def test_pointers_into_a_multidimensional_array_take_its_subscripts(self):
        lines = ['#define BYTES 4', 'struct frame { const Uint8 *bitmap; const Uint8 (*rows)[BYTES]; };',
                 'static const Uint8 pictures[3][BYTES] = {', '#include "a/pictures.inc"', '};',
                 'static struct frame frames[2] = {', '#include "a/frames.inc"', '};']
        held = [('pictures', bytes(range(12))), ('frames', words(BASE + 4, BASE, BASE + 8, BASE + 8))]
        self.assertEqual(body('frames', lines, *held),
                         '    { &pictures[1][0], &pictures[0] },\n    { &pictures[2][0], &pictures[2] },\n')

    def test_a_pointer_to_an_array_no_element_starts_fails_naming_where_it_lies(self):
        # a pointer to an array of BYTES that holds no address, or a byte of a
        # row past its start, and one to an array of points into a point
        rows = ['#define BYTES 4', 'struct frame { const Uint8 (*rows)[BYTES]; };',
                'static const Uint8 pictures[3][BYTES] = {', '#include "a/pictures.inc"', '};',
                'static struct frame frames[1] = {', '#include "a/frames.inc"', '};']
        spans = ['struct span { NJS_POINT3 (*rows)[2]; };', 'static NJS_POINT3 points[2][2] = {',
                 '#include "a/points.inc"', '};', 'static struct span spans[1] = {', '#include "a/spans.inc"', '};']
        for lines, held, error in (
                (rows, [('pictures', bytes(12)), ('frames', words(0x8428))],
                 'TEST.BIN: 0x0c00000c: a pointer to const Uint8[BYTES] holds 0x00008428, no address'),
                (rows, [('pictures', bytes(12)), ('frames', words(BASE + 6))],
                 'TEST.BIN: 0x0c00000c: a pointer to an array of const Uint8 holds 0x0c000006, where pictures '
                 'holds none'),
                (spans, [('points', bytes(48)), ('spans', words(BASE + 4))],
                 'TEST.BIN: 0x0c000030: a pointer to an array of NJS_POINT3 holds 0x0c000004, inside an element')):
            with self.subTest(error=error), tree(laid(lines, *held)), \
                    self.assertRaisesRegex(SystemExit, f': src/a\\.c: {re.escape(error)}$'):
                bodies()

    def test_a_pointer_to_an_element_of_a_name_from_elsewhere_names_the_element(self):
        # BODIES's tables put names at 0x0c000080, and a.h declares it an array of three NJS_TEXNAME
        lines = ['struct entry { NJS_TEXNAME *name; };', 'static struct entry entries[2] = {',
                 '#include "a/entries.inc"', '};']
        self.assertEqual(body('entries', lines, ('entries', words(BASE + 0x98, BASE + 0x80))),
                         '    { &names[2] },\n    { names },\n')
        with tree(laid(lines, ('entries', words(BASE + 0x84, 0)))), self.assertRaisesRegex(
                SystemExit, 'a body points 4 bytes into names, and not at an element of it'):
            bodies()

    def test_a_pointer_to_an_element_no_declared_extent_holds_fails(self):
        # names' fourth element, past the three a.h declares, and its third, where a.h declares no extent
        lines = ['struct entry { NJS_TEXNAME *name; };', 'static struct entry entries[1] = {',
                 '#include "a/entries.inc"', '};']
        for header, value, index in (('extern NJS_TEXNAME names[3];\n', BASE + 0xA4, 3),
                                     ('extern NJS_TEXNAME names[];\n', BASE + 0x98, 2)):
            files = laid(lines, ('entries', words(value)))
            files['src/a.h'] = header
            with self.subTest(header=header), tree(files), self.assertRaisesRegex(
                    SystemExit, f'a body points at element {index} of names, and its declarations give names no '
                                'extent that holds it$'):
                bodies()

    def test_a_pointer_to_a_function_a_header_declares_is_its_name(self):
        lines = ['struct kind { Sint16 level; void (*step)(void); };', 'static struct kind kinds[2] = {',
                 '#include "a/kinds.inc"', '};']
        files = laid(lines, ('kinds', struct.pack('<h2xIh2xI', 3, BASE + 0x90, 2, 0)))
        files['config/jp/test/symbols.txt'] += '0x0c000090  step\n'
        files['src/a.h'] += 'void step(void);\n'
        with tree(files):
            bodies()
            self.assertEqual(group()['kinds.inc'], '    { 3, step },\n    { 2, 0 },\n')
        # no declaration, no name, and a prototype in a comment is none
        for header in (BODIES['src/a.h'], BODIES['src/a.h'] + '/*\nvoid step(void);\n*/\n'):
            files['src/a.h'] = header
            with self.subTest(header=header), tree(files), \
                    self.assertRaisesRegex(SystemExit, 'a body points at step, which it doesn\'t declare'):
                bodies()

    def test_an_array_of_a_kind_that_is_one_record_takes_each_record(self):
        lines = ['static NJS_TEXLIST lists[2] = {', '#include "a/lists.inc"', '};']
        self.assertEqual(body('lists', lines, ('lists', words(BASE + 0x80, 1, BASE + 0x8c, 2))),
                         '    { names, 1 },\n    { &names[1], 2 },\n')

    def test_an_array_a_meshset_takes_as_uvs_writes_uvs(self):
        # colors and uvs are both NJS_COLOR, and only the meshset's uvs
        # pointer makes uvs an array of uvs
        lines = ['static NJS_COLOR colors[1] = {', '#include "a/colors.inc"', '};', 'static NJS_COLOR uvs[1] = {',
                 '#include "a/uvs.inc"', '};', 'static NJS_MESHSET meshsets[1] = {', '#include "a/meshsets.inc"', '};']
        held = [('colors', words(0xff0000ff)), ('uvs', struct.pack('<2h', 1, -2)),
                ('meshsets', struct.pack('<2H5I', 0, 1, 0, 0, 0, BASE, BASE + 4))]
        with tree(laid(lines, *held)):
            bodies()
            self.assertEqual((group()['colors.inc'], group()['uvs.inc']), ('    0xff0000ff,\n', '    UV(1, -2),\n'))

    def test_a_pointer_into_an_array_the_source_declares_names_its_element(self):
        lines = ['static NJS_TEXNAME textures[3];', 'static NJS_TEXLIST texlist = {', '#include "a/texlist.inc"', '};']
        held = [('textures', bytes(36)), ('texlist', words(BASE + 24, 1))]
        self.assertEqual(body('texlist', lines, *held), '    &textures[2], 1,\n')

    def test_a_pointer_to_a_volatile_datum_casts(self):
        lines = ['static volatile NJS_TEX corner = {1, 2};', 'struct quad { NJS_TEX *at; };',
                 'static volatile struct quad quad = {', '#include "a/quad.inc"', '};']
        self.assertEqual(body('quad', lines, ('corner', struct.pack('<2h', 1, 2)), ('quad', words(BASE))),
                         '    (NJS_TEX *)&corner,\n')

    def test_a_pointer_no_memory_has_is_its_number(self):
        lines = ['static NJS_OBJECT arm = {', '#include "a/arm.inc"', '};']
        record = words(0, 0x8428, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0x89c8, 0)
        self.assertIn('(NJS_MODEL *)0x00008428', body('arm', lines, ('arm', record)))

    def test_a_pointer_to_a_functions_static_takes_its_type(self):
        lines = ['struct quad { NJS_TEX *at; NJS_TEX *row; };', 'void f(void)', '{', '    static NJS_TEX corner = {1, 2};',
                 '    static NJS_TEX row[2] = {{1, 2}, {3, 4}};', '    static struct quad quad = {', '#include "a/quad.inc"',
                 '    };', '}']
        held = [('corner', bytes(4)), ('row', bytes(8)), ('quad', words(BASE, BASE + 8))]
        self.assertEqual(body('quad', lines, *held), '    &corner, &row[1],\n')

    def test_a_pointer_to_a_struct_of_no_tag_casts_its_address(self):
        lines = ['static struct {', '    NJS_TEX uv[2];', '} cloud = {{{1, 2}, {3, 4}}};', 'struct quad { NJS_TEX *at; };',
                 'static struct quad quad = {', '#include "a/quad.inc"', '};']
        self.assertEqual(body('quad', lines, ('cloud', bytes(8)), ('quad', words(BASE))), '    (NJS_TEX *)&cloud,\n')

    def test_a_pointer_to_a_datum_whose_declaration_goes_unread_fails(self):
        # the declarations give edge, a second declarator, no type, and give
        # corner, beside it, its own
        lines = ['static NJS_TEX corner = {1, 2}, edge = {3, 4};', 'struct quad { NJS_TEX *at; };',
                 'static struct quad quad = {', '#include "a/quad.inc"', '};']
        held = [('corner', bytes(4)), ('edge', bytes(4))]
        self.assertEqual(body('quad', lines, *held, ('quad', words(BASE))), '    &corner,\n')
        with tree(laid(lines, *held, ('quad', words(BASE + 4)))), self.assertRaisesRegex(
                SystemExit, "a body points at edge, whose declaration tools/data.py doesn't read"):
            bodies()

    def test_a_union_is_named_by_its_first_member(self):
        # at its start: past it, a pointer counts bytes from the union
        lines = ['static union {', '    NJS_TEX uv[2];', '    Sint16 coord[4];', '} uvs;',
                 'struct quad { NJS_TEX *at; Sint16 *coord; NJS_TEX *next; };',
                 'static struct quad quad = {', '#include "a/quad.inc"', '};']
        self.assertEqual(body('quad', lines, ('uvs', bytes(8)), ('quad', words(BASE, BASE, BASE + 4))),
                         '    uvs.uv, (Sint16 *)&uvs, (NJS_TEX *)((char *)&uvs + 4),\n')

    def test_a_pointer_that_drops_a_const_casts(self):
        lines = ['static const NJS_TEX corner = {1, 2};', 'struct quad { NJS_TEX *at; const NJS_TEX *kept; void *any; };',
                 'static struct quad quad = {', '#include "a/quad.inc"', '};']
        self.assertEqual(body('quad', lines, ('corner', struct.pack('<2h', 1, 2)), ('quad', words(BASE, BASE, BASE))),
                         '    (NJS_TEX *)&corner, &corner, (void *)&corner,\n')

    def test_a_pointer_to_an_array_that_drops_a_const_casts(self):
        # span.rows drops the const of points' rows, so it takes a cast, which
        # spells the member's extent as CORNERS. span.kept keeps the const and
        # takes no cast
        lines = ['#define CORNERS 2', 'static const NJS_POINT3 points[2][2] = {', '#include "a/points.inc"', '};',
                 'struct span { NJS_POINT3 (*rows)[CORNERS]; const NJS_POINT3 (*kept)[CORNERS]; };',
                 'static struct span span = {', '#include "a/span.inc"', '};']
        held = [('points', bytes(48)), ('span', words(BASE, BASE + 24))]
        self.assertEqual(body('span', lines, *held), '    (NJS_POINT3 (*)[CORNERS])&points[0], &points[1],\n')

    def test_a_pointer_to_an_array_of_another_shape_casts(self):
        # grid's rows are arrays of 3, which rows takes as they are and wide takes as 4; all takes the whole of grid,
        # 2 rows, and half takes it as 1
        lines = ['static int grid[2][3];',
                 'struct view { int (*rows)[3]; int (*wide)[4]; int (*all)[2][3]; int (*half)[1][3]; };',
                 'static struct view view = {', '#include "a/view.inc"', '};']
        held = [('grid', bytes(24)), ('view', words(BASE + 12, BASE + 12, BASE, BASE))]
        self.assertEqual(body('view', lines, *held), '    &grid[1], (int (*)[4])&grid[1], &grid, (int (*)[1][3])&grid,\n')

    def test_a_pointer_to_an_array_from_elsewhere_takes_its_address(self):
        # all and two point at names, an array of 3 or of no extent, as arrays of 3 and of 2: two takes a cast where
        # names has 3
        lines = ['struct view { NJS_TEXNAME (*all)[3]; NJS_TEXNAME (*two)[2]; };', 'static struct view view = {',
                 '#include "a/view.inc"', '};']
        files = laid(lines, ('view', words(BASE + 0x80, BASE + 0x80)))
        for header, view in (('extern NJS_TEXNAME names[3];\n', '    &names, (NJS_TEXNAME (*)[2])&names,\n'),
                             ('extern NJS_TEXNAME names[];\n', '    &names, &names,\n')):
            files['src/a.h'] = header
            with self.subTest(header=header), tree(files):
                bodies()
                self.assertEqual(group()['view.inc'], view)

    def test_a_qualifier_counts_at_its_own_level(self):
        # holder.added adds a const to the ints that list's pointers point at, which takes a cast. holder.top adds one
        # to the pointers themselves, and holder.any takes kept, whose pointers point at const ints but aren't const,
        # as void: neither takes one
        lines = ['static int *list[2];', 'static const int *kept[2];',
                 'struct holder { const int **added; int *const *top; void *any; };',
                 'static struct holder holder = {', '#include "a/holder.inc"', '};']
        held = [('list', bytes(8)), ('kept', bytes(8)), ('holder', words(BASE, BASE, BASE + 8))]
        self.assertEqual(body('holder', lines, *held), '    (const int * *)list, list, kept,\n')

    def test_an_array_of_pointers_takes_a_body(self):
        lines = ['static NJS_POINT3 points[2] = {', '#include "a/points.inc"', '};',
                 'static NJS_POINT3 *ends[2] = {', '#include "a/ends.inc"', '};']
        held = [('points', struct.pack('<6f', 1, 2, 3, 4, 5, 6)), ('ends', words(BASE + 12, 0))]
        with tree(laid(lines, *held)):
            bodies()
            self.assertEqual(group()['ends.inc'], '    &points[1], 0,\n')
            self.assertEqual(group()['bodies.txt'].splitlines()[-1], 'ends  0x0c000018  8  NJS_POINT3 *')

    def test_a_pointer_to_a_function_names_the_function(self):
        lines = ['void step(Sint32 count);', 'struct mode { Sint32 waits; void (*step)(Sint32 count); };',
                 'static struct mode modes[2] = {', '#include "a/modes.inc"', '};']
        with tree(coded(laid(lines, ('modes', words(0, BASE + 0x100, 1, 0))))):
            bodies()
            self.assertEqual(group()['modes.inc'], '    { 0, step },\n    { 1, 0 },\n')

    def test_a_pointer_into_a_function_fails(self):
        lines = ['void step(Sint32 count);', 'struct mode { Sint32 waits; void (*step)(Sint32 count); };',
                 'static struct mode mode = {', '#include "a/mode.inc"', '};']
        with tree(coded(laid(lines, ('mode', words(0, BASE + 0x104))))), self.assertRaisesRegex(
                SystemExit, "a body points at dat_0c000104, which it doesn't declare"):
            bodies()

    def test_an_array_of_no_extent_fails(self):
        lines = ['static NJS_POINT2 points[] = {', '#include "a/points.inc"', '};']
        with tree(laid(lines, ('points', bytes(8)))), self.assertRaisesRegex(
                SystemExit, "points needs an extent, and its stub build's zero body would give it one element"):
            bodies()

    def test_an_include_no_declaration_takes_fails(self):
        # a line between the #include and "};", and a qualifier after the *
        for lines in (['static NJS_POINT2 points[1] = {', '#include "a/points.inc"', '', '};'],
                      ['static NJS_POINT2 *const points[1] = {', '#include "a/points.inc"', '};']):
            with self.subTest(lines=lines), tree(laid(lines, ('points', bytes(8)))), self.assertRaisesRegex(
                    SystemExit, r'no declaration takes a/points\.inc: a body\'s #include has its declaration\'s '
                                r'"= \{" on the line before and "\};" on the line after, and the declaration puts any '
                                r'qualifiers before a type of one word or struct and a tag, then declares a datum of '
                                r'static storage, with one \* at most, or a function\'s automatic array, with no \*$'):
                bodies()

    def test_a_type_with_no_layout_fails_naming_why(self):
        lines = ['struct bits { Uint32 flag : 1; };', 'static struct bits bits = {', '#include "a/bits.inc"', '};']
        with tree(laid(lines, ('bits', bytes(4)))), self.assertRaisesRegex(
                SystemExit, 'bits is struct bits, which tools/data.py writes no body for: '
                            'struct bits: flag is a bit-field'):
            bodies()


# kinds whose numbers are values, and whose steps the source writes, and the
# bytes the image holds for them: 3, -2 and 1.5, then 0x80, 7 and -0.25
KIND = 'struct kind { Uint8 create; Sint16 attr; Float range; void (*step)(void); };'
KIND_SOURCE = [KIND, 'void ring_step(void);', '#include "a/values.inc"',
               'static struct kind kinds[2] = {', '    {VALUE_1, VALUE_2, VALUE_3, ring_step},',
               '    {VALUE_4, VALUE_5, VALUE_6, NULL},', '};']
HELD = ('kinds', struct.pack('<BxhfIBxhfI', 3, -2, 1.5, 0, 0x80, 7, -0.25, 0))


def values(lines, *held):
    # what --bodies writes for lines' values, and bodies.txt
    with tree(laid(lines, *held)):
        bodies()
        return group()['values.inc'], group()['bodies.txt']


class Values(unittest.TestCase):
    def test_each_value_is_the_number_at_its_member(self):
        self.assertEqual(values(KIND_SOURCE, HELD), (
            '#define VALUE_1 0x03\n#define VALUE_2 -2\n#define VALUE_3 1.5F\n'
            '#define VALUE_4 0x80\n#define VALUE_5 7\n#define VALUE_6 -0.25F\n',
            'VALUE_1  0x0c000000  1  Uint8\nVALUE_2  0x0c000002  2  Sint16\nVALUE_3  0x0c000004  4  Float\n'
            'VALUE_4  0x0c00000c  1  Uint8\nVALUE_5  0x0c00000e  2  Sint16\nVALUE_6  0x0c000010  4  Float\n'))

    def test_the_stub_takes_0_for_each(self):
        with tree({'a.c': '\n'.join(KIND_SOURCE) + '\n'}):
            data.main(('--values', 'a.c', 'values.inc'))
            self.assertEqual(Path('values.inc').read_text(), ''.join(f'#define VALUE_{n} 0\n' for n in range(1, 7)))

    def test_a_value_in_an_inner_aggregate_and_beside_a_body(self):
        # a record of a point and a count, and a body before it
        lines = ['struct spot { NJS_POINT3 at; Sint16 count; };', '#include "a/values.inc"',
                 'static NJS_POINT2 corner = {', '#include "a/corner.inc"', '};',
                 'static const struct spot spots[1][2] = {', '    {{{0.0F, VALUE_1, 0.0F}, 1}, {{0.0F}, VALUE_2}},', '};']
        held = [('corner', struct.pack('<2f', 1, 2)), ('spots', struct.pack('<3fh2x3fh2x', 0, 9, 0, 1, 0, 0, 0, 5))]
        self.assertEqual(values(lines, *held), (
            '#define VALUE_1 9.0F\n#define VALUE_2 5\n',
            'corner  0x0c000000  8  NJS_POINT2\nVALUE_1  0x0c00000c  4  Float\nVALUE_2  0x0c000024  2  Sint16\n'))

    def test_a_value_stands_alone(self):
        lines = KIND_SOURCE[:4] + ['    {VALUE_1 + 1, VALUE_2, VALUE_3, ring_step},'] + KIND_SOURCE[5:]
        with tree(laid(lines, HELD)), self.assertRaisesRegex(
                SystemExit, r'kinds: VALUE_1 stands alone for one number, not in VALUE_1 \+ 1'):
            bodies()

    def test_a_value_for_a_pointer_fails(self):
        lines = KIND_SOURCE[:5] + ['    {VALUE_4, VALUE_5, VALUE_6, VALUE_7},'] + KIND_SOURCE[6:]
        with tree(laid(lines, HELD)), self.assertRaisesRegex(
                SystemExit, 'kinds: VALUE_7 stands for a pointer, which the source writes itself'):
            bodies()

    def test_an_aggregate_beside_a_value_takes_braces(self):
        lines = ['struct spot { NJS_POINT3 at; Sint16 count; };', '#include "a/values.inc"',
                 'static struct spot spot = {0.0F, 0.0F, 0.0F, VALUE_1};']
        with tree(laid(lines, ('spot', bytes(16)))), self.assertRaisesRegex(
                SystemExit, 'spot: an aggregate whose initializer has no braces, beside a value'):
            bodies()

    def test_more_initializers_than_members_fail(self):
        lines = KIND_SOURCE[:5] + ['    {VALUE_4, VALUE_5, VALUE_6, NULL, NULL},'] + KIND_SOURCE[6:]
        with tree(laid(lines, HELD)), self.assertRaisesRegex(SystemExit, 'more initializers than the 4 its braces hold'):
            bodies()

    def test_a_value_no_initializer_holds_fails(self):
        lines = [*KIND_SOURCE, 'int f(void)', '{', '    return VALUE_7;', '}']
        with tree(laid(lines, HELD)), self.assertRaisesRegex(
                SystemExit, 'VALUE_7 lies in no initializer of a datum it defines'):
            bodies()

    def test_a_function_holds_a_value_in_its_static_and_none_in_its_automatic(self):
        # a function's static, whose value is the number at its member; then a function's automatic array named
        # as a file's datum is, whose value is no number of that datum's, which alone the offsets place
        lines = ['#include "a/values.inc"', 'void f(void)', '{', '    static NJS_POINT2 at = {1.0F, VALUE_1};', '}']
        self.assertEqual(values(lines, ('at', struct.pack('<2f', 1, 2.5))),
                         ('#define VALUE_1 2.5F\n', 'VALUE_1  0x0c000004  4  Float\n'))
        lines = ['#include "a/values.inc"', 'int sample[1] = {123};', 'int f(void)', '{',
                 '    int sample[1] = {VALUE_1};', '    return sample[0];', '}']
        with tree(laid(lines, ('sample', words(123)))):
            with self.assertRaisesRegex(SystemExit, 'VALUE_1 lies in no initializer of a datum it defines'):
                bodies()
            self.assertFalse(GROUP.exists())

    def test_values_are_numbered_from_1_each_once(self):
        head = KIND_SOURCE[:4] + ['    {VALUE_1, VALUE_2, VALUE_3, ring_step},']
        for lines, error in (([*head, '    {VALUE_4, VALUE_5, VALUE_7, NULL},', '};'],
                              'its values are numbered from 1, with none missing'),
                             ([*head, '    {VALUE_1, VALUE_5, VALUE_6, NULL},', '};'],
                              'it writes VALUE_1 2 times, and a value is one number'),
                             (['#define RANGE VALUE_3', *KIND_SOURCE], 'a macro holds a value'),
                             (['#define RANGE /* a comment', ' */ VALUE_3', *KIND_SOURCE], 'a macro holds a value')):
            with self.subTest(error=error), tree({'a.c': '\n'.join(lines) + '\n'}), \
                    self.assertRaisesRegex(SystemExit, error):
                data.value_stubs('a.c', 'values.inc')

    def test_values_and_their_include_come_together(self):
        for lines, held in (([line for line in KIND_SOURCE if 'values.inc' not in line], HELD),
                            (['#include "a/values.inc"', 'static NJS_POINT2 at = {1.0F, 2.0F};'], ('at', bytes(8)))):
            with self.subTest(lines=lines), tree(laid(lines, held)), self.assertRaisesRegex(
                    SystemExit, 'writes values, and includes a/values.inc, or neither'):
                bodies()

    def test_values_cant_name_a_body(self):
        lines = ['static NJS_POINT2 values = {', '#include "a/values.inc"', '};']
        with tree(laid(lines, ('values', bytes(8)))), self.assertRaisesRegex(
                SystemExit, "a/values.inc holds its values, and can't be values's body"):
            bodies()


def table_of(*rows):
    # the text of src/a.c's table with rows
    return ''.join(f'{row}\n' for row in rows)


def texts(*strings):
    # BODIES, its source with a text of 4 bytes, and its stub listing with strings, each a string's rows, from 0x10
    files = dict(BODIES, **stub(table=True, text=True))
    *data_rows, size = stub(table=True)[LISTING].splitlines()
    files[LISTING] = '\n'.join([*data_rows, *(row for string in strings for row in string), size]) + '\n'
    return files


def assembled_automatic():
    # automatic(2), with asmsh's listing: ASSEMBLED's bodies, the two templates, and the code of f that loads them
    files = automatic(2)
    files[LISTING] = assembled_listing([
        *ASSEMBLED, (0x10, 'L41:'), (0x10, ".DATA.L     H'00000000", '00000000'),
        (0x18, 'L40:'), (0x18, ".DATA.L     H'00000000,H'00000000", '0000000000000000'),
        (0, '.SECTION    P,CODE,ALIGN=4'), (0, 'L50:                             ; function: f'),
        (0, 'MOV.L       L51,R2 ; L40', 'D201'), (2, 'MOV.L       L51+4,R3 ; L41', 'D302')])
    return files


# two functions' statics named at, of which the first takes a body
SHARED = (['void f(void)', '{', '    static NJS_POINT2 at = {', '#include "a/at.inc"', '    };', '}',
           'void g(void)', '{', '    static int at = 0;', '}'], ('at', bytes(8)), ('at', bytes(4)))
# a string of TEXT_1's placeholder, and the same string again
PLACEHOLDER = ['D   00000010              L20:', directive(0x10, "H'01", '.DATA.B'), directive(0x11, '4,0', '.DATAB.B')]
AGAIN = ['D   00000018              L21:', directive(0x18, "H'01", '.DATA.B'), directive(0x19, '4,0', '.DATAB.B')]
# the rows of BODIES' two bodies in src/a.c's table, and of an automatic array's template and a text's
BODY_ROWS = ('datum  texlist  D  0x00000000  8', 'datum  table  D  0x00000008  8')
TEMPLATE_ROW, TEXT_ROW = 'template  pair  D  0x00000018  8', 'text  TEXT_1  D  0x00000010  5'


class Tables(unittest.TestCase):
    def test_records_each_named_datum_in_the_listings_order(self):
        with tree(BODIES):
            self.assertEqual(record(), table_of(*BODY_ROWS))

    def test_records_each_of_two_statics_of_one_name(self):
        with tree(laid(*SHARED)):
            self.assertEqual(record(), table_of('datum  at  D  0x00000000  8', 'datum  at  D  0x00000008  4'))

    def test_records_an_automatic_array_at_the_template_its_function_loads(self):
        for case, files in (("SHC's listing", automatic(2)), ("asmsh's", assembled_automatic())):
            with self.subTest(case), tree(files):
                self.assertEqual(record(), table_of(*BODY_ROWS, TEMPLATE_ROW))

    def test_records_a_text_with_its_null_where_its_placeholder_ends_a_string(self):
        # the placeholder alone, and after "ab" in one string
        after = ['D   00000010              L20:', directive(0x10, '"ab"', '.SDATA'),
                 directive(0x12, "H'01", '.DATA.B'), directive(0x13, '4,0', '.DATAB.B')]
        for string, row in ((PLACEHOLDER, TEXT_ROW), (after, 'text  TEXT_1  D  0x00000012  5')):
            with self.subTest(row=row), tree(texts(string)):
                self.assertEqual(record(), table_of(*BODY_ROWS, row))

    def test_reads_no_image_and_none_of_an_images_tables(self):
        files = automatic(2)
        for path in [path for path in files if path == 'TEST.BIN' or path.startswith('config/')]:
            del files[path]
        with tree(files):
            self.assertEqual(record(), table_of(*BODY_ROWS, TEMPLATE_ROW))

    def test_a_table_reads_back_as_the_listing_measured(self):
        with tree(automatic(2)):
            record()
            measured = data.measured(data.Source('src/a.c', READS), Path(LISTING))
            self.assertEqual(measured, Offsets([('texlist', 'D', 0, 8), ('table', 'D', 8, 8)],
                                               {'pair': ('D', 0x18, 8)}, {}))
            self.assertEqual(read(TABLE, 'src/a.c'), measured)

    def test_the_bodies_come_from_the_table_with_no_listing(self):
        # bodies, a text, an automatic array, values, a value beside a body, data that point at each other, and
        # asmsh's listing: each group from the table its listing gives, with the listing gone
        beside = (['struct spot { NJS_POINT3 at; Sint16 count; };', '#include "a/values.inc"',
                   'static NJS_POINT2 corner = {', '#include "a/corner.inc"', '};',
                   'static const struct spot spots[1][2] = {',
                   '    {{{0.0F, VALUE_1, 0.0F}, 1}, {{0.0F}, VALUE_2}},', '};'],
                  ('corner', struct.pack('<2f', 1, 2)), ('spots', struct.pack('<3fh2x3fh2x', 0, 9, 0, 1, 0, 0, 0, 5)))
        pointed = (['struct pair { NJS_POINT3 *at; Sint16 count; };',
                    'static NJS_POINT3 points[2] = {', '#include "a/points.inc"', '};',
                    'static struct pair pairs[2] = {', '#include "a/pairs.inc"', '};'],
                   ('points', struct.pack('<6f', 1, 2, 3, 4, 5, 6)),
                   ('pairs', struct.pack('<Ih2xIh2x', BASE + 12, 1, BASE, 2)))
        both = ['bodies.txt', 'texlist.inc', 'table.inc']
        for case, files, written in (
                ('bodies', BODIES, both),
                ('a text', dict(BODIES, **stub(table=True, text=True)), [*both, 'text.inc']),
                ('an automatic array', automatic(2), [*both, 'pair.inc']),
                ('values', laid(KIND_SOURCE, HELD), ['bodies.txt', 'values.inc']),
                ('a value beside a body', laid(*beside), ['bodies.txt', 'corner.inc', 'values.inc']),
                ('data that point at each other', laid(*pointed), ['bodies.txt', 'points.inc', 'pairs.inc']),
                ('asmsh', dict(BODIES, **{LISTING: assembled_listing(ASSEMBLED)}), both),
                ('asmsh, an automatic array', assembled_automatic(), [*both, 'pair.inc'])):
            with self.subTest(case), tree(files):
                record()
                Path(LISTING).unlink()
                from_table()
                self.assertEqual(sorted(group()), sorted(written))

    def test_a_listing_that_places_no_one_template_or_text_or_gives_another_size_writes_no_table(self):
        # an array of 12 bytes, whose function loads templates of 4 and 8, and one of 8, with both templates of 8;
        # an array named as a datum is; a text whose placeholder ends no string, or two; and table, of 8 bytes,
        # with 4 in the listing
        named, two = automatic(2), automatic(2)
        named['src/a.c'] = named['src/a.c'].replace('pair', 'table')
        two[LISTING] = two[LISTING].replace(directive(0x10, "H'00000000"), directive(0x10, "H'00000000,H'00000000"))
        short = dict(BODIES)
        short[LISTING] = short[LISTING].replace(directive(8, "H'00000000,H'00000000"), directive(8, "H'00000000"))
        for files, problem in (
                (automatic(3), r"src/a\.c: f loads 0 templates of pair's 12 bytes$"),
                (two, r"src/a\.c: f loads 2 templates of pair's 8 bytes$"),
                (named, r'src/a\.c: table names two bodies$'),
                (texts(), r"src/a\.c: its stub build ends 0 strings with TEXT_1's placeholder$"),
                (texts(PLACEHOLDER, AGAIN), r"src/a\.c: its stub build ends 2 strings with TEXT_1's placeholder$"),
                (short, r'src/a\.c: table is 4 bytes in build/stub/src/a\.lis, and 8 as it declares it$')):
            with self.subTest(problem=problem), tree(dict(files, **{str(TABLE): 'old\n'})):
                with self.assertRaisesRegex(SystemExit, problem):
                    record()
                self.assertEqual(TABLE.read_text(), 'old\n')

    def test_a_table_that_differs_from_its_source_gives_no_bodies(self):
        # a row of each kind that gives another size than the source's declaration, array or text, that is
        # missing, or that the source has nothing for; a datum and a template that lie outside the source's rows;
        # and a datum under an automatic array's name; and no row for a datum that holds values. A size, a row that
        # is missing and a row the source has nothing for are the stale table's, and the failure names the table and
        # what writes one
        stale = (r'\. offsets/jp/src/a\.txt records its offsets, and make offsets writes it on x86 Linux; see '
                 r'TOOLCHAIN\.md#stub-and-full-builds$')
        text = dict(BODIES, **stub(table=True, text=True))
        for files, old, new, problem in (
                (BODIES, BODY_ROWS[1], 'datum  table  D  0x00000008  4',
                 r'src/a\.c: table is 8 bytes as it declares it, and its offsets give it 4' + stale),
                (BODIES, f'{BODY_ROWS[1]}\n', '', r'src/a\.c: its offsets give table no place' + stale),
                (BODIES, BODY_ROWS[1], 'datum  table  D  0x00000020  8',
                 r"src/a\.c: table, 0x0c000020 to 0x0c000028, lies outside its D's rows in config/jp/test/splits\.txt$"),
                (automatic(2), TEMPLATE_ROW, 'template  pair  D  0x00000010  4',
                 r'src/a\.c: pair is 8 bytes as it declares it, and its offsets give its template 4' + stale),
                (automatic(2), TEMPLATE_ROW, 'template  pair  D  0x00000020  8',
                 r"src/a\.c: pair, 0x0c000020 to 0x0c000028, lies outside its D's rows in config/jp/test/splits\.txt$"),
                (automatic(2), f'{TEMPLATE_ROW}\n', '', r'src/a\.c: its offsets give pair no template' + stale),
                (automatic(2), TEMPLATE_ROW, f'template  other  D  0x00000010  4\n{TEMPLATE_ROW}',
                 r'src/a\.c: its offsets give other a template, and no automatic array of that name takes a '
                 r'body' + stale),
                (automatic(2), TEMPLATE_ROW, f'datum  pair  D  0x00000010  4\n{TEMPLATE_ROW}',
                 r'src/a\.c: pair names two bodies$'),
                (text, TEXT_ROW, 'text  TEXT_1  D  0x00000010  6',
                 r'src/a\.c: TEXT_1 is 4 bytes long, and its offsets give it and its null 6' + stale),
                (text, f'{TEXT_ROW}\n', '', r'src/a\.c: its offsets give TEXT_1 no place' + stale),
                (text, TEXT_ROW, f'text  TEXT_2  D  0x00000018  5\n{TEXT_ROW}',
                 r'src/a\.c: its offsets place TEXT_2, and it declares no such text' + stale),
                (laid(KIND_SOURCE, HELD), 'datum  kinds  D  0x00000000  24\n', '',
                 r'src/a\.c: its offsets give kinds no place' + stale)):
            with self.subTest(problem=problem), tree(files):
                written = record()
                self.assertIn(old, written)
                TABLE.write_text(written.replace(old, new))
                with self.assertRaisesRegex(SystemExit, problem):
                    from_table()
                self.assertFalse(GROUP.exists())

    def test_a_table_gives_the_bodies_once_its_source_changes_around_them(self):
        # a table records nothing of its source's text: a datum the source comes to name, which takes no body, leaves
        # each row as true as it was
        with tree(BODIES):
            record()
            Path('src/a.c').write_text(BODIES['src/a.c'] + 'int later;\n')
            from_table()
            self.assertTrue(GROUP.exists())

    def test_a_datums_size_is_the_one_its_one_declaration_gives(self):
        # an array of bytes, of records by a macro's extent, and of an array type; a pointer and pointers; then
        # those the source gives no one size: an array with no extent, a name declared twice, a union, a type and
        # an extent nothing defines, and a name it doesn't declare
        lines = ['typedef Float ROW[4];', '#define COUNT 3', 'struct pair { Sint16 a, b; };',
                 'static Uint8 bytes[5];', 'static struct pair grid[2][COUNT];', 'static ROW rows[2];',
                 'static const NJS_POINT3 *at;', 'NJS_POINT3 *ats[COUNT + 1] = {NULL};',
                 'static char name[] = "abc";', 'static int twice;', 'static int twice;',
                 'static union {', '    Sint32 words[2];', '} both;',
                 'static struct missing none;', 'static Uint32 bad[NONE];']
        sizes = {'bytes': 5, 'grid': 24, 'rows': 32, 'at': 4, 'ats': 16, 'name': None, 'twice': None, 'both': None,
                 'none': None, 'bad': None, 'other': None}
        with tree(laid(lines)):
            source = data.Source('src/a.c', READS)
            self.assertEqual({name: source.size(name) for name in sizes}, sizes)


if __name__ == '__main__':
    unittest.main()
