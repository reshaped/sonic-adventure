"""List the turn windows of the game's C, classed by shape: the places where
it builds a matrix on the unit matrix to transform a vector or a point by.
Or check the guarded ones.

    python3 tools/windows.py [--list | --check] [FILE...]

A window opens at a push of the unit matrix: matrix_push_unit(),
njPushMatrix(&_nj_unit_matrix_), or a push whose next call is
njUnitMatrix(NULL). A push is njPushMatrixEx(), or njPushMatrix with any
matrix. The window closes at the pop that takes the stack back to where
the window found it: njPopMatrixEx() pops one level, and njPopMatrix(n)
pops n. A pop past that level closes no window. A count that isn't a C
integer literal counts as one. FILE is each C source or header to read,
by default each .c and .h file of src/ and modules/. Without FILE, a
working directory that lacks one of them fails. The C reads as SHC reads
it, where a conditional tests NONMATCHING or DREAMCAST by #ifdef, #ifndef
or #if [!]defined: the side SHC builds, its first group or the groups
after that, with comments blanked. The scan for calls and branches also
blanks literals, and an argument keeps them as written.

A window's steps are its calls on the current matrix, in order, and its
shape names them: X, Y or Z for a turn by njRotateX, njRotateY or
njRotateZ, R for one by njRotate, XYZ or ZXY for njRotateXYZ or
njRotateZXY, T for a move by njTranslate, njTranslateV or njTranslateEx, S
for a scale by njScale, njScaleV or njScaleEx, U for njUnitMatrix, and
vector, point or points for a read by njCalcVector, njCalcPoint or
njCalcPoints, each with a null matrix. So "Y X Z vector" turns a vector by
the matrix that njRotateY, njRotateX and njRotateZ build, called in that
order. A window counts under four marks where they hold:

- calls: it calls a function that is none of its steps, such as a draw,
  whose use of the matrix this can't see.
- spread: a statement that is none of its calls lies between its push and
  its pop.
- branches: an if, a loop, a switch, a goto, a return or a ?: lies inside
  it, so its steps may not all run, or its pop may not close it.
- guarded: it stands on the matching side of a guard, whose non-matching
  side holds what replaces it.

KERNELS names the shapes a kernel of engine/dc/turn.h stands in for:
one read of a vector after one turn, or after three in an order that
zam_vec3_turn_yxz or zam_vec3_turn_zxy takes, and one read of a point
after a move and a turn about y, or after a move and three turns in the
order zam_vec3_place_xyz takes. A window of such a shape that counts under
no mark but guarded is one run of statements, which a guard can hold
whole: PORTS.md's form gives it its kernel's call (PORTS.md#sh4zam-and-the-runtime).

It prints a row for each shape: how many windows hold it, in how many
sources, how many of them count under each mark, and its kernel. Totals
follow, and the sources that hold the most windows. With --list it prints
each window instead, one to a line: its place, its function, the call
that opens it, its shape and marks, and each step's call. An
njUnitMatrix(NULL) that opens no window and lies in none, and a window
that no pop in its function closes, print as such.

With --check it checks each guarded window: its guard's matching side
must be exactly the window, its push's statement through its pop's, and
the guard's non-matching side must be one call statement, of its shape's
kernel. Each pop inside the window and the one that closes it must count
its levels by a number, no argument of its push or of a step may call a
function or change a variable, and no directive may lie inside the guard.
A function-like macro that the file defines reads as no call where each of
its definitions calls nothing and changes nothing, but by another such
macro: an accessor, as a cast of a task's member is.
The call must take each angle as the window's turn about that axis spells
it, and a move's vector and the read's two vectors each as its pointer
(&v, p, or e for a cast (T *)e). It checks each
call of a kernel too, in the C as the port reads it: the call must be the
non-matching side of a guard whose matching side is a guarded window.
Neither the window's push nor the call may follow what would take it
alone as its body, an if, an else or a loop's head: a brace, a
statement's ; or a label's : must come before each. It fails, naming each
window or call that breaks the rule and how. It measures and checks, and
changes no file.
"""

