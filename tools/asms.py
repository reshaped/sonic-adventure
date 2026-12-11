"""Check the asm statements the port wrote for GCC: each is volatile, names
its registers, and names or clobbers memory, as its template needs and no
further, so that GCC schedules its own code around it.

    python3 tools/asms.py [--allow TABLE] FILE...

FILE is each C source and header to check. A statement is a GNU asm that
names no declaration's symbol or register: an asm that follows a declarator
names one, where it has no qualifier and no colon. SHC reads no GNU asm, so
its own assembly holds no statement: a body under a #pragma inline_asm, or
a #pragma asm block. A statement belongs to the function whose body holds
it, or to the macro that defines it. One at file scope belongs to neither.
It is code of its own, with none of GCC's around it, so the notes alone
read it. One in a body whose function's name the check can't read fails as
another does, and no row answers it.

The check reads a file as make dc's GCC compiles it, where a guard decides
(PORTS.md#switches). make dc defines NONMATCHING and DREAMCAST, so the
check leaves out each group after the first of an #ifdef of either, and the
first group of an #ifndef of either, a statement's part there and SHC's
#pragma there with the rest. It resolves no other conditional. So it reads
each group of an #if or of another #ifdef or #ifndef, by the SH-4's rules,
whichever of them GCC compiles, a statement's parts in each group as one
statement's, and a host's C under engine/ as it reads the port's.

A template is the instructions a statement writes, as its strings spell
them. A rule reads them one to a line or between ;s, less each comment,
label and directive, and takes %0 or %[name] for the register GCC picks for
an operand. This fails, naming each statement's path:line, on:

- macro: a statement that a macro supplies in part, which the check can't
  read: a name among its qualifiers or in its template, an operand without
  a constraint of its own, a clobber that is no string, or the keyword with
  no parenthesis after it, as it ends the text of a macro that stands for
  it. A # before a macro's parameter is such a part of a template, and a
  token past the parenthesis that closes an operand's value is such a part
  of the operands, as MORE in "r"(p) MORE, where MORE stands for , "r"(q).
  The other rules read the statement without that part;
- volatile: an asm with outputs that is volatile without cause, or has
  cause and is not. GCC keeps an asm for its outputs: it may drop one whose
  outputs nothing reads, merge two alike, and lift one out of a loop.
  volatile stops all three, and keeps the volatile asms in their order. The
  cause is state GCC can't see, which the template touches. That is XMTRX,
  the FPU's other bank and its mode: FTRV, FRCHG, FSCHG, XMTRX, an XF or XD
  register, or FPSCR. It is the processor's state: STC, LDC, SLEEP, TRAPA,
  RTE, or SR, VBR, GBR, SSR, SPC, SGR or DBR. It is the cache and the store
  queues: PREF, MOVCA.L, OCBI, OCBP or OCBWB. It is a lock's TAS.B, and a
  call by JSR, BSR or BSRF, whose callee does what GCC can't see. A PREF, a
  MOVCA.L or FSCHGs that come in pairs allow volatile and ask for none: a
  PREF that asks the cache for a line ahead, a MOVCA.L that claims a line
  the asm's own stores fill, and pairs that leave the transfer size as they
  found it lose nothing where GCC drops such an asm with its outputs. A
  PREF that sends a store queue loses its send there, so its asm says
  volatile. The rule asks it of a PREF of an address that the template
  stores through, which sends the queue those stores fill, but can't tell a
  send of a queue that other code fills from a PREF ahead. A volatile asm
  that the operands rule names stands until its registers are named:
  volatile keeps GCC from dropping, merging or lifting its read, though it
  ties the read to nothing GCC's code writes there. An asm without outputs
  is volatile whether it says so or not, and so is an asm goto, so either
  may say so. The rule reads no operand's type. So it names a volatile asm
  that reads a hardware register through an operand, and a row answers it;
- operands: a template that names a register which no operand and no
  clobber of the statement names: R0 to R15 or SP, a float register as FRn,
  DRn or FVn, or FPUL, PR, MACH, MACL or T. GCC takes an asm to read its
  inputs and to change its outputs and its clobbers, and nothing else. So
  it may merge or move a read of a register the statement doesn't name, and
  it keeps its own values in one the template changes. A register variable
  names its register to the operand that takes it: after register void *sp
  __asm__("r15"), the input "r"(sp) is R15. The check takes an operand whose
  value is the variable's name alone, and the declaration of the name that
  is in scope at the statement by C's braces, where GCC compiles it: a
  plain declaration of the name nearer the statement hides the variable. A
  constraint of z names R0 too, one of w FR0, and one of y FPUL. A clobber
  names a register that the template writes before it reads it. One that
  it reads first holds what GCC's code left there, which the clobber
  doesn't name. An instruction reads each register that an operand but its
  last names or that an address names, and its last operand's too, but
  where it moves, loads, sets or converts a value into it. It writes its
  last operand's register, but where it compares, tests or multiplies, or
  branches to the address it holds, and the register of an @rN+ or an
  @-rN. A FIPR writes the last float of its last operand alone. A
  multiply writes MACH and MACL, and a call PR and T, though no operand
  names them. A MAC adds to MACH and MACL, and writes neither before it
  reads it. An instruction that sets SR's T bit, as CMP, TST, DT, a
  one-bit shift or SETT does, writes T, and so does an LDC to SR. BT, BF
  and MOVT read it, and ADDC, ROTCL and their like read it and then write
  it. GCC keeps a comparison's T in place across an asm that names none.
  The rule reads the template in its order, and follows no branch. A DRn
  names its two FRn and an FVn its four, in a template as in a clobber.
  It holds each operand to its constraint too, where the template takes it
  by %0 or %[name], or by the register that a register variable or a
  constraint gives it. GCC uses an input again after the asm, so the
  template writes none that no output names. An output without a + holds
  nothing of GCC's, so the template reads none before it writes it, but
  one that an input's digits tie to it. And GCC reads such an output after
  the asm, so the template writes it, where it lies in a register. The rule
  follows no branch, so it takes a write on one path for one on every path.
  %R0, %S0 and %T0 take the operand too, by a register of the pair that
  holds a value of two words. And GCC may give an output the register of an
  input, so the template writes none before it last reads an input of its
  class, R0 to R15 or the float registers, but one with an &, or one that
  a register variable or a constraint holds apart from the input's
  register. An operand whose constraint gives it no register is memory
  or a constant, which this rule doesn't hold. XMTRX and the volatile
  rule's other registers are no operand's and no clobber's to name, and
  this rule passes them. A row answers what a statement can't name: a
  register read whatever it holds, as the R0 a MOVCA.L stores to claim a
  cache line; and PR, MACH, MACL or T, read in a volatile asm where GCC's
  own code left it. No operand gives a template T, so one that needs a
  comparison's T runs the comparison itself;
- memory: a "memory" clobber the template doesn't need, or memory the
  template reaches that the statement names neither by a memory operand
  nor by the clobber. The clobber has GCC's code hold no value of memory in
  a register across the asm, and move none of its loads and stores across
  it. A memory operand names what a template reads and writes through an
  operand's register, as @%0 or @(r0,%[in]), and GCC schedules the rest:
  "m"(*p) for what p points at, "=m"(*(float (*)[3])out) for three floats,
  and an array without a bound for a run whose length the caller gives. A
  template reaches memory through its operands too where it takes a memory
  operand as %1, which GCC prints as the operand's address, and through a
  register variable's register: after register int *a __asm__("r4") and
  the input "r"(a), @r4 is an operand's. An address is its base's, its
  last register: Rn of @Rn, @Rn+, @-Rn, @(4,Rn) or @(R0,Rn), whatever gives
  the 4 or R0. So the clobber fails on a template that reaches no memory,
  or reaches it through its operands alone. It stands where the template
  reaches memory no operand names: through a register no operand names, as
  @r1 or @(8,r15), or through GBR or PC, as @(4,gbr); in the callee of a
  JSR, BSR or BSRF, or the handler of a TRAPA; by PREF, which sends a store
  queue to the address QACR gives; or by OCBI, OCBP or OCBWB, which drop a
  cache line or write it to the memory another address reads. It stands
  too on a lock's TAS.B, and a TAS.B fails without it, whatever operands
  name: the lock guards memory that no operand names, which GCC's code
  reaches before the asm and after it. A call or a trap fails without it
  too, whatever operands name: its callee or its handler may reach memory
  that no operand bounds. A template that reaches memory,
  through its operands or not, fails too where the statement has neither a
  memory operand nor the clobber: GCC then moves its own loads and stores
  across the asm's. And one that reaches memory through its operands alone
  fails where it loads through them and no memory operand is an input or
  has a +, or stores through them and none is an output, or where it loads
  from a memory operand that GCC prints that is an output alone, or stores
  to one that is an input: GCC takes an asm to read its inputs and write
  its outputs. An instruction stores to its last operand where it has
  another, but a comparison, a test or a MAC, and loads from the rest; a
  TAS.B loads from its one and stores to it. A JMP reaches no memory
  through the register it takes, and a MOVA none at the address it takes. A
  memory operand is one whose constraint holds m, o, V, < or >, or one of
  SH's memory constraints, an S and two letters more. SH's other
  constraints of three letters, as Jmb or Pso, give a constant or a scratch
  register, and their letters count for none. A template with no
  instruction is a barrier, the clobber is its whole use, and the rule
  passes it. The rule follows no value from one register to another: a
  clobber stands on a template that copies an operand's register and loads
  through the copy;
- a line of TABLE that is no row, a row that repeats another, and a row
  that answers nothing, of a file the run reads or of no file at all. A
  run of some files alone holds no other file's rows to account. Nor does
  a build hold a row to account whose function only another region's lines
  of the file name: that region's build does (TOOLCHAIN.md#regions).

It prints a note, and fails on none, for:

- registers: a clobber list that names more than FLOATS float registers,
  each once: an FRn, a DRn's two and an FVn's four. GCC can't pick a vector
  register's floats: FIPR and FTRV read FV0, FV4, FV8 or FV12 whole. One
  FIPR reads two of them, and so do two FTRVs that run by turns. That is 8
  floats, which FLOATS is. A list past it names a third vector register,
  and GCC must empty each float it names around every copy of the asm;
- shuffle: a template that runs a FIPR, in which the moves outnumber the
  other instructions by more than RATIO to one. A move loads, stores or
  copies a value, or sets a constant: MOV, FMOV, FLDI0, FLDI1, FLDS, FSTS,
  LDS or STS. A vector register holds 4 floats, which RATIO is. So such a
  template moves more than a vector register's worth for each instruction
  that computes: it brings a FIPR its floats from where they lay.

TABLE, config/asms.txt unless --allow names another, holds the exceptions.
A row is PATH FUNCTION RULE FACT REASON: a file as its path from the root, a
function or macro of it, one of the six rules above by its name, what the
rule finds there, and the rest of the line, which says in plain words why
the statement stands. A row answers each statement of FUNCTION in PATH that
RULE names for FACT, a failure or a note, and nothing else silences one: a
row for a surplus "memory" clobber answers no missing one. FACT is, for
macro, the parts a macro supplies, as template or operands,clobbers; for
volatile, needless or wanting; for operands, each kind of fault the rule
finds, unnamed, clobbered, inputs, outputs, early or unwritten, with the
places it names, as clobbered:FR7,FR3;inputs:%[n]; for memory, surplus,
missing, lock, call or direction; for registers, the floats the clobbers
name, as 16; and for shuffle, the moves and the other instructions, as 5/1.
A run that names a statement says the FACT a row would answer. A # starts a
comment. A run with an empty TABLE names every statement a rule does.
"""

