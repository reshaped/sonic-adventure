"""SH4ZAM as the tree takes it, as PORTS.md#sh4zam-and-the-runtime says. The Dreamcast port's floats may differ from the
retail game's (ENGINE.md#numbers), so no check holds an entry to the console's bits. A source names an entry that one
of three lists names only where a row of ALLOWED names the source with the entry and says why the call stands, one call
a row: DEFECTS, entries whose SH-4 code at the pin has a defect upstream hasn't fixed; COARSE, approximations whose
error a player could see or feel at the game's calls; and each entry whose page in SH4ZAM's headers says it clobbers
XMTRX, Ninja's current matrix, which a row allows only where the source keeps the caller's XMTRX around the call. A
checkout without make dc's fetch of SH4ZAM skips the check of that list. A row that allows no call fails, and so does
one whose entry no list names. Because make dc compiles game C and SH4ZAM with -ffast-math -ffp-contract=fast
-mno-ieee, FastMath checks that GCC-built sources inspect NaN, infinity and -0.0F through sdk/include/float_bits.h
rather than IEEE builtins, infinity compares or x != x. A body that hands SH4ZAM a caller's matrix as its own type,
which aligns to 8, traps in a build without NDEBUG on one that lies off 8, the push traps on a top of the matrix stack
off 32, whose lines SH4ZAM's store claims, and each runs on where its matrix or top lies on its boundary, as
tests/sh4.py's runs of their link show. GCC refuses a structure that would hold a matrix off 8. The lists hold entries,
and not how a body puts entries together, which review and tests/test_sh4.py's runs hold."""

import itertools
import math
import random
import re
import struct
import subprocess
import unittest
from pathlib import Path
from unittest import mock

import csource
import sh4
import test_ld
import windows
from support import cwd, tree
from test_sh4 import STACK, machine

ROOT = Path(__file__).resolve().parents[1]
# SH4ZAM's headers, as make dc fetches them, and the file the fetch writes last
HEADERS = ROOT / 'tools/sh4zam/include/sh4zam'
FETCHED = ROOT / 'tools/sh4zam/fetched.txt'
# a name of SH4ZAM's: a call names its entry, and so do a call through parentheses, a macro that stands for the entry
# and a function pointer that takes its address
NAME = re.compile(r'\b(?:shz|SHZ)_\w+')
# the entries whose SH-4 code at the pin has a defect upstream hasn't fixed, each with what goes wrong. A pin that
# fixes one takes it off
STALE_DOT3 = ("runs shz_vec3_dot3, whose third FIPR multiplies FR11 by 0 while FR11 still holds the first result, so "
              "an infinite or NaN first result makes the third a NaN")
STALE_DOT2 = ("runs shz_vec2_dot2, whose FIPRs multiply FR10, FR11, FR14 and FR15 by 0 without setting them, so an "
              "infinity or a NaN a caller left there makes a result a NaN")
ONE_FLOAT = ("reaches an apply whose asm names only the matrix's first float as its input, for a matrix off 8, so GCC "
             "may move or drop a store to the other fifteen")