import argparse
import re
from collections import Counter, defaultdict
from dataclasses import dataclass, field
from pathlib import Path

from regions import viewed
from tool import fail

# a string or character literal, which the scan for calls blanks
LITERAL = re.compile(r'"(?:\\.|[^"\\\n])*"|\'(?:\\.|[^\'\\\n])*\'')
# a comment or a literal: a comment is blanked (including // comments
# continued across lines by a trailing backslash), and a literal keeps a
# comment's opener in it from being one
NOISE = re.compile(r'/\*.*?\*/|//[^\n]*(?:\\\n[^\n]*)*|' + LITERAL.pattern, re.S)
# a preprocessor line: its name and the rest
DIRECTIVE = re.compile(r'[ \t]*#[ \t]*([a-z]+)(.*)')
# a conditional's test of one name: whether it is defined, and the name
DEFINED = re.compile(r'(!?)\s*defined\s*(?:\(\s*(\w+)\s*\)|(\w+))\s*')
# the switches a conditional selects by, each with whether SHC's build defines it
SWITCHES = {'NONMATCHING': False, 'DREAMCAST': True}
# a C integer literal, and its digits
INTEGER = re.compile(r'(0[xX][0-9a-fA-F]+|0[0-7]*|[1-9][0-9]*)[uUlL]*')
# what changes a variable in a step's argument: an increment, a decrement
# or an assignment, but no comparison
ASSIGNS = re.compile(r'\+\+|--|<<=|>>=|(?<![=!<>])=(?!=)')
CALL = re.compile(r'\b([A-Za-z_]\w*)\s*\(')
# a call through an expression, as (*f)() or f[i]() make: an argument list
# after a ) or a ]. A cast of a parenthesized operand, as (Angle)(a), reads
# as one too
INDIRECT = re.compile(r'[)\]]\s*\(')
# what makes a window's steps run in other than their written order
BRANCH = re.compile(r'\b(if|for|while|do|switch|goto|return|break|continue)\b|\?')
# what C spells with a parenthesis after a name, which no call is
KEYWORDS = {'if', 'for', 'while', 'switch', 'return', 'sizeof', 'case', 'do', 'else'}
# a null matrix, as the sources spell it, and the unit matrices a push loads
NULL = ('NULL', '0')
UNITS = ('&_unit_matrix_', '&_nj_unit_matrix_')
# a cast to a pointer, and what it casts
CAST = re.compile(r'\(\s*(?:const\s+)?\w+\s*\*\s*\)\s*(.+)')
# a name, or a call of one with no parentheses inside, with members and
# subscripts, which binds tighter than & and a cast
POSTFIX = re.compile(r'[A-Za-z_]\w*(?:\([^()]*\))?(?:\.\w+|->\w+|\[[^\[\]]*\])*')
# a function-like macro's definition: its name, and its body with each
# line it continues
DEFINE = re.compile(r'^[ \t]*#[ \t]*define[ \t]+([A-Za-z_]\w*)\(([^()]*)\)((?:[^\n]*\\\n)*[^\n]*)', re.M)
# an old-style definition's declarator, its name and its list of names,
# before the declaration of a parameter
OLD_STYLE = re.compile(r'([A-Za-z_]\w*)\s*\(\s*[A-Za-z_]\w*(?:\s*,\s*[A-Za-z_]\w*)*\s*\)\s*(?=[A-Za-z_])')

# each step's letters by the member that takes the matrix first, and by the
# member that works on the current matrix alone
STEPS = {'njRotateX': 'X', 'njRotateY': 'Y', 'njRotateZ': 'Z', 'njRotate': 'R', 'njRotateXYZ': 'XYZ',
         'njRotateZXY': 'ZXY', 'njTranslate': 'T', 'njTranslateV': 'T', 'njScale': 'S', 'njScaleV': 'S',
         'njUnitMatrix': 'U', 'njCalcVector': 'vector', 'njCalcPoint': 'point', 'njCalcPoints': 'points'}