import argparse
import os
import re
from collections import namedtuple

from csource import GCC, KEYWORDS, LATER, OPENING, code, compiled, parse
from regions import taken
from tool import content, fail

# the table of exceptions a run reads unless --allow names another
ALLOWED = 'config/asms.txt'
# the rules a statement fails, and those a statement earns a note by, each in the order a run gives them
FAILURES = ('macro', 'volatile', 'operands', 'memory')
NOTES = ('registers', 'shuffle')
# the float registers a clobber list may name before the registers rule notes it: two vector registers' floats
FLOATS = 8
# the moves a template may run for each other instruction before the shuffle rule notes it: a vector register's
# floats
RATIO = 4

# the keyword that opens an asm, and the qualifiers GCC takes after it, volatile's spellings first
ASM = ('__asm__', '__asm', 'asm')
VOLATILE = ('volatile', '__volatile__', '__volatile')
QUALIFIERS = (*VOLATILE, 'inline', '__inline__', '__inline', 'goto')
# the parts of a statement that a macro can supply, in a statement's order: all of it past its keyword, a
# qualifier, some of its template, an operand's constraint, and a clobber
PARTS = ('statement', 'qualifiers', 'template', 'operands', 'clobbers')
# the keywords whose parentheses, in a function's head, hold no name of the function's: an attribute's, and an asm
# label's
ATTRIBUTES = ('__attribute__', '__attribute', *ASM)
# the keywords whose parentheses a statement can follow, where an asm after a declarator's names its symbol
CONTROLS = ('if', 'while', 'for', 'switch')
# the keywords a statement can follow, where an asm after any other name is that declarator's
OPENERS = ('else', 'do')
BRACKETS = {'(': 1, '[': 1, '{': 1, ')': -1, ']': -1, '}': -1}
# what a template takes for each escape a string spells, by the character after the backslash, where it isn't
# that character. and an escape as C reads one: by up to three octal digits, by x and every hex digit after it, or by
# the character after the backslash
ESCAPES = {'n': '\n', 't': '\t', 'r': '\r', 'a': '\a', 'b': '\b', 'f': '\f', 'v': '\v'}
ESCAPE = re.compile(r'\\(?:([0-7]{1,3})|x([0-9A-Fa-f]+)|(.))', re.S)
# a raw string, as GCC reads one in GNU C: its prefix, its delimiter and its text
RAW = re.compile(r'(?:u8|[uUL])?R"([^()\\\s]{0,16})\((.*)\)\1"', re.S)

