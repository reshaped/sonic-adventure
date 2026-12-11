"""The asm statements the port wrote for GCC: which asms the tool reads as statements, what each of its six rules
names, the table of exceptions, and the tree's own statements under the tree's table."""

import contextlib
import io
import os
import re
import subprocess
import sys
import unittest
from pathlib import Path
from unittest import mock

import asms
from csource import GCC, code
from images import ROOTS
from support import ROOT, cwd, tree

# the files make lint has the tool read, as the Makefile's C_FILES and ENGINE_FILES give them: the C under each of
# ROOTS, and the engine's C and C++
LINTED = (*((root, '*.[ch]') for root in ROOTS), ('engine', '*.[ch]'), ('engine', '*.cpp'))
# statements that no rule names: a volatile asm for each kind of state GCC can't see, a call's aside, and one without
# outputs; a "memory" clobber for each way a template reaches memory no operand names, a call aside, a lock's, and a
# barrier's; memory operands in the clobber's place, through a register variable's register too; a register that a
# register variable names to an operand, and gives a value; a clobber list of FLOATS float registers, each written
# before it is read; and a FIPR with RATIO moves to each other instruction. the pair load runs from the single
# transfer size GCC's code keeps, and reads a pair that lies on 8
SOUND = """\
struct pair {
    float lane[2];
} __attribute__((aligned(8)));

static inline int get_mask(void)
{
    int sr;

    __asm__ volatile("stc sr,%0" : "=r"(sr));
    return sr;
}

static inline void transform(float *v)
{
    register float x __asm__("fr0") = v[0];
    register float y __asm__("fr1") = v[1];
    register float z __asm__("fr2") = v[2];
    register float w __asm__("fr3") = v[3];

    __asm__ volatile("ftrv xmtrx,fv0" : "+f"(x), "+f"(y), "+f"(z), "+f"(w));
    v[0] = x;
}

static inline void load(const struct pair *from)
{
    __asm__ volatile("fschg\\n\\tfmov @%0,xd0\\n\\tfschg" : : "r"(from), "m"(*from));
}

static inline int lock(char *at)
{
    int free;

    __asm__ __volatile__("tas.b @%2\\n\\tmovt %0" : "=r"(free), "+m"(*at) : "r"(at) : "t", "memory");
    return free;
}

static inline void flush(void *queue, int *word, int *other)
{
    register int *from __asm__("r4") = other;

    __asm__ volatile("pref @%0" : : "r"(queue) : "memory");
    __asm__ volatile("ocbwb @%0" : : "r"(queue) : "memory");
    __asm__ volatile("trapa #1" : : : "memory");
    __asm__ volatile("mov %1,r1\\n\\tmov.l @r1,r0\\n\\tmov.l r0,@%0" : : "r"(word), "r"(other) : "r0", "r1", "memory");
    __asm__ volatile("mov.l @(4,gbr),r0\\n\\tmov.l r0,@%0" : : "r"(word) : "r0", "memory");
    __asm__("mov.l @r4,r0\\n\\tmov.l r0,@%1" : "=m"(*word) : "r"(word), "r"(from), "m"(*from) : "r0");
    __asm__ volatile("");
    __asm__ volatile("" : : : "memory");
}

static inline int *pass(int *at)
{
    register int *from __asm__("r5") = at;
    int *to;

    __asm__("mov r5,%0" : "=r"(to) : "r"(from));
    return to;
}

static inline void scale(const float *in, float *out)
{
    __asm__("fmov.s @%[in],fr0\\n\\t"
            "fadd fr0,fr0\\n\\t"
            "fmov.s fr0,@%[out]"
            : "=m"(*out)
            : [in] "r"(in), [out] "r"(out), "m"(*in)
            : "fr0");
    __asm__("lds %0,fpul\\n\\tfsca fpul,dr0\\n\\tfsca fpul,dr2\\n\\tfsca fpul,dr4\\n\\tfsca fpul,dr6\\n\\tfipr fv0,fv4"
            : : "r"(in) : "fr0", "fr1", "fr2", "fr3", "fr4", "fr5", "fr6", "fr7", "fpul");
    __asm__("fmov.s @%0,fr0\\n\\tfldi0 fr1\\n\\tfldi0 fr2\\n\\tfldi0 fr3\\n\\tfipr fv0,fv0"
            : : "r"(in), "m"(*in) : "fr0", "fr1", "fr2", "fr3");
}
"""
# what each rule says of a statement
NEEDLESS = "a volatile asm whose template touches no state GCC can't see"
WANTING = "an asm with outputs that is not volatile, whose template touches state GCC can't see"
THROUGH = ('a "memory" clobber on a template that reaches memory through its operands alone, which memory operands '
           'name')
NONE = 'a "memory" clobber on a template that reaches no memory'
UNNAMED = ("an asm whose template loads or stores through an operand's register, with neither a memory operand nor "
           'a "memory" clobber')
REACHED = ('an asm whose template reaches memory that no operand names, with neither a memory operand nor a "memory" '
           'clobber')
LOADED = ("an asm whose template loads through an operand's register, with neither a memory input nor a \"memory\" "
          'clobber')
STORED = ("an asm whose template stores through an operand's register, with neither a memory output nor a \"memory\" "
          'clobber')
LOCKED = 'an asm whose template takes a lock by TAS.B, without the "memory" clobber it needs'


def supplied(parts):
    """What the macro rule says of a statement, of which a macro supplies parts in part."""
    return f"an asm whose {parts} a macro supplies in part, which the check can't read"


def loose(registers):
    """What the operands rule says of a statement whose template names registers, which nothing of it names."""
    return f'an asm whose template names {registers}, which none of its operands or clobbers names'


class TreeTest(unittest.TestCase):
    """A test that runs in an empty directory of its own, as the tool runs in the repository's root."""

    def setUp(self):
        scratch = contextlib.ExitStack()
        self.addCleanup(scratch.close)
        scratch.enter_context(tree({}))

    def write(self, path, text):
        """Write text to the file at path, making its directory."""
        path = Path(path)
        path.parent.mkdir(parents=True, exist_ok=True)
        path.write_text(text)


def run(main, *argv):
    """main(argv)'s exit status and what it printed and failed with, as (status, text)."""
    out = io.StringIO()
    with contextlib.redirect_stdout(out), contextlib.redirect_stderr(out):
        try:
            main(list(argv))
        except SystemExit as stopped:
            if isinstance(stopped.code, int) or stopped.code is None:
                return stopped.code or 0, out.getvalue()
            return 1, out.getvalue() + str(stopped.code)
    return 0, out.getvalue()


def early(registers, them=False):
    """What the operands rule says of a statement whose template reads registers before it writes them, which its
    clobbers alone name."""
    return (f'an asm whose template reads {registers} before it writes {"them" if them else "it"}, which only its '
            'clobbers name')


def body(statement):
    """A function f whose body is statement."""
    return f'void f(int *p, float *out)\n{{\n    {statement}\n}}\n'


def named(text, rule=None):
    """Each statement a rule names in text, as (line, function or macro, rule): under each rule, or under rule
    alone."""
    return [(hit.line, hit.name, hit.rule) for hit in asms.hits('a.c', text) if rule in (None, hit.rule)]


def said(text, rule):
    """What rule says of each statement it names in text."""
    return [hit.text for hit in asms.hits('a.c', text) if hit.rule == rule]