DEFECTS = {
    'shz_vec3_dot3': STALE_DOT3,
    'shz_vec_dot3': STALE_DOT3 + ' for a vector of three floats',
    'shz_quat_transform_vec3': STALE_DOT3,
    'shz_vec3_rotate_dir': STALE_DOT3,
    'shz_vec3_rotate_dir_u16': STALE_DOT3,
    'shz_vec3_rotate': STALE_DOT3,
    'shz_vec3_rotate_u16': STALE_DOT3,
    'shz_vec2_dot2': STALE_DOT2,
    'shz_vec_dot2': STALE_DOT2 + ' for a vector of two floats',
    'shz_mat4x4_transform_vec2': STALE_DOT2,
    'shz_mat4x4_transform_vec2_transpose': STALE_DOT2,
    'shz_mat4x4_determinant': STALE_DOT2,
    'shz_xmtrx_determinant': STALE_DOT2,
    'shz_xmtrx_apply_aligned4_4x4': ONE_FLOAT,
    'shz_xmtrx_apply_reverse_aligned4_4x4': ONE_FLOAT,
    'shz_xmtrx_apply_unaligned_4x4': ONE_FLOAT,
    'shz_xmtrx_apply_reverse_unaligned_4x4': ONE_FLOAT,
    'shz_mat4x4_apply_unaligned': ONE_FLOAT,
    'shz_mat4x4_mult_unaligned': ONE_FLOAT,
    'shz_xmtrx_load_apply_unaligned_4x4': ONE_FLOAT,
}
# the approximations too coarse for a call the game reads, each with its error as SH4ZAM's page gives it, or as its
# polynomial gives it where the page gives none. A row that allows one says what reads the value and why the error
# fits
COARSE = {
    'shz_powf': 'is 5.7% off at an exponent of 1, 40% at 8, and gives powf(1, p) as 1 only for p of 1',
    'shz_pow2f': 'is 5.7% off',
    'shz_pow10f': 'is 3.9% off',
    'shz_expf': 'is 3.9% off',
    'shz_expm1f': 'is shz_expf less 1 for x past 0.1 in size, 3.9% of e to the x off',
    'shz_log2f': 'is 0.0573 off, and gives log2f(1) as 0.0573',
    'shz_logf': 'is 0.0397 off, most of the value for x near 1',
    'shz_log10f': 'is 0.0173 off',
    'shz_log1pf': 'runs shz_logf, 0.0397 off',
    'shz_atanf': 'is a polynomial of two terms, 0.00495 radians off, 52 of Ninja\'s angle units',
    'shz_atanf_unit': 'is a polynomial of two terms, 0.00495 radians off, 52 of Ninja\'s angle units',
    'shz_atanf_q1': 'is a polynomial of two terms, 0.00495 radians off, 52 of Ninja\'s angle units',
}
# the calls the lists would refuse that a source may make, as (path, entry), each with why the call stands
ALLOWED = {
    ('engine/dc/ninja/njMultiMatrix.c', 'shz_xmtrx_apply_unaligned_4x4'):
        "an empty asm on each side of the apply names all sixteen of ms's floats as its inputs, so GCC keeps each store "
        'to ms on its side of the apply',
    ('src/system/present.c', 'shz_mat4x4_inverse_rigid'):
        'view_move stores XMTRX in a local ahead of the inverse and loads it back after, so the current matrix stays',
}
# a doc block of SH4ZAM's, its text, and the name of the function or function-like macro its declaration gives just
# after it, with no comment, ; or { between. SHZ_ACCESS's attributes may stand ahead of the declaration
DOC = re.compile(r'/\*!((?:(?!\*/).)*)\*/(?:(?!/[*/])[^;{])*?\b(shz_\w+)\s*\(', re.S)
# what a page says of an entry that clobbers XMTRX, as SH4ZAM spells it: that it clobbers XMTRX, in any of the
# spellings the pin's pages take, or that its result goes elsewhere though XMTRX is clobbered. An entry that sets
# XMTRX, as its page says, clobbers no matrix of its caller's
CLOBBERS = re.compile(r'\b(?i:clobber)\w*\s+`?XMTRX\b|\bdespite it getting clobbered\b')
# any doc block of SH4ZAM's, and the mark of one that heads a group of entries
BLOCK = re.compile(r'/\*!((?:(?!\*/).)*)\*/', re.S)
GROUP = re.compile(r'\\(?:defgroup|name)\b')
# IEEE-754 classification builtins, compares against infinity, and self-inequality (x != x) that GCC's -ffast-math
# / -ffinite-math-only folds away or deletes; Dreamcast C must inspect bit patterns via sdk/include/float_bits.h
IEEE_BUILTIN = re.compile(r'\b__builtin_(?:isnan|isinf|isfinite|signbit)\b')
INF_TOKEN = r'(?:__builtin_inff\s*\(\s*\)|__builtin_inf\s*\(\s*\)|__builtin_huge_valf\s*\(\s*\)|\bINFINITY\b|\bHUGE_VALF\b)'
INF_COMPARE = re.compile(rf'(?:==|!=|<=|>=|<|>)\s*[+-]?\s*{INF_TOKEN}|{INF_TOKEN}\s*(?:==|!=|<=|>=|<|>)')
SELF_NE = re.compile(r'(?<![.\w>])\b([A-Za-z_]\w*(?:(?:\.|->)[A-Za-z_]\w*)*)\s*!=\s*\1\b(?![.\w([]|->)')
DC_SOURCE_ROOTS = ('src/', 'sdk/', 'modules/', 'events/', 'engine/dc/', 'loader/')
# the bodies that cast a matrix a caller passes to SH4ZAM's shz_mat4x4_t, which aligns to 8: ninja_zam.h's helpers of
# njCalcPoint and njTranslate, which BOUNDARIES compiles into a function each. Each asserts that the matrix lies on 8.
# BOUNDARIES compiles ninja_zam.h's push too, which asserts that the matrix stack's top lies on 32, and defines the
# stack's words the push reads, so it links alone
BOUNDARIES = '''\
#include <ninja.h>

NJS_MATRIX *_nj_current_matrix_ptr_;
Sint32 _max_stack_size_, _stack_size_;

Bool push(NJS_MATRIX *m)
{
    return zam_njPushMatrix(m);
}

void calc_point(NJS_MATRIX *m, NJS_POINT3 *p)
{
    njCalcPoint(m, p, p);
}

void translate(NJS_MATRIX *m, NJS_VECTOR *v)
{
    njTranslateV(m, v);
}
'''
# what a false assertion runs in a build without NDEBUG, sdk/include/assert.h's TRAPA #0xc3, as tests/sh4.py names it
# when it stops a run
TRAP = 'trapa #195'
# where the runs put their matrices, points and vectors, on 64, in 48 words of 0
PLACED = 0x10000
# runs of BOUNDARIES' functions, each as (function, what it is given, its arguments, the stack's top or None, whether a
# build without NDEBUG traps). A matrix 8 past 16 with the point or the vector off 8, and a top 32 past 64 with m off 8,
# run on, so no assertion tests another pointer or more bits than its own; a matrix 4 past 8 and a top 16, 8 or 4 past
# 32 trap, so the push's assertion tests each of the bits a word's address may set below 32
RUNS = (
    ('calc_point', 'the matrix 8 past 16 and the point off 8', (PLACED + 8, PLACED + 0x4C), None, False),
    ('calc_point', 'the matrix 4 past 8 and the point on 8', (PLACED + 4, PLACED + 0x48), None, True),
    ('translate', 'the matrix 8 past 16 and the vector off 8', (PLACED + 8, PLACED + 0x4C), None, False),
    ('translate', 'the matrix 4 past 8 and the vector on 8', (PLACED + 4, PLACED + 0x48), None, True),
    ('push', 'the top 32 past 64 and m off 8', (PLACED + 4,), PLACED + 0x60, False),
    ('push', 'the top 16 past 32 and m on 8', (PLACED + 8,), PLACED + 0x90, True),
    ('push', 'the top 8 past 32 and m on 8', (PLACED + 8,), PLACED + 0x88, True),
    ('push', 'the top 4 past 32 and m on 8', (PLACED + 8,), PLACED + 0x84, True),
)
# declarations that hold an NJS_MATRIX, each with what GCC says of it under make dc's flags, whose -fpack-struct=4
# aligns a member to 4 at most, or None where the declaration compiles: a matrix 4 past a boundary, one that starts
# a structure of 4's alignment, an array of them, a union's, one #pragma pack(8) wraps, and a pointer to one
HOLDERS = (
    ('struct off {\n    int word;\n    NJS_MATRIX matrix;\n};\n',
     "'matrix' offset 4 in 'struct off' isn't aligned to 8"),
    ('struct under {\n    NJS_MATRIX matrix;\n    int word;\n};\n', "alignment 4 of 'struct under' is less than 8"),
    ('struct rows {\n    int word;\n    NJS_MATRIX matrices[2];\n};\n',
     "'matrices' offset 4 in 'struct rows' isn't aligned to 8"),
    ('union either {\n    NJS_MATRIX matrix;\n    int word;\n};\n', "alignment 4 of 'union either' is less than 8"),
    ('#pragma pack(push, 8)\nstruct wrapped {\n    int word;\n    NJS_MATRIX matrix;\n};\n#pragma pack(pop)\n', None),
    ('struct points {\n    int word;\n    NJS_MATRIX *matrix;\n};\n', None),
)


def calls(path, text):
    """Each name of SH4ZAM's in path's text, outside comments and literals, as (path:line, name): a call names its
    entry however it is spelled."""
    code = csource.blanked(text)
    return [(f'{path}:{code.count(chr(10), 0, name.start()) + 1}', name[0]) for name in NAME.finditer(code)]


