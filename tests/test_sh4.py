"""The port's SH-4 code beside the console's, each run in tests/sh4.py's reading of the instruction set: the shipped
function from the disc's 1ST_READ.BIN, and make dc's from build/dc's link, on the same registers and memory. beside()
runs one function both ways and lists what each leaves that its callers may read. What a function computes compares
by a tolerance the case states. The port's floats may differ from the console's (ENGINE.md#numbers), so a float the
port computes another way compares within one; a move compares exactly. The state a function keeps compares exactly:
R8 to R15, FR12 to FR15, FPSCR (FR flipped where the case says the entry flips it), XMTRX unless the function sets it,
and every byte of memory either run stores off its stack. A run shows what it holds for the inputs it tries, not for
every input, and a run skips where the disc's image or make dc's link is missing. The checks of sh4.py itself hold its
arithmetic to play math's console build and its FSCA, FSRRA, FIPR and FTRV to engine/numeric/sh4_fpu_approx.h, each
compiled on the host, and its instructions to listings written here.

njMultiMatrix: md = ms * md, in memory where md is given and in XMTRX where md is null, on matrices of the game's kind,
of any exponent, of any bits, and of the floats FIPR and FTRV treat apart, each at an address on 8 or 4 past it, and
with md and ms the same matrix or overlapping. The shipped body runs sixteen FIPRs for a matrix in memory and four
FTRVs for XMTRX; the port runs SH4ZAM's FTRVs for both. They give the same bits.

njSetMatrix and njUnitMatrix: md = ms, and m = _unit_matrix_, in memory, and XMTRX = ms or the unit where md or m is
null, on the same kinds of matrix at addresses on 8 or 4 past it, md and ms apart or the same. The shipped bodies move
eight floats at a time by FMOV.S; the port moves four words at a time by SH4ZAM's shz_memcpy4_16, and sets XMTRX to
the unit by FLDI1, FLDI0 and FLOAT where the shipped body loads _unit_matrix_. They give the same bits.

njRotateX, njRotateY and njRotateZ: m = R * m, R the turn by an angle about the axis, in XMTRX where m is null and in
memory where it isn't, XMTRX then kept, on the same kinds of matrix at addresses on 8 or 4 past it, at angles of each
quadrant, its ends and past a turn. Each body runs FSCA and two FTRVs; the port's are SH4ZAM's. Each float must lie
within 2^-20 of the largest of its row's. They give the same bits, and a turn about another axis, the other way or by
an angle one unit off lies outside that.

njRotateXYZ and njRotateZXY: m = Rx * Ry * Rz * m and m = Rz * Rx * Ry * m. Where m is null, the shipped bodies turn
XMTRX by three turns, each FSCA and two FTRVs, and the port by SH4ZAM's single-axis rotation where one angle isn't 0
(which restores FPSCR.FR) or fused turn where two or three aren't (three FSCAs and three FTRVs of the turns' product,
which ends on an FRCHG). On matrices of the game's kind, at angles of each quadrant, its ends, past a
turn and any word, each float must lie within 2^-18 of the largest of its row's; 4,000 runs of each found none past
2^-20.1. The port flips FPSCR.FR wherever two or three angles aren't 0, and turns nothing where all three are. A matrix
in memory takes the port's njRotateX, njRotateY and njRotateZ in the shipped order, and XMTRX stays as it was. The
shipped njRotateXYZ beside the port's njRotateZXY lies outside the tolerance.

njRotate: m = R * m, R the turn by an angle about an axis. The shipped body turns the axis onto z about x and y, turns
by the angle about z, and turns back, five turns of XMTRX or of m's rows; the port runs SH4ZAM's turn about the axis,
which scales it to unit length, and turns a matrix in memory in XMTRX, which waits on the stack meanwhile. About unit
axes in any direction, each of x, y and z either way, and the zero axis, on matrices of the game's kind, each float
must lie within 2^-17 of the largest of its row's; 4,000 runs each of XMTRX and of a matrix in memory found none past
2^-18.8 and 2^-18.4. Both turn about z for the zero axis. The port flips FPSCR.FR wherever the axis isn't zero, and
keeps XMTRX for a matrix in memory. The shipped body about x beside the port's about -x lies outside the tolerance.
The two differ where the axis isn't unit length, which the shipped body scales m by; the game's callers pass unit
axes.

njInvertMatrix: m = m^-1, in memory or in XMTRX, and TRUE; or m filled with 3.4e38, and FALSE, where m has no inverse.
The shipped body divides the adjugate by njDetMatrix's determinant, by FDIV; the port runs SH4ZAM's block-triangular
inverse, which takes the determinant's reciprocal by FSRRA, on a copy of m. On affine matrices of the game's kind,
mirrored or not, each float must lie within 2^-18 of the largest of its row's in the shipped inverse, and m times the
port's inverse within 2^-14 of the unit; 4,000 runs each found none past 2^-20.8, and the port's product with m
within 1.8e-5 of the unit, where the shipped inverse's lies within 5.0e-5. Both fill a matrix with a row of zeros.
The port fills one whose determinant lies below 2^-63 in size too, and gives one past 2^64 a wrong inverse.

njPushMatrix: the top's slot takes XMTRX and the top moves a slot on; with m null the new top's slot takes XMTRX too,
and with m given XMTRX takes m; on a full stack nothing moves and the result is FALSE. The shipped body stores by
pairs, and the port by SH4ZAM's store of a matrix on 32, whose MOVCA.Ls claim each slot's two lines, whose other bytes
sh4.py takes for poison. On slots from a base on 32, the stack, its size, its top, XMTRX and the result compare
exactly; from a base 8 past 32, poison shows past the slots.

njPopMatrix: the top moves down n slots, and XMTRX takes the matrix there; an n of the depth pops nothing and the
result is FALSE. The two compare exactly from 0 to the depth. Past it, the shipped body pops below the stack's base,
and the port pops nothing and returns FALSE.

njCalcVector: vd = (vs, 0) times m, a matrix in memory, made unit length while _nj_matrix_flag_ is set. The shipped
body takes each part by a FIPR of vs with a column of m, and the port by SH4ZAM's FMUL and two FMACs. Each part must
lie within 2^-20 of the sum of the sizes of the products it sums, and each part of a unit within 2^-18 of the
largest.

atan2f, atan2, asinf and acosf: the disc runs SHC's runtime and make dc SH4ZAM's arctangents, in every direction and
at magnitudes from 2^-120 to 2^120, and from -1 to 1. The arctangent of a quotient must lie within 2e-6 radians of the
disc's, the arcsine and the arccosine within 1e-5. On the axes the port takes y's sign as the disc does, -pi for
(-0, -1), and an infinity gives the axis's angle. Where the disc gives a NaN and sets errno, at (0, 0), for two
infinities and past 1, the port gives a 0 of y's sign, the diagonal's angle or the end of the range, and stores nothing.
angle_arc_tan2: the disc interpolates math.src's table and make dc rounds atan2f's angle, from -0x8000 to 0x8000, which
must lie within one unit of the disc's, and both give -0x8000 for (0, -1) and 0x80000000 for (0, 0).

ninja_zam.h's zam_turned and zam_turn_zxy, which the modules' code takes in place of a window of Ninja's calls: a
vector turned about y or z, beside the unit matrix turned by njRotateY or njRotateZ and read by njCalcPoint or
njCalcVector, each part within 2^-20 of the largest of the disc's vector; and XMTRX turned by three angles, beside
njRotateZ, njRotateX and njRotateY in that order, each float within 2^-18 of the largest of its row's. The tests
compile each into a function of its own under make dc's flags, as tests/test_zam.py compiles its bodies."""

import ctypes
import functools
import math
import os
import random
import shlex
import shutil
import struct
import subprocess
import tempfile
import unittest
from pathlib import Path

import images
import sh4
import tables
import test_ld

ROOT = Path(__file__).resolve().parents[1]
SHIPPED = ROOT / 'orig/1ST_READ.BIN'
LINKED = ROOT / 'build/dc/link/1st_read/final.elf'
# the floats FIPR and FTRV treat apart: zeros, denormals, which FPSCR.DN takes for zero, the least and the largest
# normal floats, infinities, quiet and signalling NaNs, one and the floats beside it, floats whose products the
# multiplier drops for their size, and pi
EDGES = (0, 1, 0x007FFFFF, 0x00800000, 0x7F7FFFFF, 0x7F800000, 0x7FC00000, 0x7F800001, 0x7FBFFFFF, 0x7FFFFFFF,
         0x3F800000, 0x3F800001, 0x3F7FFFFF, 0x1F800000, 0x20000000, 0x0C000000, 0x13000000, 0x5F000000, 0x40490FDB)
KINDS = ('game', 'wide', 'any', 'edge')
# angles of each quadrant's start, the turn's ends, and past a turn either way, whose low sixteen bits FSCA reads
ANGLES = (0, 1, 0x3FFF, 0x4000, 0x8000, 0xC000, 0xFFFF, 0x10000, 0x12345, -1, -0x4000, -0x8000)
# where a run puts its matrices and its stack, memory that neither image holds, and the bytes below STACK a run's
# stack may take, whose stores no run compares
MATRICES = 0x8CF00000
STACK = 0x8CF10000
FRAME = 0x400
# the host C that gives sh4_fpu_approx.h's FSCA, FSRRA, FIPR and FTRV, and play math's console build of the other
# float instructions, to ctypes, each float as its bits
CONSOLE = '''\
#define SA_NUMERIC_CONSOLE
#include "math.c"

static float as_float(uint32_t bits)
{
    float f;

    memcpy(&f, &bits, sizeof f);
    return f;
}

static uint32_t as_bits(float f)
{
    uint32_t bits;

    memcpy(&bits, &f, sizeof bits);
    return bits;
}

uint32_t console_fipr(const uint32_t *m, const uint32_t *n, int toward_zero)
{
    return sh4_fipr(m, n, toward_zero);
}

void console_ftrv(const uint32_t *matrix, uint32_t *vector, int toward_zero)
{
    sh4_ftrv(matrix, vector, toward_zero);
}

void console_fsca(uint32_t angle, uint32_t *pair)
{
    sh4_fsca(angle, 1, &pair[0], &pair[1]);
}

uint32_t console_fsrra(uint32_t a)
{
    return sh4_fsrra(a, 1);
}

uint32_t console_fadd(uint32_t a, uint32_t b)
{
    return as_bits(sa_fadd(as_float(a), as_float(b)));
}

uint32_t console_fsub(uint32_t a, uint32_t b)
{
    return as_bits(sa_fsub(as_float(a), as_float(b)));
}

uint32_t console_fmul(uint32_t a, uint32_t b)
{
    return as_bits(sa_fmul(as_float(a), as_float(b)));
}

uint32_t console_fdiv(uint32_t a, uint32_t b)
{
    return as_bits(sa_fdiv(as_float(a), as_float(b)));
}

uint32_t console_fmac(uint32_t a, uint32_t b, uint32_t c)
{
    return as_bits(sa_fmac(as_float(a), as_float(b), as_float(c)));
}

uint32_t console_fsqrt(uint32_t a)
{
    return as_bits(sa_fsqrt(as_float(a)));
}

uint32_t console_fcmp_gt(uint32_t a, uint32_t b)
{
    return (uint32_t)sa_fcmp_gt(as_float(a), as_float(b));
}

uint32_t console_fcmp_eq(uint32_t a, uint32_t b)
{
    return (uint32_t)sa_fcmp_eq(as_float(a), as_float(b));
}

uint32_t console_ftrc(uint32_t a)
{
    return (uint32_t)sa_ftrc(as_float(a));
}

uint32_t console_to_float(uint32_t word)
{
    return as_bits(sa_float((int32_t)word));
}
'''
# the operations CONSOLE gives sh4.py's of, each by its name there and the count of floats it takes
SCALAR = (('fadd', 2), ('fsub', 2), ('fmul', 2), ('fdiv', 2), ('fmac', 3), ('fsqrt', 1), ('fcmp_gt', 2),
          ('fcmp_eq', 2), ('ftrc', 1), ('to_float', 1), ('fsrra', 1))


def bits(value):
    """The bits of value as a single float."""
    return struct.unpack('<I', struct.pack('<f', value))[0]


def value(word):
    """The single float word's bits give."""
    return struct.unpack('<f', struct.pack('<I', word))[0]


def finite(word):
    return word & sh4.INFINITY != sh4.INFINITY


@functools.lru_cache(maxsize=None)
def console():
    """CONSOLE, compiled on the host, or a skip where the host has no C compiler."""
    cc = shlex.split(os.environ.get('CC', 'cc'))
    if not shutil.which(cc[0]):
        raise unittest.SkipTest(f'the host has no C compiler {cc[0]}')
    with tempfile.TemporaryDirectory() as directory:
        source, library = Path(directory) / 'console.c', Path(directory) / 'console.so'
        source.write_text(CONSOLE)
        subprocess.run([*cc, '-O1', '-shared', '-fPIC', '-I', str(ROOT / 'engine/numeric'), '-o', str(library),
                        str(source)], check=True)
        found = ctypes.CDLL(str(library))
    for name in ('fipr', *(name for name, _ in SCALAR)):
        getattr(found, 'console_' + name).restype = ctypes.c_uint32
    return found


class Floats:
    """Random floats of each of KINDS, as bits."""

    def __init__(self, seed):
        self.random = random.Random(seed)

    def signed(self, word):
        return word ^ self.random.choice((0, sh4.SIGN))

    def any(self):
        return self.random.getrandbits(32)

    def wide(self):
        return self.signed(self.random.randint(1, 254) << 23 | self.random.getrandbits(23))

    def edge(self):
        return self.signed(self.random.choice(EDGES)) if self.random.random() < 0.6 else self.wide()

    def near(self, word):
        """A float of word's exponent, or one beside it, of either sign: one whose sum with word cancels."""
        exponent = min(max((word >> 23 & 0xFF) + self.random.randint(-1, 1), 1), 254)
        return self.signed(exponent << 23 | self.random.getrandbits(23))

    def matrix(self, kind):
        """Sixteen floats of kind. One of the game's kind holds floats of a turn's size, scaled alike, in its first
        three rows, a move in its last, and (0, 0, 0, 1) in its last column."""
        if kind != 'game':
            return [getattr(self, kind)() for _ in range(16)]
        scale = self.random.uniform(0.01, 100.0)
        found = [bits(self.random.uniform(-1.0, 1.0) * scale) for _ in range(12)]
        found += [bits(self.random.uniform(-20000.0, 20000.0)) for _ in range(3)] + [0x3F800000]
        for row in range(3):
            found[4 * row + 3] = 0
        return found

    def angle(self):
        """An Angle: one of ANGLES, or any word."""
        return self.random.choice(ANGLES) & 0xFFFFFFFF if self.random.random() < 0.3 else self.any()


def machine(lines, spans=(), **registers):
    """A Machine on lines, instructions as objdump spells them, each two bytes past the last or at the address that
    an 'address: ' before it gives, over spans, (address, bytes), with registers, named as r4, set."""
    text, address = [], 0
    for line in lines:
        at, _, line = line.rpartition(': ')
        address = int(at, 16) if at else address
        mnemonic, _, operands = line.partition(' ')
        text.append(f'{address:8x}:\t00 00       \t{mnemonic}\t{operands}')
        address += 2
    found = sh4.Machine(sh4.Image(list(spans), read=sh4.listing('\n'.join(text))))
    for name, value in registers.items():
        found.r[int(name[1:])] = value
    return found


class Port(unittest.TestCase):
    """sh4.py's float instructions give the bits of play math's console build and of sh4_fpu_approx.h, compiled on
    the host."""

    def test_gives_the_bits_of_the_header(self):
        library = console()
        four, sixteen = ctypes.c_uint32 * 4, ctypes.c_uint32 * 16
        floats = Floats(1)
        found = []
        for i in range(8000):
            kind = KINDS[1 + i % 3]
            m, n = [getattr(floats, kind)() for _ in range(4)], [getattr(floats, kind)() for _ in range(4)]
            for toward_zero in (1, 0):
                if sh4.dot(m, n, bool(toward_zero)) != library.console_fipr(four(*m), four(*n), toward_zero):
                    found.append(f'FIPR of {[hex(w) for w in m]} and {[hex(w) for w in n]}, {toward_zero}')
        for i in range(800):
            matrix, vector = floats.matrix(KINDS[i % 4]), [getattr(floats, KINDS[1 + i % 3])() for _ in range(4)]
            expected = four(*vector)
            library.console_ftrv(sixteen(*matrix), expected, 1)
            if sh4.ftrv(matrix, vector) != list(expected):
                found.append(f'FTRV of {[hex(w) for w in matrix]} and {[hex(w) for w in vector]}')
        self.assertEqual(found[:5], [])

    def test_recodes_fvn_and_the_matrix(self):
        # two floats whose product is one unit apart as they trade roles, and FTRV's row i, which is FIPR of the
        # vector, as FVm, and XMTRX's row i, as FVn
        a, b = [0x3F8D40B4, 0, 0, 0], [0x3FBDA28A, 0, 0, 0]
        self.assertEqual((sh4.fipr(a, b), sh4.fipr(b, a)), (0x3FD144E7, 0x3FD144E8))
        floats = Floats(2)
        matrix, vector = floats.matrix('wide'), [floats.wide() for _ in range(4)]
        self.assertEqual(sh4.ftrv(matrix, vector), [sh4.fipr(vector, matrix[i::4]) for i in range(4)])

    def test_gives_play_maths_console_bits(self):
        # operands of any bits, of any exponent, of the floats the rules treat apart, and of exponents around 2^31,
        # where FTRC saturates, each with a second operand of the first's exponent, or one beside it, a third of the
        # time, where a sum cancels
        library = console()
        floats = Floats(7)
        kinds = (floats.any, floats.wide, floats.edge, lambda: floats.signed(floats.random.randint(120, 160) << 23
                                                                              | floats.random.getrandbits(23)))
        found = []
        for i in range(24000):
            operands = [kinds[i >> 2 * j & 3]() for j in range(3)]
            if i % 3 == 0:
                operands[1] = floats.near(operands[0])
            for name, count in SCALAR:
                given = operands[:count]
                ours, theirs = getattr(sh4, name)(*given), getattr(library, 'console_' + name)(*given)
                if ours != theirs:
                    found.append(f'{name} of {[hex(w) for w in given]}: {ours:#x}, play math {theirs:#x}')
        self.assertEqual(found[:5], [])

    def test_gives_the_headers_sines_and_roots(self):
        # every angle, and roots of floats of each parity and exponent, through their fractions, and of any bits
        library = console()
        pair = (ctypes.c_uint32 * 2)()
        found = []
        for angle in range(0x10000):
            library.console_fsca(angle, pair)
            if sh4.fsca(angle) != tuple(pair):
                found.append(f'FSCA of {angle:#x}: {sh4.fsca(angle)}, the header {tuple(pair)}')
        floats = Floats(8)
        for i in range(30000):
            word = floats.any() if i % 3 == 0 else (1 + i % 254) << 23 | (i * 0x9E3779B1 >> 7 & 0x7FFFFF)
            if sh4.fsrra(word) != library.console_fsrra(word):
                found.append(f'FSRRA of {word:#x}: {sh4.fsrra(word):#x}, the header {library.console_fsrra(word):#x}')
        self.assertEqual(found[:5], [])