class Statements(TreeTest):
    def test_reads_a_statements_parts(self):
        text = body('__asm__ volatile("mov #4,r0\\n\\t"\n        "fmov.s @(r0,%[at]),fr0"\n'
                    '        : [to] "=f"(*out), "=m"(p[1 ? 2 : 3])\n        : [at] "r"(p), "m" "o"(*p)\n'
                    '        : "r0", "memory");')
        self.assertEqual(asms.statements(text), [asms.Asm(
            3, 'f', True, False, 'mov #4,r0\n\tfmov.s @(r0,%[at]),fr0', ('=f', '=m'), ('r', 'mo'), ('to', '', 'at', ''),
            ('r0', 'memory'), ('', '', '', ''), ())])

    def test_reads_each_spelling_of_the_keyword_and_its_qualifiers(self):
        text = body('asm("nop"); __asm("nop"); __asm__ __volatile__("nop"); asm inline volatile("nop" : "=r"(*p));'
                    ' asm goto("bt %l0" : : : : out);')
        self.assertEqual([(each.volatile, each.goto, each.outputs, each.unread) for each in asms.statements(text)],
                         [(False, False, (), ()), (False, False, (), ()), (True, False, (), ()),
                          (True, False, ('=r',), ()), (False, True, (), ())])

    def test_reads_a_clobber_that_two_strings_spell(self):
        text = body('__asm__("fmov.s @%0,fr0" : : "r"(p) : "fr" "0", "mem" "ory");')
        self.assertEqual([each.clobbers for each in asms.statements(text)], [('fr0', 'memory')])
        self.assertEqual(named(text), [(3, 'f', 'memory')])

    def test_a_statement_belongs_to_its_function_or_to_the_macro_that_defines_it(self):
        text = ('#define STC(name, to) __asm__("stc " #name ",%0" : "=r"(to))\n'
                '#define TRAP __asm__ volatile("trapa #1")\n'
                '#define assert(e) \\\n    ((e) ? (void)0 : ({ for (;;) { __asm__ volatile("trapa #0xc3"); } }))\n'
                'int g(void)\n{\n    int sr;\n    __asm__("stc sr,%0" : "=r"(sr));\n    return sr;\n}\n'
                '__asm__("\\t.global _entry\\n_entry:\\n\\trts\\n\\tnop\\n");\n')
        self.assertEqual([(each.line, each.name, each.template) for each in asms.statements(text)], [
            (1, 'STC', 'stc ,%0'), (2, 'TRAP', 'trapa #1'), (4, 'assert', 'trapa #0xc3'), (8, 'g', 'stc sr,%0'),
            (11, None, '\t.global _entry\n_entry:\n\trts\n\tnop\n')])

    def test_names_a_function_past_its_attributes_and_its_asm_label(self):
        text = ('__attribute__((section(".text.boot"), noinline)) void start(void)\n{\n    __asm__("nop");\n}\n'
                'static inline __attribute__((always_inline)) int *pad(int (*f)(void)) __asm__("_pad");\n'
                'static inline __attribute__((always_inline)) int *pad(int (*f)(void))\n{\n    asm("nop");\n'
                '    return 0;\n}\n')
        self.assertEqual([(each.line, each.name) for each in asms.statements(text)], [(3, 'start'), (8, 'pad')])

    def test_an_asm_that_names_a_symbol_or_a_register_is_no_statement(self):
        text = ('int f(void) __asm__("_g");\nextern int x asm("_y"), z[2] __asm__("_w");\n'
                'int named(void) __asm__(NAME);\n'
                'int h(float v)\n{\n    register float x __asm__("fr4") = v;\n    register float y asm("fr5");\n'
                '    return 0;\n}\n')
        self.assertEqual(asms.statements(text), [])

    def test_a_statement_follows_a_tests_parenthesis_or_an_else(self):
        text = body('if (*p) __asm__("nop"); else __asm__("sett"); while (*p) asm("clrt"); do asm("nop"); while (0);')
        self.assertEqual([each.template for each in asms.statements(text)], ['nop', 'sett', 'clrt', 'nop'])

    def test_an_asm_with_a_colon_is_a_statement_whatever_it_follows(self):
        # a macro's call may end a statement of its own, and an asm label holds its name alone
        text = body('UNUSED(p) asm("mov.l @%0,r1" : : "r"(p) : "r1", "memory"); UNUSED(p) asm("nop");')
        self.assertEqual([each.template for each in asms.statements(text)], ['mov.l @%0,r1'])
        self.assertEqual(named(text), [(3, 'f', 'memory')])

    def test_a_statement_in_a_body_without_a_name_is_none_at_file_scope(self):
        # a function's name in parentheses is one the check can't read: its statements fail as any others do
        text = 'static int (f)(void)\n{\n    int at;\n\n    __asm__("mov r15,%0" : "=r"(at));\n    return at;\n}\n'
        self.assertEqual([(each.line, each.name) for each in asms.statements(text)], [(5, '')])
        self.assertEqual(asms.check(asms.hits('src/a.c', text), TABLE,
                                    [asms.Row(1, 'src/a.c', 'f', 'operands', 'unnamed:R15')], {'src/a.c'}), ([
            f"src/a.c:5: a body whose function's name the check can't read: {loose('R15')}, and no row of {TABLE} "
            'answers it as operands unnamed:R15',
            f'{TABLE}:1: src/a.c f operands unnamed:R15: answers nothing: the rule finds unnamed:R15 in no asm of f in '
            'src/a.c'], []))

    def test_reads_a_raw_string_as_gcc_does(self):
        text = body('asm volatile(R"(\n    pref @%[p]   ! fire\n)" : : [p] "r"(p));')
        self.assertEqual(asms.instructions(asms.statements(text)[0].template), [('pref', ['@%[p]'])])

    def test_reads_the_register_that_a_register_variable_names_to_an_operand(self):
        # the declaration nearest above the statement, in its own function or at file scope. another function's
        # variable is none of this one's. the variable's name in parentheses is the variable still, and a value that
        # is more than its name is none
        text = ('register int *gp asm("r14");\n'
                'int f(float v, int *p)\n{\n    register float x __asm__("fr4") = v, y asm("fr5") = v;\n'
                '    register int w __asm("r0");\n    int plain;\n\n'
                '    __asm__("nop" : "=r"(w), [to] "=r"(plain) : "f"(x), "f"((y)), "r"(*gp), "r"(gp), "f"(x + y));\n'
                '    {\n        register float x __asm__("fr6") = v;\n\n        __asm__("nop" : : "f"(x));\n    }\n'
                '    return w;\n}\n'
                'int g(float x)\n{\n    int w;\n\n    __asm__("nop" : "=r"(w) : "f"(x), "r"(gp));\n    return w;\n}\n'
                '#define READ(to) \\\n    do { register int at __asm__("r15"); __asm__("nop" : "=r"(to) : "r"(at)); } '
                'while (0)\n')
        self.assertEqual([(each.line, each.name, each.bound) for each in asms.statements(text)], [
            (8, 'f', ('r0', '', 'fr4', 'fr5', '', 'r14', '')), (12, 'f', ('fr6',)), (20, 'g', ('', '', 'r14')),
            (24, 'READ', ('', 'r15'))])

    def test_a_register_variable_names_its_register_where_its_declaration_is_in_scope(self):
        # its block must still be open, no plain declaration of the name may stand nearer, and GCC must compile it.
        # a label that two strings spell is read whole
        text = ('void f(int *p)\n{\n    {\n        register int *at __asm__("r4") = p;\n    }\n'
                '    __asm__("nop" : : "r"(at));\n'
                '    register int *in __asm__("r5") = p;\n    {\n        int *in = p;\n\n'
                '        __asm__("nop" : : "r"(in));\n    }\n    __asm__("nop" : : "r"(in));\n'
                '#ifdef DREAMCAST\n    int *on = p;\n#else\n    register int *on __asm__("r6") = p;\n#endif\n'
                '    __asm__("nop" : : "r"(on));\n'
                '    register int *split __asm__("r" "15");\n    __asm__("nop" : : "r"(split));\n}\n'
                'void g(int *in)\n{\n    __asm__("nop" : : "r"(in));\n}\n')
        self.write('a.c', text)
        self.assertEqual([(each.line, each.bound) for each in asms.statements(code('a.c', GCC))],
                         [(6, ('',)), (11, ('',)), (13, ('r5',)), (19, ('',)), (21, ('r15',)), (25, ('',))])

    def test_a_later_declarator_hides_a_register_variable_as_the_first_does(self):
        # past the declarators before it and their initializers, of parentheses or of braces. a comma in parentheses
        # parts a call's arguments, and one between assignments an expression's
        for declaration, hides in (
                ('int spare, *in = p;', True), ('int spare = g(1, 2), *in = p;', True),
                ('int spare[2] = {1, 2}, *in;', True), ('register int spare __asm__("r6"), *in;', True),
                ('g(spare, in);', False), ('spare = 1, in = p;', False), ('{ int other; } spare, in;', False)):
            with self.subTest(declaration=declaration):
                text = ('void f(int *p, int spare)\n{\n    register int *in __asm__("r5") = p;\n    {\n'
                        f'        {declaration}\n\n        __asm__("mov r5,r1" : : "r"(in) : "r1");\n    }}\n}}\n')
                self.assertEqual([each.bound for each in asms.statements(text)], [('',) if hides else ('r5',)])
                self.assertEqual(said(text, 'operands'), [loose('R5')] if hides else [])

    def test_reads_no_statement_shc_alone_compiles(self):
        # the matching side of a guard is no code of GCC's, and neither is SHC's own assembly, where a comment may
        # spell anything: an inline body, and a #pragma asm block
        self.write('a.c', '#ifdef NONMATCHING\nvoid f(void)\n{\n    __asm__ volatile("sleep");\n}\n#else\n'
                          '#pragma inline_asm(f)\nvoid f(void)\n{\n        SLEEP\n}\n'
                          'void g(int *p)\n{\n    __asm__ volatile("mov r15,%0" : "=r"(*p));\n}\n#endif\n'
                          '#pragma inline_asm(twice)\nstatic int twice(int x)\n{\n'
                          '        ADD R4,R4 ; asm volatile("mov r15,%0" : "=r"(x));\n}\n'
                          '#pragma asm\n        .EXPORT _h\n_h: ; asm volatile("mov r15,%0" : "=r"(x));\n'
                          '        RTS\n        NOP\n#pragma endasm\n'
                          'int after(int *p)\n{\n    __asm__("mov #0,%0" : "=r"(*p));\n    return twice(*p);\n}\n')
        self.assertEqual([(each.line, each.name) for each in asms.statements(code('a.c', GCC))],
                         [(4, 'f'), (30, 'after')])
        self.assertEqual(asms.hits('a.c', code('a.c', GCC)), [])

    def test_leaves_a_group_that_gcc_skips_out_of_a_statement_and_out_of_shcs_pragmas(self):
        # a host's clobber is none of make dc's statement, and a host's #pragma inline_asm hides no body of GCC's
        self.write('a.c', 'void f(int *p)\n{\n    __asm__("mov %0,r1" : : "r"(p)\n#ifndef DREAMCAST\n'
                          '            : "r1"\n#endif\n    );\n'
                          '    __asm__("mov %0,r2" : : "r"(p)\n#ifdef DREAMCAST\n            : "r2"\n#else\n'
                          '            : "r1"\n#endif\n    );\n}\n'
                          '#ifndef DREAMCAST\n#pragma inline_asm(g)\n#endif\n'
                          'void g(int *p)\n{\n    __asm__("mov r15,%0" : "=r"(*p));\n}\n')
        text = code('a.c', GCC)
        self.assertEqual([each.clobbers for each in asms.statements(text)], [(), ('r2',), ()])
        self.assertEqual(said(text, 'operands'), [loose('R1'), loose('R15')])

    def test_reads_no_statement_in_a_group_of_a_guard_that_gcc_skips(self):
        # make dc defines DREAMCAST, so the #else of its #ifdef is a host's code, and so is the first group of its
        # #ifndef. no other conditional is resolved: each group of an #ifdef __LP64__ and of an #if is read
        self.write('a.c', '#ifdef DREAMCAST\nvoid f(int *p)\n{\n    __asm__("mov #0,%0" : "=r"(*p));\n}\n#else\n'
                          'void f(int *p)\n{\n    __asm__ volatile("mov %%rsp,%0" : "=r"(*p));\n}\n#endif\n'
                          '#ifdef __LP64__\nvoid g(int *p)\n{\n    __asm__ volatile("mov %%rsp,%0" : "=r"(*p));\n}\n'
                          '#else\nvoid g(int *p)\n{\n    __asm__("mov #0,%0" : "=r"(*p));\n}\n#endif\n'
                          '#ifndef DREAMCAST\nvoid h(int *p)\n{\n    __asm__("mov #0,%0" : "=r"(*p));\n}\n#else\n'
                          'void h(int *p)\n{\n    __asm__("mov #0,%0" : "=r"(*p));\n}\n#endif\n'
                          '#if 0\nvoid i(int *p)\n{\n    __asm__("mov #0,%0" : "=r"(*p));\n}\n#endif\n'
                          '#ifdef NONMATCHING\n#ifdef DREAMCAST\n'
                          '#define READ(to) __asm__("mov #0,%0" : "=r"(to))\n#else\n'
                          '#define READ(to) \\\n    __asm__ volatile("mov %%rsp,%0" : "=r"(to))\n#endif\n#endif\n')
        self.assertEqual([(each.line, each.name) for each in asms.statements(code('a.c', GCC))],
                         [(4, 'f'), (15, 'g'), (20, 'g'), (31, 'h'), (37, 'i'), (42, 'READ')])
        # g's first group is a host's, which the check reads by the SH-4's rules
        self.assertEqual(named(code('a.c', GCC)), [(15, 'g', 'volatile')])