def clobbering(texts):
    """The entries whose pages in texts, SH4ZAM's headers, say that they clobber XMTRX: each name a declaration
    gives just after a doc block that CLOBBERS matches."""
    return {doc[2] for text in texts for doc in DOC.finditer(text) if CLOBBERS.search(doc[1])}


def unread(text):
    """Each doc block of text, an SH4ZAM header's, that CLOBBERS matches but that heads no group and gives no
    declaration just after it, by its line."""
    read = {doc.start() for doc in DOC.finditer(text)}
    return [text.count('\n', 0, block.start()) + 1 for block in BLOCK.finditer(text)
            if CLOBBERS.search(block[1]) and not GROUP.search(block[1]) and block.start() not in read]


def paged():
    """The entries whose pages in the fetched headers say that they clobber XMTRX."""
    return clobbering(path.read_text() for path in sorted(HEADERS.glob('*.h')))


def refused(found, clobbers=frozenset()):
    """Each of found, as calls() gives them, whose entry DEFECTS, COARSE or clobbers names and no row of ALLOWED
    allows, as path:line: entry: what is wrong with it. A row allows its source's first call of the entry alone, the
    one its reason speaks for."""
    found_refused = []
    allowed = set()
    for at, entry in found:
        row = (at.rpartition(':')[0], entry)
        if row in ALLOWED and row not in allowed:
            allowed.add(row)
            continue
        wrong = [said for said in (DEFECTS.get(entry), COARSE.get(entry),
                                   'clobbers XMTRX, as its page says' if entry in clobbers else None) if said]
        if wrong:
            found_refused.append(f'{at}: {entry} {"; ".join(wrong)}')
    return found_refused


def idle(found, clobbers=None):
    """Each row of ALLOWED whose source calls its entry no more, as found, calls()'s, gives them, and, where clobbers
    is given, each whose entry DEFECTS, COARSE and clobbers all lack, as what to do."""
    called = {(at.rpartition(':')[0], entry) for at, entry in found}
    found_idle = []
    for path, entry in sorted(ALLOWED):
        if (path, entry) not in called:
            found_idle.append(f'tests/test_zam.py: ALLOWED lets {path} call {entry}, which it calls no more: take the '
                              'row out')
        elif clobbers is not None and entry not in DEFECTS and entry not in COARSE and entry not in clobbers:
            found_idle.append(f'tests/test_zam.py: ALLOWED lets {path} call {entry}, which no list refuses: take the '
                              'row out')
    return found_idle


def fast_math_hazards(path, text):
    """Lines in path's NONMATCHING side (outside comments/literals) that use IEEE builtins, infinity compares or
    x != x."""
    ported, _ = windows.matching_side(text, port=True)
    stripped = csource.blanked(ported)
    hits = []
    for lineno, line in enumerate(stripped.splitlines(), 1):
        for kind, pattern in (('IEEE builtin', IEEE_BUILTIN), ('infinity compare', INF_COMPARE),
                              ('self-inequality (x != x)', SELF_NE)):
            match = pattern.search(line)
            if match:
                hits.append(f'{path}:{lineno}: {kind} ({match.group(0).strip()}) under -ffast-math; '
                            'use sdk/include/float_bits.h')
    return hits


def misjudged(image, runs):
    """Each of runs, as RUNS gives them, whose function in image, tests/sh4.py's reading of a link of BOUNDARIES, traps
    where the run says it runs on or runs on where the run says it traps, as what is wrong. A run that stops on
    anything else raises what stopped it."""
    found = []
    for function, said, arguments, top, traps in runs:
        run = sh4.Machine(image)
        run.put(PLACED, [0] * 48)
        if top is not None:
            for name, word in (('_nj_current_matrix_ptr_', top), ('_stack_size_', 1), ('_max_stack_size_', 2)):
                run.put(image.symbols[name], [word])
        try:
            run.call(image.symbols[function], *arguments)
            trapped = False
        except sh4.Unmodeled as stopped:
            if str(stopped).partition(': ')[2] != TRAP:
                raise
            trapped = True
        if trapped != traps:
            found.append(f'{function} {"traps" if trapped else "runs on"} in a build without NDEBUG with {said}: '
                         f'its assertion should {"fail" if traps else "hold"} there')
    return found


def tracked(*patterns):
    """The files git tracks that match patterns."""
    listed = subprocess.run(['git', 'ls-files', '-z', '--', *patterns], stdout=subprocess.PIPE, check=True).stdout
    return [path for path in listed.decode().split('\0') if path]


def fetched(case):
    """Skip case where make dc hasn't fetched SH4ZAM."""
    if not FETCHED.is_file():
        case.skipTest('tools/sh4zam lacks the fetch make dc makes')


def sources():
    """Each name of SH4ZAM's in the sources git tracks, as calls() gives them."""
    found = []
    with cwd(ROOT):
        for path in tracked('*.c', '*.h'):
            text = Path(path).read_text(errors='replace') if Path(path).is_file() else ''
            if 'shz_' in text or 'SHZ_' in text:
                found += calls(path, text)
    return found