# an assembler's comment in a template: between its marks, or from a ! to the line's end
COMMENT = re.compile(r'/\*.*?\*/|![^\n]*', re.S)
# the labels before an instruction, each of which may hold the %= that GCC numbers anew for each copy of the asm
LABELS = re.compile(r'\s*(?:(?:[\w.$]|%=)+:\s*)*')
# an operand of the statement, as its template names one, with the letter that picks its form, if any. and one
# that GCC prints as its register where it is one: without a letter, or with R, S or T, which print a register of
# the pair that holds a value of two words
OPERAND = re.compile(r'%[A-Za-z]?(?:\d+|\[\w+\])')
PLACEHOLDER = re.compile(r'%[RST]?(?:\d+|\[\w+\])')
# the instructions whose state GCC can't see, each by its mnemonic without its size: XMTRX and the FPU's mode, the
# processor's state, the cache and the store queues, a lock, and a call
BANK = ('ftrv', 'frchg', 'fschg')
SYSTEM = ('stc', 'ldc', 'sleep', 'trapa', 'rte')
CACHE = ('pref', 'movca', 'ocbi', 'ocbp', 'ocbwb')
LOCK = ('tas',)
CALLS = ('jsr', 'bsr', 'bsrf')
UNSEEN = (*BANK, *SYSTEM, *CACHE, *LOCK, *CALLS)
# those of them that leave GCC nothing to mistake where it drops an asm with its outputs, or merges two alike: a
# PREF that asks the cache for a line ahead, and a MOVCA.L that claims a line the asm's own stores fill
SPARED = ('pref', 'movca')
# a register whose state GCC can't see, as a template names one
HIDDEN = re.compile(r'(?<![\w$])(?:xmtrx|x[df]\d+|fpscr|sr|vbr|gbr|ssr|spc|sgr|dbr)(?!\w)', re.I)
# a register that an operand or a clobber can name, as a template names one: a general register, a float register
# by each of its names, FPUL, PR, MACH or MACL
NAMED = re.compile(r'(?<![\w$.])(?:r1[0-5]|r\d|sp|fr1[0-5]|fr\d|dr1[0-4]|dr\d|fv(?:12|[048])|fpul|pr|mach|macl)'
                   r'(?![\w$.])', re.I)
# the instructions by which a template reaches memory no operand names, besides its own loads and stores: those
# that run other code, a store queue's flush, and those that part a cache line from its memory. MOVCA.L is none:
# an operand names the line it claims
REACH = (*CALLS, 'trapa', 'pref', 'ocbi', 'ocbp', 'ocbwb')
# those whose memory only the "memory" clobber names, whatever operands name: a callee's and a trap handler's,
# which no operand can bound, and what a lock's TAS.B guards
CLOBBERED = (*CALLS, 'trapa', *LOCK)
# the instructions that take an address and reach no memory there: a jump takes its target, and MOVA the address
ADDRESSED = ('jmp', 'mova')
# the letters of a constraint that make its operand memory
MEMORY = 'moV<>'
# the letters that open SH's constraints of three letters: B, C, I, J, K and P give a scratch register or a
# constant, and S memory
LONG = 'BCIJKPS'
SH_MEMORY = 'S'
# the letters of a constraint that pick one register, each with the register it picks
FIXED = {'z': 'r0', 'w': 'fr0', 'y': 'fpul'}
# the letters of a constraint that give its operand a register, each with the registers' class: R0 to R15, a float
# register, or FPUL. an operand of none of them is memory or a constant
CLASSES = {'r': 'r', 'z': 'r', 'f': 'f', 'w': 'f', 'y': 'y'}
# the marks of a constraint that say how an operand is used, not where it lies
MODIFIERS = '=+&%'
# the instructions that move a value and compute none
MOVES = ('mov', 'fmov', 'fldi0', 'fldi1', 'flds', 'fsts', 'lds', 'sts')
# the instructions that write their last operand and read none of it: they move, load, set or convert a value
SETS = ('mov', 'fmov', 'mova', 'movt', 'exts', 'extu', 'swap', 'not', 'neg', 'negc', 'lds', 'ldc', 'sts', 'stc',
        'fldi0', 'fldi1', 'flds', 'fsts', 'float', 'ftrc', 'fsca', 'fcnvsd', 'fcnvds')
# the instructions that read their last operand and write none of it: they compare, test or multiply, or branch to
# where it points. a FIPR writes the last float of its last operand alone
READS = ('cmp', 'tst', 'fcmp', 'mul', 'muls', 'mulu', 'dmuls', 'dmulu', 'mac', 'div0s', 'braf', 'bsrf')
# the registers an instruction writes that no operand of its names: a multiply's MACH and MACL, a MAC's, and a
# call's PR. and those it reads first: a MAC adds to what MACH and MACL hold
IMPLIED = {'mul': ('macl',), 'muls': ('macl',), 'mulu': ('macl',), 'dmuls': ('mach', 'macl'),
           'dmulu': ('mach', 'macl'), 'clrmac': ('mach', 'macl'), 'mac': ('mach', 'macl'), 'jsr': ('pr',),
           'bsr': ('pr',), 'bsrf': ('pr',)}
ADDED = {'mac': ('mach', 'macl')}
# the instructions that write the T bit: a compare's, a test's, a one-bit shift's or a division step's result, a
# carry, a lock's, and a call's, whose callee may change it. and those that read it: a branch on it, MOVT, and an
# add, a subtract, a negate or a rotate through the carry, and a division step
SETS_T = ('cmp', 'fcmp', 'tst', 'tas', 'dt', 'div0s', 'div0u', 'div1', 'addc', 'addv', 'subc', 'subv', 'negc', 'rotl',
          'rotr', 'rotcl', 'rotcr', 'shal', 'shar', 'shll', 'shlr', 'sett', 'clrt', *CALLS)
TAKES_T = ('bt', 'bf', 'movt', 'addc', 'subc', 'negc', 'rotcl', 'rotcr', 'div1')
# the keywords that a plain declaration's type may hold before the name it declares. A name no keyword is takes a
# type's place too, as a typedef's or a tag's
TYPES = {'auto', 'char', 'const', 'double', 'enum', 'extern', 'float', 'int', 'long', 'register', 'short', 'signed',
         'static', 'struct', 'union', 'unsigned', 'void', 'volatile'}
# what a plain declaration's name stands before, and what its type stands after
DECLARED = (';', '=', ',', '[', ')')
OPENED = (';', '{', '}', '(', ',')
# a float register, as a clobber, a template or a register variable names one: its kind and its number. And the
# floats each kind holds
FLOAT = re.compile(r'(fr|dr|fv)(\d+)', re.I)
HELD = {'fr': 1, 'dr': 2, 'fv': 4}


class Asm(namedtuple('Asm', 'line name volatile goto template outputs inputs names clobbers bound unread')):
    """An asm statement: the line its keyword is on, counting from 1; the function or macro it belongs to, None at
    file scope, or '' in braces whose function's name the check can't read; whether it says it is volatile, and
    whether it is an asm goto; its template, each string of it as GCC reads it, and nothing for what a macro puts
    between them; its outputs' and its inputs' constraints, in order, each '' where no string of the operand's own
    gives it; the name in brackets of each of its outputs and then its inputs, or ''; its clobbers; the register
    that the register variable of each of its outputs and then its inputs names, or ''; and each of PARTS that a
    macro supplies, in their order."""


class Hit(namedtuple('Hit', 'path line name rule text fact')):
    """A statement a rule names: its file as the run was given it, its line, the function or macro it belongs to,
    the rule, what the rule says of it, and what the rule finds there, as a row's FACT spells it."""


class Row(namedtuple('Row', 'line path name rule fact')):
    """A row of the table of exceptions: its line, counting from 1, and its fields before the reason."""


def spelled(literal):
    """The text that a string literal gives a template, where literal is the string as C spells it."""
    raw = RAW.fullmatch(literal)
    if raw:
        return raw[2]
    return ESCAPE.sub(escaped, literal[literal.index('"') + 1:-1])