class Interpreter(unittest.TestCase):
    """sh4.py's reading of what an instruction does."""

    def test_moves_a_pair_with_frn_at_the_lower_address_and_xdn_in_xmtrx(self):
        run = machine(['fschg', 'fmov @r1+,fr0', 'fmov @r1+,fr3', 'fmov fr0,fr15', 'fmov fr3,@-r2', 'fschg', 'rts',
                       'nop'], r1=0x1000, r2=0x2010)
        run.put(0x1000, [11, 12, 13, 14])
        run.call(0)
        self.assertEqual((run.front[0:2], run.xmtrx[2:4], run.xmtrx[14:16]), ([11, 12], [13, 14], [11, 12]))
        self.assertEqual((run.words(0x2008, 2), run.r[1], run.r[2], run.sz), ([13, 14], 0x1010, 0x2008, 0))
        run.r[1] = 0x1004
        with self.assertRaisesRegex(sh4.Unmodeled, 'a load of 8 bytes at 0x1004, an address error'):
            run.call(0)

    def test_swaps_the_banks_and_runs_ftrv_and_fipr_in_the_front_one(self):
        run = machine(['frchg', 'ftrv xmtrx,fv4', 'fipr fv8,fv4', 'rts', 'nop'])
        floats = Floats(3)
        front, back = [floats.wide() for _ in range(16)], [floats.wide() for _ in range(16)]
        run.banks = [front[:], back[:]]
        run.call(0)
        turned = sh4.ftrv(front, back[4:8])
        self.assertEqual(run.fr, 1)
        self.assertEqual(run.front[4:8], [*turned[:3], sh4.fipr(back[8:12], turned)])
        self.assertEqual(run.xmtrx, front)

    def test_runs_a_delay_slot_first_and_returns_from_a_call(self):
        # a call by JSR, whose slot sets its argument, and a BT/S whose branch isn't taken, whose slot runs anyway
        pool = [(0x10, (0x14).to_bytes(4, 'little'))]
        run = machine(['sts.l pr,@-r15', 'mov.l 10,r1', 'jsr @r1', 'mov #1,r4', 'lds.l @r15+,pr', 'rts',
                       'add #12,r4', '14: tst r4,r4', 'bt.s 1e', 'mov r4,r0', 'add #1,r0', 'add #-4,r0',
                       '1e: rts', 'nop'], pool, r15=0x3000)
        self.assertEqual(run.call(0), 0xFFFFFFFE)
        self.assertEqual((run.r[4], run.r[15], run.pr), (13, 0x3000, sh4.RETURNED))
        # a BT/S that branches past an instruction, and a JMP that ends the function in the one it reaches
        run = machine(['tst #7,r0', 'bt.s 8', 'mov #5,r1', 'add #1,r1', '8: mov.l 10,r2', 'jmp @r2', 'add #1,r1',
                       '14: rts', 'mov r1,r0'], pool, r0=8)
        self.assertEqual((run.call(0), run.counted), (6, 8))

    def test_branches_by_a_register_and_takes_an_address_by_mova(self):
        # BRAF to R1 past its own address and four bytes, over two instructions, after its slot, and BSRF to a
        # function at R3 past its own, whose RTS returns past BSRF's slot
        run = machine(['sts.l pr,@-r15', 'mova 14,r0', 'mov #4,r1', 'braf r1', 'add #1,r2', 'add #16,r2', 'nop',
                       'e: bsrf r3', 'add #2,r2', 'lds.l @r15+,pr', 'rts', 'nop', '1a: rts', 'add #4,r2'],
                      r2=0, r3=8, r15=0x3000)
        run.call(0)
        self.assertEqual((run.r[0], run.r[2], run.r[15]), (0x14, 7, 0x3000))

    def test_loads_and_stores_by_each_address_form(self):
        run = machine(['mov.l @(r0,r4),r1', 'mov.l @(8,r4),r2', 'mov.w @r4+,r3', 'tst #7,r0', 'shlr2 r6',
                       'mov.l r2,@-r5', 'rts', 'nop'], r0=4, r4=0x100, r5=0x208, r6=0x13)
        run.put(0x100, [0x8001FFFE, 0x11, 0x22])
        run.call(0)
        self.assertEqual(run.r[1:7], [0x11, 0x22, 0xFFFFFFFE, 0x102, 0x204, 4])
        self.assertEqual((run.t, run.words(0x204, 1)), (0, [0x22]))

    def test_adds_and_subtracts_with_carries(self):
        # 0xFFFFFFFF + 1 carries into 2 + 3; 0 - 1 borrows; and two NEGCs from a clear T negate R2:R1, 2^32 + 5
        run = machine(['clrt', 'addc r7,r6', 'movt r8', 'addc r3,r4', 'movt r9', 'clrt', 'subc r7,r5', 'movt r10',
                       'clrt', 'negc r1,r1', 'negc r2,r2', 'movt r11', 'sett', 'negc r0,r12', 'movt r13',
                       'neg r7,r14', 'rts', 'nop'], r0=0, r1=5, r2=1, r3=2, r4=3, r5=0, r6=0xFFFFFFFF, r7=1)
        run.call(0)
        self.assertEqual((run.r[6], run.r[8], run.r[4], run.r[9]), (0, 1, 6, 0))
        self.assertEqual((run.r[5], run.r[10]), (0xFFFFFFFF, 1))
        self.assertEqual((run.r[2], run.r[1], run.r[11]), (0xFFFFFFFE, 0xFFFFFFFB, 1))
        self.assertEqual((run.r[12], run.r[13], run.r[14]), (0xFFFFFFFF, 1, 0xFFFFFFFF))

    def test_compares_as_signed_and_unsigned_numbers(self):
        # -1 and 1, which compare one way unsigned and the other signed
        tests = ['cmp/hs r2,r1', 'cmp/ge r2,r1', 'cmp/hi r1,r2', 'cmp/gt r1,r2', 'cmp/pl r1', 'cmp/pz r2',
                 'cmp/pz r1', 'cmp/eq #-1,r0', 'cmp/str r3,r4', 'cmp/str r3,r2', 'dt r5', 'dt r6']
        lines = [line for test in tests for line in (test, 'movt r7', 'shll r8', 'or r7,r8')]
        run = machine([*lines, 'rts', 'nop'], r0=0xFFFFFFFF, r1=0xFFFFFFFF, r2=1, r3=0x12345678, r4=0xAB34CDEF,
                      r5=1, r6=0, r8=0)
        run.call(0)
        self.assertEqual(f'{run.r[8]:012b}', '100101011010')
        self.assertEqual((run.r[5], run.r[6]), (0, 0xFFFFFFFF))

    def test_shifts_by_a_register_and_rotates_through_t(self):
        run = machine(['shld r1,r2', 'shld r3,r4', 'shad r3,r5', 'shad r6,r7', 'shld r6,r8', 'shar r9', 'movt r10',
                       'shal r11', 'movt r12', 'sett', 'rotcl r13', 'movt r14', 'rotcr r0', 'rotl r1', 'rotr r9',
                       'rts', 'nop'],
                      r0=2, r1=4, r2=0x80000001, r3=0xFFFFFFFC, r4=0x80000000, r5=0x80000000, r6=0xFFFFFFE0,
                      r7=0x80000001, r8=0x80000001, r9=0x80000003, r11=0xC0000000, r13=0x80000000)
        run.call(0)
        self.assertEqual(run.r[2:6], [0x10, 0xFFFFFFFC, 0x08000000, 0xF8000000])
        self.assertEqual(run.r[7:15], [0xFFFFFFFF, 0, 0xE0000000, 1, 0x80000000, 1, 1, 1])
        self.assertEqual((run.r[0], run.r[1], run.t), (0x80000001, 8, 1))

    def test_extends_swaps_and_takes_logic(self):
        run = machine(['exts.b r1,r2', 'extu.b r1,r3', 'exts.w r1,r4', 'extu.w r1,r5', 'swap.b r1,r6',
                       'swap.w r1,r7', 'xtrct r1,r8', 'not r1,r9', 'and #15,r0', 'or r1,r10', 'xor r1,r11',
                       'and r1,r12', 'or #1,r0', 'xor #255,r0', 'rts', 'nop'],
                      r0=0x1234, r1=0x12345680, r8=0xAAAABBBB, r10=0x0F, r11=0x12345680, r12=0xFF00)
        run.call(0)
        self.assertEqual(run.r[2:8], [0xFFFFFF80, 0x80, 0x5680, 0x5680, 0x12348056, 0x56801234])
        self.assertEqual(run.r[8:13], [0x5680AAAA, 0xEDCBA97F, 0x1234568F, 0, 0x5600])
        self.assertEqual(run.r[0], 0xFA)

    def test_multiplies_into_mach_and_macl(self):
        run = machine(['mul.l r1,r2', 'sts macl,r8', 'muls.w r3,r4', 'sts macl,r9', 'mulu.w r3,r4', 'sts macl,r10',
                       'dmuls.l r5,r6', 'sts mach,r11', 'sts macl,r12', 'dmulu.l r5,r6', 'sts mach,r13',
                       'sts macl,r14', 'clrmac', 'sts mach,r0', 'sts macl,r7', 'rts', 'nop'],
                      r1=0x10001, r2=0x10003, r3=0x7FFFF, r4=0x30002, r5=0xFFFFFFFE, r6=3)
        run.call(0)
        self.assertEqual(run.r[8:15], [0x40003, 0xFFFFFFFE, 0x1FFFE, 0xFFFFFFFF, 0xFFFFFFFA, 2, 0xFFFFFFFA])
        self.assertEqual((run.r[0], run.r[7]), (0, 0))

    def test_divides_by_div0u_div0s_and_div1(self):
        # the manual's divisions of R1 by R0, 32 bits each, into R1: unsigned after DIV0U, with R2 the remainder's
        # register, and signed after DIV0S, as SHC's runtime divides, where a negative dividend divides as its one's
        # complement, R3 holding its sign, and ADDC takes a negative quotient back to its two's complement
        steps = ['rotcl r1', 'div1 r0,r2'] * 32 + ['rotcl r1']
        unsigned = machine(['mov #0,r2', 'div0u', *steps, 'rts', 'nop'])
        signed = machine(['mov #0,r2', 'div0s r2,r1', 'subc r3,r3', 'subc r2,r1', 'div0s r0,r3',
                          *(line.replace('r2', 'r3') for line in steps), 'addc r2,r1', 'rts', 'nop'])
        floats, found = Floats(83), []
        words = (0, 1, 2, 3, 7, 0x7FFFFFFF, 0x80000000, 0x80000001, 0xFFFFFFFE, 0xFFFFFFFF)
        for case in range(600):
            a, b = (floats.random.choice(words) if case % 3 else floats.any() for _ in range(2))
            if case % 5 == 0:
                b = floats.random.randint(1, 300) * floats.random.choice((1, -1)) & sh4.WORD
            if not b:
                continue
            unsigned.r[0:2] = [b, a]
            unsigned.call(0)
            if unsigned.r[1] != a // b:
                found.append(f'{a:#x} / {b:#x}, unsigned: {unsigned.r[1]:#x}')
            x, y = sh4.Machine.signed(a), sh4.Machine.signed(b)
            if (x, y) == (-2 ** 31, -1):
                continue
            signed.r[0:2] = [b, a]
            signed.call(0)
            quotient = abs(x) // abs(y) * (-1 if (x < 0) != (y < 0) else 1)
            if signed.r[1] != quotient & sh4.WORD:
                found.append(f'{x} / {y}, signed: {sh4.Machine.signed(signed.r[1])}')
        self.assertEqual(found[:5], [])

    def test_moves_the_system_registers(self):
        # LDS to FPSCR sets FR, which names the other bank, and SZ, and drops the bits past FR. FLDS and FSTS move a
        # float's bits through FPUL, and STS.L and LDS.L move one system register to another through the stack
        run = machine(['sts.l pr,@-r15', 'lds r1,fpul', 'sts fpul,r2', 'lds r3,fpscr', 'sts fpscr,r4',
                       'flds fr0,fpul', 'fsts fpul,fr1', 'sts.l fpul,@-r15', 'lds.l @r15+,macl', 'sts macl,r5',
                       'lds r6,mach', 'sts.l mach,@-r15', 'lds.l @r15+,pr', 'sts pr,r7', 'sts.l fpscr,@-r15',
                       'lds r8,fpscr', 'lds.l @r15+,fpscr', 'sts.l pr,@-r15', 'lds.l @r15+,fpul', 'sts fpul,r9',
                       'lds.l @r15+,pr', 'rts', 'nop'],
                      r1=0x12345678, r3=0xFFF40001, r6=0x24, r8=0x40001, r15=0x3000)
        run.banks = [[0] * 16, [0x3F800000, 0] + [0] * 14]
        run.mode = 0
        run.call(0)
        self.assertEqual((run.r[2], run.r[4], run.r[5], run.r[7], run.r[9]),
                         (0x12345678, 0x00340001, 0x3F800000, 0x24, 0x24))
        self.assertEqual((run.fr, run.sz, run.mode, run.fpscr, run.banks[1][1], run.r[15]),
                         (1, 1, 0x40001, 0x00340001, 0x3F800000, 0x3000))

    def test_runs_the_arithmetic_toward_zero(self):
        # 1 + 1.5 units truncates to 1 + 1 unit, where rounding to nearest gives 1 + 2; 3 - 1 is FRn - FRm; (1 + a
        # unit)^2 truncates its 2^-46; 1/3 truncates to H'3EAAAAAA; FMAC rounds once, so (1 + a unit)^2 - (1 + 2
        # units) keeps the 2^-46 two roundings lose; and the root of 4, of -1 and of -0
        run = machine(['fadd fr2,fr1', 'fsub fr4,fr3', 'fmul fr6,fr5', 'fdiv fr3,fr7', 'fmac fr0,fr6,fr8',
                       'fsqrt fr9', 'fsqrt fr10', 'fsqrt fr11', 'rts', 'nop'])
        run.banks[0][:12] = [0x3F800001, 0x3F800000, 0x34400000, 0x40400000, 0x3F800000, 0x3F800001, 0x3F800001,
                             0x3F800000, 0xBF800002, 0x40800000, 0xBF800000, 0x80000000]
        run.call(0)
        self.assertEqual(run.front[1:12], [0x3F800001, 0x34400000, 0x40000000, 0x3F800000, 0x3F800002, 0x3F800001,
                                           0x3F000000, 0x28800000, 0x40000000, sh4.NAN, 0x80000000])

    def test_compares_and_converts_through_fpul(self):
        # FCMP/GT FRm,FRn sets T where FRn > FRm, and a NaN compares false; FTRC truncates -2.5 to -2, and FLOAT
        # 2^24 + 3 to 2^24 + 2, where rounding to nearest even gives 2^24 + 4
        run = machine(['fcmp/gt fr1,fr2', 'movt r1', 'fcmp/gt fr2,fr1', 'movt r2', 'fcmp/eq fr3,fr4', 'movt r3',
                       'fcmp/eq fr5,fr5', 'movt r4', 'ftrc fr6,fpul', 'sts fpul,r5', 'lds r6,fpul', 'float fpul,fr7',
                       'ftrc fr5,fpul', 'sts fpul,r7', 'rts', 'nop'], r6=0x01000003)
        run.banks[0][1:7] = [0x3F800000, 0x40000000, 0, 0x80000000, sh4.NAN, 0xC0200000]
        run.call(0)
        self.assertEqual(run.r[1:6], [1, 0, 1, 0, 0xFFFFFFFE])
        self.assertEqual((run.front[7], run.r[7]), (0x4B800001, 0x80000000))

    def test_runs_fsca_and_fsrra(self):
        # FSCA's sine of a quarter turn truncates to 0.99999994, its cosine is +0, and it reads FPUL's low sixteen
        # bits; FSRRA gives 0.5 for 4, an infinity of a zero's sign for each zero, and the console's NaN for -2
        run = machine(['fsca fpul,dr0', 'fsrra fr2', 'fsrra fr3', 'fsrra fr4', 'fsrra fr5', 'rts', 'nop'])
        run.fpul = 0x12344000
        run.banks[0][2:6] = [0x40800000, 0, 0x80000000, 0xC0000000]
        run.call(0)
        self.assertEqual(run.front[0:6], [0x3F7FFFFF, 0, 0x3F000000, sh4.INFINITY, 0xFF800000, sh4.NAN])

    def test_runs_floats_only_under_the_games_fpscr(self):
        # rounding to nearest, denormals kept, double precision and the inexact exception's enable each stop a run's
        # arithmetic; a move runs under any, and the cause and flag fields don't matter
        for fpscr in (0x40000, 0x00001, 0xC0001, 0x40081):
            with self.subTest(fpscr=hex(fpscr)), self.assertRaisesRegex(sh4.Unmodeled, f"FPSCR H'{fpscr:X}, not"):
                run = machine(['lds r4,fpscr', 'fmov fr0,fr1', 'fadd fr0,fr1', 'rts', 'nop'], r4=fpscr)
                run.call(0)
        run = machine(['lds r4,fpscr', 'fadd fr0,fr1', 'rts', 'nop'], r4=0x4107D)
        run.call(0)
        self.assertEqual(run.fpscr, 0x4107D)

    def test_claims_a_line_by_movca_l_and_poisons_its_other_bytes(self):
        # MOVCA.L at 0x1024 stores R0 and claims 0x1020 to 0x103F, whose other bytes take POISON; a store at 0x1028
        # replaces some, and a load of one still claimed stops a run, as does an address off 4
        run = machine(['movca.l r0,@r1', 'mov.l r2,@(4,r1)', 'rts', 'nop'], r0=0x11, r1=0x1024, r2=0x22)
        run.call(0)
        self.assertEqual(run.words(0x1024, 2), [0x11, 0x22])
        self.assertEqual((run.memory[0x1020], run.memory[0x103F]), (sh4.POISON, sh4.POISON))
        self.assertEqual(run.written, set(range(0x1020, 0x1040)))
        self.assertEqual(run.claimed, set(range(0x1020, 0x1024)) | set(range(0x102C, 0x1040)))
        for lines, said in ((['movca.l r0,@r1', 'mov.l @(16,r1),r3', 'rts', 'nop'],
                             'a load at 0x1030, of a line MOVCA.L claimed'),
                            (['movca.l r0,@r2', 'rts', 'nop'], 'a store of 4 bytes at 0x1022, an address error')):
            with self.subTest(lines=lines), self.assertRaisesRegex(sh4.Unmodeled, said):
                machine(lines, r0=1, r1=0x1020, r2=0x1022).call(0)

    def test_stops_on_what_it_does_not_read(self):
        for line, said in (('ldc r1,sr', r'0x0: ldc r1,sr'),
                           ('mov.l @r1,r1', 'a load at 0x400, which no store wrote'),
                           ('mov.l r1,@r2', 'a store of 4 bytes at 0x402'),
                           ('pref @r3', 'pref @r3 of the store queues'),
                           ('nop', 'no instruction at 0x2')):
            with self.subTest(line=line), self.assertRaisesRegex(sh4.Unmodeled, said):
                machine([line], r1=0x400, r2=0x402, r3=0xE0000000).call(0)


def both():
    """The disc's 1ST_READ.BIN, with the addresses config/jp/1st_read/symbols.txt names, and make dc's link, with its own
    symbols, by the name of the body each holds, or a skip where either is missing."""
    test_ld.toolchain(('bin/sh-elf-objdump',))
    for path, gives in ((SHIPPED, 'the disc'), (LINKED, 'make dc')):
        if not path.is_file():
            raise unittest.SkipTest(f'{path.relative_to(ROOT)} is missing, which {gives} provides')
    objdump = test_ld.TOOLCHAIN / 'bin/sh-elf-objdump'
    named = {name: address for address, name in tables.named(ROOT / 'config/jp/1st_read/symbols.txt')}
    linked = sh4.Image.linked(objdump, LINKED)
    return {'shipped': (sh4.Image.binary(objdump, SHIPPED, images.FIRST_BASE), named),
            'port': (linked, linked.symbols)}


class Bits:
    """Words that agree where their bits do."""

    def differs(self, shipped, port):
        """The indices of the words of port that don't agree with shipped's."""
        return [i for i, (a, b) in enumerate(zip(shipped, port)) if a != b]


EXACT = Bits()


class Within(Bits):
    """Floats, as bits, that agree where their bits do, where both are NaNs, or where both are finite and lie within
    absolute + relative * scale of each other. scale is the largest finite magnitude among the shipped floats of the
    group the float lies in, each group being group floats from the first: 4 for a matrix's row, say. Floats a period
    apart, where one is given, lie together: 2 pi apart for radians."""

    def __init__(self, absolute=0.0, relative=0.0, group=1, period=None):
        self.absolute, self.relative, self.group, self.period = absolute, relative, group, period

    def differs(self, shipped, port):
        found = []
        for i, (a, b) in enumerate(zip(shipped, port)):
            if a == b or (sh4.nan(a) and sh4.nan(b)):
                continue
            if not (finite(a) and finite(b)):
                found.append(i)
                continue
            first = i - i % self.group
            scale = max((abs(value(w)) for w in shipped[first:first + self.group] if finite(w)), default=0.0)
            gap = abs(value(a) - value(b))
            if self.period:
                gap = min(gap % self.period, self.period - gap % self.period)
            if gap > self.absolute + self.relative * scale:
                found.append(i)
        return found


