import os
import re
import subprocess
import sys
import unittest
from unittest import mock

import regions
from support import ROOT, cwd, tree

# three regions, in the order of their dates
TABLE = ('# REGION  MACRO  RELEASE  VERSION  PRODUCT  DATED  PARENT\n'
         'jp    REGION_JAPAN  Japan  1.007  HDR-0001  1998-12-10  -\n'
         'mid   REGION_MID    Mid    1.000  M-0001    1999-06-01  late\n'
         'late  REGION_LATE   Late   1.000  L-0001    1999-10-01  -\n')
NAMES = ('jp', 'mid', 'late')


def built(region):
    """An environment whose REGION names region, as make exports it, or holds none for None."""
    return mock.patch.dict(os.environ, {} if region is None else {'REGION': region})


def kept(source, path='src/a.c'):
    """What each of TABLE's regions compiles of source, the text of the source at path: by the region, the words
    view() leaves, each one space from the next."""
    with tree({'config/regions.txt': TABLE}):
        return [' '.join(regions.view(source, path, name).split()) for name in NAMES]


def refused(source, path='src/a.c'):
    """The problem view() fails with on source, the text of the source at path, for TABLE's first region."""
    with tree({'config/regions.txt': TABLE}):
        try:
            regions.view(source, path, 'jp')
        except SystemExit as failed:
            return str(failed)
    return None


class Table(unittest.TestCase):
    def listed(self, text):
        with tree({'config/regions.txt': text}):
            return regions.listed()

    def rejects(self, text, pattern):
        with self.assertRaisesRegex(SystemExit, pattern):
            self.listed(text)

    def test_reads_each_region_in_the_table_s_order(self):
        found = self.listed(TABLE)
        self.assertEqual([region.name for region in found], list(NAMES))
        self.assertEqual(found[1], ('mid', 'REGION_MID', 'Mid', '1.000', 'M-0001', '1999-06-01', 'late'))
        self.assertIsNone(found[0].parent)

    def test_rejects_a_row_out_of_form(self):
        for row in ('jp  REGION_JAPAN  Japan  1.007  HDR-0001  1998-12-10',
                    'JP  REGION_JAPAN  Japan  1.007  HDR-0001  1998-12-10  -',
                    'jp  JAPAN  Japan  1.007  HDR-0001  1998-12-10  -', 'jp  REGION_JAPAN  Japan  1.007  HDR-0001  1998  -',
                    'jp  REGION_JAPAN  Japan  1.007  HDR-0001  1998-12-10  US'):
            with self.subTest(row):
                self.rejects(f'{row}\n',
                             r'config/regions\.txt:1: not a row: REGION MACRO RELEASE VERSION PRODUCT DATED PARENT')

    def test_rejects_a_name_or_a_macro_with_two_rows(self):
        for row in ('jp  REGION_OTHER  Other  1.000  O-0001  1999-01-01  -',
                    'other  REGION_JAPAN  Other  1.000  O-0001  1999-01-01  -'):
            with self.subTest(row):
                self.rejects(TABLE + f'{row}\n', r'config/regions\.txt:5: jp has a row already, with REGION_JAPAN')

    def test_rejects_a_row_dated_before_the_one_above_it(self):
        # a source's tests compare regions by their rows, so the rows keep the discs' order
        self.rejects(TABLE + 'early  REGION_EARLY  Early  1.000  E-0001  1999-09-30  -\n',
                     r"config/regions\.txt:5: dated 1999-09-30, before late's 1999-10-01 above it")

    def test_rejects_a_table_that_names_no_region(self):
        self.rejects('# REGION  MACRO  RELEASE  VERSION  PRODUCT  DATED  PARENT\n',
                     r'config/regions\.txt: names no region')

    def test_rejects_a_parent_no_row_names_and_a_region_that_is_its_own(self):
        row = 'jp  REGION_JAPAN  Japan  1.007  HDR-0001  1998-12-10  {}\n'
        self.rejects(row.format('us'), r"config/regions\.txt: jp's parent is us, and no row names it")
        self.rejects(row.format('jp'), r'config/regions\.txt: jp is a parent of its own, through itself')
        self.rejects(row.format('xx') + 'xx  REGION_LATER  Later  1.000  XX-0001  1999-10-05  jp\n',
                     r'config/regions\.txt: jp is a parent of its own, through xx')