def escaped(escape):
    """The character that escape stands for, ESCAPE's match in a string literal: a byte, by its digits."""
    octal, hexadecimal, other = escape.groups()
    if other is not None:
        return ESCAPES.get(other, other)
    return chr((int(octal, 8) if octal else int(hexadecimal, 16)) & 0xff)


def closing(tokens, at):
    """The index of the bracket that closes the one at tokens[at], or the number of tokens where none does."""
    depth = 0
    for index in range(at, len(tokens)):
        depth += BRACKETS.get(tokens[index].text, 0)
        if not depth:
            return index
    return len(tokens)


def opening(tokens, at):
    """The index of the bracket that the one at tokens[at] closes, or -1 where it closes none."""
    depth = 0
    for index in range(at, -1, -1):
        depth += BRACKETS.get(tokens[index].text, 0)
        if not depth:
            return index
    return -1


def parts(tokens, separator):
    """tokens split at each separator among them that lies inside no bracket of theirs."""
    found, depth = [[]], 0
    for token in tokens:
        depth += BRACKETS.get(token.text, 0)
        if token.text == separator and not depth:
            found.append([])
        else:
            found[-1].append(token)
    return found


def label(tokens, at, first):
    """Whether the asm at tokens[at], which takes no qualifier, names a declaration's symbol or register: it
    follows a declarator's name, ] or ), where a statement follows none. first is the index of the first token a
    statement can open at."""
    if at == first:
        return False
    before = tokens[at - 1]
    if before.text == ')':
        opened = opening(tokens, at - 1)
        return opened < 1 or tokens[opened - 1].text not in CONTROLS
    return before.text == ']' or (before.kind == 'name' and before.text not in OPENERS)


def variables(tokens, first):
    """Each register variable that tokens declare, a run of C's tokens without comments, as (the index of the
    token of its name, its register as its asm label spells it, in strings that may part it), in order. first is
    the index of the first token a statement can open at."""
    found = []
    for at in range(first + 1, len(tokens) - 3):
        if (tokens[at].text in ASM and tokens[at - 1].kind == 'name' and tokens[at + 1].text == '('
                and label(tokens, at, first)):
            end = at + 2
            while end < len(tokens) and tokens[end].kind == 'string':
                end += 1
            if at + 2 < end < len(tokens) and tokens[end].text == ')':
                found.append((at - 1, ''.join(spelled(token.text) for token in tokens[at + 2:end])))
    return found


def nesting(tokens, directives):
    """The braces among tokens, a run of C's tokens without comments: for each token, the index of the opening
    brace that holds it, innermost, or None outside each; and for each opening brace's index, the index of the
    brace that closes it, or the number of tokens where none does. directives are those of the text the tokens are
    of. Each later group of a conditional opens with the braces open at its #if, and after its #endif the braces
    stand as its first group left them."""
    inner, closes, stack, groups, at = [], {}, [], [], 0
    for index, token in enumerate(tokens):
        while at < len(directives) and directives[at].start < token.start:
            directive = directives[at]
            at += 1
            if directive.name in OPENING:
                groups.append([list(stack), None])
            elif directive.name in LATER and groups:
                if groups[-1][1] is None:
                    groups[-1][1] = list(stack)
                stack = list(groups[-1][0])
            elif directive.name == 'endif' and groups:
                left = groups.pop()[1]
                stack = stack if left is None else left
        inner.append(stack[-1] if stack else None)
        if token.text == '{':
            stack.append(index)
            closes[index] = len(tokens)
        elif token.text == '}' and stack:
            closes[stack.pop()] = index
    return inner, closes


def declares(tokens, at, first):
    """Whether tokens[at], a name, is the one a plain declaration declares: one of DECLARED follows it, and a type
    before it, names and *s, follows one of OPENED or opens the run at first. A declarator after a comma outside
    parentheses is its declaration's, whose type stands before the first declarator, the name before the first of
    DECLARED or of ASM where the statement opens."""
    if at + 1 < len(tokens) and tokens[at + 1].text not in DECLARED:
        return False

    def bare(at):
        # the index before the *s and qualifiers before tokens[at]
        before = at - 1
        while before >= first and (tokens[before].text == '*' or tokens[before].text in ('const', 'volatile')):
            before -= 1
        return before
    before = bare(at)
    if before >= first and tokens[before].text == ',':
        # back to where the statement opens, past the declarators before this one and their initializers. a comma
        # in parentheses parts a call's arguments, and a brace that no = opens closes a block
        while before >= first and tokens[before].text not in (';', '{'):
            opened = opening(tokens, before) if tokens[before].text in (')', ']', '}') else before
            if tokens[before].text in ('(', '[') or opened < first:
                return False
            if tokens[before].text == '}' and (opened == first or tokens[opened - 1].text != '='):
                break
            before = opened - 1
        named = next((index - 1 for index in range(before + 2, at) if tokens[index].text in (*DECLARED, *ASM)), None)
        if named is None or tokens[named].kind != 'name':
            return False
        before = bare(named)
    typed = before
    while before >= first and tokens[before].kind == 'name' and (tokens[before].text not in KEYWORDS
                                                                  or tokens[before].text in TYPES):
        before -= 1
    return before < typed and (before < first or tokens[before].text in OPENED)


def extent(tokens, at, inner, closes):
    """Where the scope of the name that tokens[at] declares ends, as an offset in the text: at the brace that
    closes the braces that hold it, or past the text at file scope. A parameter's scope is the body that follows
    its parentheses, or the parentheses where no body follows. inner and closes are nesting()'s."""
    opened, depth, before = inner[at], 0, at - 1
    while before > (-1 if opened is None else opened):
        if tokens[before].text == ')':
            depth += 1
        elif tokens[before].text == '(':
            if not depth:
                break
            depth -= 1
        before -= 1
    else:
        return tokens[closes[opened]].start if opened is not None and closes[opened] < len(tokens) else float('inf')
    shut = closing(tokens, before)
    after = shut + 1
    while after + 1 < len(tokens) and tokens[after].text in ATTRIBUTES and tokens[after + 1].text == '(':
        after = closing(tokens, after + 1) + 1
    if after < len(tokens) and tokens[after].text == '{':
        return tokens[closes[after]].start if closes[after] < len(tokens) else float('inf')
    return tokens[shut].start if shut < len(tokens) else float('inf')


def held(tokens, first, directives, taken):
    """A function that gives the register of the register variable a token names, or None where it names none:
    that of the declaration of its name among tokens, a run of C's tokens without comments, that is in scope at
    the token and nearest above it, where no plain declaration of the name is nearer. first is the index of the
    first token a statement can open at, and directives are those of the text the tokens are of. A declaration on
    a line that taken, compiled()'s, gives as False is none."""
    registers = dict(variables(tokens, first))
    names = {tokens[at].text for at in registers}
    if not names:
        return lambda token: None
    inner, closes = nesting(tokens, directives)
    declared = [(tokens[at].text, tokens[at].start, extent(tokens, at, inner, closes), registers.get(at))
                for at in range(first, len(tokens))
                if tokens[at].text in names and tokens[at].kind == 'name' and taken[tokens[at].line - 1] is not False
                and (at in registers or declares(tokens, at, first))]

    def register(token):
        found = [each for each in declared if each[0] == token.text and each[1] < token.start < each[2]]
        return max(found, key=lambda each: each[1])[3] if found else None
    return register