CURRENT = {'njTranslateEx': 'T', 'njScaleEx': 'S'}
MARKS = ('calls', 'spread', 'branches', 'guarded')
# turn.h's kernel for each shape it stands in for, and what each of its
# arguments takes: the angle of the turn about an axis, the move's vector,
# or the read's vector in or out
KERNELS = {
    'X vector': ('zam_vec3_turn_x', ('X', 'in', 'out')),
    'Y vector': ('zam_vec3_turn_y', ('Y', 'in', 'out')),
    'Z vector': ('zam_vec3_turn_z', ('Z', 'in', 'out')),
    'Z X Y vector': ('zam_vec3_turn_yxz', ('X', 'Y', 'Z', 'in', 'out')),
    'Y X Z vector': ('zam_vec3_turn_zxy', ('X', 'Y', 'Z', 'in', 'out')),
    'T Y point': ('zam_vec3_place_y', ('T', 'Y', 'in', 'out')),
    'T Z Y X point': ('zam_vec3_place_xyz', ('T', 'X', 'Y', 'Z', 'in', 'out')),
    'T Z X Y point': ('zam_vec3_place_yxz', ('T', 'X', 'Y', 'Z', 'in', 'out')),
}
# how many sources the summary names, the most windows first
MOST = 12


@dataclass
class Call:
    """A call in a function's body: its name, its arguments as written with
    the spaces between their tokens collapsed, its line, and the span of its
    text."""
    name: str
    args: list
    line: int
    start: int
    end: int

    def __str__(self):
        return f'{self.name}({", ".join(self.args)})'


@dataclass
class Window:
    """A window, as the module's docstring defines it: where it opens, its
    function, the call that opens it, its steps as (letters, call), with
    'call' for a call that is none, and its marks. opening holds the calls
    that open it: its push, then the njUnitMatrix(NULL) where that loads the
    unit matrix. closed is False where no pop closes it, and pop is the pop
    that does. replaced is its guard's non-matching side, where it is
    guarded, guard counts the guard as matching_side does, exact is whether
    the guard's matching side is the window and no more, and controlled
    whether its push follows what takes it alone as its body. accessors
    holds the file's macros that read as no call in an argument."""
    path: str
    function: str
    line: int
    opener: str
    opening: list = field(default_factory=list)
    steps: list = field(default_factory=list)
    marks: set = field(default_factory=set)
    closed: bool = True
    pop: Call = None
    replaced: str = ''
    guard: int = None
    exact: bool = False
    controlled: bool = False
    reversed_guard: bool = False
    accessors: frozenset = frozenset()

    @property
    def shape(self):
        return ' '.join(letters for letters, _ in self.steps if letters != 'call')

    @property
    def kernel(self):
        """turn.h's kernel for the window's shape, or None."""
        return KERNELS[self.shape][0] if self.shape in KERNELS else None

    @property
    def taken(self):
        """Whether the window is closed, has a kernel's shape and counts
        under no mark but guarded: one run of statements, which PORTS.md's
        form can hold. Whether a guard's call is the kernel's is --check's."""
        return bool(self.kernel) and self.closed and not self.marks - {'guarded'}


def selects(name, rest):
    """What a conditional opened by #name rest selects by: (switch, built)
    for a test of one of SWITCHES, where built is 0 if SHC builds its first
    side and 1 if its #else, or (None, None) for a test this can't select."""
    if name in ('ifdef', 'ifndef'):
        switch, defined = rest.strip(), name == 'ifdef'
    else:
        test = DEFINED.fullmatch(rest.strip())
        if not test:
            return None, None
        switch, defined = test[2] or test[3], not test[1]
    if switch not in SWITCHES:
        return None, None
    return switch, 0 if SWITCHES[switch] == defined else 1