class Templates(unittest.TestCase):
    def test_reads_each_instruction_without_its_size_labels_comments_and_directives(self):
        template = ('tst %[n],%[n]\n\tbt/s 9f ! none\n1:\tFMOV.S @%[in]+,fr0; fmov.s fr0,@(r0,%[out])\n'
                    '\t.rept 2\n\tnop\n\t.endr /* twice */\n\tmov.l %a0,r1\n9: done:\n\trts\n')
        self.assertEqual(asms.instructions(template), [
            ('tst', ['%[n]', '%[n]']), ('bt', ['9f']), ('fmov', ['@%[in]+', 'fr0']),
            ('fmov', ['fr0', '@(r0,%[out])']), ('nop', ['']), ('mov', ['%a0', 'r1']), ('rts', [''])])

    def test_reads_an_escape_as_c_does(self):
        # by up to three octal digits, or by x and every hex digit after it: each parts two instructions as \n does
        for escape in ('\\n', '\\012', '\\12', '\\x0a', '\\x00a'):
            with self.subTest(escape=escape):
                self.assertEqual(asms.spelled(f'"mov %1,%0{escape}sleep"'), 'mov %1,%0\nsleep')
                self.assertEqual(said(body(f'__asm__("mov %1,%0{escape}sleep" : "=r"(*p) : "r"(p));'), 'volatile'),
                                 [WANTING])
        self.assertEqual(asms.spelled('"\\0123\\x0afschg\\"\\\\\\t"'), '\n3\xafschg"\\\t')

    def test_reads_the_instruction_after_a_label_that_gcc_numbers(self):
        # %= is the number GCC gives each copy of the asm
        for label in ('1:', '.Lhere%=:', '.L%=_a%=: 2:'):
            with self.subTest(label=label):
                self.assertEqual(asms.instructions(f'{label} mov %0,r1'), [('mov', ['%0', 'r1'])])
                self.assertEqual(said(body(f'__asm__("{label} mov %0,r1" : : "r"(p));'), 'operands'), [loose('R1')])

    def test_an_operands_name_is_no_register(self):
        self.assertFalse(asms.unseen('mov %[sr],%[xd0]\n\tlds %[fpscr],fpul'))
        self.assertTrue(asms.unseen('lds %0,fpscr'))
        self.assertEqual(named(body('__asm__("mov %[r0],%[fr4]" : [fr4] "=r"(*p) : [r0] "r"(p));')), [])


class Macro(unittest.TestCase):
    def test_names_a_statement_that_a_macro_supplies_in_part(self):
        # the whole template or some of it, a qualifier, an operand's constraint or what follows its value, and a
        # clobber
        for statement, parts in (
                ('__asm__ volatile(BODY : "=r"(*p));', 'template'),
                ('__asm__ volatile(PART "stc sr,%0" : "=r"(*p));', 'template'),
                ('__asm__ volatile("stc " NAME ",%0" : "=r"(*p));', 'template'),
                ('__asm__ BARRIER("stc sr,%0" : "=r"(*p));', 'qualifiers'),
                ('__asm__ volatile BARRIER("stc sr,%0" : "=r"(*p));', 'qualifiers'),
                ('__asm__ volatile("stc sr,%0" : OUT(*p));', 'operands'),
                ('__asm__ volatile("stc sr,%0" : "=r"(*p) : INPUTS);', 'operands'),
                ('__asm__ volatile("stc sr,%0" : [to] TO(*p));', 'operands'),
                ('__asm__ volatile("stc sr,%0" : "=r"(*p) MORE);', 'operands'),
                ('__asm__("mov #0,%1" : : "r"(p) MORE);', 'operands'),
                ('__asm__ volatile("stc sr,%0" : "=r"(*p) : : CLOBBERS);', 'clobbers'),
                ('__asm__ volatile("stc sr,%0" : "=r"(*p) : : "t", MORE);', 'clobbers'),
                ('__asm__ BARRIER(BODY : OUT(*p) : : CLOBBERS);', 'qualifiers, template, operands and clobbers')):
            with self.subTest(statement=statement):
                self.assertEqual(asms.hits('a.c', body(statement))[0],
                                 asms.Hit('a.c', 3, 'f', 'macro', supplied(parts), re.sub(', | and ', ',', parts)))

    def test_names_a_template_that_takes_its_macros_argument(self):
        text = '#define STC(name, to) __asm__ volatile("stc " #name ",%0" : "=r"(to))\n'
        self.assertEqual(asms.hits('a.h', text), [asms.Hit('a.h', 1, 'STC', 'macro', supplied('template'), 'template')])
        # an operand's value is the macro's to give, and a macro's in the value is the value's
        self.assertEqual(named('#define TRAP(vector) __asm__ volatile("trapa %0" : : "i"(vector) : "memory")\n'), [])
        self.assertEqual(named(body('__asm__ volatile("stc sr,%0" : "=r"(VALUE(p)) : "r"(TO(p) + 1));')), [])

    def test_names_a_keyword_that_a_macro_stands_for(self):
        text = ('#define ASM __asm__ volatile\n#define PLAIN asm\n'
                'int f(void)\n{\n    int at;\n\n    ASM("mov r15,%0" : "=r"(at));\n    return at;\n}\n')
        said = "an asm keyword with no statement of its own, which a macro's uses supply"
        self.assertEqual(asms.hits('a.c', text), [asms.Hit('a.c', 1, 'ASM', 'macro', said, 'statement'),
                                                  asms.Hit('a.c', 2, 'PLAIN', 'macro', said, 'statement')])

    def test_the_other_rules_read_the_statement_without_the_macros_part(self):
        # what a macro hides can change what another rule says, so the macro rule's hit comes first
        self.assertEqual(named(body('__asm__ volatile(PART "mov %1,%0" : "=r"(*p) : "r"(p));')),
                         [(3, 'f', 'macro'), (3, 'f', 'volatile')])
        self.assertEqual(named(body('__asm__ BARRIER("stc sr,%0" : "=r"(*p));')),
                         [(3, 'f', 'macro'), (3, 'f', 'volatile')])
        self.assertEqual(named(body('__asm__("fmov.s @%0,fr0" : : "r"(p) : CLOBBERS);')),
                         [(3, 'f', 'macro'), (3, 'f', 'operands'), (3, 'f', 'memory')])


class Volatile(unittest.TestCase):
    def test_passes_each_sound_form(self):
        self.assertEqual(asms.hits('a.h', SOUND), [])

    def test_names_a_volatile_asm_with_outputs_that_touches_no_hidden_state(self):
        for template in ('mov %1,%0',
                         'lds %1,fpul\\n\\tfsca fpul,dr0\\n\\tfsca fpul,dr2\\n\\tfipr fv0,fv0\\n\\tflds fr3,fpul\\n\\t'
                         'sts fpul,%0',
                         'lds %1,fpul\\n\\tfsca fpul,dr0\\n\\tflds fr1,fpul\\n\\tsts fpul,%0', 'mov.l @%1,%0'):
            with self.subTest(template=template):
                text = body(f'__asm__ volatile("{template}" : "=r"(*p) : "r"(p), "m"(*p)\n'
                            '        : "fr0", "fr1", "fr2", "fr3", "fpul");')
                self.assertEqual(asms.hits('a.c', text), [asms.Hit('a.c', 3, 'f', 'volatile', NEEDLESS, 'needless')])
                self.assertEqual(named(text.replace(' volatile', '')), [])

    def test_passes_each_kind_of_state_gcc_cannot_see_and_names_an_asm_that_is_not_volatile(self):
        for template in ('ftrv xmtrx,fv0', 'frchg', 'fschg', 'fmov @%0,xd2', 'fmov xf3,fr0', 'sts fpscr,%0',
                         'lds %0,FPSCR', 'stc vbr,%0', 'stc.l gbr,@-r15', 'ldc %0,sr', 'sleep', 'trapa #2', 'rte',
                         'ocbi @%0', 'ocbp @%0', 'ocbwb @%0', 'tas.b @%0', 'jsr @%0', 'bsr 1f', 'bsrf %0',
                         'mov.l @(4,gbr),r0', 'TRAPA #2', 'pref @%0\\n\\tfmov xd0,@-%0'):
            with self.subTest(template=template):
                text = body(f'__asm__ volatile("{template}" : "=r"(*p));')
                self.assertEqual(named(text, 'volatile'), [])
                self.assertEqual(said(text.replace(' volatile', ''), 'volatile'), [WANTING])
                # an asm without outputs is volatile whether it says so or not
                self.assertEqual(named(body(f'__asm__("{template}" : : "r"(p));'), 'volatile'), [])

    def test_a_pref_or_a_movca_may_be_volatile_and_asks_for_none(self):
        # a kernel that asks the cache for a line ahead, or claims the line its stores fill, is GCC's to drop
        # with its outputs
        for template in ('pref @%0', 'movca.l r0,@%0', 'PREF @%1\\n\\tmovca.l r0,@%0',
                         'pref @%1\\n\\tmov.l @%1,r1\\n\\tmov.l r1,@%0'):
            with self.subTest(template=template):
                text = body(f'__asm__ volatile("{template}" : "=r"(*p));')
                self.assertEqual(named(text, 'volatile'), [])
                self.assertEqual(named(text.replace(' volatile', ''), 'volatile'), [])

    def test_a_pref_that_sends_the_store_queue_the_template_fills_asks_for_volatile(self):
        # GCC that drops the asm with its outputs drops the send
        for template in ('mov.l %1,@-%0\\n\\tpref @%0', 'add #32,%[sq]\\n\\tmov.l %1,@-%[sq]\\n\\tpref @%[sq]',
                         'fmov.s fr0,@(4,r1)\\n\\tpref @r1', 'PREF @%0\\n\\tmov.l %1,@(8,%0)'):
            with self.subTest(template=template):
                text = body(f'__asm__ volatile("{template}" : [sq] "+r"(p) : "r"(*p));')
                self.assertEqual(named(text, 'volatile'), [])
                self.assertEqual(said(text.replace(' volatile', ''), 'volatile'), [WANTING])

    def test_fschgs_in_pairs_ask_for_no_volatile(self):
        # a pair's move from one pair that lies on 8 to another, from the single transfer size GCC's code keeps: the
        # second FSCHG puts back the size the first changed, and memory operands name both pairs whole. one FSCHG
        # alone leaves the size changed
        paired = 'fschg\\n\\tfmov.d @%[s],dr4\\n\\tfmov.d dr4,@%[d]\\n\\tfschg'
        text = ('struct pair {\n    float lane[2];\n} __attribute__((aligned(8)));\n'
                'void f(struct pair *to, const struct pair *from)\n{\n'
                f'    __asm__("{paired}" : "=m"(*to) : [s] "r"(from), [d] "r"(to), "m"(*from) : "fr4", "fr5");\n}}\n')
        self.assertEqual(named(text), [])
        self.assertEqual(named(text.replace('__asm__(', '__asm__ volatile(')), [])
        self.assertEqual(said(text.replace('\\n\\tfschg"', '"'), 'volatile'), [WANTING])

    def test_an_asm_goto_is_volatile_whether_it_says_so_or_not(self):
        for statement in ('asm goto("stc sr,%0\\n\\tbra %l1\\n\\tnop" : "=r"(*p) : : : out);',
                          'asm goto volatile("mov %1,%0\\n\\tbra %l2\\n\\tnop" : "=r"(*p) : "r"(p) : : out);'):
            with self.subTest(statement=statement):
                self.assertEqual(named(body(statement + '\nout:')), [])

    def test_an_asm_without_outputs_may_say_it_is_volatile(self):
        for statement in ('__asm__ volatile("");', '__asm__ volatile(".rept 8\\n\\tnop\\n\\t.endr");',
                          '__asm__ volatile("mov %0,r1" : : "r"(p) : "r1");'):
            with self.subTest(statement=statement):
                self.assertEqual(named(body(statement)), [])

    def test_a_volatile_asm_stands_until_its_registers_are_named(self):
        # a read of a register that no operand names takes what GCC's code left there, and volatile is what stops GCC
        # dropping, merging or lifting it. once a register variable names the register to an operand and gives it a
        # value, GCC sees what the read takes, and it needs no volatile
        text = body('__asm__ volatile("mov r15,%0" : "=r"(*p));')
        self.assertEqual(named(text), [(3, 'f', 'operands')])
        # PR, MACH, MACL and T as GCC's own code left them: the operands rule's row answers each, and volatile
        # stays. it ties the read to nothing of GCC's: a template that needs a comparison's T makes the comparison
        for template, clobber in (('sts pr,%0', 'pr'), ('sts mach,%0', 'mach'), ('sts macl,%0', 'macl'),
                                  ('movt %0', 't')):
            with self.subTest(template=template):
                self.assertEqual(named(body(f'__asm__ volatile("{template}" : "=r"(*p));')), [(3, 'f', 'operands')])
                # a clobber names a register the template writes, not one it reads first
                self.assertEqual(named(body(f'__asm__ volatile("{template}" : "=r"(*p) : : "{clobber}");')),
                                 [(3, 'f', 'operands')])
        text = ('void f(int *p)\n{\n    register int *at __asm__("r5") = p;\n\n'
                '    __asm__ volatile("mov r5,%0" : "=r"(*p) : "r"(at));\n}\n')
        self.assertEqual(asms.hits('a.c', text), [asms.Hit('a.c', 5, 'f', 'volatile', NEEDLESS, 'needless')])
        self.assertEqual(named(text.replace(' volatile', '')), [])

    def test_reads_no_operands_type(self):
        # a row answers a hardware register, which changes unwritten
        self.assertEqual(named(body('__asm__ volatile("mov.l @%1,%0" : "=r"(*p) : "r"(port), "m"(*port));')),
                         [(3, 'f', 'volatile')])