def constraint(operand):
    """The constraint of operand, the tokens of one of an asm's outputs or inputs: its strings before the
    parenthesis that opens its value, past the name it has in brackets. None where no string is there, or a token
    that is no string, or where a token follows the parenthesis that closes its value: a macro supplies those."""
    at = closing(operand, 0) + 1 if operand[0].text == '[' else 0
    value = next((index for index in range(at, len(operand)) if operand[index].text == '('), len(operand))
    if (value in (at, len(operand)) or any(token.kind != 'string' for token in operand[at:value])
            or closing(operand, value) != len(operand) - 1):
        return None
    return ''.join(spelled(token.text) for token in operand[at:value])


def value(operand):
    """The token of the variable that operand's value is, the tokens of one of an asm's outputs or inputs, or None
    where its value is more than a name: the lone token in the parentheses that end it, and in any that hold it
    alone."""
    opened = opening(operand, len(operand) - 1) if operand[-1].text == ')' else -1
    inside = operand[opened + 1:-1]
    while inside and inside[0].text == '(' and closing(inside, 0) == len(inside) - 1:
        inside = inside[1:-1]
    return inside[0] if opened > 0 and len(inside) == 1 and inside[0].kind == 'name' else None


def read(tokens, first, named, register, taken):
    """Each asm statement among tokens, a run of C's tokens without comments, in order. first is the index of the
    first token a statement can open at. named gives the function or macro that a statement belongs to, from the
    token of its keyword. register gives the register of the register variable that a token names, or None. A
    statement's token on a line that taken, compiled()'s, gives as False is none of its."""
    found = []
    for at in range(first, len(tokens)):
        if tokens[at].kind != 'name' or tokens[at].text not in ASM:
            continue
        # a name between the keyword and its parenthesis that is no qualifier is a macro's
        opened = at + 1
        while opened < len(tokens) and tokens[opened].kind == 'name' and tokens[opened].text not in ASM:
            opened += 1
        qualifiers = [token.text for token in tokens[at + 1:opened]]
        volatile, goto = any(text in VOLATILE for text in qualifiers), 'goto' in qualifiers
        unread = {'qualifiers'} if any(text not in QUALIFIERS for text in qualifiers) else set()
        if opened == len(tokens) or tokens[opened].text != '(':
            # the keyword alone, as the text of a macro that stands for it ends
            found.append(Asm(tokens[at].line, named(tokens[at]), volatile, goto, '', (), (), (), (), (),
                             ('statement',)))
            continue
        inside = [token for token in tokens[opened + 1:closing(tokens, opened)] if taken[token.line - 1] is not False]
        template, *lists = parts(inside, ':')
        # an asm label takes no qualifier, and its parentheses hold its name alone
        if not inside or (not qualifiers and not lists and label(tokens, at, first)):
            continue
        if not template or any(token.kind != 'string' for token in template):
            unread.add('template')
        # its outputs, its inputs and its clobbers, each as its tokens
        outputs, inputs, clobbers = ([each for each in parts(listed, ',') if each]
                                     for listed in [*lists, [], [], []][:3])
        constraints = [[constraint(operand) for operand in listed] for listed in (outputs, inputs)]
        if any(given is None for listed in constraints for given in listed):
            unread.add('operands')
        if any(token.kind != 'string' for clobber in clobbers for token in clobber):
            unread.add('clobbers')
        bound = tuple((register(token) if token else None) or '' for token in map(value, outputs + inputs))
        names = tuple(operand[1].text if operand[0].text == '[' and len(operand) > 1 else ''
                      for operand in outputs + inputs)
        found.append(Asm(tokens[at].line, named(tokens[at]), volatile, goto,
                         ''.join(spelled(token.text) for token in template if token.kind == 'string'),
                         *(tuple(given or '' for given in listed) for listed in constraints), names,
                         tuple(filter(None, (''.join(spelled(token.text) for token in clobber if token.kind == 'string')
                                             for clobber in clobbers))),
                         bound, tuple(part for part in PARTS if part in unread)))
    return found


def function(head):
    """The name of the function that head declares, the tokens of the head of a function's block: the first name a
    ( follows, but a keyword, outside the parentheses of an attribute or of an asm label. None where it gives
    none."""
    kept, at = [], 0
    while at < len(head):
        if head[at].text in ATTRIBUTES and at + 1 < len(head) and head[at + 1].text == '(':
            at = closing(head, at + 1) + 1
        else:
            kept.append(head[at])
            at += 1
    return next((token.text for token, after in zip(kept, kept[1:])
                 if token.kind == 'name' and token.text not in KEYWORDS and after.text == '('), None)


def assembly(directives, bodies, end):
    """Where SHC's own assembly lies in a C text that ends at end, as (start, end) of each run: the lines of each
    #pragma asm block, and the body of the first function below each #pragma inline_asm. directives are the
    text's, and bodies each of its functions' braces, as (start, end, name)."""
    found, opened = [], None
    for directive in directives:
        word = directive.words[0].text if directive.name == 'pragma' and directive.words else None
        if word == 'asm' and opened is None:
            opened = directive.end
        elif word == 'endasm' and opened is not None:
            found.append((opened, directive.start))
            opened = None
        elif word == 'inline_asm':
            found += [body[:2] for body in bodies if body[0] > directive.end][:1]
    return found + ([(opened, end)] if opened is not None else [])


def statements(text):
    """Each asm statement in text, C as code() gives it for GCC, that lies where make dc's GCC compiles, as far as
    compiled() tells, by its line."""
    source = parse(text)
    # each function's braces, by where they lie in text, with its name
    bodies = [(block.opening.start, block.closing.start if block.closing else len(text),
               function(block.head) or block.name) for block in source.blocks if block.name is not None]
    taken = compiled(text.split('\n'))
    # a #pragma in a group that GCC skips is no SHC's that GCC's code stands beside
    skipped = assembly([each for each in source.directives if taken[each.line - 1] is not False], bodies, len(text))
    tokens = [token for token in source.tokens if token.kind != 'comment'
              and not any(start <= token.start < end for start, end in skipped)]
    found, outside, at = [], [], 0
    for directive in source.directives:
        while at < len(tokens) and tokens[at].start < directive.end:
            if tokens[at].start < directive.start:
                outside.append(tokens[at])
            at += 1
        if directive.name == 'define' and directive.words:
            words = list(directive.words)
            # a function-like macro's parameters open right after its name
            listed = len(words) > 1 and words[1].text == '(' and words[1].start == words[0].end
            first = closing(words, 1) + 1 if listed else 1
            found += read(words, first, lambda token, name=words[0].text: name, held(words, first, (), taken), taken)
    outside += tokens[at:]
    # each pair of braces at file scope, a function's or not
    braces = [(block.opening.start, block.closing.start if block.closing else len(text)) for block in source.blocks]

    def named(token):
        # '' in braces that no function's name is read from
        scope = next((each for each in braces if each[0] < token.start < each[1]), None)
        return next((name for start, end, name in bodies if start < token.start < end), scope and '')
    found += read(outside, 0, named, held(outside, 0, source.directives, taken), taken)
    return sorted((each for each in found if taken[each.line - 1] is not False), key=lambda each: each.line)