def matching_side(text, port=False):
    """text, C, as SHC reads it, and its guards. Comments and preprocessor
    lines are blanked, with each line a directive continues, and so is each
    side of a conditional that SHC doesn't build. Every newline stays, so a
    place keeps its line, which counts from 1. The guards of NONMATCHING are
    {line: (guard, replaced, matched)} for each line of a guard's matching
    side: guard counts the guards in the order they close, from 0, and
    replaced and matched are the text of the guard's two sides, comments
    blanked, with each directive nested in them. A conditional's first
    group is one side, and the groups after it are the other, with each
    #elif that opens one. With port, text reads as the port reads it, which
    defines both switches: each guard's non-matching side is kept, and the
    guards are keyed by the lines of that side."""
    # the lines that end in a backslash, which C joins to the next before it
    # reads a comment
    spliced = {number for number, line in enumerate(text.split('\n'), 1) if line.endswith('\\')}
    text = NOISE.sub(lambda noise: noise[0] if noise[0][0] in '"\'' else re.sub(r'[^\n]', ' ', noise[0]), text)
    kept, guards, closed = [], {}, 0
    # for each conditional open: its switch, the side SHC builds, the side
    # its lines fall in now, and the lines of each side
    groups = []
    continued = False
    for number, line in enumerate(text.split('\n'), 1):
        directive = None if continued else DIRECTIVE.match(line)
        if not continued and not directive:
            built = all(switch is None or (side == at) != (port and switch == 'NONMATCHING')
                        for switch, side, at, _ in groups)
            kept.append(line if built else '')
            for group in groups:
                group[3][group[2]].append((number, line))
            continue
        continued = number in spliced
        kept.append('')
        name = directive[1] if directive else None
        if name in ('elif', 'elifdef', 'elifndef') and groups:
            # the groups after a conditional's first make its second side,
            # which an #elif opens and holds, as SHC builds one of them or none
            groups[-1][2] = 1
        # a directive lies in each side it stands inside: an #else or #endif
        # isn't its own conditional's, and an #elif is
        own = groups[-1] if groups and name in ('else', 'endif') else None
        for group in groups:
            if group is not own:
                group[3][group[2]].append((number, line))
        if name in ('if', 'ifdef', 'ifndef'):
            groups.append([*selects(name, directive[2]), 0, ([], [])])
        elif name == 'else' and groups:
            groups[-1][2] = 1
        elif name == 'endif' and groups:
            switch, side, _, sides = groups.pop()
            if switch == 'NONMATCHING':
                matching, replacing = sides[side], sides[1 - side]
                guard = (closed, '\n'.join(line for _, line in replacing), '\n'.join(line for _, line in matching),
                         side == 0)
                guards.update(dict.fromkeys((number for number, _ in (replacing if port else matching)), guard))
                closed += 1
    return '\n'.join(kept), guards


def controls(text, at):
    """Whether what comes before text[at], C as matching_side gives it with
    its literals blanked, takes a statement there alone as its body: an
    if's head, a loop's or an else. A brace, a statement's ; or a label's :
    would end what comes before."""
    before = text[:at].rstrip()
    return bool(before) and before[-1] not in '{};:'


def close(text, at):
    """The index past the parenthesis that closes the one at text[at]."""
    depth = 0
    for i in range(at, len(text)):
        if text[i] == '(':
            depth += 1
        elif text[i] == ')':
            depth -= 1
            if depth == 0:
                return i + 1
    return len(text)


def blank(text):
    """text with each literal's characters blanked, so its length stays."""
    return LITERAL.sub(lambda literal: ' ' * len(literal[0]), text)


def spaced(text):
    """text, C, with each run of spaces between its tokens made one space and
    none at its ends. A literal keeps the spaces inside it."""
    return re.sub(LITERAL.pattern + r'|\s+', lambda run: run[0] if run[0][0] in '"\'' else ' ', text).strip()