class Operands(unittest.TestCase):
    def test_names_each_register_that_no_operand_and_no_clobber_names(self):
        # and the T bit that a compare, a test or an LDC to SR writes, which GCC keeps across an asm that names none
        for template, registers in (
                ('mov r15,%0', 'R15'), ('mov sp,%0', 'R15'), ('mov.l @(r0,r4),%0', 'R0 and R4'),
                ('fmov fr12,fr13\\n\\tfmov fr12,fr14', 'FR12, FR13 and FR14'), ('fsca fpul,dr2', 'FPUL, FR2 and FR3'),
                ('fipr fv8,fv8', 'FR8, FR9, FR10 and FR11'), ('sts pr,%0', 'PR'), ('sts macl,%0', 'MACL'),
                ('sts mach,%0', 'MACH'), ('MOV R10,%0', 'R10'), ('mov #4,r0\\n\\tmov.l @(r0,%1),%0', 'R0'),
                ('tst %1,%1', 'T'), ('cmp/eq %1,%1\\n\\tmovt %0', 'T'), ('mov %1,%0\\n\\tdt %0', 'T'),
                ('mov %1,%0\\n\\tshll %0', 'T'), ('ldc %1,sr', 'T')):
            with self.subTest(template=template):
                self.assertEqual(said(body(f'__asm__("{template}\\n\\tmov #0,%0" : "=r"(*p) : "r"(p));'), 'operands'),
                                 [loose(registers)])
                self.assertEqual(said(body(f'__asm__ volatile("{template}" : "+r"(p) : "r"(p));'), 'operands'),
                                 [loose(registers)])

    def test_a_clobber_or_a_register_variable_names_a_register(self):
        for clobbers in ('"r0", "fr4", "fr5", "fr6", "fr7", "fpul"', '"r0", "dr4", "dr6", "fpul"',
                         '"R0", "FR4", "FR5", "FR6", "FR7", "FPUL"'):
            with self.subTest(clobbers=clobbers):
                text = body('__asm__("mov #0,r0\\n\\tlds r0,fpul\\n\\tfsca fpul,dr4\\n\\tfsca fpul,dr6\\n\\t'
                            f'fipr fv4,fv4" : : : {clobbers});')
                self.assertEqual(named(text), [])
        text = ('float f(float v)\n{\n    register float x __asm__("fr4") = v;\n'
                '    register float y __asm__("fr5") = v;\n    register double z __asm__("dr6") = v;\n\n'
                '    __asm__("fipr fv4,fv4" : "+f"(z) : "f"(x), "f"(y));\n    return z;\n}\n')
        self.assertEqual(named(text), [])
        self.assertEqual(named(text.replace('"f"(y)', '"f"((y))')), [])
        self.assertEqual(said(text.replace(', "f"(y)', ''), 'operands'), [loose('FR5')])

    def test_a_clobber_names_no_register_the_template_reads_before_it_writes_it(self):
        # an operand but the last, an address, and a last operand that the instruction reads too: what each reads
        # is what GCC's code left there
        for template, clobbers, said_of in (
                ('mov r4,%0', '"r4"', early('R4')), ('sts pr,%0', '"pr"', early('PR')),
                ('mov.l @r1,%0', '"r1"', early('R1')), ('mov.l %0,@(8,r1)', '"r1"', early('R1')),
                ('add #4,r1\\n\\tmov r1,%0', '"r1"', early('R1')), ('cmp/eq %0,r2', '"r2", "t"', early('R2')),
                ('fsca fpul,dr4\\n\\tfipr fv4,fv4', '"fv4", "fpul"', early('FPUL, FR6 and FR7', them=True)),
                ('fmov.s @%0,fr0\\n\\tfipr fv0,fv0', '"fr0", "fr1", "fr2", "fr3"',
                 early('FR1, FR2 and FR3', them=True)),
                ('mov.l @r1+,r0\\n\\tmov r0,%0', '"r0", "r1"', early('R1')),
                ('mac.l @%0+,@%0+\\n\\tsts macl,r1\\n\\tmov r1,%0', '"mach", "macl", "r1"',
                 early('MACH and MACL', them=True)),
                ('movt r1', '"r1", "t"', early('T')), ('rotcl r1', '"r1", "t"', early('T and R1', them=True)),
                ('mov r5,r1\\n\\tmov r1,%0', '"r1"', loose('R5'))):
            with self.subTest(template=template):
                self.assertEqual(said(body(f'__asm__("{template}" : "+r"(p) : "m"(*p) : {clobbers});'), 'operands'),
                                 [said_of])
        # a template may do both
        self.assertEqual(said(body('__asm__("mov r5,%0\\n\\tmov r1,%0" : "=r"(*p) : : "r1");'), 'operands'),
                         [f"{loose('R5')}, and reads R1 before it writes it, which only its clobbers name"])
        # a move, a load, a set or a conversion writes its last operand without reading it, and a multiply, a
        # call or an instruction that sets T writes what no operand names
        for template, clobbers in (
                ('mov %0,r1\\n\\tadd r1,r1', '"r1"'),
                ('mov %0,r2\\n\\tmov.l @r2+,r1\\n\\tmov r2,r3', '"r1", "r2", "r3"'),
                ('sett\\n\\tmovt r1\\n\\tcmp/eq #1,r1', '"r1", "t"'), ('ldc %0,sr\\n\\tmovt r1', '"r1", "t"'),
                ('tst %0,%0\\n\\tbt 1f\\n\\tnop\\n1:', '"t"'), ('cmp/eq %0,%0\\n\\tmovt r1', '"r1", "t"'),
                ('lds %0,fpul\\n\\tfloat fpul,fr4\\n\\tfneg fr4', '"fr4", "fpul"'),
                ('mul.l %0,%0\\n\\tsts macl,r1', '"macl", "r1"'),
                ('bsr 1f\\n\\tnop\\n1:\\tsts pr,r1', '"pr", "r1", "t"'),
                ('clrmac\\n\\tmac.l @%0+,@%0+\\n\\tsts macl,r1', '"mach", "macl", "r1"'),
                ('mova 1f,r0\\n\\tmov.l @r0,r1\\n\\t.align 2\\n1:\\t.long 7', '"r0", "r1"')):
            with self.subTest(template=template):
                self.assertEqual(named(body(f'__asm__ volatile("{template}" : "+r"(p) : : {clobbers}, "memory");'),
                                       'operands'), [])

    def test_names_a_register_that_an_instruction_writes_though_no_operand_names_it(self):
        # a multiply's MACH and MACL, a MAC's, and a call's PR and T. a MAC adds to MACH and MACL, so it reads them
        # first
        for template, registers, clobbers in (
                ('dmuls.l %0,%1', 'MACH and MACL', '"mach", "macl"'), ('mul.l %0,%1', 'MACL', '"macl"'),
                ('jsr @%0\\n\\tnop', 'PR and T', '"pr", "t"'), ('bsrf %0\\n\\tnop', 'PR and T', '"pr", "t"'),
                ('mac.l @%0+,@%1+', 'MACH and MACL', '"mach", "macl"')):
            with self.subTest(template=template):
                text = body(f'__asm__ volatile("{template}" : "+r"(p), "+r"(out) : "m"(*p), "m"(*out) : "memory");')
                self.assertEqual(said(text, 'operands'), [loose(registers)])
                self.assertEqual(said(text.replace('"memory"', f'{clobbers}, "memory"'), 'operands'),
                                 [early(registers, them=True)] if template.startswith('mac') else [])
        self.assertEqual(named(body('__asm__("clrmac\\n\\tmac.l @%0+,@%1+" : "+r"(p), "+r"(out)\n'
                                    '        : "m"(*p), "m"(*out) : "mach", "macl");')), [])

    def test_holds_each_operand_to_its_constraint(self):
        # an input that the template writes, an output without a + that it reads first, and an output without an &
        # that it writes before it last reads an input: by its placeholder, or by the register that a constraint or a
        # register variable gives it. each statement after the first passes
        held = 'register int *a __asm__("r4") = p;\n    register float x __asm__("fr0"), y __asm__("fr4");\n    '
        vector = 'register float x __asm__("fr4"), y __asm__("fr5"), z __asm__("fr6"), w __asm__("fr7");\n    '
        for said_of, *statements in (
                ('reads %0 before it writes it, which only an output names',
                 '__asm__("add #1,%0" : "=r"(*p));', '__asm__("add #1,%0" : "+r"(*p));',
                 '__asm__("add %2,%0" : "=r"(*p) : "0"(*p), "r"(p));'),
                ('reads %[to] and FR0 before it writes them, which only outputs name',
                 f'{held}__asm__("fadd %[to],%[to]\\n\\tfadd fr0,fr0" : [to] "=f"(*out), "=f"(x));',
                 f'{held}__asm__("fadd %[to],%[to]\\n\\tfadd fr0,fr0" : [to] "+f"(*out), "+f"(x));'),
                ('writes R0, which only an input names',
                 '__asm__("mov #0,r0" : : "z"(*p));', '__asm__("mov #0,r0" : "+z"(*p));',
                 '__asm__("mov #0,r0" : "=z"(*p) : "0"(*p));'),
                ('writes %[at] and R4, which only inputs name',
                 f'{held}__asm__("mov.l @%[at]+,r1\\n\\tmov.l @r4+,r1" : : [at] "r"(p), "r"(a), "m"(*p) : "r1");',
                 f'{held}__asm__("mov.l @%[at]+,r1\\n\\tmov.l @r4+,r1" : [at] "+r"(p), "+r"(a) : "m"(*p) : "r1");'),
                ("writes %0 before it last reads an input, without the & that keeps an output out of an input's "
                 'register',
                 '__asm__("mov %2,%0\\n\\tadd %1,%0" : "=r"(*p) : "r"(p), "r"(out));',
                 '__asm__("mov %2,%0\\n\\tadd %1,%0" : "=&r"(*p) : "r"(p), "r"(out));',
                 # a float register and R0 to R15 don't meet, and neither do two registers that variables give
                 '__asm__("fmov.s @%1,%0\\n\\tmov.l @(4,%1),r1" : "=f"(*out) : "r"(p), "m"(*p) : "r1");',
                 f'{held}__asm__("fmov fr4,fr0\\n\\tfadd fr4,fr0" : "=f"(x) : "f"(y));'),
                # a FIPR writes the last float of its last operand alone, and a comparison and a multiply write none
                # of theirs
                ('reads FR7 before it writes it, which only an output names',
                 f'{vector}__asm__("fipr fv4,fv4" : "=f"(w) : "f"(x), "f"(y), "f"(z));',
                 f'{vector}__asm__("fipr fv4,fv4" : "+f"(w) : "f"(x), "f"(y), "f"(z));',
                 '__asm__("mul.l %1,%2\\n\\tcmp/eq %1,%2\\n\\tmovt %0" : "=r"(*p) : "r"(p), "r"(out) : "t", "macl");')):
            with self.subTest(statement=statements[0]):
                self.assertEqual(said(body(statements[0]), 'operands'), [f'an asm whose template {said_of}'])
                for statement in statements[1:]:
                    self.assertEqual(named(body(statement), 'operands'), [])

    def test_names_an_output_that_the_template_writes_nowhere(self):
        # GCC takes the template to write an output in a register that no + and no tie give a value, and reads what
        # the register then holds: by its placeholder, or by the register that a register variable or a constraint
        # gives it
        loads = ('fmov.s @%[from]+,%[x]\\n\\tfmov.s @%[from]+,%[x]" : [from] "+r"(p), [x] "=f"(out[0]), '
                 '[y] "=f"(out[1]) : "m"(*(const float (*)[2])p)')
        for statement, unset in (('__asm__("nop" : "=r"(*p));', '%0'), (f'__asm__("{loads});', '%[y]'),
                                 ('__asm__("mov #0,r1" : "=r"(*p), "=z"(p[1]) : : "r1");', '%0 and %1'),
                                 ('register float w __asm__("fr7");\n    __asm__("fldi1 fr6" : "=f"(w) : : "fr6");\n'
                                  '    *out = w;', '%0')):
            with self.subTest(statement=statement):
                self.assertEqual(said(body(statement), 'operands'),
                                 [f'an asm whose template writes {unset} nowhere, '
                                  f'{"outputs" if " and " in unset else "an output"} that GCC takes it to write'])
        # each written, by its placeholder, by the register a register variable or a constraint gives it, or by the
        # registers of its pair, or given a value by its tie or its +, or by GCC, in memory
        for statement in (f'__asm__("{loads.replace("%[x]", "%[y]", 1)});',
                          'register float w __asm__("fr7");\n    __asm__("fldi1 fr7" : "=f"(w));\n    *out = w;',
                          '__asm__("mov #0,r0" : "=z"(*p));',
                          '__asm__("dmulu.l %1,%2\\n\\tsts mach,%S0\\n\\tsts macl,%R0" : "=r"(*(long long *)out)\n'
                          '        : "r"(*p), "r"(p[1]) : "mach", "macl");',
                          '__asm__("nop" : "=r"(*p) : "0"(*p));', '__asm__("nop" : "+r"(*p));',
                          '__asm__("mov #1,r1\\n\\tmov.l r1,@%1" : "=m"(*p) : "r"(p) : "r1");'):
            with self.subTest(statement=statement):
                self.assertEqual(named(body(statement)), [])

    def test_a_constraint_that_picks_one_register_names_it(self):
        for statement in ('__asm__("mov.l @(r0,%1),%0" : "=r"(*p) : "r"(p), "z"(4), "m"(*p));',
                          '__asm__("fmov fr0,fr4\\n\\tfmov fr4,%0" : "=f"(*out) : "w"(*out) : "fr4");',
                          '__asm__("sts fpul,%0" : "=r"(*p) : "y"(*out));'):
            with self.subTest(statement=statement):
                self.assertEqual(named(body(statement)), [])
        # a constraint that allows another register names none
        self.assertEqual(said(body('__asm__("mov.l @(r0,%1),%0" : "=r"(*p) : "r"(p), "rz"(4), "m"(*p));'),
                              'operands'), [loose('R0')])

    def test_passes_the_registers_that_volatile_answers_and_a_symbol_that_holds_a_registers_name(self):
        for template in ('fldi0 fr0\\n\\tfldi0 fr1\\n\\tfldi0 fr2\\n\\tfldi1 fr3\\n\\tftrv xmtrx,fv0', 'fmov xd0,@-%0',
                         'stc sr,%0', 'stc r0_bank,%0', 'lds %0,fpscr',
                         'mov.l r0_copy,%0', 'mov.l .Lr4,%0', 'bsr _sp$pr'):
            with self.subTest(template=template):
                self.assertEqual(named(body(f'__asm__ volatile("{template}" : "+r"(p)\n'
                                            '        : : "fr0", "fr1", "fr2", "fr3", "pr", "t", "memory");'),
                                       'operands'), [])

    def test_passes_an_asm_at_file_scope(self):
        # code of its own, with none of GCC's around it: a note may still name it
        text = ('__asm__("\\t.global _entry\\n_entry:\\n\\tmov.l @(r0,r15),r5\\n\\tmov.l " SLOT ",r15\\n\\trts\\n");\n'
                '__asm__("_dot:\\n\\tfldi0 fr0\\n\\tfldi0 fr1\\n\\tfldi0 fr2\\n\\tfldi0 fr3\\n\\tfmov fr0,fr4\\n\\t"\n'
                '        "fipr fv0,fv0\\n");\n')
        self.assertEqual(named(text), [(2, None, 'shuffle')])


