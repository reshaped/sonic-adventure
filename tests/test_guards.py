import unittest

import guards
from support import tree

# a header and a source that test each switch by #ifdef, one with an #else, one nested in the other
FILES = {'sdk/include/late.h': '#ifndef LATE_H\n#define LATE_H\n#ifdef NONMATCHING\nint late;\n#endif\n#endif\n',
         'src/a.c': ('#include <late.h>\n#ifdef NONMATCHING\nint a;\n#else\nint b;\n#endif\n'
                     '#ifdef DREAMCAST\n#ifdef NONMATCHING\nint d;\n#endif\n#endif\n')}
# the rule a problem with a conditional's test says, guards.RULE
RULE = 'a guard tests NONMATCHING or DREAMCAST'


def check(files):
    """guards.py's problems with the files, a {path: text} map, each named to it, each without the tool's name."""
    with tree(files):
        try:
            guards.main(sorted(files))
        except SystemExit as failed:
            return [line.split(': ', 1)[1] for line in str(failed).splitlines()]
    return []


class Spellings(unittest.TestCase):
    def test_takes_an_ifdef_of_each_switch_with_an_else(self):
        self.assertEqual(check(FILES), [])

    def test_refuses_any_other_test_of_a_switch(self):
        for test in ('#ifndef NONMATCHING', '#if defined(DREAMCAST)', '#if NONMATCHING', '#ifdef X\n#elifdef DREAMCAST',
                     '#ifdef X\n#elifndef NONMATCHING', '#ifdef X\n#elif defined DREAMCAST'):
            with self.subTest(test):
                source = f'{test}\nint e;\n#endif\n'
                self.assertRegex('\n'.join(check({**FILES, 'src/e.c': source})),
                                 rf'src/e\.c:{test.count(chr(10)) + 1}: #\w+ of \w+: {RULE} by #ifdef alone')

    def test_refuses_an_elif_in_an_ifdef_of_a_switch(self):
        for later in ('#elif 1', '#elifdef X', '#elifndef X'):
            with self.subTest(later):
                source = f'#ifdef DREAMCAST\nint e;\n{later}\nint f;\n#endif\n'
                self.assertIn(f'src/e.c:3: #{later[1:].split()[0]} in an #ifdef of DREAMCAST, whose one other group '
                              'is #else', check({**FILES, 'src/e.c': source}))

    def test_refuses_a_conditional_that_names_matching_port_gcc_or_clang(self):
        for test in ('#ifdef MATCHING', '#ifdef PORT', '#ifdef GCC', '#ifndef __clang__', '#if defined(__clang__)',
                     '#ifdef X\n#elifdef GCC', '#ifdef X\n#elif defined MATCHING'):
            with self.subTest(test):
                source = f'{test}\nint e;\n#endif\n'
                self.assertRegex('\n'.join(check({**FILES, 'src/e.c': source})),
                                 rf'src/e\.c:{test.count(chr(10)) + 1}: #\w+ of (MATCHING|PORT|GCC|__clang__): '
                                 f'{RULE}$')

    def test_refuses_a_definition_of_a_switch(self):
        for directive in ('#define NONMATCHING', '#define DREAMCAST 1', '#undef NONMATCHING', '#undef DREAMCAST'):
            with self.subTest(directive):
                self.assertEqual(check({**FILES, 'src/e.c': f'{directive}\n'}),
                                 [f"src/e.c:1: #{directive[1:].split()[0]} of {directive.split()[1]}: only a build's "
                                  'flags define it'])


# three regions, in the order of their dates
TABLE = ('jp    REGION_JAPAN  Japan  1.007  HDR-0001  1998-12-10  -\n'
         'mid   REGION_MID    Mid    1.000  M-0001    1999-06-01  -\n'
         'late  REGION_LATE   Late   1.000  L-0001    1999-10-01  -\n')
# the rule a problem with a test of REGION says, guards.FORMS
FORMS = "a test of REGION is REGION <=, >, == or != a region's macro, alone on its line"
LATER = ("a later group of a conditional that tests REGION takes REGION <= a later region's macro than the test "
         'above it')
BY_LINES = 'tools/regions.py reads the conditionals of a file that tests REGION by its lines'


def regional(source, path='src/e.c'):
    """guards.py's problems with source, the text of the source at path, where config/regions.txt is TABLE, each
    without the tool's name and the path."""
    with tree({'config/regions.txt': TABLE, path: source}):
        try:
            guards.main([path])
        except SystemExit as failed:
            return [line.split(f'{path}:', 1)[1] for line in str(failed).splitlines()]
    return []


