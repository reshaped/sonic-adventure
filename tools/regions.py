"""Region table, compiler defines, source filtering and disc identification.

    python3 tools/regions.py --defines
    python3 tools/regions.py --chain
    python3 tools/regions.py --view REGION FILE
    python3 tools/regions.py --lines REGION FILE
    python3 tools/regions.py --whose FILE [--for REGION] [--path RELPATH]

config/regions.txt lists each supported release in disc-date order, with its
name (selected by make REGION=<name>, defaulting to jp), C/asm macro, release
metadata and optional parent region. A region inherits tables (image dirs,
offsets and compilers.mk) from its parent chain when it has none of its own.

Each compiler receives REGION=<row index> and <MACRO>=<row index> for every
region so sources can guard regional differences with:

    #if REGION <= MACRO      regions up to and including MACRO
    #if REGION > MACRO       regions after MACRO
    #if REGION == MACRO      MACRO alone
    #if REGION != MACRO      all other regions
    #elif REGION <= MACRO    subsequent branch after #if REGION <=

and in .src assembly (where .AELIF takes LE only):

    .AIF \\&REGION LE \\&MACRO    with GT, EQ or NE for the other forms

view() and viewed() blank lines belonging to other regions and REGION
directives while preserving line numbers; run() drops blanked lines and returns
their original line numbers. tools/guards.py enforces these directive forms.
"""

import argparse
import hashlib
import operator
import os
import re
import sys
from collections import namedtuple
from pathlib import Path

from tables import NAME, rows
from tool import content, fail

REGIONS = Path('config/regions.txt')
DEFAULT = 'jp'
Region = namedtuple('Region', 'name macro release version product dated parent')

REGION = re.compile(r'[a-z][a-z0-9.-]*')
MACRO = re.compile(r'REGION_[A-Z0-9_]+')
DATED = re.compile(r'[0-9]{4}-[0-9]{2}-[0-9]{2}')
DIGEST = re.compile(r'[0-9a-f]{64}')
ASSEMBLY = '.src'

COMPARES = {
    '<=': operator.le, '>': operator.gt, '==': operator.eq, '!=': operator.ne,
    'LE': operator.le, 'GT': operator.gt, 'EQ': operator.eq, 'NE': operator.ne,
}
LATER = ('<=', 'LE')

# Conditional directive matcher and REGION test matcher for C and asmsh.
C = (
    re.compile(r'[ \t]*#[ \t]*(if|ifdef|ifndef|elif|elifdef|elifndef|else|endif)\b'),
    re.compile(r'[ \t]*#[ \t]*(if|elif)[ \t]+REGION[ \t]*(<=|>|==|!=)[ \t]*([A-Za-z_][A-Za-z0-9_]*)[ \t]*\r?'),
)
ASM = (
    re.compile(r'[ \t]+\.(AIFDEF|AIF|AELIF|AELSE|AENDI)\b', re.I),
    re.compile(
        r'[ \t]+\.(AIF|AELIF)[ \t]+\\&REGION[ \t]+(LE|GT|EQ|NE)[ \t]+\\&([A-Za-z_][A-Za-z0-9_]*)[ \t]*\r?',
        re.I,
    ),
)
OPENS = ('if', 'ifdef', 'ifndef', 'aif', 'aifdef')
CLOSES = ('endif', 'aendi')
ELSE = ('else', 'aelse')

# Cache for listed(), keyed by (cwd, inode, mtime_ns, size) so cwd changes in
# tests or edits to config/regions.txt always invalidate immediately.
_LISTED_CACHE = (None, None)