class Build(unittest.TestCase):
    def test_is_japan_s_where_REGION_names_none(self):
        with tree({'config/regions.txt': TABLE}), built(None):
            self.assertEqual(regions.region(), 'jp')
            self.assertEqual(regions.defines(), [('REGION', 0), ('REGION_JAPAN', 0), ('REGION_MID', 1),
                                                 ('REGION_LATE', 2)])

    def test_refuses_an_empty_REGION(self):
        with tree({'config/regions.txt': TABLE}), built(''):
            with self.assertRaisesRegex(SystemExit, r'REGION is empty; config/regions\.txt names jp, mid, late'):
                regions.region()

    def test_is_the_region_REGION_names(self):
        with tree({'config/regions.txt': TABLE}), built('late'):
            self.assertEqual(regions.region(), 'late')
            self.assertEqual(regions.defines()[0], ('REGION', 2))
            self.assertEqual(regions.view('#if REGION > REGION_MID\na\n#endif\n', 'src/a.c'), '\na\n\n')

    def test_gives_a_region_then_each_parent_up_from_it(self):
        with tree({'config/regions.txt': TABLE}), built('mid'):
            self.assertEqual(regions.chain(), ['mid', 'late'])
            self.assertEqual(regions.chain('jp'), ['jp'])
        # a tree with no table has the one region
        with tree({}), built('mid'):
            self.assertEqual(regions.chain(), ['mid'])

    def test_gives_the_regions_a_region_s_text_follows(self):
        # mid takes late's tables, so its text follows late's and Japan's. late's follows Japan's alone, though the
        # table lists mid above it too
        with tree({'config/regions.txt': TABLE}):
            self.assertEqual([regions.before(name) for name in NAMES], [[], ['late', 'jp'], ['jp']])
        with tree({'config/regions.txt': TABLE}), built('late'):
            self.assertEqual(regions.before(), ['jp'])
        # a tree with no table has the one region, which follows none
        with tree({}), built('mid'):
            self.assertEqual(regions.before(), [])

    def test_numbers_the_lines_one_of_some_regions_compiles(self):
        source = 'a\n#if REGION <= REGION_JAPAN\nb\n#elif REGION <= REGION_MID\nc\n#else\nd\n#endif\ne'
        with tree({'config/regions.txt': TABLE}):
            self.assertEqual(regions.held(source, 'src/a.c', ['jp']), {1, 3, 9})
            self.assertEqual(regions.held(source, 'src/a.c', ['late', 'jp']), {1, 3, 7, 9})
            self.assertEqual(regions.held(source, 'src/a.c', []), set())
            # every region compiles each line of a text that tests none
            self.assertEqual(regions.held('a\nb', 'src/a.c', ['mid']), {1, 2})
            self.assertEqual(regions.held('a\nb', 'src/a.c', []), set())

    def test_refuses_a_REGION_with_no_row(self):
        with tree({'config/regions.txt': TABLE}), built('us'):
            with self.assertRaisesRegex(SystemExit, r'us: no such region; config/regions\.txt names jp, mid, late'):
                regions.region()

    def test_the_makefile_and_the_editor_s_flags_take_the_same_default(self):
        # the Makefile's REGION is the tools' DEFAULT, and compile_flags.txt, which an editor reads with no make,
        # defines what a build of it does
        self.assertEqual(re.search(r'(?m)^REGION \?= (.*)$', (ROOT / 'Makefile').read_text())[1], regions.DEFAULT)
        with cwd(ROOT), built(None):
            defined = [f'-D{macro}={value}' for macro, value in regions.defines()]
        flags = (ROOT / 'compile_flags.txt').read_text().split('\n')
        self.assertEqual([flag for flag in flags if flag.startswith('-DREGION')], defined)