class Memory(unittest.TestCase):
    def test_names_a_clobber_where_operands_name_what_the_template_reaches(self):
        for template in ('fmov.s @%[in],fr0', 'mov.l @(r0,%1),r1', 'mov.l r0,@%0',
                         'movca.l r0,@%0\\n\\tmov.l r0,@(4,%0)', 'fmov.s @(%[offset], %[in]),fr0'):
            with self.subTest(template=template):
                text = body(f'__asm__("{template}" : : [in] "r"(p), [offset] "z"(4) : "r0", "r1", "fr0", "memory");')
                self.assertEqual(asms.hits('a.c', text), [asms.Hit('a.c', 3, 'f', 'memory', THROUGH, 'surplus')])
        # a template that steps its pointer changes it, so the pointer is an output too
        for template in ('fmov.s @%[in]+,fr0', 'fldi0 fr0\\n\\tfmov.s fr0,@-%[in]'):
            with self.subTest(template=template):
                text = body(f'__asm__("{template}" : [in] "+r"(p) : : "r0", "fr0", "memory");')
                self.assertEqual(asms.hits('a.c', text), [asms.Hit('a.c', 3, 'f', 'memory', THROUGH, 'surplus')])

    def test_names_a_clobber_where_the_template_reaches_no_memory(self):
        for template in ('ldc %0,sr', 'mov %0,r1\\n\\tadd #4,r1', 'mov.l 1f,r1\\n\\tnop\\n1:\\t.long 4',
                         'jmp @%0\\n\\tnop'):
            with self.subTest(template=template):
                text = body(f'__asm__ volatile("{template}" : : "r"(p), "m"(*p) : "r1", "fr0", "t", "memory");')
                self.assertEqual(asms.hits('a.c', text), [asms.Hit('a.c', 3, 'f', 'memory', NONE, 'surplus')])
        # MOVA takes an address, and reaches no memory there
        text = body('__asm__("mova @(4,pc),r0" : : : "r0", "memory");')
        self.assertEqual(asms.hits('a.c', text), [asms.Hit('a.c', 3, 'f', 'memory', NONE, 'surplus')])

    def test_a_memory_operand_that_the_template_takes_is_reached_through_its_operands(self):
        # GCC prints the operand as its address, and a register variable's register is its operand's
        for statement in ('__asm__("fmov.s %1,fr0" : : "r"(p), "m"(*p) : "fr0", "memory");',
                          '__asm__("mov.l %[at],r1" : : [at] "m"(*p) : "r1", "memory");'):
            with self.subTest(statement=statement):
                self.assertEqual(said(body(statement), 'memory'), [THROUGH])
                self.assertEqual(named(body(statement.replace(', "memory"', ''))), [])
        held = 'register int *a __asm__("r4") = p;\n    '
        for template, inputs, loaded in (('mov.l @r4,r1', '"r"(a)', '*a'),
                                         ('mov.l @(r0,r4),r1', '"r"(a), "z"(4)', 'a[1]')):
            with self.subTest(template=template):
                text = body(f'{held}__asm__("{template}" : : {inputs} : "r1", "memory");')
                self.assertEqual(said(text, 'memory'), [THROUGH])
                self.assertEqual(said(text.replace(', "memory"', ''), 'memory'), [UNNAMED])
                self.assertEqual(named(text.replace(', "memory"', '').replace(inputs, f'{inputs}, "m"({loaded})')), [])

    def test_the_clobber_stands_where_no_operand_names_what_the_template_reaches(self):
        for template in ('mov.l @r4,r0', 'mov.l r0,@(8,r15)', 'mov.l @(r0,gbr),r0', 'jsr @%0\\n\\tnop', 'bsr 1f',
                         'bsrf %0', 'trapa %0', 'pref @%0', 'ocbi @%0', 'ocbp @%0', 'ocbwb @%0', 'tas.b @%0',
                         'fmov.s @%0+,fr0\\n\\tfmov.s fr0,@r5', 'mov %0,r1\\n\\tmov.l @r1,r2', 'mov.l @(%0,r1),r2',
                         'mova 1f,r0\\n\\tmov.l @r0,r1\\n\\tbra 2f\\n\\tnop\\n\\t.align 2\\n1:\\t.long 7\\n2:'):
            with self.subTest(template=template):
                self.assertEqual(named(body(f'__asm__ volatile("{template}" : : "r"(p) : "memory");'), 'memory'), [])

    def test_names_memory_that_no_operand_names_where_the_statement_names_none(self):
        # an address is its base's, whatever gives its offset or its R0: GBR's and PC's are no operand's. and a
        # register variable is in scope or not
        for template in ('mov.l @r4,r0', 'mov.l r0,@(8,r15)', 'mov.l @(%0,gbr),r0', 'pref @%0', 'ocbi @%0',
                         'ocbp @%0', 'ocbwb @%0', 'mov.l @r15+,r0', 'mov.l @(%0,r1),r0',
                         'mov %0,r1\\n\\tmov.l @r1,r0', 'mova 1f,r0\\n\\tmov.l @r0,r1\\n\\tbra 2f\\n\\tnop\\n1:\\n2:'):
            with self.subTest(template=template):
                text = body(f'__asm__ volatile("{template}" : : "i"(4) : "r0", "r1", "pr");')
                self.assertEqual(said(text, 'memory'), [REACHED])
                self.assertEqual(said(text.replace('"pr");', '"pr", "memory");'), 'memory'), [])
                # a memory operand names what the statement reaches, as its author takes it
                self.assertEqual(said(text.replace('"i"(4)', '"i"(4), "m"(*p)'), 'memory'), [])
        text = ('void f(int *p)\n{\n    {\n        register int *a __asm__("r4") = p;\n    }\n'
                '    register int *b __asm__("r5") = p;\n\n'
                '    __asm__("mov.l @r4,r0\\n\\tmov.l @r5,r1" : : "r"(a), "r"(b) : "r0", "r1");\n}\n')
        self.assertEqual(said(text, 'memory'), [REACHED])

    def test_reads_no_sh_constant_as_memory(self):
        # SH's constraints of three letters: S and two more is memory, and the others give constants
        for given, memory in (('Jmb', False), ('Jmw', False), ('Pso', False), ('I08', False), ('K08', False),
                              ('Sra', True), ('Sua', True), ('Snd', True), ('m', True), ('rm', True)):
            with self.subTest(given=given):
                self.assertEqual(asms.memory(given), memory)
                text = body(f'__asm__("mov.l @%1,%0" : "=r"(*p) : "r"(p), "{given}"(255));')
                self.assertEqual(said(text, 'memory'), [] if memory else [UNNAMED])

    def test_reads_each_memory_constraint_as_memory(self):
        # GCC's letters for memory, after a mark of how the operand is used and beside another letter
        for given in ('m', '=m', '+m', 'o', 'V', '<', '>', 'rm', '=&rm'):
            with self.subTest(given=given):
                self.assertTrue(asms.memory(given))

    def test_the_clobber_stands_on_a_barrier(self):
        # a template with no instruction: the clobber is its whole use
        for statement in ('__asm__ volatile("" : : : "memory");', 'asm("" : : "r"(p) : "memory");',
                          '__asm__ volatile("\\n\\t! nothing\\n" : : "m"(*p) : "r1", "memory");'):
            with self.subTest(statement=statement):
                self.assertEqual(named(body(statement)), [])

    def test_memory_operands_in_the_clobbers_place_pass(self):
        text = body('__asm__("fmov.s @%[in]+,fr0\\n\\tfmov.s fr0,@%[out]"\n'
                    '        : [in] "+&r"(p), "=m"(*(float (*)[])out)\n'
                    '        : [out] "r"(out), "m"(*(const float (*)[])p)\n        : "fr0");')
        self.assertEqual(named(text), [])
        self.assertEqual(named(text.replace('"fr0");', '"fr0", "memory");')), [(3, 'f', 'memory')])

    def test_names_a_load_or_a_store_that_the_statement_names_no_memory_for(self):
        # taking the clobber off a template that goes through an operand's register leaves a statement to fail. a
        # memory operand answers it: an input for what the template loads, an output for what it stores, and an output
        # with a + for what it loads and stores
        for template, clobbers, reached, loads, stores in (
                ('fmov.s @%[at],fr0', '"fr0"', '*p', True, False),
                ('mov #4,r0\\n\\tfmov.s @(r0,%[at]),fr0', '"r0", "fr0"', 'p[1]', True, False),
                ('mov.l @(4,%[at]),r0', '"r0"', 'p[1]', True, False),
                ('fldi0 fr0\\n\\tfmov.s fr0,@%[at]', '"fr0"', '*p', False, True),
                ('mov.l @%[at],r0\\n\\tadd #1,r0\\n\\tmov.l r0,@%[at]', '"r0"', '*p', True, True)):
            with self.subTest(template=template):
                text = body(f'__asm__("{template}" : : [at] "r"(p) : {clobbers});')
                self.assertEqual(asms.hits('a.c', text), [asms.Hit('a.c', 3, 'f', 'memory', UNNAMED, 'missing')])
                self.assertEqual(said(text.replace(f'{clobbers});', f'{clobbers}, "memory");'), 'memory'), [THROUGH])
                # an input names no store, and an output without a + no load
                for constraint in ('m', 'o', 'rm'):
                    self.assertEqual(said(text.replace('[at] "r"(p)', f'[at] "r"(p), "{constraint}"({reached})'),
                                          'memory'), [STORED] if stores else [])
                for constraint in ('=m', '=o', '+m'):
                    self.assertEqual(said(text.replace(': : [at]', f': "{constraint}"({reached}) : [at]'), 'memory'),
                                     [LOADED] if loads and constraint[0] == '=' else [])
        # a memory operand that GCC prints: an output alone names no load, and an input no store
        for statement, said_of in (('__asm__("mov.l %[at],r1" : [at] "=m"(*p) : : "r1");', 'loads from %[at]'),
                                   ('__asm__("mov.l %1,%0" : "=r"(*p), "=m"(*out));', 'loads from %1'),
                                   ('__asm__("mov %1,r1\\n\\tmov.l r1,%0" : : "m"(*p), "r"(p) : "r1");',
                                    'stores to %0')):
            with self.subTest(statement=statement):
                side = 'input' if said_of.startswith('loads') else 'output'
                self.assertEqual(said(body(statement), 'memory'),
                                 [f'an asm whose template {said_of}, which is no {side}'])
        self.assertEqual(named(body('__asm__("mov.l %[at],r1\\n\\tmov.l r1,%[at]" : [at] "+m"(*p) : : "r1");')), [])
        # a template that steps its pointer changes it, so the pointer is an output too
        text = body('__asm__("fldi1 fr0\\n\\tfmov.s fr0,@-%[at]" : [at] "+r"(p) : : "fr0");')
        self.assertEqual(asms.hits('a.c', text), [asms.Hit('a.c', 3, 'f', 'memory', UNNAMED, 'missing')])
        self.assertEqual(said(text.replace('"fr0");', '"fr0", "memory");'), 'memory'), [THROUGH])
        self.assertEqual(named(text.replace('"+r"(p)', '"+r"(p), "=m"(p[-1])')), [])
        self.assertEqual(said(text.replace(': : "fr0"', ': "m"(p[-1]) : "fr0"'), 'memory'), [STORED])

    def test_a_lock_takes_the_clobber_whatever_operands_name(self):
        # a lock guards memory that no operand names, which GCC's code reaches on either side of its TAS.B
        text = body('__asm__ volatile("tas.b @%[at]\\n\\tmovt %[was]" : [was] "=r"(*p) : [at] "r"(p) : "t");')
        self.assertEqual(asms.hits('a.c', text), [asms.Hit('a.c', 3, 'f', 'memory', LOCKED, 'lock')])
        for operands in ('[was] "=r"(*p) : [at] "r"(p), "m"(*p)', '[was] "=r"(*p), "+m"(*p) : [at] "r"(p)'):
            with self.subTest(operands=operands):
                named_too = text.replace('[was] "=r"(*p) : [at] "r"(p)', operands)
                self.assertEqual(said(named_too, 'memory'), [LOCKED])
                self.assertEqual(named(named_too.replace('"t");', '"t", "memory");')), [])

    def test_a_call_or_a_trap_takes_the_clobber_whatever_operands_name(self):
        # a callee or a trap's handler reaches memory that no operand bounds, so a memory operand for one object tells
        # GCC nothing of the rest
        for template in ('jsr @%0\\n\\tnop', 'bsr 1f', 'bsrf %0', 'trapa %0', 'TRAPA #1'):
            with self.subTest(template=template):
                text = body(f'__asm__ volatile("{template}" : : "i"(4) : "r0", "r1", "pr", "t");')
                ran = (f'an asm whose template runs other code by {template.split()[0].upper()}, without the '
                       '"memory" clobber it needs')
                self.assertEqual(said(text, 'memory'), [ran])
                for operand in (': : "i"(4), "m"(*p)', ': "+m"(*p) : "i"(4)', ': "=m"(*p) : "i"(4), "m"(p[1])'):
                    self.assertEqual(said(text.replace(': : "i"(4)', operand), 'memory'), [ran])
                self.assertEqual(said(text.replace('"t");', '"t", "memory");'), 'memory'), [])

    def test_a_jump_and_a_literal_reach_no_memory_of_the_statements(self):
        # a jump's target is code, and a literal of the template's own is no memory that GCC's code reaches
        for template in ('jmp @%0\\n\\tnop', 'mov.l 1f,r0\\n1:\\t.long 4'):
            with self.subTest(template=template):
                self.assertEqual(named(body(f'__asm__ volatile("{template}" : : "r"(p) : "r0", "pr");'), 'memory'),
                                 [])