class Calls(unittest.TestCase):
    maxDiff = None

    def test_each_source_calls_a_listed_entry_only_where_a_row_allows_it_and_each_row_allows_a_call(self):
        found = sources()
        self.assertTrue(found)
        self.assertEqual(refused(found), [])
        self.assertEqual(idle(found), [])

    def test_each_source_calls_an_entry_that_clobbers_xmtrx_only_where_a_row_allows_it(self):
        # only the fetched pages say which entries clobber XMTRX, and whether a row's entry still needs its row
        fetched(self)
        clobbers = paged()
        found = sources()
        self.assertEqual(refused(found, clobbers), [])
        self.assertEqual(idle(found, clobbers), [])

    def test_names_a_refused_call_and_none_in_a_comment(self):
        text = ('/* shz_powf(x, 2) */\nfloat f(float x, shz_vec3_t a, shz_mat4x4_t *m, shz_mat4x4_t *o)\n{\n'
                '    shz_mat4x4_inverse(m, o);\n'
                '    return shz_vec3_dot3(a, a, a, a).z + shz_powf(x, 2) + shz_sqrtf(x);\n}\n'
                '#define POWER shz_powf\n'
                'float (*const g)(float) = &shz_expf;\nfloat h(float x)\n{\n    return (shz_logf)(x);\n}\n')
        # a macro that stands for an entry, a pointer to one and a call through parentheses name it too
        self.assertEqual(refused(calls('src/a.c', text), {'shz_mat4x4_inverse'}), [
            'src/a.c:4: shz_mat4x4_inverse clobbers XMTRX, as its page says',
            f'src/a.c:5: shz_vec3_dot3 {DEFECTS["shz_vec3_dot3"]}',
            f'src/a.c:5: shz_powf {COARSE["shz_powf"]}',
            f'src/a.c:7: shz_powf {COARSE["shz_powf"]}',
            f'src/a.c:8: shz_expf {COARSE["shz_expf"]}',
            f'src/a.c:11: shz_logf {COARSE["shz_logf"]}'])
        # an entry two lists name gives both
        both = refused(calls('src/a.c', 'shz_mat4x4_mult_unaligned(m, a, b);\n'), {'shz_mat4x4_mult_unaligned'})
        self.assertEqual(both, [f'src/a.c:1: shz_mat4x4_mult_unaligned {ONE_FLOAT}; clobbers XMTRX, as its page says'])

    def test_a_row_allows_one_call_in_its_own_source_alone(self):
        text = 'void f(const float *m)\n{\n    shz_xmtrx_apply_unaligned_4x4(m);\n}\n'
        self.assertEqual(refused(calls('engine/dc/ninja/njMultiMatrix.c', text)), [])
        self.assertEqual(refused(calls('engine/dc/ninja/njRotate.c', text)),
                         [f'engine/dc/ninja/njRotate.c:3: shz_xmtrx_apply_unaligned_4x4 {ONE_FLOAT}'])
        # a second call in the row's source takes no part of the row's reason
        twice = text.replace('m);\n}', 'm);\n    shz_xmtrx_apply_unaligned_4x4(m + 1);\n}')
        self.assertEqual(refused(calls('engine/dc/ninja/njMultiMatrix.c', twice)),
                         [f'engine/dc/ninja/njMultiMatrix.c:4: shz_xmtrx_apply_unaligned_4x4 {ONE_FLOAT}'])

    @mock.patch.dict(ALLOWED, {('engine/dc/ninja/njMultiMatrix.c', 'shz_xmtrx_apply_unaligned_4x4'): 'it guards ms'},
                     clear=True)
    def test_names_a_row_that_allows_no_call_and_one_whose_entry_no_list_refuses(self):
        row = ('engine/dc/ninja/njMultiMatrix.c', 'shz_xmtrx_apply_unaligned_4x4')
        self.assertEqual(idle([(f'{row[0]}:3', row[1])], set()), [])
        self.assertEqual(idle([('src/a.c:3', row[1])]), [
            f'tests/test_zam.py: ALLOWED lets {row[0]} call {row[1]}, which it calls no more: take the row out'])
        with mock.patch.dict(ALLOWED, {('src/a.c', 'shz_mat4x4_inverse'): 'it keeps XMTRX'}):
            found = [(f'{row[0]}:3', row[1]), ('src/a.c:9', 'shz_mat4x4_inverse')]
            self.assertEqual(idle(found, {'shz_mat4x4_inverse'}), [])
            # unread pages leave the row be, and pages that no more say it clobbers XMTRX name it
            self.assertEqual(idle(found), [])
            self.assertEqual(idle(found, set()), [
                'tests/test_zam.py: ALLOWED lets src/a.c call shz_mat4x4_inverse, which no list refuses: take the row '
                'out'])

    def test_reads_which_entries_a_page_says_clobber_xmtrx(self):
        text = ('/*! \\name Group\n    Some clobber XMTRX, which is undesirable. @{\n*/\n\n'
                '/*! Initializes.\n\n    \\warning This routine clobbers XMTRX.\n*/\n'
                'SHZ_INLINE void shz_a(int x) SHZ_NOEXCEPT;\n\n'
                '/*! Copies.\n\n    \\warning\n    This routine clobberx XMTRX.\n*/\n'
                'SHZ_ACCESS(write_only, 1) SHZ_ACCESS(read_only, 2)\n'
                'SHZ_INLINE void* shz_b(void* dst,\n                    const void* src) SHZ_NOEXCEPT;\n\n'
                '/*! Sets XMTRX.\n\n    \\warning This routine clobbers any previous XMTRX contents.\n*/\n'
                'SHZ_INLINE void shz_c(void) SHZ_NOEXCEPT;\n\n'
                '/*! Multiplies.\n\n    The result is not stored within XMTRX, despite it getting clobbered.\n*/\n'
                ' SHZ_INLINE void shz_d(shz_mat4x4_t* out) SHZ_NOEXCEPT;\n\n'
                '/*! Copies, and keeps XMTRX. */\nSHZ_INLINE void shz_e(void) SHZ_NOEXCEPT;\n\n'
                '/*! Rotates.\n\n    \\warning This routine clobbers `XMTRX`!\n*/\n'
                'SHZ_INLINE shz_vec3_t shz_f(shz_vec3_t v) SHZ_NOEXCEPT;\n\n'
                '/*! Rotates.\n\n    Clobbers XMTRX.\n*/\n'
                'SHZ_INLINE void shz_g(void) SHZ_NOEXCEPT;\n\n'
                '/*! Turns. This routine clobbers XMTRX.\n*/\n//! a note\nSHZ_INLINE void shz_h(void) SHZ_NOEXCEPT;\n')
        self.assertEqual(clobbering([text]), {'shz_a', 'shz_b', 'shz_d', 'shz_f', 'shz_g'})
        # the group's block heads no declaration, and a comment between shz_h's block and its declaration leaves the
        # block unread, which the fetched headers' test names
        self.assertEqual(unread(text), [text.count('\n', 0, text.index('/*! Turns.')) + 1])

    def test_sh4zam_declares_each_listed_entry_and_pages_the_clobbers(self):
        fetched(self)
        declared = ''.join(path.read_text() for path in sorted(HEADERS.rglob('*.h')))
        self.assertEqual([entry for entry in sorted({*DEFECTS, *COARSE})
                          if not re.search(rf'\b{entry}\s*\(', declared)], [])
        self.assertEqual({path.name: unread(path.read_text()) for path in sorted(HEADERS.glob('*.h'))
                          if unread(path.read_text())}, {})
        clobbers = paged()
        self.assertLessEqual({'shz_mat4x4_inverse', 'shz_mat4x4_inverse_rigid', 'shz_mat4x4_rotate_x_u16',
                              'shz_mat4x4_mult', 'shz_mat4x4_transpose', 'shz_mat4x4_copy_unaligned',
                              'shz_sq_memcpy32_1_xmtrx', 'shz_fft', 'shz_xmtrx_apply_store_4x4',
                              'shz_xmtrx_load_apply_store_3x4'}, clobbers)
        self.assertFalse({'shz_mat4x4_copy', 'shz_xmtrx_load_4x4', 'shz_xmtrx_apply_4x4', 'shz_xmtrx_init_lookat',
                          'shz_memcpy4_16'} & clobbers)


