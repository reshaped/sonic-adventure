"""Check the guards in C, and each source's tests of REGION.

A guard tests NONMATCHING or DREAMCAST, the two switches a build sets, by
#ifdef alone. make dc, the build of the non-matching code, defines
NONMATCHING, and both Dreamcast builds, SHC's and make dc, define DREAMCAST
(PORTS.md#switches). A run fails, naming each problem, on:

- a test of NONMATCHING or DREAMCAST other than an #ifdef: an #ifndef, an
  #elifdef or #elifndef of one, or an #if or #elif that names one;
- an #elif, #elifdef or #elifndef in an #ifdef of one, whose one other
  group is its #else;
- a conditional that names MATCHING, PORT, GCC or __clang__;
- a #define or #undef of NONMATCHING or DREAMCAST, which only a build's
  flags define.

A test of REGION parts the lines regions don't share
(TOOLCHAIN.md#regions), and tools/regions.py reads a source's tests by its
lines, in the forms its docstring gives. So a run fails too on:

- a conditional that names REGION or a region's macro and isn't one of
  those forms, alone on its line;
- a test of a macro no region of config/regions.txt has;
- an #elif or .AELIF of REGION that follows no test of REGION <= an
  earlier region, and any other later group but #else or .AELSE in a
  conditional that tests REGION;
- a #define or #undef of REGION or of a region's macro;
- a test of REGION in the assembly SHC hands asmsh unread, an inline body
  or a #pragma asm block;
- in a C file that tests REGION, a conditional's directive that doesn't
  open its line, and a line that reads as one and is none, as in a comment.
"""

import argparse
import re
import sys
from pathlib import Path

from csource import bodies, blanked, parse, regions
from regions import ASM, ASSEMBLY, C, LATER, macros
from tool import content, fail

# the switches, and the names a guard never tests: the matching side is
# NONMATCHING's #else, and a guard names what a build is for, never its
# compiler
SWITCHES = ('NONMATCHING', 'DREAMCAST')
REFUSED = ('MATCHING', 'PORT', 'GCC', '__clang__')
OPENING = ('if', 'ifdef', 'ifndef')
LATER_GROUPS = ('elif', 'elifdef', 'elifndef')
# the rule a problem with a conditional's test says after it names the test
RULE = 'a guard tests NONMATCHING or DREAMCAST'
# the rule a problem with a test of REGION says
FORMS = "a test of REGION is REGION <=, >, == or != a region's macro, alone on its line"
# an assembly source's directives, as C names their parts in a conditional
PARTS = {'aif': 'if', 'aifdef': 'ifdef', 'aelif': 'elif', 'aelse': 'else', 'aendi': 'endif'}


def named(directive):
    """The names among a directive's words."""
    return {word.text for word in directive.words if word.kind == 'name'}


def tested(directive):
    """The name an #ifdef tests, or None."""
    return directive.words[0].text if directive.name == 'ifdef' and directive.words else None


def check(path, directives, problems):
    """Put on problems each of the module docstring's problems in the file at path, whose directives are
    directives."""
    # for each conditional open, the switch an #ifdef that opens it tests, else None
    opened = []
    for each in directives:
        where, names = f'{path}:{each.line}', named(each)
        if each.name in (*OPENING, *LATER_GROUPS):
            if names & set(REFUSED):
                problems.append(f'{where}: #{each.name} of {", ".join(sorted(names & set(REFUSED)))}: {RULE}')
            if names & set(SWITCHES) and each.name != 'ifdef':
                problems.append(f'{where}: #{each.name} of {", ".join(sorted(names & set(SWITCHES)))}: {RULE} '
                                'by #ifdef alone')
        if each.name in OPENING:
            opened.append(tested(each) if tested(each) in SWITCHES else None)
        elif each.name in LATER_GROUPS and opened and opened[-1]:
            problems.append(f'{where}: #{each.name} in an #ifdef of {opened[-1]}, whose one other group is #else')
        elif each.name == 'endif' and opened:
            opened.pop()
        if each.name in ('define', 'undef') and each.words and each.words[0].text in SWITCHES:
            problems.append(f"{where}: #{each.name} of {each.words[0].text}: only a build's flags define it")


def regional(names, values):
    """Whether one of names, a directive's, is REGION or a macro of values, each region's."""
    return 'REGION' in names or not values.keys().isdisjoint(names)