class Regions(unittest.TestCase):
    def test_takes_each_form_of_a_test_of_REGION(self):
        source = ('#if REGION <= REGION_JAPAN\nint a;\n#elif REGION <= REGION_MID\nint b;\n#else\nint c;\n#endif\n'
                  '#ifdef NONMATCHING\n#if REGION > REGION_MID\nint d;\n#endif\n#endif\n'
                  '  #  if REGION==REGION_LATE\nint e;\n#else\nint f;\n#endif\n#if REGION != REGION_MID\n#endif\n')
        self.assertEqual(regional(source), [])

    def test_refuses_any_other_conditional_that_names_REGION_or_a_region_s_macro(self):
        for test in ('#ifdef REGION', '#if defined(REGION_MID)', '#if REGION', '#if REGION < REGION_MID',
                     '#if REGION > 0', '#if REGION > REGION_MID && X', '#if REGION_MID == REGION',
                     '#if REGION > REGION_MID /* later */', '#if REGION > \\\nREGION_MID', '#ifndef REGION_LATE'):
            with self.subTest(test):
                self.assertEqual(regional(f'{test}\nint e;\n#endif\n'), [f'1: {FORMS}'])

    def test_refuses_a_test_of_a_macro_no_region_has(self):
        self.assertEqual(regional('#if REGION > REGION_US\nint e;\n#endif\n'),
                         ['1: REGION_US: no region of config/regions.txt has this macro'])

    def test_refuses_a_later_group_that_follows_no_earlier_region_s_test(self):
        # each #elif takes REGION <= a later region's macro than the test above it, so a group has the regions
        # between the two
        for opening, later in (('<= REGION_MID', '#elif REGION <= REGION_JAPAN'),
                               ('<= REGION_MID', '#elif REGION <= REGION_MID'),
                               ('<= REGION_JAPAN', '#elif REGION == REGION_MID'),
                               ('== REGION_JAPAN', '#elif REGION <= REGION_MID'),
                               ('<= REGION_JAPAN', '#elif 1'), ('<= REGION_JAPAN', '#elifdef X')):
            with self.subTest(opening=opening, later=later):
                source = f'#if REGION {opening}\nint a;\n{later}\nint b;\n#endif\n'
                self.assertEqual(regional(source), [f'3: {LATER}, or none'])

    def test_refuses_a_test_in_a_conditional_that_opens_with_none(self):
        self.assertEqual(regional('#ifdef X\nint a;\n#elif REGION <= REGION_MID\nint b;\n#endif\n'),
                         ['3: a test of REGION in a conditional that opens with none'])

    def test_refuses_a_definition_of_REGION_or_a_region_s_macro(self):
        # a name no region has is a source's own, unless its macro body aliases REGION or a region's macro
        self.assertEqual(regional('#define REGION 1\n#undef REGION_MID\n#define REGION_BASE 0\n'
                                  '#define IS_LATER (REGION > REGION_JAPAN)\n'),
                         ["1: #define of REGION: only a build's flags define it",
                          "2: #undef of REGION_MID: only a build's flags define it",
                          "4: #define IS_LATER references REGION or a region's macro; "
                          'test REGION directly with #if REGION <=, >, == or !='])

    def test_holds_a_file_that_tests_REGION_to_conditionals_its_lines_show(self):
        tested = '#if REGION > REGION_MID\nint a;\n#endif\n'
        self.assertEqual(regional(tested + '/*\n#if 0\n*/\n'), [f'5: reads as #if and is none; {BY_LINES}'])
        self.assertEqual(regional(tested + '/* a */ #ifdef X\n#endif\n'),
                         [f"4: #ifdef doesn't open its line; {BY_LINES}"])
        # a file that tests none is the compiler's to read
        self.assertEqual(regional('/*\n#if 0\n*/\n/* a */ #ifdef X\n#endif\n'), [])

    def test_refuses_a_test_in_assembly_that_shc_hands_asmsh_unread(self):
        inside = 'a test of REGION in assembly, which SHC hands asmsh unread; test it around the inline body or the ' \
                 '#pragma asm block'
        test = '#if REGION > REGION_MID\n        NOP\n#endif\n'
        self.assertEqual(regional(f'#pragma inline_asm(f)\nstatic void f(void)\n{{\n{test}}}\n'), [f'4: {inside}'])
        self.assertEqual(regional(f'#pragma asm\n{test}#pragma endasm\n'), [f'2: {inside}'])
        around = '#if REGION > REGION_MID\n#pragma inline_asm(f)\nstatic void f(void)\n{\n        NOP\n}\n#endif\n'
        self.assertEqual(regional(around), [])

    def test_holds_an_assembly_source_s_tests_to_asmsh_s_forms(self):
        source = ('        .AIF \\&REGION LE \\&REGION_JAPAN\n        .AELIF \\&REGION LE \\&REGION_MID\n'
                  '        .AELSE\n        .AENDI\n        .aif \\&REGION NE \\&REGION_LATE\n        .aendi\n'
                  '        .AIF \\&DEBUG EQ 1 ; not REGION\n        .AENDI\n')
        self.assertEqual(regional(source, 'src/e.src'), [])
        for test in ('.AIF \\&REGION EQ 0', '.AIF \\&REGION_MID EQ \\&REGION', '.AIFDEF \\&REGION',
                     '.AIF \\&REGION GT \\&REGION_MID ; later'):
            with self.subTest(test):
                self.assertEqual(regional(f'        {test}\n        .AENDI\n', 'src/e.src'), [f'1: {FORMS}'])
        self.assertEqual(regional('        .AIF \\&REGION LE \\&REGION_MID\n        .AELIF \\&REGION LE \\&REGION_JAPAN\n'
                                  '        .AENDI\n', 'src/e.src'), [f'2: {LATER}, or none'])
        self.assertEqual(regional('        .AIF \\&REGION GT \\&REGION_US\n        .AENDI\n', 'src/e.src'),
                         ['1: REGION_US: no region of config/regions.txt has this macro'])

    def test_reads_no_table_for_a_file_that_names_no_REGION(self):
        with tree({'src/e.c': '#ifdef NONMATCHING\nint e;\n#endif\n'}):
            guards.main(['src/e.c'])


if __name__ == '__main__':
    unittest.main()