class FastMath(unittest.TestCase):
    maxDiff = None

    def test_no_ieee_classification_or_infinity_compares_in_gcc_sources(self):
        with cwd(ROOT):
            hits = []
            for path in tracked('*.c', '*.h'):
                if path.startswith(DC_SOURCE_ROOTS) and Path(path).is_file():
                    hits.extend(fast_math_hazards(path, Path(path).read_text(errors='replace')))
        self.assertEqual(hits, [])

    def test_fast_math_hazard_scanner_flags_deleted_tests_and_ignores_comments(self):
        bad = (
            'int f(float x) {\n'
            '    if (x != x) return 1;\n'
            '    if (x == __builtin_inff()) return 2;\n'
            '    if (__builtin_fabsf(x) < INFINITY) return 3;\n'
            '    return __builtin_isnan(x) + __builtin_signbit(x);\n'
            '}\n'
        )
        hits = fast_math_hazards('src/example.c', bad)
        self.assertEqual(len(hits), 4)
        clean = '/* x != x; x == __builtin_inff(); __builtin_isnan(x) */\nfloat y = INFINITY;\n'
        self.assertEqual(fast_math_hazards('src/example.c', clean), [])

    def test_zam_h_compiles_under_make_dc_fast_math_flags(self):
        test_ld.toolchain(('bin/sh-elf-gcc',))
        fetched(self)
        with tree({'consumer.c': '#include <zam.h>\n'}) as root:
            argv = ('bin/sh-elf-gcc', *test_ld.flags(), '-Isdk/include', '-Isrc', '-I.', '-fsyntax-only',
                    str(root / 'consumer.c'))
            test_ld.run(*argv, root=ROOT)

    def test_compiles_the_tree_and_sh4zam_with_the_same_arctangent_dots_and_fast_math(self):
        # the seven-term arctangent, FIPR dots/squared lengths, and -ffast-math -ffp-contract=fast -mno-ieee
        for flags in (test_ld.flags(), test_ld.flags('GCC_SH4ZAM_FLAGS')):
            self.assertEqual([flag for flag in flags if flag.startswith('-DSHZ_')],
                             ['-DSHZ_ATAN2F_TERMS=7', '-DSHZ_SH4_DOT_FIPR'])
            self.assertIn('-ffast-math', flags)
            self.assertIn('-ffp-contract=fast', flags)
            self.assertIn('-mno-ieee', flags)


# Uninitialized NONMATCHING-only statics in modules/ whose safety in unzeroed overlay .bss has been audited:
# each is written whole before any read (never tested against 0 or NULL before its first write).
ALLOWED_OVERLAY_BSS = {
    ('modules/adv00/traffic.c', 'car_mark'),
    ('modules/b_chaos2/ball.c', 'last'),
    ('modules/stg01/sea.c', 'beach_sea_grid_dirty'),
    ('modules/stg03/cart.c', 'cart_wheels_shown'),
    ('modules/stg09/flies.c', 'found_flies'),
    ('modules/stg09/flies.c', 'found_boxes'),
    ('modules/stg09/pirate_a.c', 'pirate_a_shadow'),
    ('modules/stg09/pirate_b.c', 'pirate_b_shadow'),
    ('modules/stg09/pirate_c.c', 'pirate_c_shadow'),
    ('modules/stg09/pirate_s.c', 'pirate_s_shadow'),
}
STATIC_BSS_DECL = re.compile(r'^\s*static\b[^=()]*?\b([A-Za-z_]\w*)\s*(?:\[[^\]]*\])*\s*;')


class OverlayBss(unittest.TestCase):
    """Overlay .bss is not zeroed on load (tools/memory.py, config/gcc.mk); port-only statics in modules/ must carry
    an explicit initializer (e.g. = {0}, which -fno-zero-initialized-in-bss places in .data) unless audited here."""

    def test_no_uninitialized_nonmatching_statics_in_modules(self):
        unexpected = []
        seen = set()
        for path in sorted((ROOT / 'modules').rglob('*.c')):
            rel = path.relative_to(ROOT).as_posix()
            text = path.read_text(errors='replace')
            port_lines = windows.matching_side(text, port=True)[0].splitlines()
            match_lines = windows.matching_side(text, port=False)[0].splitlines()
            for lineno, (pl, ml) in enumerate(zip(port_lines, match_lines), 1):
                if pl == ml:
                    continue
                m = STATIC_BSS_DECL.match(pl)
                if not m:
                    continue
                key = (rel, m.group(1))
                seen.add(key)
                if key not in ALLOWED_OVERLAY_BSS:
                    unexpected.append(
                        f'{rel}:{lineno}: uninitialized NONMATCHING static {m.group(1)!r} sits in unzeroed '
                        'overlay .bss; add = {0} (so -fno-zero-initialized-in-bss places it in .data)'
                    )
        self.assertEqual(unexpected, [])
        self.assertEqual(ALLOWED_OVERLAY_BSS - seen, set())