class View(unittest.TestCase):
    def test_keeps_a_group_for_the_regions_its_test_holds_for(self):
        for test, holds in (('<=', 'jp mid'), ('>', 'late'), ('==', 'mid'), ('!=', 'jp late')):
            with self.subTest(test):
                found = kept(f'a\n#if REGION {test} REGION_MID\nb\n#endif\nc\n')
                self.assertEqual(found, ['a b c' if name in holds.split() else 'a c' for name in NAMES])

    def test_gives_each_region_the_first_group_that_takes_it(self):
        # #else takes each region no test above it holds for
        source = '#if REGION <= REGION_JAPAN\na\n#elif REGION <= REGION_MID\nb\n#else\nc\n#endif\n'
        self.assertEqual(kept(source), ['a', 'b', 'c'])
        self.assertEqual(kept('#if REGION == REGION_MID\na\n#else\nb\n#endif\n'), ['b', 'a', 'b'])

    def test_reads_a_test_however_its_line_is_spaced(self):
        self.assertEqual(kept('  #  if   REGION>REGION_MID  \r\na\r\n#\tendif\r\n'), ['', '', 'a'])

    def test_empties_a_line_and_keeps_every_other_line_s_number(self):
        # a test's own directives are empty too, and each emptied line keeps its line end
        with tree({'config/regions.txt': TABLE}):
            self.assertEqual(regions.view('a\n#if REGION > REGION_MID\nb\n#else\nc\n#endif\nd\n', 'src/a.c', 'mid'),
                             'a\n\n\n\nc\n\nd\n')
            self.assertEqual(regions.view('a\r\n#if REGION > REGION_MID\r\nb\r\n#endif\r\n', 'src/a.c', 'mid'),
                             'a\r\n\r\n\r\n\r\n')

    def test_gives_a_region_s_text_as_it_runs_with_each_line_s_number(self):
        # without the lines view() empties, so what stands above a line in the region's text stands above it here
        source = 'a\n#if REGION > REGION_MID\nb\n#else\nc\n#endif\nd\n'
        with tree({'config/regions.txt': TABLE}):
            self.assertEqual(regions.run(source, 'src/a.c', 'mid'), ('a\nc\nd\n', [1, 5, 7, 8]))
            self.assertEqual(regions.run(source, 'src/a.c', 'late'), ('a\nb\nd\n', [1, 3, 7, 8]))
        with tree({}):
            self.assertEqual(regions.run('a\nb\n', 'src/a.c'), ('a\nb\n', [1, 2, 3]))

    def test_leaves_every_other_conditional_to_the_compiler(self):
        # one in a group follows the group, and one around a test keeps its directives
        source = ('#ifdef NONMATCHING\n#if REGION > REGION_JAPAN\na\n#ifdef DREAMCAST\nb\n#else\nc\n#endif\n#endif\n'
                  '#else\nd\n#endif\n')
        self.assertEqual(kept(source), ['#ifdef NONMATCHING #else d #endif',
                                        *['#ifdef NONMATCHING a #ifdef DREAMCAST b #else c #endif #else d #endif'] * 2])

    def test_reads_a_test_in_a_group_of_another(self):
        source = '#if REGION > REGION_JAPAN\na\n#if REGION == REGION_LATE\nb\n#else\nc\n#endif\nd\n#endif\n'
        self.assertEqual(kept(source), ['', 'a c d', 'a b d'])

    def test_is_the_text_itself_where_it_names_no_REGION(self):
        # with no table to read
        with tree({}):
            self.assertEqual(regions.view('#if 1\na\n#endif\n', 'src/a.c'), '#if 1\na\n#endif\n')

    def test_refuses_a_test_of_a_macro_no_region_has(self):
        self.assertIn('src/a.c:2: REGION_US: no region of config/regions.txt has this macro',
                      refused('a\n#if REGION > REGION_US\nb\n#endif\n'))

    def test_refuses_a_later_group_that_tests_otherwise(self):
        for later in ('#elif REGION > REGION_MID', '#elif REGION == REGION_MID', '#elif 1', '#elifdef X'):
            with self.subTest(later):
                source = f'#if REGION <= REGION_JAPAN\na\n{later}\nb\n#endif\n'
                self.assertIn("src/a.c:3: a later group of a conditional that tests REGION takes REGION <= a "
                              "region's macro, or none", refused(source))

    def test_refuses_a_test_in_a_conditional_that_opens_with_none(self):
        self.assertIn('src/a.c:3: a test of REGION in a conditional that opens with none',
                      refused('#ifdef X\na\n#elif REGION <= REGION_MID\nb\n#endif\n'))

    def test_ignores_commented_region_directives_like_the_c_preprocessor(self):
        # A #if REGION and #endif inside block comments must not hide live code between them
        source = '/*\n#if REGION > REGION_JAPAN\n*/\nint live(void) { return 1; }\n/*\n#endif\n*/\n'
        with tree({'config/regions.txt': TABLE}):
            self.assertEqual(regions.view(source, 'src/a.c', 'jp'), source)
            self.assertEqual(regions.view(source, 'src/a.c', 'late'), source)

    def test_reads_a_source_from_its_file(self):
        with tree({'config/regions.txt': TABLE, 'src/a.c': b'#if REGION > REGION_JAPAN\n\x83\x41\n#endif\nb\n'}), \
                built('jp'):
            self.assertEqual(regions.viewed('src/a.c', errors='replace'), '\n\n\nb\n')
            self.assertEqual(regions.viewed('src/a.c', 'latin-1'), '\n\n\nb\n')
            with self.assertRaisesRegex(SystemExit, r'src/b\.c: No such file or directory'):
                regions.viewed('src/b.c')