class Posed(Bits):
    """Matrices of 16 floats each, as bits, of the nodes of a tree posed from a base: three rows of a turn and a
    scale, then a move. A matrix whose last column in the disc's run isn't 0, 0, 0 and 1, as one where no node was
    posed, agrees by its bits. Elsewhere the last column agrees by its bits; a float of the first three rows where
    it lies within relative of the largest of its row in the disc's; and a float of the move where it lies within
    relative of the path to it from origin, the base's move, through each parent's move, as parents gives each node's
    parent, plus 2^-20 of origin's largest. A node's move is its parent's plus its own as the parent's turn and scale
    carry it, so an error in a turn moves a node by a part of the path that the turn carries, and not of the base's
    move."""

    def __init__(self, relative, origin, parents):
        self.rows = Within(relative=relative, group=4)
        self.relative, self.origin, self.parents = relative, origin, parents

    def differs(self, shipped, port):
        moves = [[value(w) for w in shipped[at + 12:at + 15]] for at in range(0, len(shipped), 16)]
        found = []
        for node, at in enumerate(range(0, len(shipped), 16)):
            a, b = shipped[at:at + 16], port[at:at + 16]
            if a[3::4] != [0, 0, 0, bits(1.0)]:
                found += [at + i for i in range(16) if a[i] != b[i]]
                continue
            found += [at + i for i in self.rows.differs(a[:12], b[:12]) if i % 4 != 3]
            found += [at + i for i in (3, 7, 11, 15) if a[i] != b[i]]
            path, step = 0.0, node
            while step is not None:
                parent = self.parents[step]
                path += math.dist(moves[step], self.origin if parent is None else moves[parent])
                step = parent
            allowed = self.relative * path + 2 ** -20 * max(map(abs, self.origin))
            for i in range(12, 15):
                if a[i] != b[i] and not (finite(a[i]) and finite(b[i]) and abs(value(a[i]) - value(b[i])) <= allowed):
                    found.append(at + i)
        return found


class Angles(Bits):
    """Words as Ninja's Angles, 0x10000 to a turn, that agree where they lie within units of each other around the
    turn."""

    def __init__(self, units):
        self.units = units

    def differs(self, shipped, port):
        return [i for i, (a, b) in enumerate(zip(shipped, port))
                if min((a - b) & 0xFFFF, (b - a) & 0xFFFF) > self.units]


class Integers(Bits):
    """Words as signed 32-bit integers that agree where they lie within units of each other."""

    def __init__(self, units):
        self.units = units

    def differs(self, shipped, port):
        return [i for i, (a, b) in enumerate(zip(shipped, port))
                if abs((a ^ sh4.SIGN) - (b ^ sh4.SIGN)) > self.units]


def placed(where, symbols):
    """where, a number, or the address an image's symbols give the name where."""
    return symbols[where] if isinstance(where, str) else where


class Memory:
    """count words at address, a number or the name of a symbol each image places itself."""

    def __init__(self, address, count):
        self.address, self.count = address, count

    def read(self, run, symbols):
        return run.words(placed(self.address, symbols), self.count)

    def holds(self, symbols):
        """The addresses of the words this place takes."""
        return set(range(placed(self.address, symbols), placed(self.address, symbols) + 4 * self.count, 4))


class Front:
    """count floats from FRn of the bank FPSCR.FR names."""

    def __init__(self, n, count=1):
        self.n, self.count = n, count

    def read(self, run, symbols):
        return run.front[self.n:self.n + self.count]

    def holds(self, symbols):
        return set()


class Register(Front):
    """Rn."""

    def read(self, run, symbols):
        return run.r[self.n:self.n + self.count]


class Matrix(Front):
    """XMTRX, the bank FPSCR.FR doesn't name."""

    def __init__(self):
        super().__init__(0, 16)

    def read(self, run, symbols):
        return run.xmtrx[:]


XMTRX = Matrix()


def beside(bodies, function, floats, arguments=(), given=(), xmtrx=None, front=None, outputs=(), flips=False,
           said=None, machine=sh4.Machine):
    """Run function's shipped body and make dc's on the same state, and list what differs that a caller may read.
    bodies is both()'s. R4 on take arguments, and memory takes given, (address, words) pairs, each argument and
    address a number or a symbol's name, which each image places itself. XMTRX takes xmtrx, and the front bank front,
    {n: FRn}, where given. floats gives the rest at random, as bits: R0 to R14, FPUL, MACH, MACL and the banks' other
    floats. R15 is STACK, PR the run's return, and FPSCR the game's. Each run is a machine, sh4.Machine or a class
    that follows it.

    outputs holds what the function computes, each (name, place, tolerance): a Memory, a Front, a Register or XMTRX,
    and a tolerance that compares the two runs' words there, or None where they may differ. The rest compares
    exactly: R8 to R15, FR12 to FR15 of the bank FPSCR.FR names, FPSCR but FR, XMTRX unless an output names it, and
    each byte either run stored outside its stack's FRAME bytes and the outputs. FPSCR.FR compares alike, or flipped
    where flips is set, as an entry that runs an odd count of FRCHGs leaves it. Returns the differences, as text each
    led by said, and each run's Machine by name."""
    said = said or function
    registers, system = [floats.any() for _ in range(15)], [floats.any() for _ in range(3)]
    banks = [[floats.any() for _ in range(16)], list(xmtrx) if xmtrx else [floats.any() for _ in range(16)]]
    for n, word in (front or {}).items():
        banks[0][n] = word
    runs, found = {}, []
    for name, (image, symbols) in bodies.items():
        run = runs[name] = machine(image)
        run.r = [*registers, STACK]
        run.banks = [banks[0][:], banks[1][:]]
        run.fpul, run.mach, run.macl = system
        for where, words in given:
            run.put(placed(where, symbols), words)
        run.written.clear()
        try:
            run.call(symbols[function], *(placed(argument, symbols) for argument in arguments))
        except sh4.Unmodeled as error:
            found.append(f'{said}: the {name} run: {error}')
    if found:
        return found, runs
    (shipped, ours), (port, theirs) = ((runs[name], bodies[name][1]) for name in ('shipped', 'port'))
    named = set()
    for name, place, tolerance in outputs:
        named |= place.holds(ours) | place.holds(theirs)
        if tolerance:
            a, b = place.read(shipped, ours), place.read(port, theirs)
            found += [f'{said}: {name} {i}: shipped {a[i]:#010x}, port {b[i]:#010x}' for i in tolerance.differs(a, b)]
    kept = {'R8 to R15': lambda run: run.r[8:], 'FR12 to FR15': lambda run: run.front[12:],
            'FPSCR but FR': lambda run: [run.fpscr & ~sh4.FR]}
    if not any(place is XMTRX for _, place, _ in outputs):
        kept['XMTRX'] = lambda run: run.xmtrx
    for name, read in kept.items():
        if read(shipped) != read(port):
            found.append(f'{said}: {name}: shipped {[hex(w) for w in read(shipped)]}, port '
                         f'{[hex(w) for w in read(port)]}')
    if (port.fr != shipped.fr) != flips:
        found.append(f'{said}: FPSCR.FR: shipped {shipped.fr}, port {port.fr}')
    stored = [{at for at in run.written if not STACK - FRAME <= at < STACK and at & -4 not in named}
              for run in (shipped, port)]
    if stored[0] != stored[1]:
        alone = [[hex(at) for at in sorted(first - second)][:8] for first, second in (stored, stored[::-1])]
        found.append(f'{said}: stores the shipped body alone makes at {alone[0]}, the port alone at {alone[1]}')
    found += [f'{said}: the byte at {at:#x}: shipped {shipped.memory[at]:#04x}, port {port.memory[at]:#04x}'
              for at in sorted(stored[0] & stored[1]) if shipped.memory[at] != port.memory[at]]
    return found, runs


class Beside(unittest.TestCase):
    """beside() reports each thing a run can leave otherwise: an output past its tolerance, a stray store, a register
    or a float a callee keeps, FPSCR and XMTRX, and an instruction sh4.py doesn't read."""

    def differences(self, port, tolerance=EXACT, flips=False):
        shipped = ['fmov.s fr4,@r4', 'rts', 'nop']
        bodies = {name: (machine(lines).image, {'f': 0}) for name, lines in (('shipped', shipped), ('port', port))}
        found, _ = beside(bodies, 'f', Floats(9), (MATRICES,), [(MATRICES, [0, 0])], front={4: 0x3F800000,
                          5: 0x34000000}, outputs=[('f', Memory(MATRICES, 1), tolerance)], flips=flips)
        return found

    def test_reports_what_differs(self):
        near = Within(relative=2 ** -20)
        self.assertEqual(self.differences(['fmov.s fr4,@r4', 'rts', 'nop']), [])
        self.assertEqual(self.differences(['fadd fr5,fr4', 'fmov.s fr4,@r4', 'rts', 'nop'], near), [])
        for port, said in ((['fadd fr5,fr4', 'fmov.s fr4,@r4', 'rts', 'nop'], 'f: f 0: shipped 0x3f800000, port '
                            '0x3f800001'),
                           (['fmov.s fr4,@r4', 'mov.l r4,@(4,r4)', 'rts', 'nop'], r"the port alone at \['0x8cf00004'"),
                           (['fmov.s fr4,@r4', 'add #1,r8', 'rts', 'nop'], 'R8 to R15'),
                           (['fmov.s fr4,@r4', 'fmov fr4,fr12', 'rts', 'nop'], 'FR12 to FR15'),
                           (['fmov.s fr4,@r4', 'fschg', 'rts', 'nop'], 'FPSCR but FR'),
                           (['fmov.s fr4,@r4', 'frchg', 'rts', 'nop'], 'FPSCR.FR: shipped 0, port 1'),
                           (['fmov.s fr4,@r4', 'fschg', 'fmov fr4,fr1', 'fschg', 'rts', 'nop'], 'XMTRX'),
                           (['fmov.s fr4,@r4', 'ldc r4,sr', 'rts', 'nop'], 'the port run: 0x2: ldc r4,sr')):
            with self.subTest(port=port):
                self.assertRegex('\n'.join(self.differences(port)), said)
        self.assertNotRegex('\n'.join(self.differences(['fmov.s fr4,@r4', 'frchg', 'rts', 'nop'], flips=True)),
                            'FPSCR.FR')

    def test_compares_by_each_tolerance(self):
        # in a row whose largest float is 1, 2^-21 off lies within 2^-20 and 2^-19 off doesn't; NaNs agree, unless
        # bit for bit, and an infinity and the largest float don't; pi and -pi lie 2 pi apart; Angles one unit
        # apart around the turn agree, where two apart don't; and integers one apart agree
        row = [bits(1.0), bits(0.25), bits(-0.5), bits(0.0)]
        near = Within(relative=2 ** -20, group=4)
        self.assertEqual(near.differs(row, [row[0], bits(0.25 + 2 ** -21), bits(-0.5 - 2 ** -19), row[3]]), [2])
        self.assertEqual(near.differs([sh4.NAN, sh4.INFINITY], [0x7FC00000, sh4.LARGEST]), [1])
        self.assertEqual(EXACT.differs([sh4.NAN], [0x7FC00000]), [0])
        radians = Within(absolute=1e-6, period=2 * math.pi)
        self.assertEqual(radians.differs([bits(math.pi), bits(1.0)], [bits(-math.pi), bits(-1.0)]), [1])
        self.assertEqual(Angles(1).differs([0xFFFF, 0x8000, 0x10], [0, 0x7FFE, 0x11]), [1])
        # as integers, -0x8000 and 0x8000 lie a turn apart, and 0x7FFFFFFF and 0x80000000 the whole range
        self.assertEqual(Integers(1).differs([0xFFFF8000, 0x7FFFFFFF, 5, 0xFFFFFFFF], [0x8000, 0x80000000, 6, 0]),
                         [0, 1])

    def test_reads_registers_and_floats_as_outputs(self):
        bodies = {name: (machine(lines).image, {'f': 0}) for name, lines in
                  (('shipped', ['mov #1,r0', 'fldi1 fr0', 'rts', 'nop']), ('port', ['mov #2,r0', 'rts', 'fldi0 fr0']))}
        found, runs = beside(bodies, 'f', Floats(11), outputs=[('R0', Register(0), EXACT), ('FR0', Front(0), EXACT)])
        self.assertEqual(found, ['f: R0 0: shipped 0x00000001, port 0x00000002',
                                 'f: FR0 0: shipped 0x3f800000, port 0x00000000'])
        self.assertEqual((runs['shipped'].r[0], runs['port'].front[0]), (1, 0))

class Multiply(unittest.TestCase):
    """make dc's njMultiMatrix leaves what the shipped body does, bit for bit: the product in memory or in XMTRX, and
    every register a callee keeps. The port's ends on SH4ZAM's FRCHG, so it flips FPSCR.FR, as ninja_zam.h says."""

    @classmethod
    def setUpClass(cls):
        cls.bodies = both()

    def differences(self, null, count=256):
        """What differs in count runs of njMultiMatrix of each kind, md null or not: md on 8 or 4 past it, and ms on
        8 or 4 past it apart from md, the same as md, or overlapping it by 48 bytes from above or below."""
        found = []
        floats = Floats(5 if null else 4)
        for kind in KINDS:
            for case in range(count):
                md = MATRICES + 4 * (case & 1)
                layout = case >> 1 & 3
                if layout < 2:
                    ms = MATRICES + 0x100 + 4 * layout
                    given = [(md, floats.matrix(kind)), (ms, floats.matrix(kind))]
                elif layout == 2:
                    ms = md
                    given = [(md, floats.matrix(kind))]
                else:
                    ms = md + 16 if case & 8 else md - 16
                    given = [(min(md, ms), floats.matrix(kind) + floats.matrix(kind)[:4])]
                said = f'{kind} {case}, md {"null" if null else hex(md)}, ms {ms:#x}'
                outputs = [('XMTRX', XMTRX, EXACT)] if null else [('md', Memory(md, 16), EXACT)]
                left, runs = beside(self.bodies, 'njMultiMatrix', floats, (0 if null else md, ms), given,
                                    floats.matrix(kind), outputs=outputs, flips=True, said=said)
                found += left
                stored = sorted({at & -4 for at in runs['shipped'].written if not STACK - FRAME <= at < STACK})
                if stored != ([] if null else list(range(md, md + 64, 4))):
                    found.append(f'{said}: the shipped body stores {stored}')
        return found

    def test_gives_the_shipped_bits_for_a_matrix_in_memory(self):
        self.assertEqual(self.differences(null=False)[:5], [])

    def test_gives_the_shipped_bits_in_xmtrx(self):
        self.assertEqual(self.differences(null=True)[:5], [])


class Copy(unittest.TestCase):
    """make dc's njSetMatrix and njUnitMatrix leave what the shipped bodies do, bit for bit: the matrix in memory or
    in XMTRX, the source as it was, and every register a callee keeps, with FPSCR.SZ and FR as they were."""

    @classmethod
    def setUpClass(cls):
        cls.bodies = both()

    def differences(self, function, cases, count=64):
        """What differs in count runs of each kind of each of cases(case, floats, kind), each (arguments, given,
        outputs, said), as beside() takes them."""
        found = []
        floats = Floats(6)
        for kind in KINDS:
            for case in range(count):
                for arguments, given, outputs, said in cases(case, floats, kind):
                    found += beside(self.bodies, function, floats, arguments, given, floats.matrix(kind),
                                    outputs=outputs, said=f'{function} {kind} {case} {said}')[0]
        return found

    def test_set_gives_the_shipped_matrix_in_memory_and_in_xmtrx(self):
        def cases(case, floats, kind):
            md, ms = MATRICES + 4 * (case & 1), MATRICES + 0x100 + 4 * (case >> 1 & 1)
            given = [(md, floats.matrix(kind)), (ms, floats.matrix(kind))]
            yield (md, ms), given, [('md', Memory(md, 16), EXACT)], f'md {md:#x}, ms {ms:#x}'
            yield (md, md), given, [('md', Memory(md, 16), EXACT)], f'md and ms {md:#x}'
            yield (0, ms), given, [('XMTRX', XMTRX, EXACT)], f'md null, ms {ms:#x}'
        self.assertEqual(self.differences('njSetMatrix', cases)[:5], [])

    def test_unit_gives_the_shipped_matrix_in_memory_and_in_xmtrx(self):
        # the port's null m sets XMTRX to the unit itself, so _unit_matrix_ holds the unit there, as the game keeps it
        unit = [0x3F800000 if i % 5 == 0 else 0 for i in range(16)]

        def cases(case, floats, kind):
            m = MATRICES + 4 * (case & 1)
            for words, which in ((floats.matrix(kind), 'any'), (unit, 'the unit')):
                given = [(m, floats.matrix(kind)), ('_unit_matrix_', words)]
                yield (m,), given, [('m', Memory(m, 16), EXACT)], f'm {m:#x}, _unit_matrix_ {which}'
            yield (0,), [('_unit_matrix_', unit)], [('XMTRX', XMTRX, EXACT)], 'm null'
        self.assertEqual(self.differences('njUnitMatrix', cases)[:5], [])


class Rotate(unittest.TestCase):
    """make dc's njRotateX, njRotateY and njRotateZ turn XMTRX, or a matrix in memory, as the shipped bodies do, each
    float within 2^-20 of the largest of its row's, and keep XMTRX where they turn a matrix in memory."""

    @classmethod
    def setUpClass(cls):
        cls.bodies = both()

    def differences(self, function, null, count=48):
        found = []
        floats = Floats(10 + 2 * 'XYZ'.index(function[-1]) + null)
        near = Within(relative=2 ** -20, group=4)
        for kind in KINDS:
            for case in range(count):
                angle, m = floats.angle(), 0 if null else MATRICES + 4 * (case & 1)
                given = [] if null else [(m, floats.matrix(kind))]
                outputs = [('XMTRX', XMTRX, near)] if null else [('m', Memory(m, 16), near)]
                found += beside(self.bodies, function, floats, (m, angle), given, floats.matrix(kind),
                                outputs=outputs, said=f'{function} {kind} {case}, m {m:#x}, angle {angle:#x}')[0]
        return found

    def test_turns_xmtrx(self):
        for function in ('njRotateX', 'njRotateY', 'njRotateZ'):
            with self.subTest(function=function):
                self.assertEqual(self.differences(function, null=True)[:5], [])

    def test_turns_a_matrix_in_memory_and_keeps_xmtrx(self):
        for function in ('njRotateX', 'njRotateY', 'njRotateZ'):
            with self.subTest(function=function):
                self.assertEqual(self.differences(function, null=False)[:5], [])

    def test_tells_another_axis_the_other_way_and_a_unit_off(self):
        # the tolerance holds a turn to its axis, its sign and its angle: the shipped njRotateX beside the port's
        # njRotateY, or beside the port's own at -angle or angle + 1, differs. An Angle a symbol names lets each
        # image take its own
        near = Within(relative=2 ** -20, group=4)
        floats = Floats(16)
        (shipped, ours), (port, theirs) = self.bodies['shipped'], self.bodies['port']
        for function, angle in (('njRotateY', 0x1234), ('njRotateX', -0x1234), ('njRotateX', 0x1235)):
            bodies = {'shipped': (shipped, {'f': ours['njRotateX'], 'angle': 0x1234}),
                      'port': (port, {'f': theirs[function], 'angle': angle})}
            with self.subTest(function=function, angle=angle):
                self.assertNotEqual(beside(bodies, 'f', floats, (0, 'angle'), xmtrx=floats.matrix('game'),
                                           outputs=[('XMTRX', XMTRX, near)])[0], [])