class Alignment(unittest.TestCase):
    maxDiff = None

    def test_a_build_without_ndebug_traps_where_a_caller_hands_sh4zam_a_matrix_off_8(self):
        # an NJS_MATRIX aligns to 8 in make dc, as shz_mat4x4_t does, and sdk/include/njtypes.h says what keeps one
        # there. Each body that casts a caller's matrix to SH4ZAM's type asserts it, which a build without NDEBUG
        # checks, as config/gcc.mk says. The push's two stores claim the slots' lines by MOVCA.L, which a top off 32
        # would let take bytes past the slot. tests/sh4.py runs each function of the build's link
        test_ld.toolchain(('bin/sh-elf-gcc', 'bin/sh-elf-objdump'))
        fetched(self)
        compiled = test_ld.flags()
        checked = [flag for flag in compiled if flag != '-DNDEBUG']
        self.assertNotEqual(checked, compiled)
        with tree({'boundaries.c': BOUNDARIES}) as root:
            test_ld.run('bin/sh-elf-gcc', *checked, '-Isdk/include', '-Isrc', '-I.', '-nostdlib', '-Wl,-e,_push',
                        '-o', str(root / 'checked.elf'), str(root / 'boundaries.c'), root=ROOT)
            image = sh4.Image.linked(test_ld.TOOLCHAIN / 'bin/sh-elf-objdump', root / 'checked.elf')
            self.assertEqual(misjudged(image, RUNS), [])

    def test_gcc_refuses_a_structure_that_holds_a_matrix_off_8(self):
        # -fpack-struct=4 would put a structure's matrix on 4, and a body handed its address would give SH4ZAM a
        # matrix off 8. sdk/include/njtypes.h has GCC warn of the structure, and make dc fails on a warning
        test_ld.toolchain(('bin/sh-elf-gcc',))
        fetched(self)
        compiled = test_ld.flags()
        with tree({}) as root:
            for text, said in HOLDERS:
                (root / 'holder.c').write_text(f'#include <ninja.h>\n\n{text}')
                argv = ('bin/sh-elf-gcc', *compiled, '-Isdk/include', '-Isrc', '-I.', '-fsyntax-only',
                        str(root / 'holder.c'))
                if said is None:
                    test_ld.run(*argv, root=ROOT)
                    continue
                with self.assertRaises(AssertionError, msg=text) as raised:
                    test_ld.run(*argv, root=ROOT)
                self.assertIn(f'error: {said} [-Werror=if-not-aligned]', str(raised.exception))

    def test_names_a_trap_on_another_pointer_on_a_matrix_on_8_or_on_other_bits(self):
        # GCC's guard of the matrix in R4: a test of its low three bits, and a branch past the trap where they are 0,
        # run as calc_point is in RUNS
        guard = ['mov r4,r0', 'tst #7,r0', 'bt 8', 'trapa #195', '8: rts', 'nop']
        on, off = RUNS[:2]

        def judged(lines):
            image = machine(lines).image
            image.symbols = {'calc_point': 0}
            return misjudged(image, [on, off])
        self.assertEqual(judged(guard), [])
        holds = f'calc_point traps in a build without NDEBUG with {on[1]}: its assertion should hold there'
        fails = f'calc_point runs on in a build without NDEBUG with {off[1]}: its assertion should fail there'
        # a guard of the point in R5, one whose branch takes the trap where the matrix lies on 8, and guards of the
        # low two bits and of the low four
        for old, new, said in (('r4,r0', 'r5,r0', [holds, fails]), ('bt 8', 'bf 8', [holds, fails]),
                               ('#7,r0', '#3,r0', [fails]), ('#7,r0', '#15,r0', [holds])):
            self.assertEqual(judged([line.replace(old, new) for line in guard]), said, new)


# plain C !(a > b) and a <= b under stock GCC -ffast-math -mno-ieee, each as a value and as a branch
COMPARED = """\
#include <sg_xpt.h>

int c_value(Float a, Float b)
{
    return !(a > b);
}

int c_branch(Float a, Float b)
{
    if (!(a > b)) {
        return 7;
    }
    return 3;
}

int le_value(Float a, Float b)
{
    return a <= b;
}

int le_branch(Float a, Float b)
{
    if (a <= b) {
        return 7;
    }
    return 3;
}
"""
# the levels make dc compiles game C at, after GCCFLAGS' -Os: GCC_HOT's -O2, and the model walk's -O3
LEVELS = ([], ['-O2'], ['-O3', '-fno-unswitch-loops', '-fno-split-paths'])
# the floats a compare meets: each zero, 1 and -1, the largest float of each sign, each infinity, and the console's
# NaN and a signaling one, whose fraction's top bit is set, each of either sign
COMPARED_WORDS = (0, sh4.SIGN, 0x3F800000, 0xBF800000, sh4.LARGEST, sh4.LARGEST | sh4.SIGN, sh4.INFINITY,
                  sh4.INFINITY | sh4.SIGN, sh4.NAN, sh4.NAN | sh4.SIGN, 0x7FC00000, 0xFFC00000)


class Compare(unittest.TestCase):
    """Plain C !(a > b) and a <= b under make dc's -ffast-math -mno-ieee flags, at each level, as a value and as a
    branch: each compiles to FCMP/GT alone with zero calls (no libgcc __unordsf2) and holds where FCMP/GT finds a no
    greater than b, including NaN on either side."""

    def test_negated_compare_emits_fcmp_gt_with_no_unordsf2_call(self):
        test_ld.toolchain(('bin/sh-elf-gcc', 'bin/sh-elf-objdump'))
        with tree({'compared.c': COMPARED}) as root:
            for level in LEVELS:
                test_ld.run('bin/sh-elf-gcc', *test_ld.flags(), *level, '-Isdk/include', '-nostdlib',
                            '-Wl,-e,_c_value', '-o', str(root / 'compared.elf'), str(root / 'compared.c'),
                            '-lgcc', root=ROOT)
                image = sh4.Image.linked(test_ld.TOOLCHAIN / 'bin/sh-elf-objdump', root / 'compared.elf')
                starts = sorted(set(image.symbols.values()))
                called = {}
                cmps = {}
                for name in ('c_value', 'c_branch', 'le_value', 'le_branch'):
                    start = image.symbols[name]
                    image.instruction(start)
                    next_starts = [s for s in starts if s > start]
                    end = next_starts[0] if next_starts else max(image.read) + 2
                    called[name] = [address for address in image.read
                                    if start <= address < end
                                    and image.instruction(address)[0] in ('jsr', 'bsr', 'bsrf')] != []
                    cmps[name] = [image.instruction(address)[0] for address in image.read
                                  if start <= address < end
                                  and image.instruction(address)[0].startswith('fcmp/')]
                self.assertEqual(called, {'c_value': False, 'c_branch': False, 'le_value': False,
                                          'le_branch': False}, level)
                self.assertEqual(cmps, {'c_value': ['fcmp/gt'], 'c_branch': ['fcmp/gt'],
                                        'le_value': ['fcmp/gt'], 'le_branch': ['fcmp/gt']}, level)
                self.assertNotIn('__unordsf2', image.symbols)
                for (a, b), shape in itertools.product(itertools.product(COMPARED_WORDS, repeat=2),
                                                       ('value', 'branch')):
                    with self.subTest(level=level, a=f'{a:#010x}', b=f'{b:#010x}', shape=shape):
                        found = []
                        for name in (f'c_{shape}', f'le_{shape}'):
                            run = sh4.Machine(image)
                            run.r[15] = STACK
                            run.front[4], run.front[5] = a, b
                            found.append(run.call(image.symbols[name]))
                        held = {'value': (0, 1), 'branch': (3, 7)}[shape][1 - sh4.fcmp_gt(a, b)]
                        self.assertEqual(found, [held, held])