class Registers(unittest.TestCase):
    def test_counts_the_floats_a_clobber_list_names(self):
        self.assertEqual(asms.floats(('r0', 'fr0', 'FR11', 'fpul', 't', 'pr', 'memory', 'fr1x')), 2)
        self.assertEqual(asms.floats(('dr0', 'fv4', 'fr8')), 7)
        # a float that two names hold counts once
        self.assertEqual(asms.floats(('fv0', 'dr0', 'fv4')), 8)
        self.assertEqual(asms.floats(('fv0', 'DR2', 'fr1', 'fr4')), 5)

    def test_notes_a_list_past_two_vector_registers(self):
        listed = [f'"fr{number}"' for number in range(asms.FLOATS + 1)]
        text = body(f'__asm__("fldi0 fr0" : : : {", ".join(listed)});')
        self.assertEqual(asms.hits('a.c', text), [asms.Hit(
            'a.c', 3, 'f', 'registers', "its clobbers name 9 float registers, more than two vector registers' 8", '9')])
        self.assertEqual(named(body(f'__asm__("fldi0 fr1" : : : {", ".join(listed[1:])}, "fpul", "r0");')), [])
        self.assertEqual(named(body('__asm__("fldi0 fr0" : : : "fv0", "fv4", "fr8");')), [(3, 'f', 'registers')])
        self.assertEqual(named(body('__asm__("fldi0 fr0" : : : "fv0", "dr0", "fv4", "dr6");')), [])