def listed():
    """Return config/regions.txt rows as Region tuples in table order.

    Fails on malformed rows, duplicate names or macros, out-of-order dates,
    unknown parents, or parent cycles.
    """
    global _LISTED_CACHE
    try:
        st = REGIONS.stat()
        key = (os.getcwd(), st.st_ino, st.st_mtime_ns, st.st_size)
    except OSError:
        key = None
    if key is not None and _LISTED_CACHE[0] == key:
        return list(_LISTED_CACHE[1])

    found = []
    for where, row in rows(REGIONS):
        if len(row) != 7 or not (
            REGION.fullmatch(row[0]) and MACRO.fullmatch(row[1]) and NAME.fullmatch(row[2])
            and DATED.fullmatch(row[5]) and (row[6] == '-' or REGION.fullmatch(row[6]))
        ):
            fail(f'{where}: not a row: REGION MACRO RELEASE VERSION PRODUCT DATED PARENT')
        region = Region(*row[:6], None if row[6] == '-' else row[6])
        for each in found:
            if region.name == each.name or region.macro == each.macro:
                fail(f'{where}: {each.name} has a row already, with {each.macro}')
        if found and region.dated < found[-1].dated:
            fail(f"{where}: dated {region.dated}, before {found[-1].name}'s {found[-1].dated} above it")
        found.append(region)
    if not found:
        fail(f'{REGIONS}: names no region')

    parents = {each.name: each.parent for each in found}
    for each in found:
        seen, above = [each.name], each.parent
        while above is not None:
            if above not in parents:
                fail(f"{REGIONS}: {seen[-1]}'s parent is {above}, and no row names it")
            if above in seen:
                fail(f'{REGIONS}: {each.name} is a parent of its own, through {", ".join(seen[1:]) or "itself"}')
            seen.append(above)
            above = parents[above]

    if key is not None:
        _LISTED_CACHE = (key, tuple(found))
    return found


def named(name):
    """Validate that name is in config/regions.txt and return it."""
    names = [each.name for each in listed()]
    if name not in names:
        fail(f'{name}: no such region; {REGIONS} names {", ".join(names)}')
    return name


def chosen():
    """Return the active region name from REGION in the environment, or DEFAULT."""
    if 'REGION' not in os.environ:
        return DEFAULT
    name = os.environ['REGION']
    if not name:
        fail(f'REGION is empty; {REGIONS} names {", ".join(each.name for each in listed())}')
    return name


def region():
    """Return the validated active region name."""
    return named(chosen())


def chain(name=None):
    """Return [region, parent, ...] in table lookup order.

    In a tree without config/regions.txt, returns [name] with no parents.
    """
    name = chosen() if name is None else name
    if not REGIONS.is_file():
        return [name]
    table = listed()
    parents = {each.name: each.parent for each in table}
    if name not in parents:
        fail(f'{name}: no such region; {REGIONS} names {", ".join(parents)}')
    found = [name]
    while parents[found[-1]] is not None:
        found.append(parents[found[-1]])
    return found


def before(name=None):
    """Return the regions whose text precedes name's for comment address checks.

    A region's parents come first, followed by earlier regions in
    config/regions.txt that do not inherit from name. An address cited on a
    shared line belongs to the first region that compiles that line.
    """
    name = chosen() if name is None else name
    if not REGIONS.is_file():
        return []
    table = listed()
    names = [each.name for each in table]
    if name not in names:
        fail(f'{name}: no such region; {REGIONS} names {", ".join(names)}')
    above = names[:names.index(name)]
    return chain(name)[1:] + [each for each in above if name not in chain(each)]


def macros():
    """Return {macro: row_index} for every region in config/regions.txt."""
    return {each.macro: index for index, each in enumerate(listed())}


def number(name=None):
    """Return the numeric REGION value (0-based row index) for name."""
    name = chosen() if name is None else name
    table = listed()
    for index, each in enumerate(table):
        if each.name == name:
            return index
    fail(f'{name}: no such region; {REGIONS} names {", ".join(each.name for each in table)}')


def defines():
    """Return [('REGION', n), (macro, i), ...] compiler definitions for the build."""
    table = listed()
    name = chosen()
    value = None
    for index, each in enumerate(table):
        if each.name == name:
            value = index
            break
    if value is None:
        fail(f'{name}: no such region; {REGIONS} names {", ".join(each.name for each in table)}')
    return [('REGION', value), *((each.macro, index) for index, each in enumerate(table))]


