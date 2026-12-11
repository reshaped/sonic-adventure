"""Raise the alignment an assembly text declares for one of its sections.

OUT gets IN with ALIGNMENT in the ALIGN= operand of the one .SECTION line
that declares SECTION; every other byte is IN's. asmsh records the
alignment a section declares in its object, and the linker starts the
section on a multiple of it.

With --pools, OUT puts each literal pool in SECTION on ALIGNMENT too: where
an .ALIGN line stands before a .POOL line, as shckit's use-assembler-pools
writes each pool, the .ALIGN takes ALIGNMENT, and a copy of it follows the
.POOL. asmsh then pads with NOPs up to the boundary, branches over the pool,
and pads after the literals up to the next boundary, as US 1.005's
src/draw/action.c and src/draw/action_link.c hold their pools.

The tool fails, and leaves OUT as it was, where no .SECTION line declares
SECTION, where two declare it with different operands, where the declaration
gives no ALIGN= operand or more than one, where ALIGNMENT is no larger than
its ALIGN=, and where any other line would change. asmsh warns where a later
declaration of a section gives another alignment than the first, so a second
declaration, even one alike, would have to change too. With --pools, the
tool fails too where SECTION holds no pool, where a .POOL line in it follows
no .ALIGN line, and where a pool's .ALIGN is no smaller than ALIGNMENT.

The tool reads only the text, and takes the section and the alignment as
given: compilers.mk gives them for an object as its ALIGN, and
--pools as its POOLS, with the evidence beside them.
"""

import argparse
import re
import sys

from tool import content, fail, save

# a section's declaration: the directive, which asmsh takes in either case, and
# its operands, which run to a blank or a comment
DECLARATION = re.compile(r'(\s+\.SECTION\s+)([^\s;]+)(.*)', re.I | re.S)
# the operand that gives a section's alignment, in decimal
ALIGN = re.compile(r'ALIGN=([0-9]{1,9})', re.I)
# a pool's line, and the alignment line before it, each to its line end, a CR
# before the LF included
POOL = re.compile(r'\s+\.POOL\s*', re.I)
POOL_ALIGN = re.compile(r'(\s+\.ALIGN\s+)([0-9]{1,9})(\s*)', re.I)


def align(text, section, alignment, where):
    """text with section's declaration on alignment, as OUT gets it. where
    names text in a failure."""
    if not alignment or alignment & (alignment - 1):
        fail(f'{alignment}: not a power of two')
    # a line runs to its LF, a CR before it included, so OUT keeps every byte
    # IN has but the alignment
    lines = text.split('\n')
    declared = [(number, match) for number, line in enumerate(lines)
                if (match := DECLARATION.fullmatch(line)) and match[2].split(',')[0] == section]
    if not declared:
        fail(f'{where}: no .SECTION line declares {section}')
    first, match = declared[0]
    for number, other in declared[1:]:
        if other[2].upper() != match[2].upper():
            fail(f'{where}:{number + 1}: declares {section} as {other[2]}, and line {first + 1} as {match[2]}')
    operands = match[2].split(',')
    given = [index for index, operand in enumerate(operands) if ALIGN.fullmatch(operand)]
    if len(given) != 1:
        fail(f'{where}:{first + 1}: {match[2]} gives {len(given) or "no"} ALIGN= operands, not one')
    old = int(ALIGN.fullmatch(operands[given[0]])[1])
    if alignment <= old:
        fail(f'{where}:{first + 1}: {section} is on {old} already, and {alignment} is no larger')
    if len(declared) > 1:
        fail(f'{where}:{declared[1][0] + 1}: declares {section} again, and would change with line {first + 1}; '
             'the tool changes one line')
    operands[given[0]] = f'{operands[given[0]].split("=")[0]}={alignment}'
    lines[first] = f'{match[1]}{",".join(operands)}{match[3]}'
    return '\n'.join(lines)


def pools(text, section, alignment, where):
    """text with each literal pool in section on alignment, as OUT gets it
    under --pools: each pool's .ALIGN line on alignment, and a copy of that
    line after its .POOL. where names text in a failure."""
    lines, out, current, found = text.split('\n'), [], None, 0
    for number, line in enumerate(lines):
        if match := DECLARATION.fullmatch(line):
            current = match[2].split(',')[0]
        if current != section or not POOL.fullmatch(line):
            out.append(line)
            continue
        before = POOL_ALIGN.fullmatch(out[-1]) if out else None
        if not before:
            fail(f'{where}:{number + 1}: a pool with no .ALIGN line before it')
        if int(before[2]) >= alignment:
            fail(f'{where}:{number}: the pool is on {int(before[2])} already, and {alignment} is no larger')
        out[-1] = f'{before[1]}{alignment}{before[3]}'
        out += [line, out[-1]]
        found += 1
    if not found:
        fail(f'{where}: {section} holds no pool')
    return '\n'.join(out)


def main(argv):
    parser = argparse.ArgumentParser(prog='align', description=__doc__.split('\n\n')[0])
    parser.add_argument('section', metavar='SECTION', help='the section whose alignment to raise, such as P')
    parser.add_argument('alignment', metavar='ALIGNMENT', help='its new alignment in bytes, a power of two')
    parser.add_argument('source', metavar='IN', help='an assembly text, as asmsh reads it')
    parser.add_argument('out', metavar='OUT', help='where to write IN with the new alignment')
    parser.add_argument('--pools', action='store_true', help="put each literal pool in SECTION on ALIGNMENT too")
    args = parser.parse_args(argv)
    if not re.fullmatch(r'[0-9]{1,9}', args.alignment):
        fail(f'{args.alignment}: no alignment, a number of bytes')
    # latin-1 maps each byte to one character and back, so OUT keeps IN's bytes, Shift JIS comments included
    text = align(content(args.source).decode('latin-1'), args.section, int(args.alignment), args.source)
    if args.pools:
        text = pools(text, args.section, int(args.alignment), args.source)
    save(args.out, text.encode('latin-1'))


if __name__ == '__main__':
    main(sys.argv[1:])