class Assembly(unittest.TestCase):
    def test_reads_asmsh_s_conditionals_in_an_assembly_source(self):
        source = ('        .AIF \\&REGION LE \\&REGION_JAPAN\na\n        .AELIF \\&REGION LE \\&REGION_MID\nb\n'
                  '        .AELSE\nc\n        .AENDI\n')
        self.assertEqual(kept(source, 'src/a.src'), ['a', 'b', 'c'])
        for test, holds in (('GT', 'late'), ('EQ', 'mid'), ('NE', 'jp late'), ('gt', 'late')):
            with self.subTest(test):
                found = kept(f'        .aif \\&REGION {test} \\&REGION_MID\na\n        .aendi\n', 'src/a.src')
                self.assertEqual(found, ['a' if name in holds.split() else '' for name in NAMES])

    def test_leaves_every_other_conditional_to_asmsh(self):
        source = '        .AIF \\&DEBUG EQ 1\na\n        .AELSE\nb\n        .AENDI\n'
        self.assertEqual(kept(source + '; REGION\n', 'src/a.src'), [' '.join((source + '; REGION\n').split())] * 3)

    def test_reads_no_C_directive_in_an_assembly_source(self):
        # nor asmsh's in C
        self.assertEqual(kept('#if REGION > REGION_MID\na\n#endif\n', 'src/a.src')[0],
                         '#if REGION > REGION_MID a #endif')
        self.assertEqual(kept('        .AIF \\&REGION GT \\&REGION_MID\na\n        .AENDI\n')[0],
                         '.AIF \\&REGION GT \\&REGION_MID a .AENDI')

    def test_refuses_a_later_group_that_tests_otherwise(self):
        source = ('        .AIF \\&REGION LE \\&REGION_JAPAN\na\n        .AELIF \\&REGION EQ \\&REGION_MID\nb\n'
                  '        .AENDI\n')
        self.assertIn('src/a.src:3: a later group of a conditional that tests REGION', refused(source, 'src/a.src'))