def arguments(text, scanned):
    """The arguments of a call whose parentheses hold text, each with the
    spaces between its tokens collapsed, as spaced() does. scanned is text
    with its literals blanked, where the commas between arguments are
    found."""
    found, depth, start = [], 0, 0
    for i, char in enumerate(scanned):
        if char in '([{':
            depth += 1
        elif char in ')]}':
            depth -= 1
        elif char == ',' and depth == 0:
            found.append(text[start:i])
            start = i + 1
    found.append(text[start:])
    return [spaced(argument) for argument in found] if text.strip() else []


def functions(text):
    """Each function of text, C as matching_side gives it, as (name, start,
    end): the span of its body, from its opening brace to past its
    closing one. A body follows its declarator's ), or in an old-style
    definition the ; of its parameters' last declaration."""
    # the index past the last brace that closes at file scope, from which
    # an old-style definition's declarator is sought
    found, depth, opened, after = [], 0, None, 0
    for brace in re.finditer(r'[{}]', text):
        i = brace.start()
        if brace[0] == '}':
            depth -= 1
            if depth == 0:
                after = i + 1
                if opened:
                    found.append((*opened, i + 1))
                    opened = None
            continue
        if depth == 0:
            j = i - 1
            while j >= 0 and text[j].isspace():
                j -= 1
            if j >= 0 and text[j] == ')':
                inside = 0
                while j >= 0:
                    inside += {')': 1, '(': -1}.get(text[j], 0)
                    if inside == 0:
                        break
                    j -= 1
                name = re.search(r'([A-Za-z_]\w*)\s*$', text[max(0, j - 200):j])
                opened = (name[1] if name else '?', i)
            elif j >= 0 and text[j] == ';':
                declarators = list(OLD_STYLE.finditer(text, after, j))
                opened = (declarators[-1][1] if declarators else '?', i)
        depth += 1
    return found


def calls(text, start=0, end=None):
    """Each outermost call of text[start:end], in order, as a Call. A call
    inside another's arguments is the other's, and one inside a literal is
    none."""
    end = len(text) if end is None else end
    scanned = blank(text[start:end])
    found, past = [], 0
    line, counted = text.count('\n', 0, start) + 1, 0
    for call in CALL.finditer(scanned):
        if call.start() < past or call[1] in KEYWORDS:
            continue
        line += scanned.count('\n', counted, call.start())
        counted = call.start()
        opening = call.end() - 1
        past = close(scanned, opening)
        inner = slice(start + opening + 1, start + past - 1)
        found.append(Call(call[1], arguments(text[inner], scanned[opening + 1:past - 1]), line, start + call.start(),
                          start + past))
    return found


def accessors(text):
    """The function-like macros that text, C, defines, each of whose
    definitions calls nothing and changes nothing, but by another of them.
    Each reads in an argument as the expression it stands for, as a cast of
    a task's member does, and runs nothing a kernel's call could reorder."""
    bodies = defaultdict(list)
    for define in DEFINE.finditer(NOISE.sub(lambda noise: re.sub(r'[^\n]', ' ', noise[0]), text)):
        bodies[define[1]].append(blank(define[3].replace('\\\n', ' ')))
    taken = set(bodies)
    while True:
        stirring = {name for name in taken if any(
            ASSIGNS.search(body) or INDIRECT.search(body)
            or any(called not in KEYWORDS and called not in taken for called in CALL.findall(body))
            for body in bodies[name])}
        if not stirring:
            return frozenset(taken)
        taken -= stirring


def stirs(call, taken=frozenset()):
    """Whether an argument of call calls a function, by its name or through
    an expression, or changes a variable, which a kernel's call may run in
    another order than the window's. A macro of taken, accessors' for the
    call's file, calls nothing."""
    inside = blank(', '.join(call.args))
    return (any(name not in KEYWORDS and name not in taken for name in CALL.findall(inside))
            or bool(INDIRECT.search(inside)) or bool(ASSIGNS.search(inside)))


def null(call):
    return bool(call.args) and call.args[0] in NULL


def pushes(call):
    """Whether call pushes the matrix stack."""
    return call.name in ('njPushMatrixEx', 'njPushMatrix', 'matrix_push_unit')