def tests(path, found, values, problems):
    """Put on problems each problem with the tests of REGION among found, the
    conditional directives of the source at path in order, each as (its
    line's number, its part in its conditional as C names it, whether it
    names REGION or a region's macro, and its line's match as a test of
    REGION or None). values is each region's macro and its value."""
    # for each conditional open: None where it tests no REGION, else the
    # value its last test of REGION <= compares, or None where it has none
    opened = []
    for line, part, names, test in found:
        where, value = f'{path}:{line}', None
        if names and not test:
            problems.append(f'{where}: {FORMS}')
        elif test and test[3] not in values:
            problems.append(f'{where}: {test[3]}: no region of config/regions.txt has this macro')
        elif test and test[2].upper() in LATER:
            value = values[test[3]]
        if part in OPENING:
            opened.append((value,) if names else None)
        elif part == 'endif' and opened:
            opened.pop()
        elif part in LATER_GROUPS and opened:
            above = opened[-1]
            if above is None and names:
                problems.append(f'{where}: a test of REGION in a conditional that opens with none')
            elif above is not None and (value is None or above[0] is None or value <= above[0]):
                problems.append(f"{where}: a later group of a conditional that tests REGION takes REGION <= a later "
                                "region's macro than the test above it, or none")
            if above is not None:
                opened[-1] = (value,)


def check_c(path, text, directives, values, problems):
    """Put on problems each of the module docstring's problems with REGION in the C at path, whose text is text and
    whose directives are directives."""
    lines, found = text.split('\n'), []
    for each in directives:
        names = regional(named(each), values)
        if each.name in ('define', 'undef') and each.words:
            if regional([each.words[0].text], values):
                problems.append(f"{path}:{each.line}: #{each.name} of {each.words[0].text}: only a build's flags define it")
            elif each.name == 'define' and names:
                problems.append(f"{path}:{each.line}: #define {each.words[0].text} references REGION or a region's macro; "
                                'test REGION directly with #if REGION <=, >, == or !=')
        if each.name in (*OPENING, *LATER_GROUPS, 'else', 'endif'):
            test = C[1].fullmatch(lines[each.line - 1]) if names and each.last == each.line else None
            found.append((each.line, each.name, names, test))
    if not any(names for _, _, names, _ in found):
        return
    tests(path, found, values, problems)
    directed = {line: part for line, part, _, _ in found}
    for number, line in enumerate(lines, 1):
        reads = C[0].match(line)
        if reads and directed.get(number) != reads[1]:
            problems.append(f'{path}:{number}: reads as #{reads[1]} and is none; tools/regions.py reads the '
                            "conditionals of a file that tests REGION by its lines")
        elif not reads and number in directed:
            problems.append(f"{path}:{number}: #{directed[number]} doesn't open its line; tools/regions.py reads the "
                            'conditionals of a file that tests REGION by its lines')
    blank = blanked(text).split('\n')
    assembly = [(start, end) for start, end, _ in regions(blank)]
    assembly += [(opening, closing) for _, _, _, opening, closing in bodies(path, blank, problems)]
    for line, _, names, _ in found:
        if names and any(start < line - 1 < end for start, end in assembly):
            problems.append(f'{path}:{line}: a test of REGION in assembly, which SHC hands asmsh unread; test it '
                            'around the inline body or the #pragma asm block')


def check_assembly(path, text, values, problems):
    """Put on problems each of the module docstring's problems with REGION in the assembly source at path, whose text
    is text."""
    found = []
    for number, line in enumerate(text.split('\n'), 1):
        reads = ASM[0].match(line)
        if reads:
            names = set(re.findall(r'\\&(\w+)', line.split(';')[0]))
            found.append((number, PARTS[reads[1].lower()], regional(names, values), ASM[1].fullmatch(line)))
    tests(path, found, values, problems)


def main(argv):
    parser = argparse.ArgumentParser(prog='guards', description=__doc__.split('\n\n')[0])
    parser.add_argument('paths', metavar='FILE', nargs='+',
                        help='a C or C++ source or header, or an assembly source, as make lint names it')
    problems, values = [], None
    for path in parser.parse_args(argv).paths:
        data = content(path)
        if b'REGION' in data and values is None:
            values = macros()
        if Path(path).suffix == ASSEMBLY:
            if b'REGION' in data:
                check_assembly(path, data.decode('latin-1'), values, problems)
            continue
        text = data.decode(errors='replace')
        directives = parse(text).directives
        check(path, directives, problems)
        if b'REGION' in data:
            check_c(path, text, directives, values, problems)
    if problems:
        fail(*problems)


if __name__ == '__main__':
    main(sys.argv[1:])