class Shuffle(unittest.TestCase):
    def test_counts_a_fiprs_moves_and_its_other_instructions(self):
        template = ('mov #4,r0\n\tfmov.s @%0,fr0\n\tfmov.s @(r0,%0),fr1\n\tfldi0 fr2\n\tfldi1 fr3\n\tlds %1,fpul\n\t'
                    'fsts fpul,fr4\n\tflds fr4,fpul\n\tsts fpul,%1\n\tfneg fr1\n\tfipr fv0,fv0\n\tadd #4,%0')
        self.assertEqual(asms.shuffle(template), (9, 3))
        self.assertIsNone(asms.shuffle(template.replace('fipr fv0,fv0', 'ftrv xmtrx,fv0')))

    def test_notes_a_fipr_fed_by_more_moves_than_a_vector_register_holds(self):
        moves = ['fmov.s @%0+,fr0', 'fmov.s @%0+,fr1', 'fmov.s @%0+,fr2', 'fldi0 fr3', 'fmov fr0,fr4']
        text = body('__asm__("%s\\n\\tfipr fv0,fv0" : "+r"(p), "=m"(*out) : "m"(*p)\n'
                    '        : "fr0", "fr1", "fr2", "fr3", "fr4");' % '\\n\\t'.join(moves))
        self.assertEqual(asms.hits('a.c', text), [asms.Hit(
            'a.c', 3, 'f', 'shuffle', 'its template runs 5 moves around its FIPR alone, more than 4 to one', '5/1')])
        self.assertEqual(named(text.replace('fmov fr0,fr4\\n\\t', '')), [])
        self.assertEqual(named(text.replace('fmov fr0,fr4', 'fneg fr0')), [])
        twice = text.replace('fipr fv0,fv0', 'fipr fv0,fv0\\n\\t' + '\\n\\t'.join(moves) + '\\n\\tfipr fv0,fv0')
        self.assertEqual(asms.hits('a.c', twice), [asms.Hit(
            'a.c', 3, 'f', 'shuffle',
            'its template runs 10 moves around 2 other instructions, a FIPR among them, more than 4 to one',
            '10/2')])

    def test_notes_no_template_without_a_fipr(self):
        self.assertEqual(named(body('__asm__("mov %0,r0\\n\\tmov r0,r1\\n\\tmov r1,r2" : : "r"(p)\n'
                                    '        : "r0", "r1", "r2");')), [])


# a statement that fails the volatile and the memory rule, one that earns each of the two notes, and one that
# fails the macro and the operands rule
FAULTY = ('void f(int *p)\n{\n    __asm__ volatile("mov.l @%1,%0" : "=r"(*p) : "r"(p) : "memory");\n}\n'
          'void g(void)\n{\n    __asm__("fldi0 fr0\\n\\tfldi0 fr1\\n\\tfldi0 fr2\\n\\tfldi0 fr3\\n\\tfldi0 fr8\\n\\t"\n'
          '            "fipr fv0,fv0"\n'
          '            : : : "fr0", "fr1", "fr2", "fr3", "fr4", "fr5", "fr6", "fr7", "fr8");\n}\n')
UNREAD = 'void h(int *p)\n{\n    __asm__(PART "mov r15,%0" : "=r"(*p));\n}\n'
TABLE = 'config/asms.txt'


def unanswered(where, text, fact):
    """What a run fails with for a statement at where, its place and its function, that a rule says text of, and
    that no row answers as fact, its rule and what the rule finds."""
    return f'{where}: {text}, and no row of {TABLE} answers it as {fact}'


def stale(number, row):
    """What a run fails with for row, a row's fields before its reason, on line number of the table, that answers
    nothing."""
    path, name, _, fact = row.split()
    return f'{TABLE}:{number}: {row}: answers nothing: the rule finds {fact} in no asm of {name} in {path}'


class Table(TreeTest):
    def rows(self, text):
        """text's rows, and the problems of its lines."""
        problems = []
        return asms.rows(TABLE, text, problems), problems

    def test_reads_each_row_and_no_comment(self):
        text = ('# path function rule fact reason\n\nsrc/a.c  f  memory  lock  a lock: the reason # and why\n'
                '   # src/a.c g volatile wanting commented out\nsrc/a.h MACRO shuffle 5/1 its loads post-increment\n')
        self.assertEqual(self.rows(text), ([asms.Row(3, 'src/a.c', 'f', 'memory', 'lock'),
                                            asms.Row(5, 'src/a.h', 'MACRO', 'shuffle', '5/1')], []))

    def test_a_row_gives_its_fact_and_reason_names_a_rule_and_repeats_none(self):
        # a row of another fact of the same rule is a row of its own
        text = ('src/a.c f memory surplus\nsrc/a.c f fast surplus the reason\nsrc/a.c f memory surplus the reason\n'
                'src/a.c f volatile needless why\nsrc/a.c f memory surplus another reason\nsrc/a.c\n'
                'src/a.c f memory surplus # the reason\nsrc/a.c f macro template why\n'
                'src/a.c f operands unnamed:R1 why\nsrc/a.c f memory missing why\nsrc/a.c f memory the reason\n')
        self.assertEqual(self.rows(text), ([asms.Row(3, 'src/a.c', 'f', 'memory', 'surplus'),
                                            asms.Row(4, 'src/a.c', 'f', 'volatile', 'needless'),
                                            asms.Row(8, 'src/a.c', 'f', 'macro', 'template'),
                                            asms.Row(9, 'src/a.c', 'f', 'operands', 'unnamed:R1'),
                                            asms.Row(10, 'src/a.c', 'f', 'memory', 'missing'),
                                            asms.Row(11, 'src/a.c', 'f', 'memory', 'the')], [
            f'{TABLE}:1: not a row: PATH FUNCTION RULE FACT REASON',
            f'{TABLE}:2: fast: no rule: one of macro, volatile, operands, memory, registers, shuffle',
            f'{TABLE}:5: src/a.c f memory surplus: line 3 answers it already',
            f'{TABLE}:6: not a row: PATH FUNCTION RULE FACT REASON',
            f'{TABLE}:7: not a row: PATH FUNCTION RULE FACT REASON']))

    def check(self, path, *rows, text=FAULTY):
        """What a run says of text, the file at path, under rows."""
        return asms.check(asms.hits(path, text), TABLE,
                          [asms.Row(number, *row.split()) for number, row in enumerate(rows, 1)], {asms.rooted(path)})

    def test_a_failure_fails_and_a_note_is_printed_where_no_row_answers(self):
        self.assertEqual(self.check('src/a.c'), ([
            unanswered('src/a.c:3: f', NEEDLESS, 'volatile needless'),
            unanswered('src/a.c:3: f', THROUGH, 'memory surplus')], [
            "src/a.c:7: note: g: its clobbers name 9 float registers, more than two vector registers' 8 (registers 9)",
            'src/a.c:7: note: g: its template runs 5 moves around its FIPR alone, more than 4 to one (shuffle 5/1)']))
        self.assertEqual(self.check('src/a.c', text=UNREAD), ([
            unanswered('src/a.c:3: h', supplied('template'), 'macro template'),
            unanswered('src/a.c:3: h', loose('R15'), 'operands unnamed:R15')], []))

    def test_a_row_answers_its_functions_statements_under_its_rule_alone(self):
        problems, notes = self.check('src/a.c', 'src/a.c f memory surplus', 'src/a.c g shuffle 5/1')
        self.assertEqual(problems, [unanswered('src/a.c:3: f', NEEDLESS, 'volatile needless')])
        self.assertEqual(notes, ["src/a.c:7: note: g: its clobbers name 9 float registers, more than two vector "
                                 "registers' 8 (registers 9)"])
        self.assertEqual(self.check('src/a.c', 'src/a.c f memory surplus', 'src/a.c f volatile needless',
                                    'src/a.c g shuffle 5/1', 'src/a.c g registers 9'), ([], []))
        self.assertEqual(self.check('src/a.c', 'src/a.c h macro template', text=UNREAD),
                         ([unanswered('src/a.c:3: h', loose('R15'), 'operands unnamed:R15')], []))
        self.assertEqual(self.check('src/a.c', 'src/a.c h macro template', 'src/a.c h operands unnamed:R15',
                                    text=UNREAD), ([], []))

    def test_a_row_answers_what_its_rule_finds_alone(self):
        # a row for a surplus "memory" clobber answers no missing one, and one for a register read before it is
        # written answers no write of an input beside it
        surplus = body('__asm__("mov.w @%[at]+,%[k]" : [at] "+r"(p), [k] "=r"(p[1]) : : "memory");')
        missing = surplus.replace(' : : "memory");', ');')
        self.assertEqual(self.check('src/a.c', 'src/a.c f memory surplus', text=surplus), ([], []))
        self.assertEqual(self.check('src/a.c', 'src/a.c f memory surplus', text=missing), ([
            unanswered('src/a.c:3: f', UNNAMED, 'memory missing'), stale(1, 'src/a.c f memory surplus')], []))
        self.assertEqual(self.check('src/a.c', 'src/a.c f memory missing', text=missing), ([], []))
        first = body('__asm__("fadd fr1,fr1\\n\\tmov %[in],%0" : "=r"(*p) : [in] "r"(p) : "fr1");')
        written = first.replace('mov %[in]', 'add #1,%[in]\\n\\tmov %[in]')
        self.assertEqual(self.check('src/a.c', 'src/a.c f operands clobbered:FR1', text=first), ([], []))
        self.assertEqual(self.check('src/a.c', 'src/a.c f operands clobbered:FR1', text=written), ([
            unanswered('src/a.c:3: f', f"{early('FR1')}, and writes %[in], which only an input names",
                       'operands clobbered:FR1;inputs:%[in]'), stale(1, 'src/a.c f operands clobbered:FR1')], []))

    def test_a_row_that_answers_nothing_fails(self):
        rows = ('src/a.c f memory surplus', 'src/a.c f volatile needless', 'src/a.c g shuffle 5/1',
                'src/a.c g registers 9')
        stale_rows = ('src/a.c g memory surplus', 'src/a.c h volatile needless', 'src/b.c f memory surplus',
                      'src/a.c f registers 9', 'src/a.c f macro template', 'src/a.c f operands unnamed:R15',
                      'src/a.c f volatile wanting', 'src/a.c g registers 8')
        self.assertEqual(self.check('src/a.c', *rows, *stale_rows),
                         ([stale(number, row) for number, row in enumerate(stale_rows, len(rows) + 1)], []))

    def test_a_row_names_a_file_by_its_path_from_the_root_however_the_run_spells_it(self):
        rows = ('src/a.c f memory surplus', 'src/a.c f volatile needless', 'src/a.c g shuffle 5/1',
                'src/a.c g registers 9')
        for spelling in ('./src/a.c', 'src/./a.c', os.path.abspath('src/a.c')):
            with self.subTest(spelling=spelling):
                self.assertEqual(self.check(spelling, *rows), ([], []))
                self.assertEqual(self.check(spelling)[0][0], unanswered(f'{spelling}:3: f', NEEDLESS,
                                                                        'volatile needless'))