def taken(lines, path, name=None):
    """Return a list of booleans saying whether name compiles each line of path.

    Lines belonging to another region and directives of REGION conditionals are
    False. For C files, conditional directives are identified via csource.parse()
    so commented or string-embedded directives are never mistaken for live
    preprocessor guards. Fails on unknown region macros or malformed #elif/.AELIF
    chains.
    """
    is_asm = Path(path).suffix == ASSEMBLY
    conditional, test = ASM if is_asm else C
    table = listed()
    target = chosen() if name is None else name
    value = None
    values = {}
    for index, each in enumerate(table):
        values[each.macro] = index
        if each.name == target:
            value = index
    if value is None:
        fail(f'{target}: no such region; {REGIONS} names {", ".join(each.name for each in table)}')

    c_directives = None
    if not is_asm:
        import csource
        c_conds = {'if', 'ifdef', 'ifndef', 'elif', 'elifdef', 'elifndef', 'else', 'endif'}
        c_directives = {
            d.line: d for d in csource.parse('\n'.join(lines)).directives if d.name in c_conds
        }

    # Stack of open conditionals: None for non-REGION conditionals, or
    # (any_earlier_branch_taken, current_branch_taken) for REGION conditionals.
    opened, found = [], []
    for at, line in enumerate(lines, 1):
        if is_asm:
            directive = conditional.match(line)
            part = directive[1].lower() if directive else None
            tested = test.fullmatch(line) if part else None
        else:
            d = c_directives.get(at)
            part = d.name if d is not None else None
            tested = test.fullmatch(line) if (d is not None and d.last == at) else None
            if d is not None and not tested and part in ('if', 'ifdef', 'ifndef', 'elif', 'elifdef', 'elifndef'):
                words = {w.text for w in d.words}
                if 'REGION' in words or not values.keys().isdisjoint(words):
                    fail(f'{path}:{at}: a test of REGION is REGION <=, >, == or != a region\'s macro, alone on its line')
        if tested and tested[3] not in values:
            fail(f'{path}:{at}: {tested[3]}: no region of {REGIONS} has this macro')
        holds = tested and COMPARES[tested[2].upper()](value, values[tested[3]])
        kept = all(each is None or each[1] for each in opened)
        if part in OPENS:
            opened.append((holds, holds) if tested else None)
            kept = kept and not tested
        elif part in CLOSES:
            closed = opened.pop() if opened else None
            kept = kept and closed is None
        elif part and opened and opened[-1] is not None:
            above = opened[-1][0]
            if part not in ELSE and not (tested and tested[2].upper() in LATER):
                fail(f"{path}:{at}: a later group of a conditional that tests REGION takes REGION <= a region's "
                     'macro, or none')
            opened[-1] = (True, not above) if part in ELSE else (above or holds, holds and not above)
            kept = False
        elif tested:
            fail(f'{path}:{at}: a test of REGION in a conditional that opens with none')
        found.append(kept)
    return found


def view(text, path, name=None):
    """Return text as name compiles it, blanking inactive lines to preserve line numbers."""
    if 'REGION' not in text:
        return text
    lines = text.split('\n')
    return '\n'.join(
        line if kept else '\r' * line.endswith('\r')
        for line, kept in zip(lines, taken(lines, path, name))
    )


def run(text, path, name=None):
    """Return (active_text, original_line_numbers) with inactive lines removed."""
    lines = text.split('\n')
    kept = taken(lines, path, name) if 'REGION' in text else [True] * len(lines)
    return (
        '\n'.join(line for line, keep in zip(lines, kept) if keep),
        [at for at, keep in enumerate(kept, 1) if keep],
    )


def held(text, path, names):
    """Return the set of 1-based line numbers compiled by at least one region in names."""
    lines = text.split('\n')
    if 'REGION' not in text:
        return set(range(1, len(lines) + 1)) if names else set()
    return {at for name in names for at, kept in enumerate(taken(lines, path, name), 1) if kept}


def viewed(path, encoding='utf-8', errors='strict'):
    """Read path and return its text filtered for the active region."""
    return view(content(path).decode(encoding, errors), path)


def described(name):
    """Format a region's release, version and product code for diagnostics."""
    if REGIONS.is_file():
        for each in listed():
            if each.name == name:
                return f'{each.release} {each.version} ({each.product})'
    return f'region {name}'