class CommandLine(unittest.TestCase):
    def run_tool(self, *args, region=None):
        """The status, stdout and stderr of tools/regions.py run with args where config/regions.txt is TABLE and
        src/a.c parts a line for each side of mid, in a build of region."""
        source = 'a\n#if REGION <= REGION_MID\nb\n#else\nc\n#endif\nd\n'
        with tree({'config/regions.txt': TABLE, 'src/a.c': source}) as root, built(region):
            result = subprocess.run([sys.executable, '-B', str(ROOT / 'tools/regions.py'), *args], cwd=root,
                                    stdout=subprocess.PIPE, stderr=subprocess.PIPE, text=True)
        return result.returncode, result.stdout, result.stderr

    def test_prints_the_build_s_defines_as_shc_takes_them(self):
        self.assertEqual(self.run_tool('--defines'), (0, 'REGION=0,REGION_JAPAN=0,REGION_MID=1,REGION_LATE=2\n', ''))
        self.assertEqual(self.run_tool('--defines', region='late'),
                         (0, 'REGION=2,REGION_JAPAN=0,REGION_MID=1,REGION_LATE=2\n', ''))

    def test_prints_the_build_s_region_and_its_parents(self):
        self.assertEqual(self.run_tool('--chain', region='mid'), (0, 'mid late\n', ''))
        self.assertEqual(self.run_tool('--chain'), (0, 'jp\n', ''))

    def test_refuses_a_REGION_with_no_row(self):
        self.assertEqual(self.run_tool('--defines', region='us'),
                         (1, '', 'regions: us: no such region; config/regions.txt names jp, mid, late\n'))

    def test_prints_a_source_as_a_region_compiles_it(self):
        # the region it names, whatever the build's, without the emptied lines
        self.assertEqual(self.run_tool('--view', 'jp', 'src/a.c', region='late'), (0, 'a\nb\nd\n', ''))
        self.assertEqual(self.run_tool('--view', 'late', 'src/a.c'), (0, 'a\nc\nd\n', ''))
        # and with them, so that each line keeps its number
        self.assertEqual(self.run_tool('--lines', 'late', 'src/a.c'), (0, 'a\n\n\n\nc\n\nd\n', ''))
        self.assertEqual(self.run_tool('--view', 'us', 'src/a.c'),
                         (1, '', 'regions: us: no such region; config/regions.txt names jp, mid, late\n'))

    def test_identifies_a_disc_file_from_another_region(self):
        import hashlib
        jp_bytes, late_bytes = b'jp-boot', b'late-boot'
        jp_hash = hashlib.sha256(jp_bytes).hexdigest()
        late_hash = hashlib.sha256(late_bytes).hexdigest()
        files = {
            'config/regions.txt': TABLE,
            'config/jp/SHA256SUMS': f'{jp_hash}  orig/1ST_READ.BIN\n',
            'config/late/SHA256SUMS': f'{late_hash}  orig/1ST_READ.BIN\n',
            'orig/1ST_READ.BIN': late_bytes,
        }
        with tree(files) as root:
            result = subprocess.run(
                [sys.executable, '-B', str(ROOT / 'tools/regions.py'), '--whose', 'orig/1ST_READ.BIN', '--for', 'jp'],
                cwd=root, stdout=subprocess.PIPE, stderr=subprocess.PIPE, text=True,
            )
            self.assertEqual(result.returncode, 0, result.stderr)
            self.assertIn('1ST_READ.BIN of Late 1.000 (L-0001)', result.stdout)
            self.assertIn('run make REGION=late for that disc', result.stdout)
            # Same region produces no hint.
            same = subprocess.run(
                [sys.executable, '-B', str(ROOT / 'tools/regions.py'), '--whose', 'orig/1ST_READ.BIN', '--for', 'late'],
                cwd=root, stdout=subprocess.PIPE, stderr=subprocess.PIPE, text=True,
            )
            self.assertEqual((same.returncode, same.stdout), (0, ''))

    def test_prefers_exact_path_and_reports_ambiguous_cross_region_ties(self):
        # When EU and US share a digest under different directories, exact path selects US over EU's earlier basename
        # match; without a distinguishing path, other() reports ambiguity and points to 1ST_READ.BIN; ties including
        # the current region return no hint.
        shared = 'a' * 64
        reg_table = ('jp  REGION_JAPAN   Japan   1.007  HDR-0001     1998-12-10  -\n'
                     'eu  REGION_EUROPE  Europe  1.003  MK-51000-50  1999-09-09  us\n'
                     'us  REGION_US      US      1.005  MK-51000     1999-10-05  -\n')
        files = {
            'config/regions.txt': reg_table,
            'config/eu/SHA256SUMS': f'{shared}  orig/SONICAD/EV0053.PRS\n',
            'config/us/SHA256SUMS': f'{shared}  orig/SONICADV/EV0053.PRS\n',
        }
        with tree(files):
            self.assertEqual(regions.whose(shared, 'SONICADV/EV0053.PRS'), ('us', 'SONICADV/EV0053.PRS'))
            self.assertEqual(regions.whose(shared, 'SONICAD/EV0053.PRS'), ('eu', 'SONICAD/EV0053.PRS'))
            self.assertEqual(regions.other(shared, 'us', 'SONICADV/EV0053.PRS'), '')
            self.assertEqual(regions.other(shared, 'us', 'EV0053.PRS'), '')
            hint = regions.other(shared, 'jp', 'EV0053.PRS')
            self.assertIn('multiple other regions', hint)
            self.assertIn('1ST_READ.BIN', hint)


if __name__ == '__main__':
    unittest.main()