# rows that answer each statement of FAULTY
ANSWERS = ('src/a.c f volatile needless its reason\nsrc/a.c f memory surplus its reason\n'
           'src/a.c g registers 9 its reason\nsrc/a.c g shuffle 5/1 its reason\n')


class Main(TreeTest):
    def test_passes_sound_files_and_fails_each_problem_by_its_place(self):
        self.write('src/a.h', SOUND)
        self.write('src/b.h', 'int plain(void);\n')
        self.write(TABLE, '# no exception\n')
        self.assertEqual(run(asms.main, 'src/a.h', 'src/b.h'), (0, ''))
        self.write('src/a.c', FAULTY + UNREAD)
        status, output = run(asms.main, 'src/a.h', 'src/a.c', 'src/b.h')
        self.assertEqual(status, 1)
        self.assertEqual(output.splitlines()[:2], [
            "src/a.c:7: note: g: its clobbers name 9 float registers, more than two vector registers' 8 (registers 9)",
            'src/a.c:7: note: g: its template runs 5 moves around its FIPR alone, more than 4 to one (shuffle 5/1)'])
        self.assertEqual([line.split(': ', 1)[1] for line in output.splitlines()[2:]], [
            unanswered('src/a.c:3: f', NEEDLESS, 'volatile needless'),
            unanswered('src/a.c:3: f', THROUGH, 'memory surplus'),
            unanswered('src/a.c:13: h', supplied('template'), 'macro template'),
            unanswered('src/a.c:13: h', loose('R15'), 'operands unnamed:R15')])

    def test_a_note_fails_nothing(self):
        self.write('src/a.c', FAULTY)
        self.write(TABLE, ANSWERS.split('src/a.c g')[0])
        status, output = run(asms.main, 'src/a.c')
        self.assertEqual((status, len(output.splitlines())), (0, 2), output)
        self.write(TABLE, ANSWERS)
        self.assertEqual(run(asms.main, 'src/a.c'), (0, ''))

    def test_holds_the_rows_of_the_files_it_reads_and_of_no_file_to_account(self):
        # a run of one file can't say what another's rows answer, but it can say that no file has them
        self.write('src/a.c', FAULTY)
        self.write('src/b.c', FAULTY)
        self.write(TABLE, ANSWERS + 'src/b.c f memory surplus its reason\nsrc/c.c f memory surplus its reason\n')
        status, output = run(asms.main, 'src/a.c')
        self.assertEqual(status, 1)
        self.assertEqual([line.split(': ', 1)[1] for line in output.splitlines()],
                         [stale(6, 'src/c.c f memory surplus')])
        status, output = run(asms.main, 'src/a.c', 'src/b.c')
        self.assertIn(unanswered('src/b.c:3: f', NEEDLESS, 'volatile needless'), output)
        self.assertNotIn('src/b.c f memory surplus: answers nothing', output)

    def test_leaves_a_row_to_the_region_whose_lines_name_its_function(self):
        # Japan's lines alone hold the statements the rows answer. A later region's build finds none of them, and
        # leaves the rows to Japan's
        self.write('config/regions.txt', 'jp  REGION_JAPAN  Japan  1.007  HDR-0001  1998-12-10  -\n'
                                         'xx  REGION_LATER  Later  1.000  XX-0001  1999-10-05  -\n')
        self.write('src/a.c', '#if REGION <= REGION_JAPAN\n' + FAULTY + '#endif\n')
        self.write(TABLE, ANSWERS)
        self.assertEqual(run(asms.main, 'src/a.c'), (0, ''))
        with mock.patch.dict(os.environ, {'REGION': 'xx'}):
            self.assertEqual(run(asms.main, 'src/a.c'), (0, ''))
        # a row whose function no region's lines name answers nothing in each
        self.write(TABLE, ANSWERS + 'src/a.c gone memory surplus its reason\n')
        with mock.patch.dict(os.environ, {'REGION': 'xx'}):
            status, output = run(asms.main, 'src/a.c')
        self.assertEqual(status, 1)
        self.assertIn('src/a.c gone memory surplus: answers nothing', output)

    def test_fails_on_the_tables_own_problems(self):
        self.write('src/a.h', SOUND)
        self.write(TABLE, 'src/a.h lock memory lock\nsrc/a.h lock memory lock a lock\n')
        status, output = run(asms.main, 'src/a.h')
        self.assertEqual(status, 1)
        self.assertEqual([line.split(': ', 1)[1] for line in output.splitlines()], [
            f'{TABLE}:1: not a row: PATH FUNCTION RULE FACT REASON', stale(2, 'src/a.h lock memory lock')])

    def test_reads_the_table_allow_names(self):
        self.write('src/a.c', FAULTY)
        self.write('other.txt', ANSWERS)
        self.assertEqual(run(asms.main, '--allow', 'other.txt', 'src/a.c'), (0, ''))
        # a run fails without its table, though its file holds no statement
        self.write('src/b.h', 'int plain(void);\n')
        status, output = run(asms.main, 'src/b.h')
        self.assertEqual(status, 1, output)
        self.assertIn(f'{TABLE}: No such file or directory', output)

    def test_helps_without_its_docstring(self):
        tools = os.path.dirname(asms.__file__)
        result = subprocess.run([sys.executable, '-OO', os.path.join(tools, 'asms.py'), '--help'],
                                capture_output=True, text=True, env={**os.environ, 'PYTHONPATH': tools})
        self.assertEqual(result.returncode, 0, result.stderr)
        self.assertIn('usage: asms', result.stdout)


class Docstring(unittest.TestCase):
    def test_names_each_rule_and_gives_each_threshold_its_value(self):
        said = ' '.join(asms.__doc__.split())
        rules = (*asms.FAILURES, *asms.NOTES)
        for rule in rules:
            with self.subTest(rule=rule):
                self.assertIn(f' - {rule}: ', said)
        self.assertEqual(len(rules), 6)
        self.assertIn('one of the six rules above by its name', said)
        self.assertIn(f'That is {asms.FLOATS} floats, which FLOATS is.', said)
        self.assertIn(f'A vector register holds {asms.RATIO} floats, which RATIO is.', said)
        self.assertIn(f'TABLE, {asms.ALLOWED} unless --allow names another', said)
        self.assertIn(f'A memory operand is one whose constraint holds {", ".join(asms.MEMORY[:-1])} or '
                      f"{asms.MEMORY[-1]}, or one of SH's memory constraints, an {asms.SH_MEMORY} and two letters "
                      'more.', said)


class TheTree(unittest.TestCase):
    def test_every_asm_statement_passes_under_the_trees_table(self):
        # as make lint runs the tool: a note fails nothing, and each of the table's rows answers a statement here
        with cwd(ROOT):
            files = sorted(str(path) for root, pattern in LINTED for path in Path(root).rglob(pattern))
            status, output = run(asms.main, *files)
        self.assertEqual(status, 0, output)


if __name__ == '__main__':
    unittest.main()