def pushes_unit(call):
    """Whether call pushes the matrix stack and makes the unit matrix
    current."""
    return call.name == 'matrix_push_unit' or call.name == 'njPushMatrix' and len(call.args) == 1 and call.args[0] in UNITS


def counted(call):
    """Whether call pops no levels, or as many as a number says."""
    return call.name != 'njPopMatrix' or bool(call.args) and bool(INTEGER.fullmatch(call.args[0]))


def pops(call):
    """How many levels of the matrix stack call pops."""
    if call.name == 'njPopMatrixEx':
        return 1
    if call.name != 'njPopMatrix':
        return 0
    if not counted(call):
        return 1
    digits = INTEGER.fullmatch(call.args[0])[1]
    return int(digits, 16 if digits[1:2] in ('x', 'X') else 8 if digits[0] == '0' else 10)


def letters(call):
    """call's letters as a window's shape names its step, or 'call'."""
    if call.name == 'TURN' and len(call.args) == 2 and call.args[0] in ('njRotateX', 'njRotateY', 'njRotateZ'):
        return STEPS[call.args[0]]
    if call.name in CURRENT:
        return CURRENT[call.name]
    return STEPS[call.name] if call.name in STEPS and null(call) else 'call'


def windows(path, text):
    """Each window of text, the C of the file at path, and each
    njUnitMatrix(NULL) that opens none and lies in none, as a Window that
    call opens, with no steps, that no pop closes."""
    taken = accessors(text)
    text, guards = matching_side(text)
    scanned = blank(text)
    found = []
    for function, start, end in functions(scanned):
        body = calls(text, start, end)
        # the places in body of the calls a window holds
        held = set()
        for i, call in enumerate(body):
            unit = call.name == 'njUnitMatrix' and null(call)
            if pushes_unit(call):
                opened, first = i, i + 1
            elif unit and i and pushes(body[i - 1]) and not pushes_unit(body[i - 1]):
                opened, first, call = i - 1, i + 1, body[i - 1]
            elif unit and i not in held:
                found.append(Window(path, function, call.line, str(call), closed=False))
                continue
            else:
                continue
            window = Window(path, function, call.line, str(call), body[opened:first], accessors=taken)
            if call.line in guards:
                window.marks.add('guarded')
                window.guard, window.replaced = guards[call.line][:2]
                window.reversed_guard = guards[call.line][3]
                window.controlled = controls(scanned, call.start)
            depth, last = 1, None
            for place, inner in enumerate(body[first:], first):
                held.add(place)
                depth += pushes(inner) - pops(inner)
                if depth <= 0:
                    last = inner if depth == 0 else None
                    break
                window.steps.append((letters(inner), inner))
            if last is None:
                window.closed = False
                found.append(window)
                continue
            window.pop = last
            statement = re.compile(r'\s*;').match(scanned, last.end)
            if call.line in guards and statement:
                window.exact = ' '.join(guards[call.line][2].split()) == ' '.join(
                    text[call.start:statement.end()].split())
            inside = scanned[call.end:last.start]
            if any(letters == 'call' for letters, _ in window.steps):
                window.marks.add('calls')
            if BRANCH.search(inside):
                window.marks.add('branches')
            for inner in body[i:first]:
                inside = inside.replace(scanned[inner.start:inner.end], ' ', 1)
            for _, inner in window.steps:
                inside = inside.replace(scanned[inner.start:inner.end], ' ', 1)
            if re.sub(r'[\s;]', '', inside):
                window.marks.add('spread')
            found.append(window)
    return found


def vector_pointers(pointer):
    """The spellings of the NJS_VECTOR/NJS_POINT3 pointer that pointer, C,
    gives, as the module's docstring defines them."""
    cast = CAST.fullmatch(pointer)
    if cast and POSTFIX.fullmatch(cast[1]):
        return {pointer, cast[1]}
    return {pointer}