FLOAT_BITS_CHECK = """\
#include <float_bits.h>
#include <math.h>
#include <mathf.h>

int is_nan_of(float x) { return float_is_nan(x); }
int is_inf_of(float x) { return isinf(x); }
int sign_of(float x) { return float_sign_bit(x); }
float asin_of(float x) { return asinf(x); }
float acos_of(float x) { return acosf(x); }
float atan2_of(float y, float x) { return atan2f(y, x); }
"""


class FloatBitsAndUnfused(unittest.TestCase):
    """Bit-level NaN/Inf/sign helpers, runtime arc functions under -ffast-math, and GCC_UNFUSED polygon_normal_unfused."""

    def test_float_bits_and_runtime_arcs_preserve_nan_inf_and_neg_zero_under_fast_math(self):
        test_ld.toolchain(('bin/sh-elf-gcc', 'bin/sh-elf-objdump'))
        fetched(self)
        with tree({'bits.c': FLOAT_BITS_CHECK}) as root:
            test_ld.run('bin/sh-elf-gcc', *test_ld.flags(), '-O2', '-Isdk/include', '-Isrc', '-I.', '-nostdlib',
                        '-Wl,-e,_is_nan_of', '-o', str(root / 'bits.elf'),
                        str(root / 'bits.c'), 'sdk/runtime/asinf.c', 'sdk/runtime/acosf.c', 'sdk/runtime/atan2f.c',
                        '-lgcc', root=ROOT)
            image = sh4.Image.linked(test_ld.TOOLCHAIN / 'bin/sh-elf-objdump', root / 'bits.elf')

            def call1(name, word):
                run = sh4.Machine(image)
                run.r[15] = STACK
                run.front[4] = word
                return run.call(image.symbols[name]), run.front[0]

            def call2(name, y, x):
                run = sh4.Machine(image)
                run.r[15] = STACK
                run.front[4], run.front[5] = y, x
                run.call(image.symbols[name])
                return run.front[0]

            for word in (sh4.NAN, sh4.NAN | sh4.SIGN, 0x7FC00000, 0xFFC00000):
                self.assertEqual(call1('is_nan_of', word)[0], 1, hex(word))
                self.assertEqual(call1('is_inf_of', word)[0], 0, hex(word))
                self.assertGreater(call1('asin_of', word)[1] & ~sh4.SIGN, sh4.INFINITY, hex(word))
                self.assertGreater(call1('acos_of', word)[1] & ~sh4.SIGN, sh4.INFINITY, hex(word))
                self.assertGreater(call2('atan2_of', word, 0x3F800000) & ~sh4.SIGN, sh4.INFINITY, hex(word))
                self.assertGreater(call2('atan2_of', 0x3F800000, word) & ~sh4.SIGN, sh4.INFINITY, hex(word))
            for word in (sh4.INFINITY, sh4.INFINITY | sh4.SIGN):
                self.assertEqual(call1('is_nan_of', word)[0], 0, hex(word))
                self.assertEqual(call1('is_inf_of', word)[0], 1, hex(word))
            self.assertEqual(call1('sign_of', 0)[0], 0)
            self.assertEqual(call1('sign_of', sh4.SIGN)[0], 1)
            # atan2f(-0.0F, 1.0F) preserves -0.0F; atan2f(-0.0F, -1.0F) == -pi;
            # origin (±0.0F, ±0.0F) follows the SHC-compatible ±0.0F exception
            self.assertEqual(call2('atan2_of', sh4.SIGN, 0x3F800000), sh4.SIGN)
            self.assertEqual(call2('atan2_of', 0, 0x3F800000), 0)
            self.assertEqual(call2('atan2_of', 0, 0), 0)
            self.assertEqual(call2('atan2_of', sh4.SIGN, 0), sh4.SIGN)
            self.assertEqual(call2('atan2_of', 0, sh4.SIGN), 0)
            self.assertEqual(call2('atan2_of', sh4.SIGN, sh4.SIGN), sh4.SIGN)
            neg_pi_word = call2('atan2_of', sh4.SIGN, 0xBF800000)
            self.assertEqual(neg_pi_word & sh4.SIGN, sh4.SIGN)
            self.assertAlmostEqual(struct.unpack('<f', struct.pack('<I', neg_pi_word))[0], -math.pi, delta=2e-6)

    def test_unfused_polygon_normal_emits_zero_fmacs_and_exact_zero_on_flat_z_face(self):
        test_ld.toolchain(('bin/sh-elf-gcc', 'bin/sh-elf-objdump'))
        # verify the target-specific make rule itself applies GCC_UNFUSED without -flto
        make = 'gmake' if subprocess.run(['which', 'gmake'], capture_output=True).returncode == 0 else 'make'
        recipe = subprocess.run([make, '-B', '-n', 'build/dc/engine/dc/unfused.o'],
                                cwd=ROOT, check=True, capture_output=True, text=True).stdout
        self.assertIn('-fno-fast-math', recipe)
        self.assertIn('-ffp-contract=off', recipe)
        self.assertNotIn('-flto', recipe)
        with tree({}) as root:
            test_ld.run('bin/sh-elf-gcc', *test_ld.flags(), *test_ld.flags('GCC_UNFUSED'),
                        '-Isdk/include', '-Isrc', '-I.', '-nostdlib', '-Wl,-e,_polygon_normal_unfused',
                        '-o', str(root / 'unfused.elf'), 'engine/dc/unfused.c', root=ROOT)
            image = sh4.Image.linked(test_ld.TOOLCHAIN / 'bin/sh-elf-objdump', root / 'unfused.elf')
            start = image.symbols['polygon_normal_unfused']
            image.instruction(start)
            fmacs = [addr for addr in image.read
                     if addr >= start and image.instruction(addr)[0] == 'fmac']
            self.assertEqual(fmacs, [])
            # flat z-axis face: (0.1, 0.2, 0), (0.4, 0.8, 0), (0.7, 1.4, 1) -> uy*vx - ux*vy == 0.0F exactly
            run = sh4.Machine(image)
            run.r[15] = STACK
            p0, p1, p2, out = 0x10000, 0x10010, 0x10020, 0x10030
            for base, pts in ((p0, (0.1, 0.2, 0.0)), (p1, (0.4, 0.8, 0.0)), (p2, (0.7, 1.4, 1.0))):
                for i, val in enumerate(pts):
                    run.store(base + i * 4, struct.unpack('<I', struct.pack('<f', val))[0], 4)
            run.r[4], run.r[5], run.r[6], run.r[7] = p0, p1, p2, out
            run.call(start)
            self.assertEqual(run.load(out + 8, 4) & ~sh4.SIGN, 0)