class Turns(unittest.TestCase):
    """make dc's njRotateXYZ and njRotateZXY turn XMTRX by SH4ZAM's single-axis or fused turns, where m is null, as the
    shipped bodies turn it by three turns in their order: each float within 2^-18 of the largest of its row's, on
    matrices of the game's kind. Where two or three angles aren't 0, the fused turn ends on an FRCHG, so FPSCR.FR comes
    back flipped; a single nonzero angle restores FPSCR.FR, and where all three are 0, neither body turns. A matrix in
    memory takes the port's njRotateX, njRotateY and njRotateZ in the shipped order, on matrices of each kind, and XMTRX
    stays as it was."""

    # each float may lie this far off, relative to the largest of its row's
    NEAR = Within(relative=2 ** -18, group=4)

    @classmethod
    def setUpClass(cls):
        cls.bodies = both()

    def differences(self, function, null, kinds, count):
        found = []
        floats = Floats(30 + 2 * ('njRotateXYZ', 'njRotateZXY').index(function) + null)
        for kind in kinds:
            for case in range(count):
                angles = (0, 0, 0) if case == 0 else tuple(floats.angle() for _ in range(3))
                if case % 8 == 1:
                    angles = tuple(angle if floats.random.random() < 0.5 else 0 for angle in angles)
                m = 0 if null else MATRICES + 4 * (case & 1)
                given = [] if null else [(m, floats.matrix(kind))]
                outputs = [('XMTRX', XMTRX, self.NEAR)] if null else [('m', Memory(m, 16), self.NEAR)]
                flips = null and sum(bool(angle & sh4.WORD) for angle in angles) >= 2
                found += beside(self.bodies, function, floats, (m, *angles), given, floats.matrix(kind),
                                outputs=outputs, flips=flips,
                                said=f'{function} {kind} {case}, m {m:#x}, angles {[hex(a) for a in angles]}')[0]
        return found

    def test_turns_xmtrx_by_all_three_at_once(self):
        for function in ('njRotateXYZ', 'njRotateZXY'):
            with self.subTest(function=function):
                self.assertEqual(self.differences(function, True, ('game',), 1024)[:5], [])

    def test_turns_a_matrix_in_memory_by_three_and_keeps_xmtrx(self):
        for function in ('njRotateXYZ', 'njRotateZXY'):
            with self.subTest(function=function):
                self.assertEqual(self.differences(function, False, KINDS, 32)[:5], [])

    def test_tells_the_other_order(self):
        # the tolerance holds the fused turn to its order: the shipped njRotateXYZ beside the port's njRotateZXY,
        # on the same angles, differs
        floats = Floats(36)
        (shipped, ours), (port, theirs) = self.bodies['shipped'], self.bodies['port']
        bodies = {'shipped': (shipped, {'f': ours['njRotateXYZ']}), 'port': (port, {'f': theirs['njRotateZXY']})}
        self.assertNotEqual(beside(bodies, 'f', floats, (0, 0x1234, 0x2345, 0x3456), xmtrx=floats.matrix('game'),
                                   outputs=[('XMTRX', XMTRX, self.NEAR)], flips=True)[0], [])


class Axis(unittest.TestCase):
    """make dc's njRotate turns XMTRX, or a matrix in memory, by SH4ZAM's turn about an axis, where the shipped body
    makes five turns: each float within 2^-17 of the largest of its row's, on matrices of the game's kind, about unit
    axes, each of x, y and z either way, and a zero axis, about which both turn about z. A matrix in memory leaves
    XMTRX as it was. Wherever the axis isn't zero, the port's turn ends on an FRCHG, so FPSCR.FR comes back flipped."""

    NEAR = Within(relative=2 ** -17, group=4)
    # where a run puts the axis
    AXIS = MATRICES + 0x200
    # the axes each run tries first: x, y and z either way, and the zero axis
    PLAIN = ((1.0, 0.0, 0.0), (-1.0, 0.0, 0.0), (0.0, 1.0, 0.0), (0.0, -1.0, 0.0), (0.0, 0.0, 1.0), (0.0, 0.0, -1.0),
             (0.0, 0.0, 0.0), (-0.0, 0.0, -0.0))

    @classmethod
    def setUpClass(cls):
        cls.bodies = both()

    def axis(self, floats, case):
        """One of PLAIN, or a unit axis in any direction, as floats."""
        if case < len(self.PLAIN):
            return self.PLAIN[case]
        while True:
            found = [floats.random.gauss(0.0, 1.0) for _ in range(3)]
            length = math.sqrt(sum(v * v for v in found))
            if length > 1e-3:
                return tuple(value(bits(v / length)) for v in found)

    def differences(self, null, count):
        found = []
        floats = Floats(40 + null)
        for case in range(count):
            axis, angle = self.axis(floats, case), floats.angle()
            m = 0 if null else MATRICES + 4 * (case & 1)
            given = [(self.AXIS, [bits(v) for v in axis])] + ([] if null else [(m, floats.matrix('game'))])
            outputs = [('XMTRX', XMTRX, self.NEAR)] if null else [('m', Memory(m, 16), self.NEAR)]
            found += beside(self.bodies, 'njRotate', floats, (m, self.AXIS, angle), given, floats.matrix('game'),
                            outputs=outputs, flips=any(axis),
                            said=f'njRotate {case}, m {m:#x}, axis {axis}, angle {angle:#x}')[0]
        return found

    def test_turns_xmtrx_about_an_axis(self):
        self.assertEqual(self.differences(True, 1024)[:5], [])

    def test_turns_a_matrix_in_memory_about_an_axis_and_keeps_xmtrx(self):
        self.assertEqual(self.differences(False, 1024)[:5], [])

    def test_tells_the_other_way_round(self):
        # the tolerance holds the turn to its axis's sign: the shipped body about x beside the port's about -x differs
        floats = Floats(42)
        (shipped, ours), (port, theirs) = self.bodies['shipped'], self.bodies['port']
        bodies = {'shipped': (shipped, {'f': ours['njRotate'], 'axis': MATRICES + 0x200}),
                  'port': (port, {'f': theirs['njRotate'], 'axis': MATRICES + 0x210})}
        given = [(MATRICES + 0x200, [bits(1.0), 0, 0]), (MATRICES + 0x210, [bits(-1.0), 0, 0])]
        self.assertNotEqual(beside(bodies, 'f', floats, (0, 'axis', 0x1234), given, floats.matrix('game'),
                                   outputs=[('XMTRX', XMTRX, self.NEAR)], flips=True)[0], [])

def affine(floats, scales=None):
    """Sixteen floats of an affine matrix in Ninja's rows: a turn by three random angles, each of its first three rows
    scaled, by a size from 0.01 to 100 with a spread of 2 between the rows, or by scales where given, and a move to
    within 10,000, with (0, 0, 0, 1) in its last column."""
    angles = [floats.random.uniform(-math.pi, math.pi) for _ in range(3)]
    turn = [[1.0, 0.0, 0.0], [0.0, 1.0, 0.0], [0.0, 0.0, 1.0]]
    for axis, angle in enumerate(angles):
        c, s = math.cos(angle), math.sin(angle)
        a, b = (axis + 1) % 3, (axis + 2) % 3
        for row in turn:
            row[a], row[b] = c * row[a] - s * row[b], s * row[a] + c * row[b]
    if scales is None:
        size = 10 ** floats.random.uniform(-2, 2)
        scales = [size * floats.random.uniform(0.5, 2.0) * floats.random.choice((1, -1)) for _ in range(3)]
    found = []
    for row in range(3):
        found += [turn[row][0] * scales[row], turn[row][1] * scales[row], turn[row][2] * scales[row], 0.0]
    found += [floats.random.uniform(-10000.0, 10000.0) for _ in range(3)] + [1.0]
    return [bits(v) for v in found]


def product(a, b):
    """a * b, two matrices of sixteen floats as bits in Ninja's rows, in doubles."""
    a, b = [value(w) for w in a], [value(w) for w in b]
    return [sum(a[4 * i + k] * b[4 * k + j] for k in range(4)) for i in range(4) for j in range(4)]