def matches(digest, relpath=None):
    """Return [(region_name, orig_relpath), ...] for digest in the best matching
    tier across all regions:
      1) exact orig_relpath matches (when relpath is given),
      2) basename matches (when relpath is given),
      3) any orig/ path matches.
    """
    if not REGIONS.is_file() or not DIGEST.fullmatch(digest):
        return []
    all_found = []
    for each in listed():
        sums = Path('config', each.name, 'SHA256SUMS')
        if not sums.is_file():
            continue
        for line in content(sums).decode(errors='replace').splitlines():
            if not line.startswith(digest) or len(line) <= 66 or line[64:66] != '  ':
                continue
            path = line[66:]
            if path.startswith('orig/'):
                all_found.append((each.name, path[5:]))
    if not all_found or relpath is None:
        return all_found
    exact = [m for m in all_found if m[1] == relpath]
    if exact:
        return exact
    wanted_name = Path(relpath).name
    by_name = [m for m in all_found if Path(m[1]).name == wanted_name]
    return by_name or all_found


def whose(digest, relpath=None, current=None):
    """Identify which region's config/<r>/SHA256SUMS holds digest for an orig/ file.

    Searches all manifests for exact path matches first, then basename matches,
    then any path. Prefers current among valid ties; returns None when no region
    matches or when multiple other regions tie ambiguously.
    """
    found = matches(digest, relpath)
    if not found:
        return None
    if current is not None:
        for match in found:
            if match[0] == current:
                return match
    regions_seen = list(dict.fromkeys(r for r, _ in found))
    if len(regions_seen) == 1:
        return found[0]
    return None


def other(digest, current=None, relpath=None):
    """Return a hint string if digest belongs to another region's disc, else ''."""
    current = chosen() if current is None else current
    found = matches(digest, relpath)
    if not found or any(r == current for r, _ in found):
        return ''
    by_region = {}
    for reg, matched in found:
        by_region.setdefault(reg, matched)
    if len(by_region) == 1:
        reg, matched = next(iter(by_region.items()))
        return (f'it is {matched} of {described(reg)}, and this build is of {described(current)}: '
                f'run make REGION={reg} for that disc')
    choices = ', '.join(f'{matched} of {described(reg)}' for reg, matched in by_region.items())
    return (f'its bytes match multiple other regions ({choices}), and this build is of {described(current)}: '
            'identify the disc by its 1ST_READ.BIN')


def main(argv):
    parser = argparse.ArgumentParser(prog='regions', description=__doc__.split('\n\n')[0])
    mode = parser.add_mutually_exclusive_group(required=True)
    mode.add_argument('--defines', action='store_true',
                      help="print compiler defines for the build's region (SHC -define format)")
    mode.add_argument('--chain', action='store_true',
                      help="print the build's region followed by its parent chain")
    mode.add_argument('--view', nargs=2, metavar=('REGION', 'FILE'),
                      help='print FILE as REGION compiles it, omitting inactive lines')
    mode.add_argument('--lines', nargs=2, metavar=('REGION', 'FILE'),
                      help='print FILE as REGION compiles it, blanking inactive lines')
    mode.add_argument('--whose', metavar='FILE',
                      help='report if FILE matches an original disc file of another region')
    parser.add_argument('--for', dest='built', metavar='REGION', default=None,
                        help='with --whose, the region being built (defaults to REGION env or jp)')
    parser.add_argument('--path', metavar='RELPATH', default=None,
                        help='with --whose, disc-relative path (defaults to FILE without leading orig/)')
    args = parser.parse_args(argv)
    if args.defines:
        print(','.join(f'{macro}={value}' for macro, value in defines()))
        return
    if args.chain:
        print(*chain(region()))
        return
    if args.whose is not None:
        path = Path(args.whose)
        if not path.is_file():
            return
        rel = args.path
        if rel is None:
            rel = args.whose[5:] if args.whose.startswith('orig/') else path.name
        digest = hashlib.sha256(content(path)).hexdigest()
        hint = other(digest, args.built, rel)
        if hint:
            print(f'{args.whose}: {hint}')
        return
    name, path = args.view or args.lines
    name, text = named(name), content(path).decode('latin-1')
    sys.stdout.buffer.write((run(text, path, name)[0] if args.view else view(text, path, name)).encode('latin-1'))


if __name__ == '__main__':
    main(sys.argv[1:])