def instructions(template):
    """Each instruction of template, as (mnemonic, operands): its mnemonic in lower case, without its size or its
    delay slot's mark, and each operand's text. A directive is none."""
    found = []
    for line in re.split('[\n;]', COMMENT.sub('', template)):
        line = line[LABELS.match(line).end():].strip()
        if not line or line.startswith('.'):
            continue
        mnemonic, *rest = line.split(None, 1)
        operands, depth = [''], 0
        for character in ''.join(rest):
            depth += BRACKETS.get(character, 0)
            if character == ',' and not depth:
                operands.append('')
            else:
                operands[-1] += character
        found.append((re.split('[./]', mnemonic.lower())[0], [operand.strip() for operand in operands]))
    return found


def unseen(template, spared=()):
    """Whether template touches state GCC can't see, as the volatile rule gives it, by more than the instructions
    spared name."""
    return any((mnemonic in UNSEEN and mnemonic not in spared)
               or any(HIDDEN.search(OPERAND.sub('', operand)) for operand in operands)
               for mnemonic, operands in instructions(template))


def sparing(template):
    """The instructions of UNSEEN that ask no volatile of template: SPARED's, but PREF where template stores
    through an address with the base of one it PREFs, which sends the store queue the stores fill; and FSCHG where
    template runs it an even number of times, which leaves the transfer size as it found it."""
    found = instructions(template)
    stored = {base(operands[-1]).lower() for mnemonic, operands in found
              if len(operands) > 1 and '@' in operands[-1] and mnemonic not in READS}
    sends = any(mnemonic == 'pref' and '@' in operands[0] and base(operands[0]).lower() in stored
                for mnemonic, operands in found)
    paired = sum(mnemonic == 'fschg' for mnemonic, _ in found) % 2 == 0
    return (*(mnemonic for mnemonic in SPARED if not (sends and mnemonic == 'pref')), *(('fschg',) if paired else ()))


def units(constraint):
    """The constraints that constraint, a string of them, holds, in order: each a letter or a mark, or one of SH's
    constraints of three letters, which a letter of LONG opens."""
    found, at = [], 0
    while at < len(constraint):
        width = 3 if constraint[at] in LONG else 1
        found.append(constraint[at:at + width])
        at += width
    return found


def memory(constraint):
    """Whether constraint makes its operand memory, as the memory rule gives it."""
    return any(unit in MEMORY if len(unit) == 1 else unit[0] in SH_MEMORY for unit in units(constraint))


def fixed(constraint):
    """The register that constraint picks for its operand where it allows one alone, as FIXED gives it, or None."""
    letters = {unit for unit in units(constraint) if unit not in MODIFIERS}
    return FIXED[letters.pop()] if len(letters) == 1 and next(iter(letters)) in FIXED else None


def which(each, operand):
    """The index among the outputs and then the inputs of each, an Asm, of the operand that operand, an operand of
    an instruction of its template, takes as %0 or %[name], or None where it takes none. %l0 takes an asm goto's
    label."""
    taken = OPERAND.fullmatch(operand.strip())
    if not taken or taken[0][1] == 'l':
        return None
    named = re.search(r'\[(\w+)\]|(\d+)', taken[0])
    if named[1] is not None:
        return each.names.index(named[1]) if named[1] in each.names else None
    return int(named[2]) if int(named[2]) < len(each.outputs) + len(each.inputs) else None


def given(each, operand):
    """The constraint of the operand of each, an Asm, that operand, an operand of an instruction of its template,
    takes as which() gives it, or None where it takes none."""
    at = which(each, operand)
    return None if at is None else (*each.outputs, *each.inputs)[at]


def registers(each):
    """The registers of each operand of each, an Asm, its outputs and then its inputs, as spread() spells them:
    those its register variable names, or the one its constraint picks, or none."""
    named = (variable or fixed(given) for variable, given in zip(each.bound, (*each.outputs, *each.inputs)))
    return [set(spread(register)) if register else set() for register in named]


def bound(each):
    """The registers that the operands of each name, an Asm, as spread() spells them: by register variables, and
    by the constraints that pick one register."""
    return set().union(*registers(each))


def way(each, operand, held):
    """How operand, an operand of an instruction of the template of each, an Asm, reaches memory: 'operands' as an
    address based on an operand's register, which held, bound()'s, holds where a register variable gives it, or as
    a memory operand that GCC prints; 'unnamed' as an address based on a register that no operand of each names, or
    on GBR or PC; else None. An address's base is base()'s."""
    if '@' not in operand:
        return 'operands' if memory(given(each, operand) or '') else None
    based = base(operand)
    return 'operands' if OPERAND.fullmatch(based) or set(spread(based)) & held else 'unnamed'


def base(operand):
    """The base of operand, an address as an instruction's operand spells it: its last register, Rn of @Rn, @Rn+,
    @-Rn, @(4,Rn) or @(R0,Rn), and GBR or PC of @(4,GBR), @(R0,GBR) or @(4,PC)."""
    return re.split('[(,]', operand.split('@', 1)[1].strip(' ()+-'))[-1].strip()


def reach(each):
    """How the template of each, an Asm, reaches memory: 'unnamed' where it reaches memory that no operand names,
    as the memory rule gives it; else 'operands' where it loads or stores through its operands; else None."""
    found, held = None, bound(each)
    for mnemonic, operands in instructions(each.template):
        ways = [way(each, operand, held) for operand in operands] if mnemonic not in ADDRESSED else []
        if mnemonic in REACH or 'unnamed' in ways:
            return 'unnamed'
        if 'operands' in ways:
            found = 'operands'
    return found


def moves(each):
    """Each load and store that the template of each, an Asm, makes through its operands, as the memory rule gives
    them, once, in its order: as ('load' or 'store', the index among the outputs and then the inputs of the memory
    operand that GCC prints, or None for an address that an operand's register holds)."""
    found, held = [], bound(each)
    for mnemonic, operands in instructions(each.template):
        for at, operand in enumerate(operands):
            if mnemonic in ADDRESSED or way(each, operand, held) != 'operands':
                continue
            where = None if '@' in operand else which(each, operand)
            stores = mnemonic in LOCK or (0 < at == len(operands) - 1 and mnemonic not in READS)
            if mnemonic in LOCK or not stores:
                found.append(('load', where))
            if stores:
                found.append(('store', where))
    return list(dict.fromkeys(found))


def wanting(each):
    """What the template of each, an Asm, loads or stores through its operands that no memory operand of each names
    so, as the memory rule gives it, each as a phrase of what the rule says, once, in the template's order."""
    count, constraints = len(each.outputs), (*each.outputs, *each.inputs)
    # the memory operands that GCC takes the asm to read, the inputs and the outputs with a +, and to write
    read = {at for at, given in enumerate(constraints) if memory(given) and (at >= count or '+' in given)}
    written = {at for at, given in enumerate(constraints) if memory(given) and at < count}
    found = []
    for move, at in moves(each):
        named, side = (read, 'input') if move == 'load' else (written, 'output')
        if at is None and not named:
            found.append(f"{move}s through an operand's register, with neither a memory {side} nor a \"memory\" "
                         'clobber')
        elif at is not None and at not in named:
            found.append(f"{'loads from' if move == 'load' else 'stores to'} "
                         f"{f'%[{each.names[at]}]' if each.names[at] else f'%{at}'}, which is no {side}")
    return list(dict.fromkeys(found))