def problems(window):
    """What breaks --check's rule in window, a guarded window, each as a
    line that names its place."""
    where = f'{window.path}:{window.line}: {window.function}'
    if window.reversed_guard:
        return [f'{where}: NONMATCHING guard must place the non-matching side first (#ifdef NONMATCHING, not #ifndef)']
    if not window.closed:
        return [f'{where}: a guard holds a window that no pop takes back to the depth it opened at']
    if not window.kernel or not window.taken:
        return [f'{where}: a guard holds a window whose shape and marks take no kernel: {window.shape or "(none)"}']
    if not window.exact:
        return [f'{where}: the guard\'s matching side must be the window, from its push to its pop, and no more']
    if window.controlled:
        return [f'{where}: {window.opener} follows what takes it alone as its body, an if, an else or a loop\'s head: '
                'braces must hold the guard']
    guessed = [call for call in (*(call for _, call in window.steps), window.pop) if not counted(call)]
    if guessed:
        return [f'{where}: {guessed[0]} pops levels that no number counts, so the window may close elsewhere']
    # the unit matrix replaces the matrix a push takes, but the push's
    # argument still runs, where the kernel's call runs none of it
    stirring = [call for call in (*window.opening, *(call for _, call in window.steps))
                if stirs(call, window.accessors)]
    if stirring:
        return [f'{where}: {stirring[0]} calls or changes something in its arguments, which its kernel\'s call may '
                'run in another order or not at all']
    name, takes = KERNELS[window.shape]
    made = calls(window.replaced)
    if len(made) != 1 or made[0].name != name or window.replaced[:made[0].start].strip() or not re.fullmatch(
            r'\s*;\s*', window.replaced[made[0].end:]):
        return [f'{where}: the guard\'s other side must be one call of {name}, and no more']
    # how many arguments the check reads of each step's call: the turn's
    # angle, the move's vector, or the read's two vectors
    reads = {'X': 2, 'Y': 2, 'Z': 2, 'T': 1, 'vector': 3, 'point': 3}
    short = [call for letter, call in window.steps if len(call.args) < reads[letter]]
    if short:
        return [f'{where}: {short[0]}, on line {short[0].line}, takes too few arguments for its step']
    given = {}
    for letter, call in window.steps:
        if letter in ('X', 'Y', 'Z'):
            given[letter] = {call.args[1]}
        elif letter == 'T':
            given['T'] = vector_pointers(call.args[-1]) if call.name != 'njTranslate' else set()
        else:
            given['in'], given['out'] = vector_pointers(call.args[1]), vector_pointers(call.args[2])
    found = []
    for i, (taken, argument) in enumerate(zip(takes, made[0].args)):
        if argument not in given[taken]:
            want = ' or '.join(sorted(given[taken])) or 'a vector, which njTranslate gives as three floats'
            found.append(f'{where}: {name}\'s argument {i + 1} is {argument}, where the window gives {want}')
    if len(made[0].args) != len(takes):
        found.append(f'{where}: {name} takes {len(takes)} arguments, and the guard gives {len(made[0].args)}')
    return found


def strays(path, text, found):
    """--check's lines for each call of a kernel in text, the C of the file
    at path, as the port reads it: a call that isn't the non-matching side
    of a guard whose matching side is a guarded window of found, the file's
    windows, or that follows what takes it alone as its body."""
    ported, guards = matching_side(text, port=True)
    scanned = blank(ported)
    held = {window.guard for window in found if 'guarded' in window.marks}
    names = {name for name, _ in KERNELS.values()}
    lines = []
    for function, start, end in functions(scanned):
        for match in CALL.finditer(scanned[start:end]):
            name = match[1]
            if name not in names:
                continue
            pos = start + match.start()
            line = ported.count('\n', 0, pos) + 1
            where = f'{path}:{line}: {function}'
            if line not in guards or guards[line][0] not in held:
                lines.append(f'{where}: {name} stands in for no window: it must be the non-matching side of a '
                             'guard whose matching side is the window it replaces')
            elif controls(scanned, pos):
                lines.append(f'{where}: {name} follows what takes it alone as its body, an if, an else or a '
                             'loop\'s head: braces must hold the guard')
    return lines