# floorf, ceilf, njRoundOff and njTan as game C calls them, inline: mathf.h's shz_floorf and shz_ceilf, and
# ninja_zam.h's shz_truncf and shz_sincos_tanf
ROUNDED = """\
#include <mathf.h>
#include <ninja.h>

Float floor_of(Float x)
{
    return floorf(x);
}

Float ceil_of(Float x)
{
    return ceilf(x);
}

Float round_off(Float n)
{
    return njRoundOff(n);
}

Float tan_of(Angle n)
{
    return njTan(n);
}
"""
# the floats the roundings meet: zeros, denormals, infinities and NaNs of either sign, the largest float, and
# fractions, whole numbers, 2^23 and past it of either sign
ROUNDED_WORDS = (0, sh4.SIGN, 1, 1 | sh4.SIGN, 0x007FFFFF, 0x807FFFFF, sh4.INFINITY, sh4.INFINITY | sh4.SIGN, sh4.NAN,
                 sh4.NAN | sh4.SIGN, 0x7FC00000, 0xFFC00000, sh4.LARGEST, sh4.LARGEST | sh4.SIGN,
                 *(struct.unpack('<I', struct.pack('<f', sign * size))[0] for sign in (1.0, -1.0) for size in
                   (0.25, 0.5, 0.999, 1.0, 1.5, 2.0, 2.5, 3.75, 99.5, 2.0 ** 23 - 0.5, 2.0 ** 23, 2.0 ** 23 + 2,
                    2.0 ** 31, 3e9, 1e20)))


def rounded(word, how):
    """What the port's floorf, ceilf or njRoundOff gives for the float word, by how, math.floor, math.ceil or
    math.trunc: word itself for a NaN, an infinity or a magnitude of 2^23 or more, +0 for a zero or a denormal, which
    FPSCR.DN takes for a zero, and else the whole number how gives, a zero +0."""
    if word & sh4.INFINITY == sh4.INFINITY or word & ~sh4.SIGN >= 0x4B000000:
        return word
    if not word & sh4.INFINITY:
        return 0
    whole = how(struct.unpack('<f', struct.pack('<I', word))[0])
    return struct.unpack('<I', struct.pack('<f', whole))[0] if whole else 0


class Ninja(unittest.TestCase):
    """floorf, ceilf, njRoundOff and njTan, which game C runs inline through SH4ZAM, compiled from ROUNDED under make
    dc's flags at each of LEVELS and run in tests/sh4.py's reading of their link. floorf, ceilf and njRoundOff give
    the whole number below, above or toward zero of each fraction and whole number of either sign, a zero and a
    denormal +0, and return a float of 2^23 or more in size, an infinity and a NaN as they are, since their >= holds
    for a NaN under -mno-ieee. njTan lies within 2^-20 of FSCA's sine over its cosine at every Angle, and gives an
    infinity of the sine's sign at each quarter turn, whose cosine FSCA gives as +0."""

    @classmethod
    def setUpClass(cls):
        test_ld.toolchain(('bin/sh-elf-gcc', 'bin/sh-elf-objdump'))
        if not FETCHED.is_file():
            raise unittest.SkipTest('tools/sh4zam lacks the fetch make dc makes')
        # tests/sh4.py reads a link's instructions as a run meets them, so the links stay until the class ends
        cls.links = tree({'rounded.c': ROUNDED})
        root = cls.links.__enter__()
        cls.images = {}
        for number, level in enumerate(LEVELS):
            linked = root / f'rounded{number}.elf'
            test_ld.run('bin/sh-elf-gcc', *test_ld.flags(), *level, '-Isdk/include', '-Isrc', '-I.', '-nostdlib',
                        '-Wl,-e,_floor_of', '-o', str(linked), str(root / 'rounded.c'), '-lgcc', root=ROOT)
            cls.images[' '.join(level) or '-Os'] = sh4.Image.linked(test_ld.TOOLCHAIN / 'bin/sh-elf-objdump', linked)

    @classmethod
    def tearDownClass(cls):
        cls.links.__exit__(None, None, None)

    @staticmethod
    def run_one(image, name, word):
        """What image's function name leaves in FR0, given word in R4 and FR4."""
        run = sh4.Machine(image)
        run.r[15] = STACK
        run.front[4] = word
        run.call(image.symbols[name], word)
        return run.front[0]

    def rounds(self, name, how):
        rand = random.Random(86)
        words = list(ROUNDED_WORDS) + [struct.unpack('<I', struct.pack('<f', rand.uniform(-1.0, 1.0) *
                                                                       10 ** rand.uniform(-3, 8)))[0]
                                       for _ in range(200)]
        for level, image in self.images.items():
            found = [f'{name} {word:#010x} at {level}: {given:#010x}' for word in words
                     for given in (self.run_one(image, name, word),) if given != rounded(word, how)]
            self.assertEqual(found[:5], [])

    def test_floorf_and_ceilf_round_as_c_s_but_a_zero_s_sign(self):
        self.rounds('floor_of', math.floor)
        self.rounds('ceil_of', math.ceil)

    def test_njroundoff_rounds_toward_zero_as_c_s_truncf_but_a_zero_s_sign(self):
        self.rounds('round_off', math.trunc)

    def test_njtan_lies_within_2_20_of_fsca_s_sine_over_its_cosine(self):
        for level, image in self.images.items():
            found, worst = [], 0.0
            for angle in range(0, 0x10000, 1 if level == '-Os' else 61):
                sine, cosine = sh4.fsca(angle)
                tangent = self.run_one(image, 'tan_of', angle)
                if cosine & ~sh4.SIGN == 0:
                    if cosine or tangent != sh4.INFINITY | (sine & sh4.SIGN):
                        found.append(f'tan_of {angle:#x} at {level}: {tangent:#010x} for a cosine {cosine:#010x}')
                    continue
                wanted = (struct.unpack('<f', struct.pack('<I', sine))[0] /
                          struct.unpack('<f', struct.pack('<I', cosine))[0])
                got = struct.unpack('<f', struct.pack('<I', tangent))[0]
                worst = max(worst, abs(got - wanted) / abs(wanted) if wanted else abs(got))
            self.assertEqual(found[:5], [], level)
            self.assertLess(worst, 2 ** -20, level)