def spread(register):
    """The registers that register names, as a template, a clobber or a register variable spells it, in lower
    case: the FRn of each float of a DRn or an FVn, R15 for SP, and else itself."""
    register = register.lower().lstrip('%#')
    wide = FLOAT.fullmatch(register)
    if wide:
        return [f'fr{int(wide[2]) + lane}' for lane in range(HELD[wide[1]])]
    return ['r15' if register == 'sp' else register]


def accesses(mnemonic, operands):
    """The places that an instruction reads and those it writes, as the operands rule gives them: each register
    as spread() spells it, and each operand of the statement as its placeholder spells it, %0 or %[name]. By
    mnemonic, as instructions() gives it, and its operands."""
    reads = [*ADDED.get(mnemonic, ()), *(['t'] if mnemonic in TAKES_T else [])]
    writes = [*IMPLIED.get(mnemonic, ()), *(['t'] if mnemonic in SETS_T else [])]
    # an LDC to SR writes T with the rest of SR
    writes += ['t'] if mnemonic == 'ldc' and operands[-1].strip().lower() == 'sr' else []
    for index, operand in enumerate(operands):
        places = [*(register for found in NAMED.findall(OPERAND.sub('', operand)) for register in spread(found)),
                  *PLACEHOLDER.findall(operand)]
        last = index == len(operands) - 1
        if '@' in operand:
            reads += places
            if re.search(r'@-|\+\s*$', operand):
                writes += places
        elif not last or mnemonic not in SETS:
            reads += places
        if last and '@' not in operand and mnemonic not in READS:
            writes += places[-1:] if mnemonic == 'fipr' else places
    return reads, writes


def unlisted(each):
    """The registers that the template of each, an Asm, reads or writes, by an instruction's operands or by the
    instruction alone, and that none of its operands or clobbers names, as the operands rule gives them: in the
    template's order, each once, as spread() spells it. A register that a clobber names is among them where the
    template reads it before it writes it."""
    held = bound(each)
    clobbered = {register for named in each.clobbers for register in spread(named)}
    named, loose, written = [], set(), set()
    for mnemonic, operands in instructions(each.template):
        reads, writes = ([place for place in places if place[0] != '%'] for places in accesses(mnemonic, operands))
        named += reads + writes
        loose |= {register for register in reads if register not in clobbered or register not in written}
        loose |= {register for register in writes if register not in clobbered}
        written |= set(writes)
    return [register for register in dict.fromkeys(named) if register in loose and register not in held]


def misused(each):
    """The operands that the template of each, an Asm, uses as their constraints don't let it, as the operands rule
    gives them, each as the template spells it, by its placeholder or its register, once, in the template's order:
    those it writes that only inputs name; those it reads before it writes them that only outputs without a + name;
    outputs without an & or a + that it writes before it last reads an input of their class; and outputs without a
    + in a register that it writes nowhere, where no input ties them, each as %0 or %[name]."""
    count, constraints, held = len(each.outputs), (*each.outputs, *each.inputs), registers(each)
    # the class of each operand's registers, and the output that an input's digits tie it to, whose register it takes
    classes = [{CLASSES[unit] for unit in units(given) if unit in CLASSES} for given in constraints]
    ties = {at: int(given) for at, given in enumerate(each.inputs, count) if given.isdigit() and int(given) < count}
    inputs, outputs, early, first, last, written = [], [], [], {}, {}, set()

    def taken(place):
        # the operands that place, a placeholder or a register, is: an input that ties to an output as the output
        at = which(each, place) if place[0] == '%' else None
        found = [at] if at is not None else [at for at, named in enumerate(held) if place in named]
        return [ties.get(at, at) for at in found if classes[ties.get(at, at)]]

    def output(at):
        # an output alone, which no + and no input's digits make an input too
        return at < count and '+' not in constraints[at] and at not in ties.values()

    def apart(at, other):
        # whether register variables or constraints hold two operands to registers that don't meet
        return bool(held[at] and held[other]) and held[at].isdisjoint(held[other])

    for step, (mnemonic, operands) in enumerate(instructions(each.template)):
        reads, writes = accesses(mnemonic, operands)
        for place in reads:
            found = taken(place)
            last.update((at, step) for at in found if at >= count)
            if found and all(output(at) and at not in written for at in found):
                outputs.append(shown(place))
        for place in writes:
            found = taken(place)
            if found and all(at >= count for at in found):
                inputs.append(shown(place))
            for at in found:
                if at < count and at not in written:
                    written.add(at)
                    first[at] = step, shown(place)
    # GCC may give an output without an & the register of an input that the template reads after it writes the
    # output, where their classes meet and no register variable or constraint holds them to two registers
    for at, (step, place) in first.items():
        if output(at) and '&' not in constraints[at] and any(
                read > step and classes[at] & classes[other] and not apart(at, other) for other, read in last.items()):
            early.append(place)
    # GCC takes the asm to write each output in a register that no + and no tie give a value
    unset = [f'%[{each.names[at]}]' if each.names[at] else f'%{at}' for at in range(count)
             if output(at) and classes[at] and not memory(constraints[at]) and at not in written]
    return [list(dict.fromkeys(found)) for found in (inputs, outputs, early, unset)]


def shown(place):
    """place, a register as spread() spells it or a placeholder, as a run's report spells it."""
    return place if place[0] == '%' else place.upper()


def floats(clobbers):
    """The float registers that clobbers name, each once: an FRn, the two of a DRn and the four of an FVn."""
    return len({register for named in clobbers if FLOAT.fullmatch(named) for register in spread(named)})


def shuffle(template):
    """template's moves and its other instructions, as two counts, where it runs a FIPR; else None."""
    mnemonics = [mnemonic for mnemonic, _ in instructions(template)]
    if 'fipr' not in mnemonics:
        return None
    moves = sum(mnemonic in MOVES for mnemonic in mnemonics)
    return moves, len(mnemonics) - moves


def listing(words):
    """words as a sentence lists them: with commas, and an and before the last."""
    return ' and '.join(filter(None, (', '.join(words[:-1]), words[-1])))