def listing(window):
    """window's line of --list."""
    where = f'{window.path}:{window.line}: {window.function}'
    if not window.closed and window.opener.startswith('njUnitMatrix('):
        return f'{where}: {window.opener} opens no window'
    marks = ''.join(f' [{mark}]' for mark in MARKS if mark in window.marks)
    unclosed = ', which no pop closes' if not window.closed else ''
    steps = '; '.join(f'{letters} {call}' for letters, call in window.steps)
    return f'{where}: {window.opener}: {window.shape or "(none)"}{marks}{unclosed}: {steps}'


def summary(found):
    """The summary's lines: a row for each shape, the totals, and the
    sources that hold the most windows."""
    whole = [window for window in found if window.closed]
    shapes = defaultdict(list)
    for window in whole:
        shapes[window.shape or '(none)'].append(window)
    width = max([len(shape) for shape in shapes] + [len('shape')])
    lines = [f'{"shape":<{width}}  windows  sources  ' + '  '.join(MARKS) + '  kernel']
    for shape, held in sorted(shapes.items(), key=lambda row: (-len(row[1]), row[0])):
        counts = '  '.join(f'{sum(mark in window.marks for window in held):{len(mark)}}' for mark in MARKS)
        lines.append(f'{shape:<{width}}  {len(held):7}  {len({window.path for window in held}):7}  {counts}  '
                     f'{held[0].kernel or "-"}')
    taken = [window for window in whole if window.taken]
    kernels = sum(1 for window in whole if window.kernel)
    lines.append(f'{len(whole)} windows in {len({window.path for window in whole})} sources. {kernels} take a '
                 f'kernel\'s shape, {len(taken)} of them in one run of statements, and '
                 f'{sum("guarded" in window.marks for window in taken)} of those are guarded')
    stray = len(found) - len(whole)
    if stray:
        lines.append(f'{stray} more, which --list names: an njUnitMatrix(NULL) that opens no window, or a window '
                     'that no pop closes')
    lines.append('')
    lines.append('sources with the most windows')
    for path, count in Counter(window.path for window in whole).most_common(MOST):
        lines.append(f'{count:7}  {path}')
    return lines


def sources():
    """Each .c and .h file of src/ and modules/, in path order. A working
    directory that lacks one of them fails."""
    tops = ('src/', 'modules/')
    missing = [top for top in tops if not Path(top).exists()]
    if missing:
        fail(*(f'{top}: not found (run from repository root)' for top in missing))
    return sorted(str(path) for top in tops for kind in ('*.c', '*.h') for path in Path(top).rglob(kind))


def main(argv=None):
    parser = argparse.ArgumentParser(prog='windows', description=__doc__.split('\n\n')[0])
    parser.add_argument('files', metavar='FILE', nargs='*', help='a C source; by default those of src/ and modules/')
    shown = parser.add_mutually_exclusive_group()
    shown.add_argument('--list', action='store_true', help='print each window, not the summary')
    shown.add_argument('--check', action='store_true', help="check each guarded window's kernel call")
    args = parser.parse_args(argv)
    paths = args.files or sources()
    if args.check:
        kernel_names = {name for name, _ in KERNELS.values()}
        broken = []
        for path in paths:
            text = viewed(path, 'latin-1')
            found = windows(path, text)
            broken += [line for window in found
                       if 'guarded' in window.marks
                       and (window.kernel or any(name in window.replaced for name in kernel_names))
                       for line in problems(window)]
            broken += strays(path, text, found)
        if broken:
            fail(*broken)
        return
    found = [window for path in paths for window in windows(path, viewed(path, 'latin-1'))]
    print('\n'.join([listing(window) for window in found] if args.list else summary(found)))


if __name__ == '__main__':
    main()