class Invert(unittest.TestCase):
    """make dc's njInvertMatrix inverts by SH4ZAM's shz_mat4x4_inverse_block_triangular, in memory where m is given
    and in XMTRX where m is null, where the shipped body divides the adjugate by njDetMatrix's determinant. On affine
    matrices of the game's kind, mirrored or not, at addresses on 8 or 4 past it, each float lies within 2^-18 of the
    largest of its row's in the shipped inverse, and m times the port's inverse lies within 2^-14 of the unit matrix,
    relative to each row's size. A matrix with a row of zeros, as a scale of 0 on an axis gives, or with no float at
    all, has no inverse: both fill it with 3.4e38 and return FALSE. A matrix in memory leaves XMTRX as it was, and
    both return TRUE for an inverse. The port takes the determinant's reciprocal by FSRRA of its square, so it takes
    one below 2^-63 in size for none, and gives one past 2^64 a reciprocal too large."""

    NEAR = Within(relative=2 ** -18, group=4)
    FILL = [bits(3.4e38)] * 16

    @classmethod
    def setUpClass(cls):
        cls.bodies = both()

    def run_both(self, words, null, case, floats, tolerance):
        m = 0 if null else MATRICES + 4 * (case & 1)
        given = [] if null else [(m, words)]
        xmtrx = words if null else floats.matrix('game')
        place = XMTRX if null else Memory(m, 16)
        return beside(self.bodies, 'njInvertMatrix', floats, (m,), given, xmtrx,
                      outputs=[('the inverse', place, tolerance), ('the result', Register(0), EXACT)],
                      said=f'njInvertMatrix {case}, m {m:#x}'), place

    def differences(self, null, count):
        found = []
        floats = Floats(50 + null)
        for case in range(count):
            words = affine(floats)
            (left, runs), place = self.run_both(words, null, case, floats, self.NEAR)
            found += left
            inverse = place.read(runs['port'], self.bodies['port'][1])
            near = product(words, inverse)
            for row in range(4):
                size = max(abs(value(w)) for w in words[4 * row:4 * row + 4])
                unit = [1.0 if row == col else 0.0 for col in range(4)]
                if max(abs(a - b) for a, b in zip(near[4 * row:4 * row + 4], unit)) > 2 ** -14 * max(size, 1.0):
                    found.append(f'njInvertMatrix {case}: m times the port inverse, row {row}: {near[4 * row:]}')
            if runs['port'].r[0] != 1:
                found.append(f'njInvertMatrix {case}: returns {runs["port"].r[0]}')
        return found

    def test_inverts_a_matrix_in_memory_and_keeps_xmtrx(self):
        self.assertEqual(self.differences(False, 1024)[:5], [])

    def test_inverts_xmtrx(self):
        self.assertEqual(self.differences(True, 1024)[:5], [])

    def test_fills_a_matrix_with_no_inverse_and_returns_false(self):
        floats = Floats(52)
        for case in range(48):
            null = bool(case & 2)
            scales = [floats.random.uniform(0.5, 2.0) for _ in range(3)]
            scales[case % 3] = 0.0
            words = affine(floats, scales) if case < 45 else [0] * 16
            (left, runs), place = self.run_both(words, null, case, floats, EXACT)
            with self.subTest(case=case, null=null):
                self.assertEqual(left, [])
                self.assertEqual((place.read(runs['port'], self.bodies['port'][1]), runs['port'].r[0]),
                                 (self.FILL, 0))

    def test_inverts_a_determinant_from_2_63_to_2_64_in_size(self):
        # scales giving determinants of 2^-63, 2^63 and 2^64, which the port inverts: 2^64's square stops at the
        # largest float under the game's rounding toward zero, whose reciprocal by FSRRA is 2^-64. One of 2^-66 has a
        # square that flushes to 0, so the port fills the matrix. Past 2^64 the reciprocal stays 2^-64, too large, so
        # the port returns TRUE and scales 1.5 times the inverse's for 1.5 * 2^64, and 4 times for 2^66
        floats = Floats(53)
        for case, (scales, result, factor) in enumerate((
                ((2.0 ** -21,) * 3, 1, 1.0), ((2.0 ** 21,) * 3, 1, 1.0), ((2.0 ** 22, 2.0 ** 21, 2.0 ** 21), 1, 1.0),
                ((2.0 ** -22,) * 3, 0, None), ((2.0 ** 22, 2.0 ** 21, 1.5 * 2 ** 21), 1, 1.5),
                ((2.0 ** 22,) * 3, 1, 4.0))):
            words = [bits(scales[i // 5] if i in (0, 5, 10) else 1.0 if i == 15 else 0.0) for i in range(16)]
            (_, runs), place = self.run_both(words, False, case, floats, None)
            inverse = place.read(runs['port'], self.bodies['port'][1])
            with self.subTest(scales=scales):
                self.assertEqual(runs['port'].r[0], result)
                if factor is None:
                    self.assertEqual(inverse, self.FILL)
                    continue
                for i, near in ((0, factor / scales[0]), (5, factor / scales[1]), (10, factor / scales[2]), (15, 1.0)):
                    self.assertTrue(math.isclose(value(inverse[i]), near, rel_tol=2 ** -18), (i, value(inverse[i])))


class Push(unittest.TestCase):
    """make dc's njPushMatrix stores XMTRX in the top's slot by SH4ZAM's store of a matrix on 32, whose MOVCA.Ls claim
    the slot's two cache lines without reading them, and moves the top a slot on, as the shipped body does by pairs:
    with m null it stores XMTRX in the new top's slot too, and with m given XMTRX takes m. On a full stack both push
    nothing and return FALSE. sh4.py takes a claimed line's other bytes for poison, so a slot off 32 would leave
    poison past it. On slots from a base on 32, the stack's words, its size, its top, XMTRX and the result compare
    exactly."""

    # the stack's base, on 32, its room in slots, and where m lies, on 8, as the shipped body's pair loads need
    BASE = MATRICES + 0x400
    ROOM = 6
    GIVEN = MATRICES + 0x200

    @classmethod
    def setUpClass(cls):
        cls.bodies = both()

    def differences(self, base, count=96):
        found = []
        floats = Floats(60)
        for case in range(count):
            size = 1 + case % self.ROOM
            null = bool(case & 8)
            m = 0 if null else self.GIVEN
            given = [('_stack_size_', [size]), ('_max_stack_size_', [self.ROOM]),
                     ('_nj_current_matrix_ptr_', [base + 64 * (size - 1)]),
                     (base, [floats.any() for _ in range(16 * self.ROOM)])]
            given += [] if null else [(m, floats.matrix('any'))]
            outputs = [('the stack', Memory(base, 16 * self.ROOM), EXACT), ('XMTRX', XMTRX, EXACT),
                       ('the result', Register(0), EXACT), ('the size', Memory('_stack_size_', 1), EXACT),
                       ('the top', Memory('_nj_current_matrix_ptr_', 1), EXACT)]
            found += beside(self.bodies, 'njPushMatrix', floats, (m,), given, floats.matrix('any'), outputs=outputs,
                            said=f'njPushMatrix {case}, size {size}, m {m:#x}')[0]
        return found

    def test_pushes_as_the_shipped_body_does_on_a_stack_on_32(self):
        self.assertEqual(self.differences(self.BASE)[:5], [])

    def test_leaves_poison_past_a_slot_off_32(self):
        # a base 8 past 32 puts each slot across three lines, whose claimed bytes outside the slot hold poison
        self.assertRegex('\n'.join(self.differences(self.BASE + 8, 16)), 'the stack|alone at')


class Pop(unittest.TestCase):
    """make dc's njPopMatrix moves the top down n slots and loads XMTRX from the slot it reaches, as the shipped body
    does, for an n below the stack's depth, 0 among them, which loads the top's slot again; for an n of the depth both
    pop nothing and return FALSE. The shipped body pops a greater n too, wherever the depth less n, taken unsigned, is 1
    or more, which takes the top below the stack's base, where the next push stores. The port pops nothing there and
    returns FALSE, its stack, size, top and XMTRX as they were."""

    BASE = MATRICES + 0x400
    ROOM = 6

    @classmethod
    def setUpClass(cls):
        cls.bodies = both()

    def given(self, floats, size):
        """A stack of ROOM slots of any floats, size of them in use."""
        return [('_stack_size_', [size]), ('_max_stack_size_', [self.ROOM]),
                ('_nj_current_matrix_ptr_', [self.BASE + 64 * (size - 1)]),
                (self.BASE, [floats.any() for _ in range(16 * self.ROOM)])]

    def test_pops_as_the_shipped_body_does_up_to_the_depth(self):
        found, floats = [], Floats(63)
        outputs = [('XMTRX', XMTRX, EXACT), ('the result', Register(0), EXACT),
                   ('the size', Memory('_stack_size_', 1), EXACT),
                   ('the top', Memory('_nj_current_matrix_ptr_', 1), EXACT)]
        for size in range(1, self.ROOM + 1):
            for n in range(size + 1):
                found += beside(self.bodies, 'njPopMatrix', floats, (n,), self.given(floats, size), outputs=outputs,
                                said=f'njPopMatrix({n}), size {size}')[0]
        self.assertEqual(found[:5], [])

    def test_pops_nothing_past_the_depth(self):
        floats = Floats(64)
        image, symbols = self.bodies['port']
        found = []
        for size in (1, 4):
            for n in (size + 1, size + 2, 0xFFFFFFFF):
                run = sh4.Machine(image)
                run.r[15] = STACK
                given = self.given(floats, size)
                for where, words in given:
                    run.put(placed(where, symbols), words)
                xmtrx = [floats.any() for _ in range(16)]
                run.banks[1 - run.fr] = xmtrx[:]
                run.written.clear()
                try:
                    result = run.call(symbols['njPopMatrix'], n)
                except sh4.Unmodeled as stopped:
                    # a pop below the base loads from memory the run gave no word
                    found.append(f'njPopMatrix({n:#x}), size {size}: {stopped}')
                    continue
                left = (result, run.words(symbols['_stack_size_'], 1), run.words(symbols['_nj_current_matrix_ptr_'], 1),
                        run.xmtrx, sorted(at for at in run.written if not STACK - FRAME <= at < STACK))
                kept = (0, given[0][1], given[2][1], xmtrx, [])
                if left != kept:
                    found.append(f'njPopMatrix({n:#x}), size {size}: leaves {left}')
        self.assertEqual(found, [])

class Arctangent(unittest.TestCase):
    """make dc's atan2f, atan2, asinf and acosf return SH4ZAM's arctangents, and its angle_arc_tan2 rounds atan2f's
    angle, where the disc runs SHC's runtime and math.src's table. Each lies near the disc's result in every direction
    and at magnitudes from 2^-120 to 2^120, keeps what a callee keeps, and stores nothing. Where the disc's result is
    a NaN for arguments that hold none, the port's is a number, and errno, which the disc's sets there, stays as it
    was."""

    # the radians and units each may lie off the disc's: SH4ZAM's documented error and the runtime's, and a unit's
    # rounding either way
    ARCTANGENT = Within(absolute=2e-6)
    ARCSINE = Within(absolute=1e-5)
    UNITS = Integers(1)
    # magnitudes of (x, y): below 2^-58, the least SH4ZAM's arctangent takes as it is, the game's, and 2^58 or more
    MAGNITUDES = (2.0 ** -120, 1e-19, 1e-3, 1.0, 300.0, 1e5, 1e18, 2.0 ** 120)
    ERRNO = Memory('_errno', 1)

    @classmethod
    def setUpClass(cls):
        cls.bodies = both()

    def directions(self, function, output, tolerance, magnitudes, count, seed):
        """What differs where function takes (y, x) at count angles about the turn at each of magnitudes."""
        found = []
        floats, turns = Floats(seed), random.Random(seed)
        for magnitude in magnitudes:
            for turn in range(count):
                angle = 2 * math.pi * (turn + turns.random()) / count - math.pi
                y, x = magnitude * math.sin(angle), magnitude * math.cos(angle)
                found += beside(self.bodies, function, floats, front={4: bits(y), 5: bits(x)},
                                outputs=[('the angle', output, tolerance)], said=f'{function}({y!r}, {x!r})')[0]
        return found

    def given(self, function, *arguments, output=Front(0)):
        """The shipped body's and the port's results for arguments, floats in FR4 on, and whether each stored to
        errno, which only the shipped body may; or what else differs."""
        floats = Floats(24)
        found, runs = beside(self.bodies, function, floats, front=dict(enumerate(map(bits, arguments), 4)),
                             outputs=[('the result', output, None), ('errno', self.ERRNO, None)],
                             said=f'{function}{arguments}')
        self.assertEqual(found, [])
        stored = [any(at in run.written for at in self.ERRNO.holds(self.bodies[name][1]))
                  for name, run in runs.items()]
        return [output.read(runs[name], self.bodies[name][1])[0] for name in ('shipped', 'port')], stored

    def test_atan2f_and_atan2_lie_within_2e_6_radians_in_every_direction(self):
        for function in ('atan2f', 'atan2'):
            with self.subTest(function=function):
                self.assertEqual(self.directions(function, Front(0), self.ARCTANGENT, self.MAGNITUDES, 64, 20)[:5],
                                 [])

    def test_atan2f_takes_the_sign_of_y_on_the_axes_and_gives_0_at_the_origin(self):
        # a y of -0 counts as negative, as the runtime's does: -pi for (-0, -1)
        for magnitude in (1e-30, 1.0, 1e30):
            for y, x in ((0.0, -1.0), (-0.0, -1.0), (0.0, 1.0), (-0.0, 1.0), (1.0, 0.0), (1.0, -0.0), (-1.0, 0.0),
                         (-1.0, -0.0)):
                y, x = y * magnitude, x * magnitude
                with self.subTest(y=y, x=x):
                    (shipped, port), stored = self.given('atan2f', y, x)
                    self.assertEqual(self.ARCTANGENT.differs([shipped], [port]), [])
                    self.assertEqual(shipped & sh4.SIGN, port & sh4.SIGN)
                    self.assertEqual(stored, [False, False])
        # the shipped body divides 0 by 0 and sets errno to EDOM, 1101; the port gives a 0 of y's sign
        for y, x in ((0.0, 0.0), (-0.0, 0.0), (0.0, -0.0), (-0.0, -0.0)):
            with self.subTest(y=y, x=x):
                (shipped, port), stored = self.given('atan2f', y, x)
                self.assertTrue(sh4.nan(shipped))
                self.assertEqual(port, bits(y))
                self.assertEqual(stored, [True, False])

    def test_atan2f_gives_an_axis_s_angle_for_an_infinity_and_a_diagonal_s_for_two(self):
        # the shipped body gives the axis's angle for an infinity, and the port must too. a sum of two finite floats
        # near the largest stays finite under the game's rounding toward zero, and scales as any large one
        inf = math.inf
        for function in ('atan2f', 'atan2'):
            for y, x in ((1.0, inf), (-1e30, inf), (0.0, -inf), (-0.0, -inf), (1.0, -inf), (-0.0, inf), (inf, -0.0),
                         (-inf, 1e30), (3e38, 3e38), (-3e38, -3e38), (3e38, -1e38)):
                with self.subTest(function=function, y=y, x=x):
                    (shipped, port), stored = self.given(function, y, x)
                    self.assertEqual(self.ARCTANGENT.differs([shipped], [port]), [])
                    self.assertEqual(shipped & sh4.SIGN, port & sh4.SIGN)
                    self.assertEqual(stored, [False, False])
            # the shipped body gives a NaN for two infinities and sets errno to EDOM; the port, the diagonal's angle
            for y, x in ((inf, inf), (inf, -inf), (-inf, inf), (-inf, -inf)):
                with self.subTest(function=function, y=y, x=x):
                    (shipped, port), stored = self.given(function, y, x)
                    self.assertTrue(sh4.nan(shipped))
                    self.assertEqual(self.ARCTANGENT.differs([bits(math.atan2(y, x))], [port]), [])
                    self.assertEqual(stored, [True, False])
            # a NaN gives a NaN either way
            for y, x in ((math.nan, inf), (inf, math.nan), (math.nan, 1.0)):
                with self.subTest(function=function, y=y, x=x):
                    (shipped, port), _ = self.given(function, y, x)
                    self.assertEqual((sh4.nan(shipped), sh4.nan(port)), (True, True))

    def test_asinf_and_acosf_lie_within_1e_5_radians_from_minus_1_to_1(self):
        values = [i / 128 - 1 for i in range(257)] + [s * (1 - 2.0 ** -k) for s in (1, -1) for k in (8, 16, 24)]
        values += [s * v for s in (1, -1) for v in (2.0 ** -20, 2.0 ** -126, 0.0)]
        for function in ('asinf', 'acosf'):
            for value in values:
                with self.subTest(function=function, value=value):
                    (shipped, port), stored = self.given(function, value)
                    self.assertEqual(self.ARCSINE.differs([shipped], [port]), [])
                    self.assertEqual(stored, [False, False])

    def test_asinf_and_acosf_give_the_end_of_the_range_past_1(self):
        # the shipped bodies give a NaN and set errno; the port's give pi/2 of x's sign, and 0 or pi
        ends = {'asinf': (math.pi / 2, -math.pi / 2), 'acosf': (0.0, math.pi)}
        for function, (above, below) in ends.items():
            for value in (1.0000001, 2.0, 1e30, math.inf, -1.0000001, -2.0, -1e30, -math.inf):
                with self.subTest(function=function, value=value):
                    (shipped, port), stored = self.given(function, value)
                    self.assertTrue(sh4.nan(shipped))
                    self.assertEqual(self.ARCSINE.differs([bits(above if value > 0 else below)], [port]), [])
                    self.assertEqual(stored, [True, False])

    def test_asinf_and_acosf_give_a_nan_for_a_nan(self):
        # the shipped bodies give a NaN and set errno; the port's give a NaN, where make dc's -mno-ieee holds
        # SH4ZAM's test of 1 or more for a NaN
        for function in ('asinf', 'acosf'):
            for value in (math.nan, -math.nan):
                with self.subTest(function=function, value=value):
                    (shipped, port), stored = self.given(function, value)
                    self.assertTrue(sh4.nan(shipped))
                    self.assertTrue(sh4.nan(port))
                    self.assertEqual(stored, [True, False])

    def test_angle_arc_tan2_lies_within_a_unit_in_every_direction(self):
        self.assertEqual(self.directions('angle_arc_tan2', Register(0), self.UNITS, (1e-3, 1.0, 300.0, 1e5), 128,
                                         21)[:5], [])

    def test_angle_arc_tan2_gives_the_tables_angles_on_the_axes_and_at_the_origin(self):
        # from -0x8000 to 0x8000: a y of 0 or -0 and an x below 0 give -0x8000, and (0, 0) 0x80000000
        for y, x, angle in ((0.0, -1.0, -0x8000), (-0.0, -1.0, -0x8000), (1e-30, -1.0, 0x8000), (0.0, 1.0, 0),
                            (-0.0, 1.0, 0), (1.0, 0.0, 0x4000), (1.0, -0.0, 0x4000), (-1.0, 0.0, -0x4000),
                            (0.0, 0.0, -0x80000000), (-0.0, -0.0, -0x80000000)):
            with self.subTest(y=y, x=x):
                (shipped, port), stored = self.given('angle_arc_tan2', y, x, output=Register(0))
                self.assertEqual((shipped, port), (angle & sh4.WORD, angle & sh4.WORD))
                self.assertEqual(stored, [False, False])


def vector(floats, case):
    """Three floats, as bits: the zero vector for case 0, an axis either way for cases 1 to 6, or else parts from -size
    to size, size from 1e-3 to 1e4, a part at times a ten-thousandth of that or 0."""
    if case == 0:
        return [0, 0, 0]
    size = 10 ** floats.random.uniform(-3, 4)
    if case <= 6:
        found = [0.0, 0.0, 0.0]
        found[(case - 1) % 3] = size if case <= 3 else -size
        return [bits(v) for v in found]
    found = []
    for _ in range(3):
        part = floats.random.uniform(-size, size)
        chance = floats.random.random()
        found.append(0.0 if chance < 0.1 else part * 10 ** floats.random.uniform(-4, 0) if chance < 0.3 else part)
    return [bits(v) for v in found]


def cross_bound(a, b):
    """2^-20 of the largest sum of the sizes of the two products a part of a x b takes."""
    a, b = [value(w) for w in a], [value(w) for w in b]
    return 2 ** -20 * max(abs(a[i] * b[j]) + abs(a[j] * b[i]) for i, j in ((1, 2), (2, 0), (0, 1)))


class Vectors(unittest.TestCase):
    """make dc's dots, lengths, units, crosses and distances on SH4ZAM's dots, crosses and squared lengths, beside the
    disc's: math.src's vector_inner_product, vector_magnitude, vector_unit and point_distance with its across and
    squared forms, mesh.src's vector_length_squared and mesh_point_distance2 with its across form, and Ninja's
    njInnerProduct, njScalor, njScalor2, njUnitVector and njOuterProduct. On vectors of the game's sizes, from 1e-3 to
    1e4, of parts of mixed sizes, along an axis and zero, a dot or a cross lies within 2^-20 of the sum of the sizes of
    the products it sums, and a length, a squared length or a unit's scale within 2^-20 of its size, and a unit
    vector's floats within 2^-20 of its largest. Both give the zero vector a unit of NaNs and an infinite scale. The
    shipped cross beside the port's of the vectors the other way round lies outside the tolerance. math.src's FIPRs
    take the caller's FR7, times a 0, as a fourth term, which an infinity or a NaN there makes a NaN, where the port's
    dot has no such term: the runs leave finite floats in the front bank, as the game's callers do."""

    # where a run puts its vectors, a and b, and what it writes
    A, B, OUT = MATRICES, MATRICES + 0x10, MATRICES + 0x20
    NEAR = Within(relative=2 ** -20)
    UNIT = Within(relative=2 ** -20, group=3)
    # the functions of one vector or two whose result is a dot, and those whose result is a length or its square
    DOTS = ('vector_inner_product', 'njInnerProduct')
    LENGTHS = ('vector_magnitude', 'njScalor', 'njScalor2', 'point_distance', 'point_distance_across',
               'point_distance_squared', 'point_distance_squared_across', 'mesh_point_distance2',
               'mesh_point_distance2_across')

    @classmethod
    def setUpClass(cls):
        cls.bodies = both()
        port, symbols = cls.bodies['port']
        if 'njOuterProduct' not in symbols:
            # ninja_zam.h expands every C caller inline, so final.elf keeps no out-of-line copy;
            # compile a caller that includes ninja.h without #undef to exercise that expansion
            with tempfile.TemporaryDirectory() as directory:
                root = Path(directory)
                (root / 'outer.c').write_text(
                    '#include <ninja.h>\n'
                    'Float outer_caller(NJS_VECTOR *v1, NJS_VECTOR *v2, NJS_VECTOR *ov)\n'
                    '{\n'
                    '    return njOuterProduct(v1, v2, ov);\n'
                    '}\n')
                flags = [f for f in test_ld.flags() if not f.startswith(('-flto', '-frandom-seed'))]
                test_ld.run('bin/sh-elf-gcc', *flags, '-I', 'sdk/include', '-I', '.',
                            '-isystem', 'tools/sh4zam/include', '-c', str(root / 'outer.c'),
                            '-o', str(root / 'outer.o'), root=ROOT)
                test_ld.run('bin/sh-elf-ld', '-EL', '-e', '_outer_caller', '-Ttext=0x8ce00000',
                            str(root / 'outer.o'), '-o', str(root / 'outer.elf'), root=ROOT)
                extra = sh4.Image.linked(port.objdump, root / 'outer.elf')
                extra_read = sh4.listing(subprocess.run(
                    [str(port.objdump), '-d', '-z', str(root / 'outer.elf')],
                    stdout=subprocess.PIPE, check=True, text=True).stdout)
            merged = sh4.Image([*port.spans, *extra.spans], port.objdump, port.path, port.flags,
                               {**port.read, **extra_read})
            merged.windows = set(port.windows)
            merged.symbols = {**symbols, **extra.symbols, 'njOuterProduct': extra.symbols['outer_caller']}
            cls.bodies = {'shipped': cls.bodies['shipped'], 'port': (merged, merged.symbols)}

    def dot_bound(self, a, b):
        """2^-20 of the sum of the sizes of a's and b's products."""
        return 2 ** -20 * sum(abs(value(x) * value(y)) for x, y in zip(a, b))

    def differences(self, function, count=256):
        """What differs in count runs of function on vectors at A and B, and OUT for its result where it writes
        one."""
        found = []
        floats = Floats(60 + sum(map(ord, function)))
        for case in range(count):
            a, b = vector(floats, case), vector(floats, (case * 7 + 3) % count)
            given = [(self.A, a), (self.B, b)]
            # math.src's FIPRs take FR7 from the caller, times a 0, as a fourth term, so the front bank holds finite
            # floats, as the game's callers leave it
            arguments, front = (self.A, self.B), {n: floats.wide() for n in range(12)}
            if function in self.DOTS:
                outputs = [('the dot', Front(0), Within(absolute=self.dot_bound(a, b)))]
            elif function in self.LENGTHS:
                outputs = [('the length', Front(0), self.NEAR)]
            elif function == 'vector_length_squared':
                arguments = ()
                front.update(zip((4, 5, 6), a))
                outputs = [('the length', Front(0), self.NEAR)]
            elif function == 'vector_unit':
                arguments = (self.A, self.OUT)
                outputs = [('the scale', Front(0), self.NEAR), ('the unit', Memory(self.OUT, 3), self.UNIT)]
            elif function == 'njUnitVector':
                arguments = (self.A,)
                outputs = [('the length', Front(0), self.NEAR), ('the unit', Memory(self.A, 3), self.UNIT)]
            else:
                arguments = (self.A, self.B, self.OUT)
                bound = cross_bound(a, b)
                outputs = [('the cross', Memory(self.OUT, 3), Within(absolute=bound)),
                           ('the length', Front(0), Within(absolute=2 * bound))]
            found += beside(self.bodies, function, floats, arguments, given, front=front, outputs=outputs,
                            said=f'{function} {case}, a {[value(w) for w in a]}, b {[value(w) for w in b]}')[0]
        return found

    def test_dots_lie_within_2_20_of_their_products(self):
        for function in self.DOTS:
            with self.subTest(function=function):
                self.assertEqual(self.differences(function)[:5], [])

    def test_lengths_and_their_squares_lie_within_2_20_of_their_size(self):
        for function in (*self.LENGTHS, 'vector_length_squared'):
            with self.subTest(function=function):
                self.assertEqual(self.differences(function)[:5], [])

    def test_units_lie_within_2_20_of_their_largest_part(self):
        for function in ('vector_unit', 'njUnitVector'):
            with self.subTest(function=function):
                self.assertEqual(self.differences(function)[:5], [])

    def test_crosses_lie_within_2_20_of_their_products(self):
        self.assertEqual(self.differences('njOuterProduct')[:5], [])

    def test_tells_the_cross_the_other_way_round(self):
        floats = Floats(61)
        (shipped, ours), (port, theirs) = self.bodies['shipped'], self.bodies['port']
        bodies = {'shipped': (shipped, {'f': ours['njOuterProduct'], 'a': self.A, 'b': self.B}),
                  'port': (port, {'f': theirs['njOuterProduct'], 'a': self.B, 'b': self.A})}
        a, b = [bits(1.0), bits(2.0), bits(3.0)], [bits(-2.0), bits(0.5), bits(4.0)]
        found, _ = beside(bodies, 'f', floats, ('a', 'b', self.OUT), [(self.A, a), (self.B, b)],
                          outputs=[('the cross', Memory(self.OUT, 3), Within(absolute=cross_bound(a, b))),
                                   ('the length', Front(0), None)])
        self.assertNotEqual(found, [])


class CalcVector(unittest.TestCase):
    """make dc's njCalcVector of a vector by a matrix in memory beside the disc's, with _nj_matrix_flag_ clear and
    set. The shipped body takes each part of (vs, 0) times m by a FIPR of vs with a column of m; the port by SH4ZAM's
    shz_mat4x4_transform_vec3, an FMUL and two FMACs a part. On matrices of the game's kind, on 8 or 4 past it, and
    vectors of the game's sizes, along an axis and zero, each part lies within 2^-20 of the sum of the sizes of the
    products it sums; 4,096 runs found none past 2^-22.0. With the flag set, both scale the parts by FSRRA of their
    dot with themselves, and each part of the unit lies within 2^-18 of the largest; 4,096 runs found none past
    2^-20.7. On the zero vector the shipped body gives a unit of NaNs, while the port's shz_vec3_normalize_safe gives
    zeros. vd may be vs."""

    # where a run puts vs and what it writes
    VS, VD = MATRICES + 0x80, MATRICES + 0x90
    UNIT = Within(relative=2 ** -18, group=3)

    @classmethod
    def setUpClass(cls):
        cls.bodies = both()

    def differences(self, flag, count=512):
        """What differs in count runs of njCalcVector with m in memory, _nj_matrix_flag_ flag, and vd apart from vs
        or the same."""
        found = []
        floats = Floats(70 + flag)
        for case in range(count):
            m = MATRICES + 4 * (case & 1)
            matrix, vs = floats.matrix('game'), vector(floats, case >> 1)
            vd = self.VS if case & 2 else self.VD
            zero = flag and all(value(w) == 0.0 for w in vs)
            if flag:
                outputs = [('the unit', Memory(vd, 3), None if zero else self.UNIT)]
            else:
                outputs = [(f'part {part}', Memory(vd + 4 * part, 1),
                            Within(absolute=2 ** -20 * sum(abs(value(vs[row]) * value(matrix[4 * row + part]))
                                                           for row in range(3))))
                           for part in range(3)]
            said = f'{case}, m {m:#x}, vs {floats_of(vs)}, flag {flag}'
            differs, runs = beside(self.bodies, 'njCalcVector', floats, (m, self.VS, vd),
                                   [(m, matrix), (self.VS, vs), ('_nj_matrix_flag_', [flag])], outputs=outputs,
                                   said=said)
            found += differs
            if zero and not differs:
                place = Memory(vd, 3)
                shipped = place.read(runs['shipped'], self.bodies['shipped'][1])
                port = place.read(runs['port'], self.bodies['port'][1])
                if not all(sh4.nan(w) for w in shipped) or any(value(w) != 0.0 for w in port):
                    found.append(f'{said}: the unit: shipped {shipped}, port {port}')
        return found

    def test_turns_a_vector_by_a_matrix_in_memory_within_2_20_of_its_products(self):
        self.assertEqual(self.differences(flag=0)[:5], [])

    def test_turns_a_vector_to_unit_length_within_2_18_of_its_largest_part(self):
        self.assertEqual(self.differences(flag=1)[:5], [])


def floats_of(words):
    """The floats words' bits give."""
    return [value(w) for w in words]


def plane_bound(p, pp, n):
    """2^-18 of the sizes of p's and pp's parts and of p's distance from the plane through pp across n, whose nearest
    point and distance from p carry them."""
    p, pp, n = floats_of(p), floats_of(pp), floats_of(n)
    size = math.hypot(*n)
    height = abs(sum(a * (b - c) for a, b, c in zip(n, p, pp)))
    return 2 ** -18 * (max(map(abs, p)) + max(map(abs, pp)) + (height / size if size else 0.0))


class Distances(unittest.TestCase):
    """make dc's njDistanceP2P, njDistanceP2L, njDistanceP2PL, njDistanceL2PL and njCollisionCheckSS on SH4ZAM's dots
    and squared lengths, and its njGetPlaneNormal2 on SH4ZAM's cross product, beside the disc's SHC code; and
    njDistancePL2PL, whose parallel planes take njDistanceP2PL's distance. The port subtracts a point from another
    before a dot, divides by a squared length by FSRRA of its square and by a slope by FDIV, and compares squares where
    njCollisionCheckSS compares a root. On points of the game's sizes, from 1e-3 to 1e4, of mixed sizes, along an axis,
    the same and zero: a distance between points lies within 2^-20 of its size, and a plane's normal within 2^-20 of the
    sizes of the products it sums. A point's nearest point on a line or a plane, and its distance, lie within 2^-18 of
    the sizes of the points' parts and of that distance; a line's crossing with a plane within 2^-18 of those and of how
    far the crossing lies along the line, times how near the line runs to the plane's direction. A vector of 0 gives
    NaNs on both. A line parallel to the plane takes njDistanceP2PL's distance from its point, a line all but parallel
    to it crosses it as on the disc, a null cp takes no store, and a cp that is p gives a distance of 0.
    njCollisionCheckSS gives the disc's answer for spheres whose reach lies 2^-16 or more from the centers' distance,
    for spheres of whole sizes that touch or overlap by a float, and for a reach of 0, below 0 or a NaN."""

    # where a run puts what it reads, and what it writes
    A, B, C, OUT = MATRICES, MATRICES + 0x20, MATRICES + 0x40, MATRICES + 0x60
    NEAR = Within(relative=2 ** -20)

    @classmethod
    def setUpClass(cls):
        cls.bodies = both()

    def run_both(self, function, floats, arguments, given, outputs, said, bodies=None):
        """What differs where function runs on arguments over given, with finite floats in the front bank, in
        bodies, both()'s where none are given."""
        front = {n: floats.wide() for n in range(12)}
        return beside(bodies or self.bodies, function, floats, arguments, given, front=front, outputs=outputs,
                      said=said)[0]

    def test_point_distances_lie_within_2_20_of_their_size(self):
        found, floats = [], Floats(70)
        for case in range(256):
            a = vector(floats, case)
            b = a if case % 16 == 15 else vector(floats, (case * 7 + 3) % 256)
            found += self.run_both('njDistanceP2P', floats, (self.A, self.B), [(self.A, a), (self.B, b)],
                                   [('the distance', Front(0), self.NEAR)], f'njDistanceP2P {case}, {floats_of(a)}, '
                                   f'{floats_of(b)}')
        self.assertEqual(found[:5], [])

    def spheres(self, floats, case):
        """Two spheres, each a center and a radius, as bits: centers of vector()'s, the same now and then, and radii
        whose sum lies 2^-16 or more on either side of the centers' distance, or is 0, below 0 or a NaN."""
        first = vector(floats, case)
        second = first if case % 32 == 31 else vector(floats, (case * 5 + 1) % 256)
        distance = math.dist(floats_of(first), floats_of(second))
        kind = case % 8
        if kind == 0:
            reach = 0.0
        elif kind == 1:
            reach = -floats.random.uniform(0.0, 1e4)
        elif kind == 2:
            return first + [sh4.NAN], second + [bits(1.0)]
        else:
            reach = distance * (1 + floats.random.choice((1, -1)) * 2 ** floats.random.uniform(-16, 0))
            if distance == 0:
                reach = floats.random.uniform(1e-3, 1e4)
        part = reach * floats.random.random()
        return first + [bits(part)], second + [bits(reach - part)]

    def collides(self, first, second, said):
        """What differs where njCollisionCheckSS tests first and second, and the port's answer."""
        found, runs = beside(self.bodies, 'njCollisionCheckSS', Floats(71), (self.A, self.B),
                             [(self.A, first), (self.B, second)], outputs=[('the answer', Register(0), EXACT)],
                             said=said)
        return found, runs['port'].r[0]

    def test_spheres_collide_as_on_the_disc_away_from_touching(self):
        found, floats = [], Floats(72)
        for case in range(256):
            first, second = self.spheres(floats, case)
            found += self.collides(first, second, f'njCollisionCheckSS {case}, {floats_of(first)}, '
                                   f'{floats_of(second)}')[0]
        self.assertEqual(found[:5], [])

    def test_spheres_of_whole_sizes_touch_as_on_the_disc(self):
        # centers 5 apart, and 3 apart, at reaches of the distance, a float past it and a float short of it, where
        # both sides give 0, 1 and 0; and centers the same at reaches of 0, 2^-20 and -1
        found, answers = [], []
        cases = [(second, value(bits(distance) + step)) for second, distance in (((3.0, 4.0, 0.0), 5.0),
                                                                                 ((-1.0, 2.0, 2.0), 3.0))
                 for step in (0, 1, -1)]
        cases += [((0.0, 0.0, 0.0), reach) for reach in (0.0, 2.0 ** -20, -1.0)]
        for second, reach in cases:
            for first_r in (0.0, 1.0):
                first = [bits(0.0)] * 3 + [bits(first_r)]
                other = [bits(v) for v in second] + [bits(reach - first_r)]
                self.assertEqual(value(first[3]) + value(other[3]), reach)
                differs, answer = self.collides(first, other, f'njCollisionCheckSS {second}, {first_r} + '
                                                f'{reach - first_r}')
                found += differs
                answers.append(answer)
        self.assertEqual(found, [])
        self.assertEqual(answers, [0, 0, 1, 1, 0, 0] * 2 + [0, 0, 1, 1, 0, 0])

    def test_plane_normals_lie_within_2_20_of_their_products(self):
        found, floats = [], Floats(73)
        for case in range(256):
            points = [vector(floats, (case * k + k) % 256) for k in (1, 3, 7)]
            edges = [[bits(value(a) - value(b)) for a, b in zip(points[k], points[0])] for k in (1, 2)]
            found += self.run_both('njGetPlaneNormal2', floats, (self.A, self.B, self.C, self.OUT),
                                   list(zip((self.A, self.B, self.C), points)),
                                   [('the normal', Memory(self.OUT, 3), Within(absolute=cross_bound(*edges)))],
                                   f'njGetPlaneNormal2 {case}, {[floats_of(p) for p in points]}')
        self.assertEqual(found[:5], [])

    def line_runs(self, floats, case):
        """A point and a line, a point and a vector, as bits, the bound of their nearest point and distance, and
        whether the run passes a null cp."""
        point, origin, direction = (vector(floats, (case * k + k) % 256) for k in (1, 5, 11))
        if case % 16 == 9:
            # a point on the line, a whole step along it
            point = [bits(value(o) + 2.0 * value(v)) for o, v in zip(origin, direction)]
        p, o, v = floats_of(point), floats_of(origin), floats_of(direction)
        squared = sum(x * x for x in v)
        t = sum(a * (b - c) for a, b, c in zip(v, p, o)) / squared if squared else 0.0
        bound = 2 ** -18 * (max(map(abs, o)) + math.dist(p, o) + math.sqrt(squared) * abs(t))
        return point, origin + direction, bound, case % 4 == 3

    def test_nearest_points_on_lines_lie_within_2_18_of_their_sizes(self):
        found, floats = [], Floats(74)
        for case in range(256):
            point, line, bound, null = self.line_runs(floats, case)
            outputs = [('the distance', Front(0), Within(absolute=bound, relative=2 ** -20))]
            if not null:
                outputs.append(('the nearest point', Memory(self.OUT, 3), Within(absolute=bound)))
            found += self.run_both('njDistanceP2L', floats, (self.A, self.B, 0 if null else self.OUT),
                                   [(self.A, point), (self.B, line)], outputs,
                                   f'njDistanceP2L {case}, {floats_of(point)}, {floats_of(line)}, null {null}')
        self.assertEqual(found[:5], [])

    def test_a_nearest_point_stored_over_its_point_lies_0_from_it_as_on_the_disc(self):
        # cp the same as p: the shipped body measures p, which now holds the nearest point, from cp
        found, floats = [], Floats(80)
        for case in range(64):
            point, line, bound, _ = self.line_runs(floats, case)
            found += self.run_both('njDistanceP2L', floats, (self.A, self.B, self.A), [(self.A, point), (self.B, line)],
                                   [('the nearest point', Memory(self.A, 3), Within(absolute=bound)),
                                    ('the distance', Front(0), EXACT)],
                                   f'njDistanceP2L {case} in place, {floats_of(point)}, {floats_of(line)}')
        self.assertEqual(found[:5], [])

    def plane_runs(self, floats, case):
        """A point and a plane, a point and a normal, as bits, and the bound of their nearest point and distance."""
        point, base, normal = (vector(floats, (case * k + k) % 256) for k in (1, 5, 11))
        if case % 16 == 9:
            # a point on the plane
            point = base
        return point, base + normal, plane_bound(point, base, normal)

    def test_nearest_points_on_planes_lie_within_2_18_of_their_sizes(self):
        found, floats = [], Floats(75)
        for case in range(256):
            point, plane, bound = self.plane_runs(floats, case)
            null = case % 4 == 3
            outputs = [('the distance', Front(0), Within(absolute=bound, relative=2 ** -20))]
            if not null:
                outputs.append(('the nearest point', Memory(self.OUT, 3), Within(absolute=bound)))
            found += self.run_both('njDistanceP2PL', floats, (self.A, self.B, 0 if null else self.OUT),
                                   [(self.A, point), (self.B, plane)], outputs,
                                   f'njDistanceP2PL {case}, {floats_of(point)}, {floats_of(plane)}, null {null}')
        self.assertEqual(found[:5], [])

    def test_a_vector_along_a_planes_normal_projects_to_0_as_on_the_disc(self):
        # the player's path step tests whether its speed projected on the ground's plane through 0 is 0
        found, floats = [], Floats(79)
        for normal in ((0.0, 1.0, 0.0), (0.0, 0.0, -1.0), (0.6, 0.8, 0.0), (0.0, 2.0, 0.0)):
            for scale in (0.0, 5.0, -0.25, 1000.0):
                point = [bits(scale * v) for v in normal]
                plane = [0, 0, 0] + [bits(v) for v in normal]
                found += self.run_both('njDistanceP2PL', floats, (self.A, self.B, self.OUT),
                                       [(self.A, point), (self.B, plane)],
                                       [('the nearest point', Memory(self.OUT, 3), EXACT),
                                        ('the distance', Front(0), EXACT)], f'njDistanceP2PL {normal} {scale}')
        self.assertEqual(found, [])

    def crossing_bound(self, line, plane):
        """2^-18 of the sizes of a crossing's terms: the line's point, the step to the crossing, scaled by how near the
        line runs to the plane's direction, and the plane's point; or njDistanceP2PL's bound for a parallel line."""
        o, v, pp, n = (floats_of(words) for words in (line[:3], line[3:], plane[:3], plane[3:]))
        slope = sum(a * b for a, b in zip(n, v))
        if slope == 0:
            return plane_bound(line[:3], plane[:3], plane[3:])
        height = sum(a * (b - c) for a, b, c in zip(n, o, pp))
        size, step = math.hypot(*v), abs(height / slope) * math.hypot(*v)
        near = sum(abs(a * b) for a, b in zip(n, v)) / abs(slope)
        across = sum(abs(a) * (abs(b) + abs(c)) for a, b, c in zip(n, o, pp)) / abs(slope)
        return 2 ** -18 * (max(map(abs, o)) + step * (1 + near) + size * across)

    def test_crossings_of_lines_and_planes_lie_within_2_18_of_their_terms(self):
        found, floats = [], Floats(76)
        for case in range(256):
            origin, direction, base, normal = (vector(floats, (case * k + k) % 256) for k in (1, 5, 11, 13))
            if case % 8 == 5:
                # a line parallel to the plane, whose products with its normal cancel
                normal = vector(floats, 7 + case)
                direction = [normal[1], normal[0] ^ sh4.SIGN, 0]
            line, plane = origin + direction, base + normal
            null = case % 4 == 3
            bound = self.crossing_bound(line, plane)
            outputs = [('the distance', Front(0), Within(absolute=bound, relative=2 ** -20))]
            if not null:
                outputs.append(('the crossing', Memory(self.OUT, 3), Within(absolute=bound)))
            found += self.run_both('njDistanceL2PL', floats, (self.A, self.B, 0 if null else self.OUT),
                                   [(self.A, line), (self.B, plane)], outputs,
                                   f'njDistanceL2PL {case}, {floats_of(line)}, {floats_of(plane)}, null {null}')
        self.assertEqual(found[:5], [])

    def test_a_line_all_but_parallel_to_a_plane_crosses_it_as_on_the_disc(self):
        # slopes below 2^-63 in size, whose squares flush to 0, which njIsParalellL2PL still takes for a crossing
        found, floats = [], Floats(81)
        for slope in (2.0 ** -64, -(2.0 ** -70), 2.0 ** -100, -(2.0 ** -126)):
            for normal, direction in (((0.0, 0.0, 1.0), (1.0, 0.0, slope)), ((0.0, -1.0, 0.0), (0.5, -slope, 0.25))):
                line = [bits(w) for w in (0.5, 0.25, 2.0, *direction)]
                plane = [bits(w) for w in (-1.0, 3.0, 1.0, *normal)]
                bound = self.crossing_bound(line, plane)
                found += self.run_both('njDistanceL2PL', floats, (self.A, self.B, self.OUT),
                                       [(self.A, line), (self.B, plane)],
                                       [('the crossing', Memory(self.OUT, 3), Within(absolute=bound)),
                                        ('the distance', Front(0), EXACT)],
                                       f'njDistanceL2PL slope {slope}, normal {normal}')
        self.assertEqual(found, [])

    def test_tells_a_line_from_a_plane(self):
        # the shipped nearest point on a line beside the port's on the plane of the same six floats
        floats = Floats(78)
        (shipped, ours), (port, theirs) = self.bodies['shipped'], self.bodies['port']
        bodies = {'shipped': (shipped, {'f': ours['njDistanceP2L']}), 'port': (port, {'f': theirs['njDistanceP2PL']})}
        point, line, bound, _ = self.line_runs(floats, 20)
        found = self.run_both('f', floats, (self.A, self.B, self.OUT), [(self.A, point), (self.B, line)],
                              [('the nearest point', Memory(self.OUT, 3), Within(absolute=bound)),
                               ('the distance', Front(0), None)], 'f', bodies)
        self.assertNotEqual(found, [])

    def test_parallel_planes_take_the_distance_of_a_point_from_a_plane(self):
        # the second plane's normal is the first's times a power of two, one for all three parts, so the normals'
        # cross product is 0
        found, floats = [], Floats(77)
        for case in range(64):
            base, normal, other = (vector(floats, (case * k + k) % 64 + 7) for k in (1, 5, 11))
            factor = floats.random.choice((2.0, -0.5, 1.0))
            scaled = [bits(value(w) * factor) for w in normal]
            first, second = base + normal, other + scaled
            null = case % 4 == 3
            outputs = [('the distance', Front(0), Within(absolute=plane_bound(base, other, scaled), relative=2 ** -20))]
            if not null:
                outputs.append(('the line', Memory(self.OUT, 6), EXACT))
            found += self.run_both('njDistancePL2PL', floats, (self.A, self.B, 0 if null else self.OUT),
                                   [(self.A, first), (self.B, second)], outputs,
                                   f'njDistancePL2PL {case}, {floats_of(first)}, {floats_of(second)}, null {null}')
        self.assertEqual(found[:5], [])


def turn(random_):
    """The rows of a turn by three angles at random, as doubles."""
    a, b, c = (random_.uniform(-math.pi, math.pi) for _ in range(3))
    x = ((1, 0, 0), (0, math.cos(a), math.sin(a)), (0, -math.sin(a), math.cos(a)))
    y = ((math.cos(b), 0, -math.sin(b)), (0, 1, 0), (math.sin(b), 0, math.cos(b)))
    z = ((math.cos(c), math.sin(c), 0), (-math.sin(c), math.cos(c), 0), (0, 0, 1))
    found = x
    for rows in (y, z):
        found = [[sum(found[i][k] * rows[k][j] for k in range(3)) for j in range(3)] for i in range(3)]
    return found


class View(unittest.TestCase):
    """make dc's draw_in_view takes a sphere's 1/z by SH4ZAM's shz_invf_fsrra, FSRRA of the far z's square, where the
    disc's model.src divides by FDIV; the rest of its test is model.src's. On spheres about the screen's edges, before
    the near clip and past the far, in a view of the unit matrix or of a turn and a move, under near clips of 1, 3
    and 10: both give the same answer where each projected edge lies 2^-12 or more of its distance from the screen's
    center from its clip, which FSRRA's 2^-21 can't cross, and on frame_step 1 both give FALSE. A model of the test in
    doubles gives the disc's answer there too, TRUE and FALSE many times each."""

    # NJS_SCREEN's dist, w, h, cx and cy, and the 2D clip's corners
    SCREEN = (500.0, 640.0, 480.0, 320.0, 240.0)
    CLIP = (0.0, 0.0, 640.0, 480.0)
    # how near an edge may lie to its clip, a fraction of its distance from the screen's center, in a case that counts
    NEAR = 2.0 ** -12

    @classmethod
    def setUpClass(cls):
        cls.bodies = both()

    def case(self, floats, number):
        """XMTRX, the sphere's world center and radius, as bits, the near and far clips, and the center in view space,
        in doubles. The center projects about the screen's edges, or anywhere near the screen."""
        rand = floats.random
        near, far = rand.choice((1.0, 3.0, 10.0)), rand.choice((3000.0, 65535.0))
        r = 0.0 if number % 8 == 0 else rand.uniform(0.0, 200.0)
        z = 10 ** rand.uniform(-0.5, 4.9) * (-1 if number % 10 == 3 else 1)
        sx, sy = (rand.choice(edges) + rand.uniform(-5.0, 5.0) if rand.random() < 0.5 else rand.uniform(-400.0, 1040.0)
                  for edges in ((0.0, 640.0), (0.0, 240.0, 480.0)))
        view = [(sx - self.SCREEN[3]) * (z + r) / self.SCREEN[0] + rand.uniform(-r, r),
                (sy - self.SCREEN[4]) * (z + r) / self.SCREEN[0] + rand.uniform(-r, r), z]
        rows, move = ([[1.0, 0.0, 0.0], [0.0, 1.0, 0.0], [0.0, 0.0, 1.0]], [0.0, 0.0, 0.0]) if number % 2 == 0 else \
            (turn(rand), [rand.uniform(-20000.0, 20000.0) for _ in range(3)])
        matrix = [value(bits(v)) for row in rows for v in (*row, 0.0)] + [value(bits(v)) for v in move] + [1.0]
        center = [value(bits(sum((view[j] - move[j]) * rows[i][j] for j in range(3)))) for i in range(3)]
        seen = [sum(center[i] * matrix[4 * i + j] for i in range(3)) + matrix[12 + j] for j in range(3)]
        return [bits(v) for v in matrix], [bits(v) for v in center], bits(r), near, far, seen

    def answer(self, center, r, near, far):
        """draw_in_view's answer in doubles for a sphere about center in view space, and whether an edge test lies
        within NEAR of its clip."""
        dist, _, _, cx, cy = self.SCREEN
        x, y, z = center
        if not z > value(bits(near - r)) or z > value(bits(far + r)):
            return False, abs(z - (near - r)) < 1e-3 * (abs(z) + 1) or abs(z - (far + r)) < 1e-3 * (abs(z) + 1)
        inv = 1 / (z + r)
        # each test: the projected edge, the screen's center, the clip it must pass or not, and whether it must
        tests = (((x + r) * dist * inv + cx, cx, self.CLIP[0], True),
                 ((x - r) * dist * inv + cx, cx, self.CLIP[2], False),
                 ((y + r) * cx * inv + cy, cy, self.CLIP[1], True),
                 ((y - r) * dist * inv + cy, cy, self.CLIP[2], False))
        close = any(abs(edge - clip) <= self.NEAR * (abs(edge - middle) + 1) for edge, middle, clip, _ in tests)
        return all((edge > clip) == wanted for edge, _, clip, wanted in tests), close

    def test_gives_the_disc_s_answer_away_from_the_edges(self):
        found, floats, answers, close = [], Floats(80), [], 0
        for number in range(512):
            matrix, center, r, near, far, seen = self.case(floats, number)
            step = 1 if number % 16 == 15 else 0
            given = [('_nj_screen_', [bits(v) for v in self.SCREEN]), ('_nj_2d_clip_', [bits(v) for v in self.CLIP]),
                     ('_nj_near_clip_', [bits(near)]), ('_nj_far_clip_', [bits(far)]),
                     ('_nj_scr_aspect_x_', [bits(1.0)]), ('_nj_scr_aspect_y_', [bits(1.0)]), ('frame_step', [step])]
            said = f'draw_in_view {number}, {floats_of(center)}, r {value(r)}, near {near}, far {far}, step {step}'
            differs, runs = beside(self.bodies, 'draw_in_view', floats, (), given, matrix,
                                   front={4: center[0], 5: center[1], 6: center[2], 7: r},
                                   outputs=[('the answer', Register(0), None)], said=said)
            found += differs
            shipped, port = runs['shipped'].r[0], runs['port'].r[0]
            if step:
                found += [] if (shipped, port) == (0, 0) else [f'{said}: shipped {shipped}, port {port}']
                continue
            wanted, near_edge = self.answer(seen, value(r), near, far)
            if near_edge:
                close += 1
            elif (shipped, port) != (int(wanted), int(wanted)):
                found.append(f'{said}: in doubles {int(wanted)}, shipped {shipped}, port {port}')
            else:
                answers.append(wanted)
        self.assertEqual(found[:5], [])
        self.assertLess(close, 16)
        self.assertGreater(min(answers.count(True), answers.count(False)), 100)


class Pose(unittest.TestCase):
    """make dc's pose_action takes each key's rate, the frame's part of the way from one key to the next, by SH4ZAM's
    shz_divf_fsrra, FSRRA of the keys' span's square, where the disc's pose.c divides by FDIV; its turns, moves and
    scales are make dc's Ninja's. A tree of five nodes poses at frames between keys, on them and in the span past the
    last key, by motions of two and three factors, whose nodes take keys or their own values, up to each node, from
    XMTRX or a base, each a turn scaled alike along its axes and a move: each node's matrix must lie within 2^-11 of the
    disc's, as Posed holds it, a float of a row of its turn by the largest of the row, and one of its move by the path
    the moves take to it from the base's, which a base's move far off doesn't widen; 4,352 runs found none past 2^-11.8.
    Its last column, 0, 0, 0 and 1, matches by its bits. The copy pose_action makes is the node's matrix in each run;
    on the disc each slot of the stack holds its words on entry, XMTRX's, the base's or a node's matrix, while in make
    dc pose_action's njPushMatrix(NULL) writes XMTRX into slots 0 and 1 and pose_node leaves slots 2 and above untouched
    as they were on entry. A
    node's angles take a key's part of the turn to the next truncated to a
    whole Angle, which a rate of the other rounding can move by a unit, 2^-13.3 of a radian, at each node a pose turns
    through. The count and the limit of the nodes posed compare exactly, and the port flips FPSCR.FR once for each node
    it turns."""

    # the matrix stack's base, on 32, and its room in slots; where the copy goes, and the base matrix, on 8; and where
    # the action, its motion, its nodes, their records and the keys lie
    BASE = MATRICES + 0x400
    ROOM = 8
    OUT, GIVEN = MATRICES + 0x200, MATRICES + 0x280
    TREE = MATRICES + 0x1000
    OBJECTS, RECORDS, KEYS = TREE + 0x20, TREE + 0x200, TREE + 0x400
    # each node's child and sibling, in the order the walk meets them, and the parent each gives each node: None
    # for the first, whose parent is the base
    LINKS = ((1, None), (2, 3), (None, None), (4, None), (None, None))
    PARENTS = (None, 0, 1, 0, 3)

    @classmethod
    def setUpClass(cls):
        cls.bodies = both()

    def keys(self, rand, count, frames, factor):
        """count keys of factor from frame 0 to frames - 1, as words: positions, angles whose third lies from
        0x2000 to 0x3000, so that no turn is 0, or scales."""
        between = sorted(rand.sample(range(1, frames - 1), min(count - 2, frames - 2)))
        found = []
        for keyframe in [0, *between, frames - 1]:
            if factor == 1:
                found += [keyframe, rand.randint(-0x10000, 0x10000) & sh4.WORD,
                          rand.randint(-0x10000, 0x10000) & sh4.WORD, rand.randint(0x2000, 0x3000)]
            elif factor == 0:
                found += [keyframe, *(bits(rand.uniform(-100.0, 100.0)) for _ in range(3))]
            else:
                found += [keyframe] + [bits(rand.uniform(0.25, 4.0))] * 3
        return found

    def tree(self, rand, factors, frames):
        """The tree's words from TREE, and for each node whether it turns."""
        words = {}
        keys = self.KEYS

        def put(address, values):
            for i, word in enumerate(values):
                words[address + 4 * i] = word

        put(self.TREE, [self.OBJECTS, self.TREE + 8, self.RECORDS, frames, (factors << 16) | (1 << factors) - 1])
        turns = []
        for node, (child, sibling) in enumerate(self.LINKS):
            flags = rand.randrange(8)
            own = [bits(rand.uniform(-100.0, 100.0)) for _ in range(3)]
            own += [rand.randint(-0x10000, 0x10000) & sh4.WORD for _ in range(2)] + [rand.randint(0x2000, 0x3000)]
            own += [bits(rand.uniform(0.25, 4.0))] * 3
            put(self.OBJECTS + 52 * node, [flags, 0, *own, *(0 if link is None else self.OBJECTS + 52 * link
                                                              for link in (child, sibling))])
            record, counts = [], []
            for factor in range(factors):
                if rand.random() < 0.25:
                    record.append(0)
                    counts.append(0)
                    continue
                found = self.keys(rand, rand.randint(2, 5), frames, factor)
                put(keys, found)
                record.append(keys)
                counts.append(len(found) // 4)
                keys += 4 * len(found)
            put(self.RECORDS + 4 * 2 * factors * node, record + counts)
            turns.append(record[1] != 0 or not flags & 2)
        top = max(words) + 4
        return [words.get(at, 0) for at in range(self.TREE, top, 4)], turns

    def view(self, rand):
        """A matrix of a turn, scaled alike along each axis from 0.01 to 100, and a move, as bits."""
        scale = 10 ** rand.uniform(-2, 2)
        found = [v * scale for row in turn(rand) for v in (*row, 0.0)]
        return [bits(v) for v in found] + [bits(rand.uniform(-20000.0, 20000.0)) for _ in range(3)] + [bits(1.0)]

    def test_poses_each_node_within_2_11_of_its_rows(self):
        found, floats = [], Floats(81)
        rand = floats.random
        for case in range(256):
            factors, frames = 2 + case % 2, rand.choice((2, 3, 10, 30, 120))
            tree, turns = self.tree(rand, factors, frames)
            kind = case % 6
            frame = (float(rand.randrange(frames)) if kind == 0 else frames - 1 + rand.random() if kind == 1
                     else rand.uniform(0.0, frames - 1))
            node = rand.randrange(len(self.LINKS))
            base = self.GIVEN if case % 3 == 0 else 0
            out = 0 if case % 4 == 3 else self.OUT
            entry = [floats.any() for _ in range(16 * self.ROOM)]
            given = [('_stack_size_', [1]), ('_max_stack_size_', [self.ROOM]), ('_nj_current_matrix_ptr_', [self.BASE]),
                     (self.BASE, entry), (self.TREE, tree),
                     ('pose_matrices', [0] * 16 * len(self.LINKS)), ('pose_count', [0]), ('pose_limit', [0])]
            view = self.view(rand) if base else None
            given += [(base, view)] if base else []
            xmtrx = self.view(rand)
            start = view or xmtrx
            near = Posed(2 ** -11, [value(w) for w in start[12:15]], self.PARENTS)
            # the stack and the copy hold copies, which copies() compares
            outputs = [('the result', Register(0), EXACT), ('the count', Memory('pose_count', 1), EXACT),
                       ('the limit', Memory('pose_limit', 1), EXACT),
                       ('the poses', Memory('pose_matrices', 16 * len(self.LINKS)), near),
                       ('the stack', Memory(self.BASE, 16 * self.ROOM), None),
                       ('the size', Memory('_stack_size_', 1), EXACT),
                       ('the top', Memory('_nj_current_matrix_ptr_', 1), EXACT)]
            outputs += [('the copy', Memory(out, 16), None)] if out else []
            flips = sum(turns[:node + 1]) % 2 == 1
            said = (f'pose_action {case}, {factors} factors, frame {frame} of {frames}, node {node}, base {base:#x}, '
                    f'out {out:#x}')
            differences, runs = beside(self.bodies, 'pose_action', floats, (base, self.TREE, node, out), given, xmtrx,
                                       front={4: bits(frame)}, outputs=outputs, flips=flips, said=said)
            found += differences + self.copies(runs, entry, {'XMTRX': xmtrx, 'the base': view}, node, out, said)
        self.assertEqual(found[:5], [])

    def copies(self, runs, entry, given, node, out, said):
        """What differs where pose_action leaves copies of matrices. Each slot of the stack holds, in the disc's run,
        the words it held on entry, a matrix of given's, by name, or a node's matrix; in make dc's run, slots 0 and 1
        hold XMTRX on entry (written once by pose_action's njPushMatrix(NULL)) and slots 2 and above stay untouched as
        they were on entry (pose_node reloads parent matrices from pose_matrices instead of pushing the stack). The copy
        holds the node's matrix in each run."""
        held = {}
        for name, run in runs.items():
            symbols = self.bodies[name][1]
            poses = Memory('pose_matrices', 16 * len(self.LINKS)).read(run, symbols)
            held[name] = ([poses[at:at + 16] for at in range(0, len(poses), 16)],
                          Memory(self.BASE, 16 * self.ROOM).read(run, symbols),
                          Memory(out, 16).read(run, symbols) if out else None)
        found = [f'{said}: the {name} run copies out other than node {node}\'s matrix'
                 for name, (poses, _, copy) in held.items() if out and copy != poses[node]]
        (poses, stack, _), (_, theirs, _) = held['shipped'], held['port']
        for at in range(0, len(stack), 16):
            sources = [('its words on entry', entry[at:at + 16])]
            sources += [(name, words) for name, words in given.items() if words]
            sources += [(f'node {n}\'s matrix', poses[n]) for n in range(len(poses))]
            if not any(shipped == stack[at:at + 16] for _, shipped in sources):
                found.append(f'{said}: stack slot {at // 16} holds none of the matrices the disc\'s run copies')
            expected_name, expected = (('XMTRX', given['XMTRX']) if at < 32
                                       else ('its words on entry', entry[at:at + 16]))
            if theirs[at:at + 16] != expected:
                found.append(f'{said}: stack slot {at // 16} holds other than {expected_name} in make dc\'s run')
        return found


class Normals(unittest.TestCase):
    """make dc's model_calc_point_normals walks a model of 32 points or fewer, in strips alone, once: each triangle
    adds its normal, read from its meshset's first as on the disc, once to each point it names, and each sum then
    takes its count's reciprocal by SH4ZAM's shz_invf_fsrra, FSRRA of the count's square. The disc's walks every
    strip once for each point and divides by FDIV. A larger model takes the shipped walk in both. On models of 1 to
    40 points in one to three meshsets of one to four strips each, of 0 to 8 points, whose strips repeat a point,
    name points past the model's and leave a point out: each normal must lie within 2^-20 of its largest part in the
    disc's; 4,000 runs found none past 2^-21.9. A point no triangle names takes NaNs in both, 0 / 0 on the disc and
    0 times FSRRA's infinity in make dc's. A walk that adds a triangle's normal twice to a point it names twice lies
    outside the tolerance."""

    # the model, its meshsets, their face normals, their strips and its point normals
    MODEL = MATRICES + 0x1000
    MESHSETS, FACES, STRIPS, NORMALS = MODEL + 0x40, MODEL + 0x100, MODEL + 0x300, MODEL + 0x400
    NEAR = Within(relative=2 ** -20, group=3)

    @classmethod
    def setUpClass(cls):
        cls.bodies = both()

    def model(self, rand, points, left):
        """The model's words from MODEL, its strips naming any point to two past the last but left."""
        words = {}

        def put(address, values):
            for i, word in enumerate(values):
                words[address + 4 * i] = word

        named = [point for point in range(points + 2) if point != left]
        meshsets, strips = rand.randint(1, 3), self.STRIPS
        for meshset in range(meshsets):
            count, halves = rand.randint(1, 4), []
            for _ in range(count):
                length = rand.randint(0, 2) if rand.random() < 0.1 else rand.randint(3, 8)
                # a strip of fewer than 2 points still holds 2 indices
                strip = [rand.choice(named) for _ in range(max(length, 2))]
                if rand.random() < 0.5:
                    # a point again, beside itself or a step later
                    at = rand.randrange(1, len(strip))
                    strip[at] = strip[at - rand.randint(1, min(2, at))]
                halves += [length | rand.choice((0, 0x8000)), *strip]
            # the index past the last strip, which the disc's walk reads, and the half that ends the word
            halves += [0] * (2 if len(halves) % 2 == 0 else 1)
            faces = self.FACES + 0x60 * meshset
            put(faces, [bits(rand.uniform(-1.0, 1.0)) for _ in range(3 * 8)])
            put(strips, [halves[i] | halves[i + 1] << 16 for i in range(0, len(halves), 2)])
            # a strip meshset of material meshset: its type and count, its strips, no attributes, its normals, and
            # no colors or texture coordinates
            put(self.MESHSETS + 24 * meshset, [count << 16 | 0xC000 | meshset, strips, 0, faces, 0, 0])
            strips += 2 * len(halves)
        put(self.MODEL, [0, self.NORMALS, points, self.MESHSETS, 0, meshsets, 0, 0, 0, 0])
        top = max(words) + 4
        return [words.get(at, 0) for at in range(self.MODEL, top, 4)]

    def test_gives_each_point_the_disc_s_normal_within_2_20(self):
        found, floats, left = [], Floats(82), []
        rand = floats.random
        for case in range(96):
            points = rand.randint(33, 40) if case % 8 == 7 else 32 if case % 8 == 6 else rand.randint(1, 32)
            out = rand.randrange(points)
            given = [(self.MODEL, self.model(rand, points, out)),
                     (self.NORMALS, [floats.any() for _ in range(3 * points)])]
            differs, runs = beside(self.bodies, 'model_calc_point_normals', floats, (self.MODEL,), given,
                                   outputs=[('the normals', Memory(self.NORMALS, 3 * points), self.NEAR)],
                                   said=f'model_calc_point_normals {case}, {points} points')
            found += differs
            left.append(all(sh4.nan(word) for run in runs.values()
                            for word in run.words(self.NORMALS + 12 * out, 3)))
        self.assertEqual(found[:5], [])
        self.assertTrue(all(left))


class Ninja(unittest.TestCase):
    """Ninja's functions whose port takes SH4ZAM's routines for its divisions and roundings, beside the disc's.

    njTan: make dc's multiplies FSCA's sine by SH4ZAM's shz_invf of its cosine, FSRRA of the cosine's square with its
    sign put back, where the disc's divides by FDIV. At every Angle the tangent lies within 2^-20 of the disc's; 65,536
    runs found none past 2^-22. At each quarter turn FSCA's cosine is +0, and both give an infinity of the sine's
    sign.

    njRoundOff: make dc's rounds toward zero by SH4ZAM's shz_truncf, FTRC and FLOAT, where the disc's takes the
    runtime's floorf of n's magnitude, negated for n below 0. On fractions and whole numbers of either sign, zeros,
    denormals, 2^23 and past it, infinities and NaNs, both give the same bits but in three places: +0 where the disc's
    gives -0, for n between -1 and 0; n itself from 2^31 to 2^32 in size, where the disc's floorf gives 2^31 - 128 of
    n's sign; and a NaN of n's bits, where the disc's gives a NaN of its own. The disc's alone stores errno, for an
    infinity or a NaN.

    njGenerateFogTable3: make dc's fills the table by SH4ZAM's shz_invf_fsrra and shz_divf_fsrra where the disc's
    divides by FDIV, and counts the entries farther than n by FDIV, as the disc's does. On every caller's n and f, the
    tie of n with an entry's distance among them, and on n and f at random, the density word it writes and the count
    of entries above 0 are the disc's, and each entry lies within 2^-19 of the disc's, so its byte, entry times 255
    truncated, a step from it at most; 599 runs found none past 2^-21."""

    # where the runs put the fog table
    TABLE = MATRICES + 0x1000

    @classmethod
    def setUpClass(cls):
        cls.bodies = both()

    def test_tan_lies_within_2_20_of_the_disc_s_and_gives_its_infinities(self):
        found, floats, worst = [], Floats(83), 0.0
        near = Within(relative=2 ** -20)
        for angle in range(0x10000):
            # FSCA reads FPUL's low sixteen bits, so a word past them turns no further
            given = angle | floats.random.getrandbits(16) << 16 if angle % 64 == 7 else angle
            differs, runs = beside(self.bodies, 'njTan', floats, (given,),
                                   outputs=[('the tangent', Front(0), near)], said=f'njTan {given:#x}')
            found += differs
            shipped, port = runs['shipped'].front[0], runs['port'].front[0]
            if finite(shipped) and finite(port) and value(shipped):
                worst = max(worst, abs(value(port) / value(shipped) - 1))
            if angle in (0x4000, 0xC000):
                found += [] if port == shipped == (sh4.INFINITY | (angle & 0x8000) << 16) else \
                    [f'njTan {angle:#x}: shipped {shipped:#010x}, port {port:#010x}']
        self.assertEqual(found[:5], [])
        self.assertLess(worst, 2 ** -20)

    def test_round_off_gives_the_disc_s_bits_but_a_zero_s_sign_past_2_31_and_a_nan(self):
        floats = Floats(84)
        rand = floats.random
        given = [0, sh4.SIGN, 1, 1 | sh4.SIGN, 0x007FFFFF, 0x807FFFFF, sh4.INFINITY, sh4.INFINITY | sh4.SIGN,
                 sh4.NAN, sh4.NAN | sh4.SIGN, 0x7FC00000, 0xFFC00000, sh4.LARGEST, sh4.LARGEST | sh4.SIGN]
        given += [bits(sign * v) for sign in (1.0, -1.0) for v in
                  (0.25, 0.5, 0.999, 1.0, 1.5, 2.0, 2.5, 3.75, 99.5, 2.0 ** 23 - 0.5, 2.0 ** 23, 2.0 ** 23 + 2,
                   2.0 ** 24, 1e9, 2.0 ** 31 - 128, 2.0 ** 31, 3e9, 2.0 ** 32 - 256, 2.0 ** 32, 1e20)]
        given += [bits(rand.uniform(-1.0, 1.0) * 10 ** rand.uniform(-3, 9)) for _ in range(300)]
        found = []
        for word in given:
            n = value(word)
            differs, runs = beside(self.bodies, 'njRoundOff', floats, (), front={4: word},
                                   outputs=[('the result', Front(0), None), ('errno', Memory('_errno', 1), None)],
                                   said=f'njRoundOff {word:#010x}')
            found += differs
            shipped, port = runs['shipped'].front[0], runs['port'].front[0]
            if sh4.nan(word):
                wanted = (sh4.nan(shipped), port)
                held = (True, word)
            elif -1.0 < n < 0.0 and word & 0x7F800000:
                wanted, held = (shipped, port), (sh4.SIGN, 0)
            elif finite(word) and 2.0 ** 31 <= abs(n) < 2.0 ** 32:
                wanted, held = (shipped, port), (bits(math.copysign(2.0 ** 31 - 128, n)), word)
            else:
                wanted, held = port, shipped
            if wanted != held:
                found.append(f'njRoundOff {word:#010x}: shipped {shipped:#010x}, port {port:#010x}')
        self.assertEqual(found[:5], [])

    def test_fog_table_lies_within_2_19_of_the_disc_s_and_counts_as_it_does(self):
        floats = Floats(85)
        rand = floats.random
        # each caller's n and f, Icecap's bands, Windy Valley's storm, Sky Deck's blend and the Mirror room's far
        # fog among them, the tie of -10 with -1200 / 120, and n and f at random
        cases = [(-7000.0, -8000.0), (-350.0, -950.0), (-550.0, -850.0), (-550.0, -800.0), (-5000.0, -8000.0),
                 (-400.0, -1500.0), (-80.0, -400.0), (-450.0, -850.0), (-30.0, -2000.0), (-5000.0, -7000.0),
                 (-1900.0, -2400.0), (-1850.0, -2200.0), (-1000.0, -2000.0), (-600.0, -1000.0), (-800.0, -1400.0),
                 (-1200.0, -1600.0), (-10.0, -6500.0), (-10.0, -1200.0), (-10.0, -3000.0), (-10.0, -220.0),
                 (-800.0, -1200.0), (-400.0, -800.0), (-400.0, -600.0), (-2000.0, -3000.0), (-400.0, -1000.0),
                 (0.0, -600.0), (-3500.0, -4000.0), (-300.0, -5000.0), (-10.0, -1600.0), (-550.0, -9600.0),
                 (-850.0, -1200.0), (-500.0, -5000.0), (-500.0, -8000.0), (-800.0, -3000.0), (-10.0, -108.0),
                 (-1250.0, -9999.0), (-1600.0, -1100.0), (-600.0, -100.0), (-70000.0, -80000.0)]
        cases += [(-rand.uniform(0.0, 2000.0), -rand.uniform(100.0, 10000.0)) for _ in range(560)]
        found, worst = [], 0.0
        near = Within(absolute=2 ** -19)
        for n, f in cases:
            n, f = value(bits(n)), value(bits(f))
            differs, runs = beside(self.bodies, 'njGenerateFogTable3', floats, (self.TABLE,),
                                   [(self.TABLE, [floats.any() for _ in range(128)])], front={4: bits(n), 5: bits(f)},
                                   outputs=[('the table', Memory(self.TABLE, 128), near)],
                                   said=f'njGenerateFogTable3 n {n}, f {f}')
            found += differs
            tables = [runs[name].words(self.TABLE, 128) for name in ('shipped', 'port')]
            counted = [sum(1 for word in table if word & ~sh4.SIGN) for table in tables]
            if counted[0] != counted[1]:
                found.append(f'njGenerateFogTable3 n {n}, f {f}: {counted[0]} entries above 0 on the disc, '
                             f'{counted[1]} in make dc')
            worst = max([worst] + [abs(value(a) - value(b)) for a, b in zip(*tables) if finite(a) and finite(b)])
        self.assertEqual(found[:5], [])
        self.assertLess(worst, 2 ** -19)


class Copies(unittest.TestCase):
    """make dc's njMemCopy4, which copies by SH4ZAM's shz_memcpy4 for a count above 0, njMemCopy, which calls memcpy,
    njMemCopy2, the shipped C, and fill_bytes, which calls memset, beside the disc's loops: on counts from 1 to 300
    elements, from addresses on each boundary the element allows, in blocks apart, and for njMemCopy and njMemCopy2
    in blocks that overlap with the copy below its source or at it, the memory each leaves is the disc's, byte for
    byte, and so are the registers and floats a callee keeps. shz_memcpy4 takes no blocks that overlap, and no caller
    of njMemCopy4 passes them."""

    SOURCE, TARGET = MATRICES, MATRICES + 0x1000
    # the bytes each copy's elements take, and whether it takes blocks that overlap
    SIZES = {'njMemCopy': (1, True), 'njMemCopy2': (2, True), 'njMemCopy4': (4, False)}

    @classmethod
    def setUpClass(cls):
        cls.bodies = both()

    def block(self, start, count):
        """The words from the one start lies in to the one the count bytes from it end in."""
        first = start & -4
        return Memory(first, (start + count + 3 - first) // 4)

    def test_copies_leave_the_disc_s_bytes(self):
        floats = Floats(80)
        for function, (size, overlaps) in self.SIZES.items():
            found = []
            for case in range(160):
                count = case + 1 if case < 64 else floats.random.randint(1, 300)
                source = self.SOURCE + 0x40 + size * floats.random.randint(0, 31 // size)
                target = self.TARGET + size * floats.random.randint(0, 31 // size)
                if case % 8 == 7 and overlaps:
                    # a block that overlaps the source, below it or at it
                    target = source - size * floats.random.randint(0, 8)
                given = [(self.SOURCE, [floats.any() for _ in range(0x500 // 4)]),
                         (self.TARGET, [floats.any() for _ in range(0x500 // 4)])]
                found += beside(self.bodies, function, floats, (target, source, count), given,
                                outputs=[('the copy', self.block(target, count * size), EXACT)],
                                said=f'{function}({target:#x}, {source:#x}, {count})')[0]
            with self.subTest(function=function):
                self.assertEqual(found[:5], [])

    def test_fill_bytes_leaves_the_disc_s_bytes(self):
        floats, found = Floats(81), []
        for case in range(160):
            count = case + 1 if case < 64 else floats.random.randint(1, 300)
            start = self.TARGET + floats.random.randint(0, 31)
            fill = floats.random.choice((0, 0xFF, floats.random.randint(0, 0xFFFF)))
            given = [(self.TARGET, [floats.any() for _ in range(0x200 // 4)])]
            found += beside(self.bodies, 'fill_bytes', floats, (start, fill, count), given,
                            outputs=[('the fill', self.block(start, count), EXACT)],
                            said=f'fill_bytes({start:#x}, {fill:#x}, {count})')[0]
        self.assertEqual(found[:5], [])


class Copier(sh4.Machine):
    """A Machine that records how a run copies: the address and size of each store from its first instruction on, how
    many times it enters memcpy, the most calls it holds open at once, and whether it runs _shz_memcpy128_sh4_ and a
    MOVCA.L. The disc's image names no symbol, so only make dc's run counts its entries."""

    def __init__(self, image):
        super().__init__(image)
        self.entry = image.symbols.get('memcpy')
        self.lines = image.symbols.get('shz_memcpy128_sh4_')
        self.stepping = False
        self.stores, self.ran = [], set()
        self.entered = self.open = self.deepest = 0

    def store(self, address, value, size):
        if self.stepping:
            self.stores.append((address, size))
        super().store(address, value, size)

    def step(self, pc):
        self.stepping = True
        self.entered += pc == self.entry
        if pc == self.lines:
            self.ran.add('_shz_memcpy128_sh4_')
        if self.image.instruction(pc)[0] == 'movca.l':
            self.ran.add('movca.l')
        taken = super().step(pc)
        if taken and taken[0] == 'call':
            self.open += 1
            self.deepest = max(self.deepest, self.open)
        elif taken and taken[0] == 'return':
            self.open -= 1
        return taken


class Memcpy(unittest.TestCase):
    """make dc's memcpy beside the disc's, which copies bytes, and copies blocks that overlap as memmove does: from
    source and destination addresses on any of a line's 32 bytes, of 0 to 300 bytes, 1,152 and 2,048, in blocks apart,
    in blocks that overlap either way, from a block to itself, and to and from video memory through P2, outside system
    RAM, the memory each leaves is the disc's, byte for byte, and so are the result, the destination, and the registers
    and floats a callee keeps, XMTRX among them. A line MOVCA.L claims shows poison where no store follows. memcpy runs
    at most twice in a copy, the second time called from shz_memcpy for a source off 4, with at most two calls open at
    once. Outside system RAM, and where the blocks overlap, it stores the copy a byte at a time, as the disc does. The
    cases run SH4ZAM's copy of four lines, its MOVCA.Ls and the second run of memcpy."""

    SOURCE, TARGET = MATRICES, MATRICES + 0x1000
    # video memory through P2, which isn't system RAM
    VIDEO = 0xA5000000

    @classmethod
    def setUpClass(cls):
        cls.bodies = both()

    def cases(self, floats):
        """Each case: (target, source, count, whether the port may store more than a byte at a time)."""
        pick = floats.random.randint
        found = [(self.TARGET + pick(0, 31), self.SOURCE + pick(0, 31), count, True) for count in range(0, 301, 3)]
        found += [(self.TARGET + to, self.SOURCE + 4 * pick(0, 7), count, True)
                  for count in (256, 257, 300, 1152, 2048) for to in (0, 1, 2, 4, 8, 24, 31)]
        for gap in (1, 2, 4, 31, 100, 299):
            for sign in (1, -1):
                source = self.SOURCE + 0x400 + pick(0, 31)
                found.append((source + sign * gap, source, pick(gap, 300), False))
        found += [(self.SOURCE + 0x40 + start, self.SOURCE + 0x40 + start, count, False)
                  for start, count in ((0, 0), (1, 5), (0, 64), (3, 300))]
        for count in (3, 64, 300, 1152):
            found.append((self.VIDEO + pick(0, 31), self.SOURCE + 4 * pick(0, 7), count, False))
            found.append((self.TARGET + 4 * pick(0, 7), self.VIDEO + pick(0, 31), count, False))
        return found

    def block(self, start, count):
        """The words from the one start lies in to the one the count bytes from it end in."""
        first = start & -4
        return Memory(first, (start + count + 3 - first) // 4)

    def test_memcpy_leaves_the_disc_s_bytes(self):
        floats, found, ran, again = Floats(82), [], set(), 0
        for to, source, count, wide in self.cases(floats):
            said = f'memcpy({to:#x}, {source:#x}, {count})'
            given = [(self.SOURCE, [floats.any() for _ in range(0x1000 // 4)]),
                     (self.TARGET, [floats.any() for _ in range(0x1000 // 4)]),
                     (self.VIDEO, [floats.any() for _ in range(0x900 // 4)])]
            differences, runs = beside(self.bodies, 'memcpy', floats, (to, source, count), given,
                                       outputs=[('the copy', self.block(to, count), EXACT),
                                                ('the result', Register(0), EXACT)], said=said, machine=Copier)
            found += differences
            port = runs['port']
            ran |= port.ran
            again += port.entered == 2
            if port.entered > 2 or port.deepest > 2:
                found.append(f'{said}: runs memcpy {port.entered} times, with {port.deepest} calls open at once')
            wider = [(at, size) for at, size in port.stores if to <= at < to + count and size > 1]
            if wider and not wide:
                found.append(f'{said}: stores {wider[0][1]} bytes at {wider[0][0]:#x}, where the disc stores a byte')
        self.assertEqual(found[:5], [])
        self.assertEqual(ran, {'_shz_memcpy128_sh4_', 'movca.l'})
        self.assertGreater(again, 0)


class Divide(unittest.TestCase):
    """make dc's division of 32-bit integers beside the disc's. GCC's code calls libgcc's __sdivsi3_i4i or
    __udivsi3_i4i for a quotient of R4 by R5 in R0, and make dc's link binds each call to engine/dc/divide.s's
    wrapper, which gives 0 for a divisor of 0 and otherwise jumps to libgcc's routine. SHC's code calls __divls or
    __divlu, which divide R1 by R0 into R0, and give 0 and set errno for a divisor of 0. For each pair of words, 0 and
    the ends of the range among them, each wrapper gives the disc's quotient, 0 for a divisor of 0. GCC's call takes
    R0, R1, T, PR, MACH and MACL to change, and keeps every other register live across it: each run of a wrapper keeps
    R2 to R15, the floats of both banks, FPUL and FPSCR, returns to its caller, and stores nothing outside its stack."""

    # the ends of the range, the words beside them and beside 0, and small divisors
    WORDS = (0, 1, 2, 3, 7, 10, 0x7FFFFFFF, 0x80000000, 0x80000001, 0xFFFFFFFE, 0xFFFFFFFF)

    @classmethod
    def setUpClass(cls):
        cls.bodies = both()

    def quotients(self, shipped, wrapper, seed):
        (disc, named), (linked, symbols) = self.bodies['shipped'], self.bodies['port']
        floats, found = Floats(seed), []
        for case in range(800):
            a, b = (floats.random.choice(self.WORDS) if case % 2 else floats.any() for _ in range(2))
            if case % 4 == 1:
                b = floats.random.randint(1, 0x10000) * floats.random.choice((1, -1)) & sh4.WORD
            if case % 16 == 3:
                b = 0
            said = f'{wrapper}({a:#x}, {b:#x})'
            run = sh4.Machine(disc)
            run.r = [floats.any() for _ in range(15)] + [STACK]
            run.r[0], run.r[1] = b, a
            run.call(named[shipped])
            registers = [floats.any() for _ in range(15)] + [STACK]
            banks = [[floats.any() for _ in range(16)] for _ in range(2)]
            fpul = floats.any()
            port = sh4.Machine(linked)
            port.r, port.banks, port.fpul = registers[:], [bank[:] for bank in banks], fpul
            try:
                port.call(symbols[wrapper], a, b)
            except sh4.Unmodeled as error:
                found.append(f'{said}: {error}')
                continue
            registers[4:6] = [a, b]
            if port.r[0] != run.r[0]:
                found.append(f'{said}: the disc gives {run.r[0]:#x}, the port {port.r[0]:#x}')
            if b == 0 and port.r[0] != 0:
                found.append(f'{said}: gives {port.r[0]:#x} for a divisor of 0')
            if port.r[2:] != registers[2:]:
                found.append(f'{said}: R2 to R15 {[hex(w) for w in port.r[2:]]}, given '
                             f'{[hex(w) for w in registers[2:]]}')
            if (port.banks, port.fpul, port.fpscr) != (banks, fpul, sh4.GAME):
                found.append(f'{said}: changes the floats, FPUL or FPSCR')
            stray = sorted(at for at in port.written if not STACK - FRAME <= at < STACK)
            if stray:
                found.append(f'{said}: stores at {[hex(at) for at in stray[:4]]}, outside its stack')
        return found

    def test_libgcc_s_routines_raise_an_address_error_for_a_divisor_of_0(self):
        # each reads its table's byte for the divisor, -6 for 0, and loads a word 6 bytes below a table on 4: the
        # address error the wrappers keep a division by 0 from
        linked, symbols = self.bodies['port']
        for routine in ('__sdivsi3_i4i', '__udivsi3_i4i'):
            for dividend in (0, 1, 0x7FFFFFFF, 0x80000000, 0xFFFFFFFF):
                with self.subTest(routine=routine, dividend=dividend):
                    run = sh4.Machine(linked)
                    run.r[15] = STACK
                    with self.assertRaisesRegex(sh4.Unmodeled, r'a load of 4 bytes at 0x[0-9a-f]+, an address error'):
                        run.call(symbols[routine], dividend, 0)

    def test_signed_division_gives_the_disc_s_quotient_and_0_for_a_divisor_of_0(self):
        self.assertEqual(self.quotients('_divls', '__wrap___sdivsi3_i4i', 84)[:5], [])

    def test_unsigned_division_gives_the_disc_s_quotient_and_0_for_a_divisor_of_0(self):
        self.assertEqual(self.quotients('_divlu', '__wrap___udivsi3_i4i', 85)[:5], [])


class Print(unittest.TestCase):
    """make dc's bitmap_print beside the disc's, in the message window: 500 dots wide, a texture of 512 by 64, letters
    2 dots apart and lines 28. A block text starts each line with a bell and a centered text each with a tab, as an
    event's and a hint's do. Each measure takes a width for the bell or the tab after a newline, which the draw passes
    over. The disc's reads it from before font_widths, where font_ascii's last bytes make it 1 dot, and make dc's
    font_width gives that 1 without the read. Each text leaves the disc's pixels and bitmap, byte for byte."""

    BITMAP, TEXT, PIXELS = MATRICES, MATRICES + 0x100, MATRICES - 0x100000
    # EV0002's second text, a block whose second line, led by a bell, is its widest, and EV0029's, two centered lines
    # each led by a tab
    TEXTS = {
        'block': b'\a\x82\xe2\x82\xc1\x82\xc6 \x8c\xa9\x82\xc2\x82\xaf\x82\xbd\x82\xbc\x81B\n\a\x8b\x86\x8b\xc9'
                 b'\x82\xcc\x94j\x89\xf3\x90_\x81w\x83J\x83I\x83X\x81x\x82\xe6\x81c\0',
        'centered': b'\t\x83e\x83C\x83\x8b\x83X\x81I\n\t\x83G\x83b\x83O\x83L\x83\x83\x83\x8a\x83A\x82\xc9\x92\x85'
                    b'\x97\xa4\x82\xbe\x81I\0',
    }

    @classmethod
    def setUpClass(cls):
        cls.bodies = both()

    def words(self, data):
        """data as little-endian words, padded with zeros to a whole word."""
        data += bytes(-len(data) % 4)
        return list(struct.unpack(f'<{len(data) // 4}I', data))

    def window(self):
        """The message window's struct bitmap, as bitmap_init_window sets it up, its pixels at PIXELS: 60 bytes."""
        return self.words(struct.pack('<BxhhHHHHhhhhHIIIIIIIII', 0, 70, 384, 500, 52, 512, 64, 0, 0, 2, 4, 0xFFFF,
                                      0xFFFFFFFF, 0, self.PIXELS, 100, 0, 0, 0, 0, 0))

    def test_block_and_centered_texts_leave_the_disc_s_pixels(self):
        for name, text in self.TEXTS.items():
            with self.subTest(text=name):
                found, _ = beside(self.bodies, 'bitmap_print', Floats(86), (self.BITMAP, self.TEXT),
                                  [(self.BITMAP, self.window()), (self.TEXT, self.words(text))],
                                  outputs=[('the bitmap', Memory(self.BITMAP, 15), EXACT)], said=name)
                self.assertEqual(found[:5], [])


# ninja_zam.h's turns that the modules' code takes in place of a window of the disc's calls, each compiled into a
# function of its own, as make dc compiles game C
MODULE_TURNS = '''\
#include <ninja.h>

void turned_y(NJS_POINT3 *in, NJS_POINT3 *out, Angle ang)
{
    zam_store_vec3(out, zam_turned(ZAM_Y, zam_load_vec3(in), ang));
}

void turned_z(NJS_POINT3 *in, NJS_POINT3 *out, Angle ang)
{
    zam_store_vec3(out, zam_turned(ZAM_Z, zam_load_vec3(in), ang));
}

void turn_zxy(Angle angz, Angle angx, Angle angy)
{
    zam_turn_zxy(angz, angx, angy);
}
'''


class ModuleTurns(unittest.TestCase):
    """ninja_zam.h's zam_turned and zam_turn_zxy, compiled under make dc's flags, beside the windows of the disc's
    calls that the modules' code replaces with them. zam_turned turns a vector about y, as Chaos 4's sickle wave
    places its shapes, and about z, as Chaos 0's wobble sways its points: beside the unit matrix in XMTRX turned by
    njRotateY or njRotateZ, skipped at an angle of 0, then njCalcPoint or njCalcVector, each part must lie within
    2^-20 of the largest of the disc's vector, with XMTRX and FPSCR as they were. zam_turn_zxy turns XMTRX by three
    angles, as Casinopolis's fan bits turn: beside njRotateZ, njRotateX and njRotateY in that order, each skipped at
    an angle of 0, on matrices of the game's kind, each float must lie within 2^-18 of the largest of its row's,
    with FPSCR.FR flipped where an angle isn't 0. A turn about the other axis, or in another order, lies outside
    each."""

    IN, OUT = MATRICES, MATRICES + 0x40
    UNIT = [0x3F800000 if i % 5 == 0 else 0 for i in range(16)]
    NEAR = Within(relative=2 ** -20, group=3)
    ROWS = Within(relative=2 ** -18, group=4)

    @classmethod
    def setUpClass(cls):
        cls.shipped = both()['shipped']
        cls.directory = tempfile.TemporaryDirectory()
        root = Path(cls.directory.name).resolve()
        (root / 'turns.c').write_text(MODULE_TURNS)
        test_ld.run('bin/sh-elf-gcc', *test_ld.flags(), '-Isdk/include', '-Isrc', '-I.', '-nostdlib',
                    '-Wl,-e,_turned_y', '-o', str(root / 'turns.elf'), str(root / 'turns.c'), root=ROOT)
        cls.port = sh4.Image.linked(test_ld.TOOLCHAIN / 'bin/sh-elf-objdump', root / 'turns.elf')

    @classmethod
    def tearDownClass(cls):
        cls.directory.cleanup()

    def vectors(self, axis, port, count=256):
        """What differs in count runs of the port's function port, at an angle and a vector of the game's sizes,
        beside the disc's window that turns about axis."""
        image, symbols = self.shipped
        floats = Floats(90 + 'YZ'.index(axis))
        found = []
        for case in range(count):
            angle = 0 if case % 16 == 0 else floats.angle()
            vector = [bits(floats.random.uniform(-2000.0, 2000.0)) for _ in range(3)]
            if case % 4 == 1:
                vector[1:] = [0, 0]
            said = f'{port} {case}, angle {angle:#x}, vector {[hex(w) for w in vector]}'
            runs = []
            for name, (body, at) in (('shipped', (image, symbols)), ('port', (self.port, self.port.symbols))):
                run = sh4.Machine(body)
                run.r[15] = STACK
                run.banks = [[floats.any() for _ in range(16)], self.UNIT[:]]
                run.put(self.IN, vector)
                run.put(self.OUT, [0, 0, 0])
                if name == 'shipped':
                    run.put(at['_nj_matrix_flag_'], [0])
                    if angle:
                        run.call(at[f'njRotate{axis}'], 0, angle)
                    run.call(at['njCalcPoint' if axis == 'Y' else 'njCalcVector'], 0, self.IN, self.OUT)
                else:
                    run.call(at[port], self.IN, self.OUT, angle)
                runs.append(run)
            shipped, ported = (run.words(self.OUT, 3) for run in runs)
            found += [f'{said}: part {i}: shipped {shipped[i]:#010x}, port {ported[i]:#010x}'
                      for i in self.NEAR.differs(shipped, ported)]
            if runs[1].xmtrx != self.UNIT or runs[1].fpscr != runs[0].fpscr:
                found.append(f'{said}: changes XMTRX or FPSCR')
        return found

    def test_turns_a_vector_about_y_as_the_sickle_s_window_does(self):
        self.assertEqual(self.vectors('Y', 'turned_y')[:5], [])

    def test_turns_a_vector_about_z_as_the_wobble_s_window_does(self):
        self.assertEqual(self.vectors('Z', 'turned_z')[:5], [])

    def test_tells_the_other_axis(self):
        self.assertNotEqual(self.vectors('Y', 'turned_z', 16), [])
        self.assertNotEqual(self.vectors('Z', 'turned_y', 16), [])

    def matrices(self, order, count=512):
        """What differs in count runs of the port's turn_zxy beside the disc's single turns, in order, each skipped
        at an angle of 0."""
        image, symbols = self.shipped
        floats = Floats(92)
        found = []
        for case in range(count):
            angles = (0, 0, 0) if case == 0 else tuple(floats.angle() for _ in range(3))
            if case % 8 == 1:
                angles = tuple(angle if floats.random.random() < 0.5 else 0 for angle in angles)
            matrix = floats.matrix('game')
            said = f'turn_zxy {case}, angles {[hex(a) for a in angles]}'
            front = [floats.any() for _ in range(16)]
            shipped = sh4.Machine(image)
            shipped.r[15] = STACK
            shipped.banks = [front[:], matrix[:]]
            for axis in order:
                angle = angles['ZXY'.index(axis)]
                if angle:
                    shipped.call(symbols[f'njRotate{axis}'], 0, angle)
            port = sh4.Machine(self.port)
            port.r[15] = STACK
            port.banks = [front[:], matrix[:]]
            port.call(self.port.symbols['turn_zxy'], *angles)
            found += [f'{said}: XMTRX {i}: shipped {shipped.xmtrx[i]:#010x}, port {port.xmtrx[i]:#010x}'
                      for i in self.ROWS.differs(shipped.xmtrx, port.xmtrx)]
            if (port.fr != shipped.fr) != any(angle & sh4.WORD for angle in angles):
                found.append(f'{said}: FPSCR.FR: shipped {shipped.fr}, port {port.fr}')
        return found

    def test_turns_xmtrx_as_the_fan_bits_three_turns_do(self):
        self.assertEqual(self.matrices('ZXY')[:5], [])

    def test_tells_the_other_order(self):
        self.assertNotEqual(self.matrices('YXZ', 16), [])