def hits(path, text):
    """Each statement a rule names in text, the C of the file at path as code() gives it for GCC, as a Hit, by
    line and then in the rules' order."""
    found = []
    for each in statements(text):
        said, reached, hidden, loose = {}, reach(each), unseen(each.template), unlisted(each)
        written, read, early, unset = misused(each)
        # what each rule finds, as a row's FACT spells it
        facts = {'macro': ','.join(each.unread)}
        if each.unread == ('statement',):
            said['macro'] = "an asm keyword with no statement of its own, which a macro's uses supply"
        elif each.unread:
            said['macro'] = f"an asm whose {listing(each.unread)} a macro supplies in part, which the check can't read"
        # an asm goto is volatile whether it says so or not
        if each.volatile and not each.goto and each.outputs and not hidden and not loose:
            said['volatile'] = "a volatile asm whose template touches no state GCC can't see"
            facts['volatile'] = 'needless'
        if each.outputs and unseen(each.template, sparing(each.template)) and not (each.volatile or each.goto):
            said['volatile'] = "an asm with outputs that is not volatile, whose template touches state GCC can't see"
            facts['volatile'] = 'wanting'
        if loose or written or read or early or unset:
            # a register a clobber names is loose where the template reads it first
            clobbered = {register for named in each.clobbers for register in spread(named)}
            unnamed = [register.upper() for register in loose if register not in clobbered]
            first = [register.upper() for register in loose if register in clobbered]
            said['operands'] = 'an asm whose template ' + ', and '.join(
                [*([f'names {listing(unnamed)}, which none of its operands or clobbers names'] if unnamed else []),
                 *([f'reads {listing(first)} before it writes {"it" if len(first) == 1 else "them"}, which only its '
                    'clobbers name'] if first else []),
                 *([f'writes {listing(written)}, which only {"an input names" if len(written) == 1 else "inputs name"}']
                   if written else []),
                 *([f'reads {listing(read)} before it writes {"it" if len(read) == 1 else "them"}, which only '
                    f'{"an output names" if len(read) == 1 else "outputs name"}'] if read else []),
                 *([f'writes {listing(early)} before it last reads an input, without the & that keeps '
                    f'{"an output" if len(early) == 1 else "outputs"} out of an input\'s register'] if early else []),
                 *([f'writes {listing(unset)} nowhere, {"an output" if len(unset) == 1 else "outputs"} that GCC '
                    'takes it to write'] if unset else [])])
            facts['operands'] = ';'.join(f'{kind}:{",".join(places)}' for kind, places in (
                ('unnamed', unnamed), ('clobbered', first), ('inputs', written), ('outputs', read), ('early', early),
                ('unwritten', unset)) if places)
        needs = [mnemonic for mnemonic, _ in instructions(each.template) if mnemonic in CLOBBERED]
        if 'memory' in each.clobbers:
            # a template with no instruction is a barrier, a call or a trap runs code that reaches what it likes, and a
            # lock's TAS.B orders what the lock guards
            if reached != 'unnamed' and not needs and instructions(each.template):
                said['memory'] = ('a "memory" clobber on a template that reaches memory through its operands alone, '
                                  'which memory operands name' if reached else
                                  'a "memory" clobber on a template that reaches no memory')
                facts['memory'] = 'surplus'
        elif any(mnemonic in LOCK for mnemonic in needs):
            said['memory'] = 'an asm whose template takes a lock by TAS.B, without the "memory" clobber it needs'
            facts['memory'] = 'lock'
        elif needs:
            said['memory'] = (f'an asm whose template runs other code by {needs[0].upper()}, without the "memory" '
                              'clobber it needs')
            facts['memory'] = 'call'
        elif reached and not any(map(memory, (*each.outputs, *each.inputs))):
            said['memory'] = ("an asm whose template loads or stores through an operand's register, with neither a "
                              'memory operand nor a "memory" clobber' if reached == 'operands' else
                              'an asm whose template reaches memory that no operand names, with neither a memory '
                              'operand nor a "memory" clobber')
            facts['memory'] = 'missing'
        elif reached == 'operands' and wanting(each):
            said['memory'], facts['memory'] = 'an asm whose template ' + ', and '.join(wanting(each)), 'direction'
        if floats(each.clobbers) > FLOATS:
            said['registers'] = (f'its clobbers name {floats(each.clobbers)} float registers, more than two vector '
                                 f"registers' {FLOATS}")
            facts['registers'] = str(floats(each.clobbers))
        moves, others = shuffle(each.template) or (0, 0)
        if moves > RATIO * others:
            around = 'its FIPR alone' if others == 1 else f'{others} other instructions, a FIPR among them'
            said['shuffle'] = f'its template runs {moves} moves around {around}, more than {RATIO} to one'
            facts['shuffle'] = f'{moves}/{others}'
        # an asm at file scope is code of its own, which the notes alone read
        found += [Hit(path, each.line, each.name, rule, said[rule], facts[rule])
                  for rule in (*FAILURES, *NOTES) if rule in said and (each.name is not None or rule in NOTES)]
    return found


def rows(table, text, problems):
    """Each row of text, the text of the table of exceptions at the path table, as a Row, in order. A line that is
    no row goes on problems, and so does a row that repeats another."""
    found = {}
    for number, line in enumerate(text.split('\n'), 1):
        fields = line.split('#')[0].split(None, 4)
        key = tuple(fields[:4])
        if not fields:
            continue
        if len(fields) < 5:
            problems.append(f'{table}:{number}: not a row: PATH FUNCTION RULE FACT REASON')
        elif fields[2] not in (*FAILURES, *NOTES):
            problems.append(f'{table}:{number}: {fields[2]}: no rule: one of {", ".join((*FAILURES, *NOTES))}')
        elif key in found:
            problems.append(f'{table}:{number}: {" ".join(key)}: line {found[key].line} answers it already')
        else:
            found[key] = Row(number, *key)
    return list(found.values())


def owner(name):
    """What a run calls the function or macro a statement belongs to, by name, an Asm's."""
    return name or ('file scope' if name is None else "a body whose function's name the check can't read")


def rooted(path):
    """path as a row of the table names a file: by its path from the root, however the run spells it."""
    return os.path.relpath(path).replace(os.sep, '/')


def only_in_other_regions(path, name):
    """Return True if name only appears in lines inactive for the active region."""
    text = content(path).decode('latin-1') if os.path.isfile(path) else ''
    if 'REGION' not in text:
        return False
    lines, word = text.split('\n'), re.compile(rf'\b{re.escape(name)}\b')
    named = [kept for line, kept in zip(lines, taken(lines, path)) if word.search(line)]
    return bool(named) and not any(named)


def check(found, table, allowed, read):
    """What a run says of found, each Hit of the files it read, under allowed, the Rows of the table at the path
    table: as (problems, notes), the lines it fails with and the lines it prints. read holds each file the run read,
    as rooted() gives it."""
    problems, notes, answered = [], [], set()
    keys = {row[1:] for row in allowed}
    for hit in found:
        key = rooted(hit.path), hit.name, hit.rule, hit.fact
        where = f'{hit.path}:{hit.line}'
        if key in keys:
            answered.add(key)
        elif hit.rule in FAILURES:
            problems.append(f'{where}: {owner(hit.name)}: {hit.text}, and no row of {table} answers it as '
                            f'{hit.rule} {hit.fact}')
        else:
            notes.append(f'{where}: note: {owner(hit.name)}: {hit.text} ({hit.rule} {hit.fact})')
    # a row of a file that the run didn't read answers what the run can't say, but where no such file is
    problems += [f'{table}:{row.line}: {" ".join(row[1:])}: answers nothing: the rule finds {row.fact} in no asm of '
                 f'{row.name} in {row.path}' for row in allowed if row[1:] not in answered
                 and (row.path in read and not only_in_other_regions(row.path, row.name) or not os.path.isfile(row.path))]
    return problems, notes


def main(argv=None):
    parser = argparse.ArgumentParser(prog='asms', description=__doc__ and __doc__.split('\n\n')[0])
    parser.add_argument('--allow', metavar='TABLE', default=ALLOWED,
                        help=f'the table of exceptions, in place of {ALLOWED}')
    parser.add_argument('files', metavar='FILE', nargs='+', help='a C source or header')
    args = parser.parse_args(argv)
    # a file that doesn't spell asm holds no statement, and most don't
    found = [hit for path in dict.fromkeys(args.files) if b'asm' in content(path)
             for hit in hits(path, code(path, GCC))]
    problems = []
    allowed = rows(args.allow, content(args.allow).decode(errors='replace'), problems)
    faults, notes = check(found, args.allow, allowed, set(map(rooted, args.files)))
    for note in notes:
        print(note)
    if problems or faults:
        fail(*problems, *faults)


if __name__ == '__main__':
    main()
