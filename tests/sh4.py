"""A reading of the SH-4's instruction set, enough to run linked code as sh-elf-objdump prints it: the console's from
the disc's 1ST_READ.BIN, and make dc's from build/dc's final.elf. It is no console: it runs what the SH7750 manual says
each instruction does, as this file reads the manual, and a console that does otherwise goes unseen. tests/test_sh4.py
compares what a run leaves: a move and the state a function keeps exactly, and a float the port computes another way
within a tolerance.

It knows these instructions, and any other stops a run and names itself:

- moves, loads and stores: MOV, MOV.L, MOV.W, MOV.B and MOVA;
- integers: ADD, ADDC, SUB, SUBC, NEG, NEGC, AND, OR, XOR, NOT, TST, CMP/EQ, CMP/HS, CMP/GE, CMP/HI, CMP/GT, CMP/PL,
  CMP/PZ, CMP/STR, DT, MOVT, CLRT, SETT, EXTU.B, EXTU.W, EXTS.B, EXTS.W, SWAP.B, SWAP.W and XTRCT;
- shifts: SHLL, SHLR, SHAL, SHAR, the shifts of two, eight and sixteen bits, SHLD, SHAD, ROTL, ROTR, ROTCL and ROTCR;
- products: MUL.L, MULS.W, MULU.W, DMULS.L, DMULU.L and CLRMAC, into MACH and MACL;
- the steps of a division: DIV0U, DIV0S and DIV1, through SR's Q, M and T;
- branches: BT and BF, and BT/S, BF/S, BRA, BRAF, BSR, BSRF, JMP, JSR and RTS with their delay slots;
- the system registers: LDS, STS, LDS.L and STS.L of PR, MACH, MACL, FPUL and FPSCR;
- PREF, MOVCA.L and NOP;
- float moves: FMOV and FMOV.S, FLDS and FSTS, FLDI0 and FLDI1;
- float arithmetic: FNEG, FABS, FADD, FSUB, FMUL, FDIV, FMAC, FSQRT, FCMP/EQ, FCMP/GT, FTRC and FLOAT;
- the vector unit: FSCA, FSRRA, FIPR and FTRV;
- the banks: FRCHG and FSCHG.

A load or a store addresses memory at @Rn, @-Rn, @Rn+, @(disp,Rn) or @(R0,Rn), or at the address objdump gives a load
from a pool. A load or a store off its size's boundary, which is an address error on the console, stops a run, and so
does a load of a byte that no store wrote and the image doesn't hold. A PREF of the store queues' area stops a run too,
as it would write memory this reading doesn't follow.

MOVCA.L stores R0 and claims the 32-byte line of the operand cache that holds its address without reading the
line from memory, so on a miss the line's other bytes hold whatever the cache held. This reading takes that miss:
it stores POISON to each of those bytes, as a store that a caller's memory compares, and a load of one before a
store replaces it stops a run.

FPSCR.FR names banks[FR] FR0 to FR15 and the other bank XF0 to XF15, which is XMTRX. FPSCR.SZ decides whether FMOV
moves one float or a pair: DRn is FRn and FRn+1, and XDn is XFn and XFn+1, which sh-elf-objdump spells as FRn+1. A
pair's FRn moves from and to the lower address, as SH4ZAM's paired loads of a float matrix take it. FRCHG, FSCHG and
LDS to FPSCR change FR and SZ. Each float instruction but a move runs only under the game's FPSCR, H'40001
(engine/numeric/play_math.h): RM rounds toward zero, DN takes a denormal for a zero of its sign, PR is clear, so each
works in single floats, and no exception is enabled. Under any other RM, DN, PR or enable bit one stops a run. FPSCR's
cause and flag fields keep what LDS gave them: no instruction here sets them, where the console's do.

The arithmetic is play math's console build (engine/numeric/math.c with SA_NUMERIC_CONSOLE), in Python: each result
is the exact one, rounded toward zero, a result past the largest float is the largest, and one below the least normal
float is a zero of its sign. A NaN operand, an infinity less an infinity, a zero times an infinity, 0/0, an infinity
over an infinity and the root of a negative float give the console's one NaN, H'7FBFFFFF. FTRC gives H'80000000 for a
NaN, and the nearest end of the range for a float past it. tests/test_sh4.py holds each to math.c, compiled on the host.

FSCA, FSRRA, FIPR and FTRV are engine/numeric/sh4_fpu_approx.h's model of the silicon, in Python, rounding toward
zero, with the coefficient tables read from the header. That header says its model gave a Dreamcast's bits for every
input it was tried on, and tests/test_sh4.py holds this port to the header. FIPR and FTRV are four truncated Booth
products, aligned and added, and the sum rounded once. FIPR FVm,FVn takes FVm as the multiplicand and recodes FVn.
FTRV takes the vector as the multiplicand and recodes the matrix's element, so its row i is FIPR of the vector, as
FVm, and XMTRX's row i, as FVn. The multiplier is not symmetric, so the roles can change a result's bits."""

import functools
import math
import re
import subprocess
from pathlib import Path

import elf

# the header whose model of FSCA, FSRRA, FIPR and FTRV this file runs, and whose coefficient tables it reads
HEADER = Path(__file__).resolve().parents[1] / 'engine/numeric/sh4_fpu_approx.h'

# the bits of a single float's sign, the console's one NaN, which each operation gives for any NaN, an infinity, and
# the largest float, which an overflow rounds toward zero to
SIGN = 0x80000000
NAN = 0x7FBFFFFF
INFINITY = 0x7F800000
LARGEST = 0x7F7FFFFF
# the most and the least a word holds as a signed number, and the bits of a word
MOST = 0x7FFFFFFF
LEAST = 0x80000000
WORD = 0xFFFFFFFF
# FPSCR's fields: the bits LDS can set, FR and SZ, and the fields a float instruction here runs only as the game sets
# them, RM, the enables, DN and PR, with the game's
FPSCR = 0x003FFFFF
FR = 0x00200000
SZ = 0x00100000
FOLLOWED = 0x000C0F83
GAME = 0x00040001
# PR's value while a run's first function runs, which its RTS returns to
RETURNED = 0xFFFFFFFE
# the byte MOVCA.L leaves in each byte of its line but the four it stores, and the size of that line
POISON = 0xA5
LINE_BYTES = 32
# the store queues' area, where a PREF writes a queue to memory
QUEUES = range(0xE0000000, 0xE4000000)
# how many bytes of an image objdump lists at a time, from a multiple of it
WINDOW = 0x200
# an instruction's line in sh-elf-objdump's output: its address, its two bytes, its mnemonic and its operands
LINE = re.compile(r'\s*([0-9a-f]+):\t([0-9a-f]{2}) ([0-9a-f]{2})\s*\t(\S+)\s*(.*)')
# a comma between operands, not one inside @(disp,Rn)
OPERANDS = re.compile(r',(?![^(]*\))')
# an operand that names a register, R4, FR4, DR4, XD4 or FV4, or as @R4 the address a jump, a call or a prefetch takes
REGISTER = re.compile(r'@?(?:r|fr|dr|xd|fv)(\d+)')
# the memory operands a load or a store takes: the address objdump gives a load from a pool, @Rn, @-Rn and @Rn+,
# @(disp,Rn) and @(R0,Rn)
POOL = re.compile(r'[0-9a-f]+')
MOVED = re.compile(r'@(-)?r(\d+)(\+)?')
DISPLACED = re.compile(r'@\((\d+),r(\d+)\)')
INDEXED = re.compile(r'@\(r0,r(\d+)\)')


class Unmodeled(Exception):
    """An instruction, an operand or an access this reading doesn't cover."""


def array(rec, mul):
    """sh4_fpu__arr: the truncated Booth radix-4 array's product of rec, the recoded operand, and mul, the
    multiplicand, before the rounding constant every product register adds. Python's >> of a negative number is
    the header's arithmetic shift."""
    low = rec & 0x3FFFF
    total = (rec - (low - (0x40000 if low & 0x20000 else 0))) * mul
    bits = low << 1
    carry = parity = 0
    for k in range(9):
        digit = (bits & 1) + (bits >> 1 & 1) - 2 * (bits >> 2 & 1)
        size = abs(digit) * mul
        row = (~size if digit < 0 else size) << 2 * k
        total += (row >> 16) * 65536
        if k < 3:
            carry += row >> 15 & 1
        if k >= 6:
            parity ^= row >> 16 & 1
        bits >>= 2
    if carry >= 2:
        total += 65536
    if parity:
        total -= 65536
    return total


def dot(mul, rec, toward_zero=True):
    """sh4_fipr__dot with FPSCR.DN set: the inner product of four floats, as bits, of mul, the multiplicands, and
    rec, the recoded operands, rounded toward zero or else to nearest."""
    nan = positive = negative = 0
    first = (mul[0] ^ rec[0]) >> 31 & 1
    products = []
    for a, b in zip(mul, rec):
        fa, fb, ea, eb = a & 0x7FFFFF, b & 0x7FFFFF, a >> 23 & 0xFF, b >> 23 & 0xFF
        infinite_a, infinite_b = ea == 0xFF and not fa, eb == 0xFF and not fb
        if (ea == 0xFF and fa) or (eb == 0xFF and fb) or (infinite_a and not eb) or (infinite_b and not ea):
            nan = 1
        elif infinite_a or infinite_b:
            if (a ^ b) & SIGN:
                negative += 1
            else:
                positive += 1
        elif ea and eb and ea + eb > 75:
            product = (array(fb | 0x800000, fa | 0x800000) + (1 << 19)) >> 20
            if product:
                products.append(((a ^ b) & SIGN, ea + eb, product))
    if nan or (positive and negative):
        return NAN
    if positive + negative >= 2:
        return INFINITY | (SIGN if first else 0)
    if positive or negative:
        return INFINITY | (SIGN if negative else 0)
    largest = max((exponent for _, exponent, _ in products), default=0)
    total = sum((-1 if sign else 1) * (product >> (largest - exponent) if largest - exponent < 40 else 0)
                for sign, exponent, product in products)
    if not total:
        return 0
    sign = SIGN if total < 0 else 0
    total = abs(total)
    top = total.bit_length() - 1
    exponent = top + largest - 280 + 127
    shift = top - 23
    if shift > 0:
        rest, half, kept = total & ((1 << shift) - 1), 1 << (shift - 1), total >> shift
        if not toward_zero:
            kept += rest > half or (rest == half and kept & 1)
    else:
        kept = total << -shift
    if kept >> 24:
        kept >>= 1
        exponent += 1
    if exponent < 1:
        return sign
    if exponent >= 0xFF:
        return sign | (LARGEST if toward_zero else INFINITY)
    return sign | exponent << 23 | kept & 0x7FFFFF


def fipr(fvm, fvn):
    """FIPR FVm,FVn's sum, FVn's fourth float, as bits."""
    return dot(fvm, fvn)


def ftrv(xmtrx, vector):
    """FTRV XMTRX,FVn's four floats, as bits, of xmtrx, XF0 to XF15, and vector, FVn's."""
    return [dot(vector, xmtrx[i::4]) for i in range(4)]


def table(name):
    """The rows of the header's coefficient table name, each a tuple of its numbers."""
    body = re.search(re.escape(name) + r'\[\d+\] = \{(.*?)\n\};', HEADER.read_text(), re.S)[1]
    return [tuple(int(number.rstrip('UL'), 0) for number in re.findall(r'(?:0x[0-9a-f]+|\d+)[UL]*', row))
            for row in re.findall(r'\{([^}]*)\}', body)]


# the header's tables: FSCA's seventeen words, each C0, L, E and Q, and FSRRA's thirty-four, each C0, REC1, E1, C2F and
# C3F; FSCA's constant of its even term; and the rounding constant every product register adds
SINES = table('sh4_fsca_rom')
ROOTS = table('sh4_fsrra_rom')
KC = int(re.search(r'#define SH4_FSCA_KC (0x[0-9a-f]+)L', HEADER.read_text())[1], 16)
ROUNDING = 1 << 19


def aligned(product, shift):
    """sh4_fpu__sm: a signed product truncated by the aligner, every negative one taking a hot one."""
    return product >> shift if product >= 0 else -(~product >> shift)


@functools.lru_cache(maxsize=None)
def sine(angle):
    """sh4_fsca_sin: the sine of angle's low sixteen bits, 0x10000 to a turn, as bits, truncated."""
    angle &= 0xFFFF
    node = (angle + 512) >> 10 & 63
    quadrant, swap = node >> 4, node >> 4 & 1
    m = 16 - (node & 15) if swap else node & 15
    own, other = SINES[m], SINES[16 - m]
    dx = (((angle + 512) & 1023) - 512) * 8192
    square = (array(dx, dx) + ROUNDING) >> 23
    linear = aligned(array(other[1], dx) + ROUNDING, 23 + other[2])
    cubed = (array(square, dx) + ROUNDING) >> 23
    cubic = aligned(array(other[3] * 32, cubed) + ROUNDING, 26)
    even = (array(dx, (array(KC, dx) + ROUNDING) >> 23) + ROUNDING) >> 23
    value = own[0] + (cubic - linear if swap else linear - cubic) - aligned(array(own[1], even) + ROUNDING, 27 + own[2])
    if quadrant & 2:
        value = -value
    if not value:
        return 0
    top = abs(value).bit_length() - 1
    kept = abs(value) >> top - 23 if top > 23 else abs(value) << 23 - top
    return (SIGN if value < 0 else 0) | (127 - 26 + top) << 23 | kept & 0x7FFFFF


def fsca(angle):
    """FSCA FPUL,DRn's sine and cosine, as bits, of angle, FPUL."""
    return sine(angle), sine(angle + 0x4000)


def fsrra(bits):
    """FSRRA FRn's 1/sqrt of a float, as bits, truncated: an infinity of a zero's sign for a zero or a denormal, +0
    for +infinity, and the console's NaN for a NaN, -infinity or a negative float."""
    exponent, fraction = bits >> 23 & 0xFF, bits & 0x7FFFFF
    if exponent == 0xFF:
        return NAN if fraction or bits & SIGN else 0
    if not exponent:
        return bits & SIGN | INFINITY
    if bits & SIGN:
        return NAN
    parity = (exponent - 127) & 1
    node = (fraction + (1 << 18)) >> 19
    c0, rec1, e1, c2f, c3f = ROOTS[17 * parity + node]
    dx = (fraction - (node << 19)) * 16
    square = (array(dx, dx) + ROUNDING) >> 23
    third = (array(c3f * 256, square) + ROUNDING) >> 23
    value = (c0 - aligned(array(rec1, dx) + ROUNDING, 26 - e1) + aligned(array(c2f * 512, square) + ROUNDING, 29)
             - aligned(array(dx, third) + ROUNDING, 27))
    top = 26 if value >> 26 else 25
    return (top - 26 - (exponent - 127 - parity) // 2 + 127) << 23 | value >> top - 23 & 0x7FFFFF


# the kinds of float unpack() tells apart
ZERO, FINITE, INFINITE, UNORDERED = range(4)


def unpack(bits):
    """A float's kind, its sign and, where it is finite, its fraction and exponent: fraction * 2 ** exponent. A
    denormal is a zero of its sign, as FPSCR.DN takes it."""
    exponent, fraction, sign = bits >> 23 & 0xFF, bits & 0x7FFFFF, bits & SIGN
    if exponent == 0xFF:
        return (UNORDERED if fraction else INFINITE), sign, 0, 0
    if not exponent:
        return ZERO, sign, 0, 0
    return FINITE, sign, fraction | 0x800000, exponent - 150


def nan(bits):
    return bits & ~SIGN > INFINITY


def pack(sign, fraction, exponent):
    """The float of sign and fraction * 2 ** exponent, toward zero: the largest float past it, and a zero of sign
    below the least normal float."""
    if not fraction:
        return sign
    shift = fraction.bit_length() - 24
    fraction = fraction >> shift if shift > 0 else fraction << -shift
    biased = exponent + shift + 150
    if biased >= 0xFF:
        return sign | LARGEST
    if biased <= 0:
        return sign
    return sign | biased << 23 | fraction & 0x7FFFFF


def summed(first, second):
    """The float of the exact sum of two finite nonzero values, each (sign, fraction, exponent): +0 where they cancel,
    as rounding toward zero gives."""
    low = min(first[2], second[2])
    total = sum((-1 if sign else 1) * (fraction << exponent - low) for sign, fraction, exponent in (first, second))
    return pack(SIGN if total < 0 else 0, abs(total), low)


def add(a, b):
    """a + b, neither a NaN."""
    (ka, sa, fa, ea), (kb, sb, fb, eb) = unpack(a), unpack(b)
    if INFINITE in (ka, kb):
        if ka == kb == INFINITE and sa != sb:
            return NAN
        return a if ka == INFINITE else b
    if ka == kb == ZERO:
        return sa & sb
    if ka == ZERO:
        return b
    if kb == ZERO:
        return a
    return summed((sa, fa, ea), (sb, fb, eb))


def fadd(a, b):
    """FADD FRm,FRn's FRn + FRm, of a, FRn, and b, FRm."""
    return NAN if nan(a) or nan(b) else add(a, b)


def fsub(a, b):
    """FSUB FRm,FRn's FRn - FRm, of a, FRn, and b, FRm."""
    return NAN if nan(a) or nan(b) else add(a, b ^ SIGN)


def fmul(a, b):
    (ka, sa, fa, ea), (kb, sb, fb, eb) = unpack(a), unpack(b)
    if UNORDERED in (ka, kb):
        return NAN
    if INFINITE in (ka, kb):
        return NAN if ZERO in (ka, kb) else (sa ^ sb) | INFINITY
    if ZERO in (ka, kb):
        return sa ^ sb
    return pack(sa ^ sb, fa * fb, ea + eb)


def fdiv(a, b):
    """FDIV FRm,FRn's FRn / FRm, of a, FRn, and b, FRm."""
    (ka, sa, fa, ea), (kb, sb, fb, eb) = unpack(a), unpack(b)
    if UNORDERED in (ka, kb) or ka == kb == ZERO or ka == kb == INFINITE:
        return NAN
    if ka == INFINITE or kb == ZERO:
        return (sa ^ sb) | INFINITY
    if ka == ZERO or kb == INFINITE:
        return sa ^ sb
    return pack(sa ^ sb, (fa << 40) // fb, ea - eb - 40)


def fsqrt(a):
    kind, sign, fraction, exponent = unpack(a)
    if kind == UNORDERED or (sign and kind != ZERO):
        return NAN
    if kind != FINITE:
        return a if kind == INFINITE else sign
    # a shift of 37 or 38 bits leaves an even exponent, and a root of 31 bits
    shift = 37 if (exponent - 37) % 2 == 0 else 38
    return pack(0, math.isqrt(fraction << shift), (exponent - shift) // 2)


def fmac(f0, fm, fn):
    """FMAC FR0,FRm,FRn's FR0 * FRm + FRn, rounded once."""
    (k0, s0, x0, e0), (km, sm, xm, em), (kn, sn, xn, en) = unpack(f0), unpack(fm), unpack(fn)
    if UNORDERED in (k0, km, kn) or {k0, km} == {ZERO, INFINITE}:
        return NAN
    sign = s0 ^ sm
    if INFINITE in (k0, km):
        return NAN if kn == INFINITE and sn != sign else sign | INFINITY
    if kn == INFINITE:
        return fn
    if ZERO in (k0, km):
        return sign & sn if kn == ZERO else fn
    if kn == ZERO:
        return pack(sign, x0 * xm, e0 + em)
    return summed((sign, x0 * xm, e0 + em), (sn, xn, en))


def order(bits):
    """A float that isn't a NaN as a number that orders as it does: each zero, and a denormal, as 0."""
    magnitude = bits & ~SIGN if bits & 0x7F800000 else 0
    return -magnitude if bits & SIGN else magnitude


def fcmp_gt(a, b):
    """FCMP/GT FRm,FRn's T, FRn > FRm, of a, FRn, and b, FRm."""
    return int(not nan(a) and not nan(b) and order(a) > order(b))


def fcmp_eq(a, b):
    return int(not nan(a) and not nan(b) and order(a) == order(b))


def ftrc(a):
    """FTRC FRm,FPUL's word: a truncated toward zero, H'80000000 for a NaN, and the nearest end of the range past it."""
    kind, sign, fraction, exponent = unpack(a)
    if kind == UNORDERED:
        return LEAST
    if kind == INFINITE or (kind == FINITE and exponent >= 8):
        return LEAST if sign else MOST
    if kind == ZERO or exponent <= -25:
        return 0
    magnitude = fraction << exponent if exponent >= 0 else fraction >> -exponent
    return -magnitude & WORD if sign else magnitude


def to_float(word):
    """FLOAT FPUL,FRn's float of word, FPUL, a signed number, toward zero."""
    value = word - (1 << 32) if word & SIGN else word
    return pack(SIGN if value < 0 else 0, abs(value), 0)


def listing(text):
    """Each instruction of text, sh-elf-objdump's listing, by its address: its mnemonic and its operands. A load from
    a pool keeps the pool's address, a branch its target, each as hex digits, and neither the symbol objdump names it
    by nor the word it loads."""
    found = {}
    for row in map(LINE.match, text.splitlines()):
        if row:
            operands = re.sub(r'\b0x', '', re.sub(r'\s*<[^>]*>', '', re.sub(r'\s*!.*', '', row[5]))).strip()
            found[int(row[1], 16)] = (row[4], [part.strip() for part in OPERANDS.split(operands)] if operands else [])
    return found


class Image:
    """An image's bytes by address, in spans, each (address, bytes), and its instructions, which objdump lists a
    WINDOW at a time as a run reaches them. symbols gives a link's functions and data by C name."""

    def __init__(self, spans, objdump=None, path=None, flags=(), read=None):
        self.spans = spans
        self.objdump, self.path, self.flags = objdump, path, flags
        self.read = dict(read or {})
        self.windows = set()
        self.symbols = {}

    @classmethod
    def linked(cls, objdump, path):
        """The ELF link at path: its sections that hold bytes, and its symbols."""
        found = elf.read(Path(path).read_bytes(), str(path))
        image = cls([(section.address, section.data) for section in found.sections
                     if section.flags & elf.ALLOC and section.kind != elf.NOBITS and section.data],
                    objdump, path, ('-d', '-z'))
        image.symbols = {elf.as_c_name(symbol.name): symbol.value for symbol in found.symbols
                         if elf.names_definition(symbol)}
        return image

    @classmethod
    def binary(cls, objdump, path, base):
        """The image at path, a binary that loads at base."""
        return cls([(base, Path(path).read_bytes())], objdump, path,
                   ('-D', '-b', 'binary', '-m', 'sh4', '-EL', f'--adjust-vma={base:#x}'))

    def byte(self, address):
        """The byte the image holds at address, or None."""
        for start, data in self.spans:
            if start <= address < start + len(data):
                return data[address - start]
        return None

    def instruction(self, address):
        """The instruction at address, as listing() gives one."""
        start = address & -WINDOW
        if address not in self.read and self.objdump and start not in self.windows:
            self.windows.add(start)
            self.read.update(listing(subprocess.run(
                [str(self.objdump), *self.flags, f'--start-address={start:#x}', f'--stop-address={start + WINDOW:#x}',
                 str(self.path)], stdout=subprocess.PIPE, check=True, text=True).stdout))
        if address not in self.read:
            raise Unmodeled(f'no instruction at {address:#x}')
        return self.read[address]


class Machine:
    """One SH-4 core's registers, and the memory a run stores to over its image's. banks[0] and banks[1] are the
    FPU's two banks of sixteen floats, as bits. fr and sz are FPSCR.FR and SZ, and mode the rest of FPSCR. memory maps
    the address of each byte a store wrote to the byte, and written holds the address of each byte a store wrote."""

    def __init__(self, image):
        self.image = image
        self.r = [0] * 16
        self.banks = [[0] * 16, [0] * 16]
        self.fr = 0
        self.sz = 0
        self.mode = GAME
        self.fpul = 0
        self.mach = 0
        self.macl = 0
        self.pr = RETURNED
        self.t = 0
        self.q = 0
        self.m = 0
        self.pc = 0
        self.memory = {}
        self.written = set()
        self.claimed = set()
        self.counted = 0

    @property
    def front(self):
        return self.banks[self.fr]

    @property
    def xmtrx(self):
        return self.banks[1 - self.fr]

    @property
    def fpscr(self):
        return self.mode | (FR if self.fr else 0) | (SZ if self.sz else 0)

    @fpscr.setter
    def fpscr(self, word):
        word &= FPSCR
        self.fr, self.sz, self.mode = int(bool(word & FR)), int(bool(word & SZ)), word & ~(FR | SZ)

    def load(self, address, size, claims=True):
        """The size bytes at address, a little-endian number. A load of a byte MOVCA.L claimed stops a run, unless
        claims is False, as for what a run left."""
        if address % size:
            raise Unmodeled(f'a load of {size} bytes at {address:#x}, an address error on the console')
        found = []
        for at in range(address, address + size):
            if claims and at in self.claimed:
                raise Unmodeled(f'a load at {at:#x}, of a line MOVCA.L claimed, which holds no byte of memory')
            byte = self.memory.get(at)
            if byte is None:
                byte = self.image.byte(at)
            if byte is None:
                raise Unmodeled(f'a load at {at:#x}, which no store wrote and the image does not hold')
            found.append(byte)
        return int.from_bytes(bytes(found), 'little')

    def store(self, address, value, size):
        if address % size:
            raise Unmodeled(f'a store of {size} bytes at {address:#x}, an address error on the console')
        for i, byte in enumerate((value & ((1 << 8 * size) - 1)).to_bytes(size, 'little')):
            self.memory[address + i] = byte
            self.written.add(address + i)
            self.claimed.discard(address + i)

    def words(self, address, count):
        """The count words at address, as the run left them, POISON and all."""
        return [self.load(address + 4 * i, 4, claims=False) for i in range(count)]

    def put(self, address, words):
        """Store words at address."""
        for i, word in enumerate(words):
            self.store(address + 4 * i, word, 4)

    def call(self, address, *arguments):
        """Run the function at address, R4 to R7 taking arguments, from its first instruction to the RTS that
        returns from it, and that RTS's slot. Returns R0."""
        for i, argument in enumerate(arguments):
            self.r[4 + i] = argument & WORD
        self.pr = RETURNED
        pc = address
        while True:
            taken = self.step(pc)
            if taken is None:
                pc += 2
                continue
            kind, target = taken
            if kind == 'now':
                pc = target
                continue
            if kind == 'call':
                self.pr = pc + 4
            if self.step(pc + 2) is not None:
                raise Unmodeled(f'{pc + 2:#x}: a branch in a delay slot')
            if kind == 'past':
                pc += 4
            elif kind == 'return' and target == RETURNED:
                return self.r[0]
            else:
                pc = target

    def step(self, pc):
        """Run the instruction at pc. Returns None to go on, ('now', target) for a branch with no slot, and
        ('slot', target), ('call', target), ('return', target) or ('past', None) for one whose slot runs first."""
        mnemonic, operands = self.image.instruction(pc)
        self.counted += 1
        self.pc = pc
        run = getattr(self, 'do_' + re.sub(r'\W', '_', mnemonic), None)
        if run is None:
            raise Unmodeled(f'{pc:#x}: {mnemonic} {",".join(operands)}')
        return run(*operands)

    @staticmethod
    def number(register):
        """The number of the register an operand names: 4 for R4, FR4, DR4, XD4, FV4 or @R4."""
        named = REGISTER.fullmatch(register)
        if not named:
            raise Unmodeled(f'an operand that names no register: {register}')
        return int(named[1])

    @staticmethod
    def immediate(operand):
        """The number #n gives, or None for another operand."""
        return int(operand[1:]) & WORD if operand.startswith('#') else None

    def address(self, operand, size):
        """The address a memory operand names, after the change @-Rn or @Rn+ makes to Rn by size bytes."""
        if POOL.fullmatch(operand):
            return int(operand, 16)
        moved = MOVED.fullmatch(operand)
        if moved and not (moved[1] and moved[3]):
            n = int(moved[2])
            if moved[1]:
                self.r[n] = (self.r[n] - size) & WORD
            found = self.r[n]
            if moved[3]:
                self.r[n] = (self.r[n] + size) & WORD
            return found
        indexed = INDEXED.fullmatch(operand)
        if indexed:
            return (self.r[0] + self.r[int(indexed[1])]) & WORD
        displaced = DISPLACED.fullmatch(operand)
        if displaced:
            return (int(displaced[1]) + self.r[int(displaced[2])]) & WORD
        raise Unmodeled(f'a memory operand: {operand}')

    def source(self, operand):
        """The value of an operand an instruction reads: #n or a register."""
        value = self.immediate(operand)
        return self.r[self.number(operand)] if value is None else value

    # integer moves, loads and stores. A store takes Rm as it was before @-Rn moves Rn, which the manual's MOV.L
    # Rm,@-Rn stores where m is n. A load of a word or a byte extends its sign
    def move(self, source, target, size):
        if target.startswith('@'):
            value = self.r[self.number(source)]
            self.store(self.address(target, size), value, size)
        elif source.startswith('@') or POOL.fullmatch(source):
            value = self.load(self.address(source, size), size)
            bit = 1 << (8 * size - 1)
            self.r[self.number(target)] = ((value ^ bit) - bit) & WORD
        else:
            raise Unmodeled(f'mov of {size} bytes from {source} to {target}')

    def do_mov(self, source, target):
        self.r[self.number(target)] = self.source(source)

    def do_mov_l(self, source, target):
        self.move(source, target, 4)

    def do_mov_w(self, source, target):
        self.move(source, target, 2)

    def do_mov_b(self, source, target):
        self.move(source, target, 1)

    def do_mova(self, source, target):
        # objdump gives the address MOVA takes, as it gives a pool's
        if not POOL.fullmatch(source) or target != 'r0':
            raise Unmodeled(f'mova {source},{target}')
        self.r[0] = int(source, 16)

    # arithmetic and logic. Rn is the second operand, and the result
    def operate(self, source, target, operation):
        n = self.number(target)
        self.r[n] = operation(self.r[n], self.source(source)) & WORD

    def do_add(self, source, target):
        self.operate(source, target, lambda n, m: n + m)

    def do_addc(self, source, target):
        total = self.r[self.number(target)] + self.r[self.number(source)] + self.t
        self.r[self.number(target)], self.t = total & WORD, total >> 32

    def do_sub(self, source, target):
        self.operate(source, target, lambda n, m: n - m)

    def do_subc(self, source, target):
        difference = self.r[self.number(target)] - self.r[self.number(source)] - self.t
        self.r[self.number(target)], self.t = difference & WORD, int(difference < 0)

    def do_neg(self, source, target):
        self.r[self.number(target)] = -self.r[self.number(source)] & WORD

    def do_negc(self, source, target):
        # 0 - Rm - T, and T the borrow
        difference = -self.r[self.number(source)] - self.t
        self.r[self.number(target)], self.t = difference & WORD, int(difference < 0)

    def do_and(self, source, target):
        self.operate(source, target, lambda n, m: n & m)

    def do_or(self, source, target):
        self.operate(source, target, lambda n, m: n | m)

    def do_xor(self, source, target):
        self.operate(source, target, lambda n, m: n ^ m)

    def do_not(self, source, target):
        self.r[self.number(target)] = ~self.r[self.number(source)] & WORD

    def do_extu_b(self, source, target):
        self.r[self.number(target)] = self.r[self.number(source)] & 0xFF

    def do_extu_w(self, source, target):
        self.r[self.number(target)] = self.r[self.number(source)] & 0xFFFF

    def do_exts_b(self, source, target):
        self.r[self.number(target)] = ((self.r[self.number(source)] & 0xFF ^ 0x80) - 0x80) & WORD

    def do_exts_w(self, source, target):
        self.r[self.number(target)] = ((self.r[self.number(source)] & 0xFFFF ^ 0x8000) - 0x8000) & WORD

    def do_swap_b(self, source, target):
        m = self.r[self.number(source)]
        self.r[self.number(target)] = m & 0xFFFF0000 | (m & 0xFF) << 8 | m >> 8 & 0xFF

    def do_swap_w(self, source, target):
        m = self.r[self.number(source)]
        self.r[self.number(target)] = (m << 16 | m >> 16) & WORD

    def do_xtrct(self, source, target):
        # the middle word of Rm:Rn
        self.operate(source, target, lambda n, m: m << 16 | n >> 16)

    # tests, which set T. CMP/x Rm,Rn compares Rn with Rm, and as signed numbers where x is GE, GT, PL or PZ
    def flag(self, value):
        self.t = int(bool(value))

    @staticmethod
    def signed(word):
        return word - (1 << 32) if word & SIGN else word

    def do_tst(self, first, second):
        self.flag(self.source(first) & self.r[self.number(second)] == 0)

    def do_cmp_eq(self, first, second):
        self.flag(self.source(first) == self.r[self.number(second)])

    def do_cmp_hs(self, first, second):
        self.flag(self.r[self.number(second)] >= self.r[self.number(first)])

    def do_cmp_hi(self, first, second):
        self.flag(self.r[self.number(second)] > self.r[self.number(first)])

    def do_cmp_ge(self, first, second):
        self.flag(self.signed(self.r[self.number(second)]) >= self.signed(self.r[self.number(first)]))

    def do_cmp_gt(self, first, second):
        self.flag(self.signed(self.r[self.number(second)]) > self.signed(self.r[self.number(first)]))

    def do_cmp_pl(self, register):
        self.flag(self.signed(self.r[self.number(register)]) > 0)

    def do_cmp_pz(self, register):
        self.flag(self.signed(self.r[self.number(register)]) >= 0)

    def do_cmp_str(self, first, second):
        same = self.r[self.number(first)] ^ self.r[self.number(second)]
        self.flag(any(not same >> 8 * i & 0xFF for i in range(4)))

    def do_dt(self, register):
        n = self.number(register)
        self.r[n] = (self.r[n] - 1) & WORD
        self.flag(self.r[n] == 0)

    def do_movt(self, register):
        self.r[self.number(register)] = self.t

    def do_clrt(self):
        self.t = 0

    def do_sett(self):
        self.t = 1

    # shifts. A shift of one bit sets T to the bit it shifts out, as a rotation does
    def shift(self, register, bits):
        n = self.number(register)
        self.r[n] = (self.r[n] << bits if bits > 0 else self.r[n] >> -bits) & WORD

    def do_shll(self, register):
        self.t = self.r[self.number(register)] >> 31
        self.shift(register, 1)

    do_shal = do_shll

    def do_shlr(self, register):
        self.t = self.r[self.number(register)] & 1
        self.shift(register, -1)

    def do_shar(self, register):
        n = self.number(register)
        self.t = self.r[n] & 1
        self.r[n] = self.r[n] >> 1 | self.r[n] & SIGN

    def do_shll2(self, register):
        self.shift(register, 2)

    def do_shlr2(self, register):
        self.shift(register, -2)

    def do_shll8(self, register):
        self.shift(register, 8)

    def do_shlr8(self, register):
        self.shift(register, -8)

    def do_shll16(self, register):
        self.shift(register, 16)

    def do_shlr16(self, register):
        self.shift(register, -16)

    def shifted(self, source, target, arithmetic):
        """SHLD and SHAD: Rn shifted left by Rm's low five bits where Rm is positive or zero, else right by 32 less
        them, which is 32 where they are 0, filling with Rn's sign where arithmetic is set."""
        m, n = self.r[self.number(source)], self.number(target)
        value = self.signed(self.r[n]) if arithmetic else self.r[n]
        if m & SIGN:
            self.r[n] = (value >> (32 - (m & 31)) if m & 31 else (-1 if value < 0 else 0)) & WORD
        else:
            self.r[n] = (value << (m & 31)) & WORD

    def do_shld(self, source, target):
        self.shifted(source, target, False)

    def do_shad(self, source, target):
        self.shifted(source, target, True)

    def rotate(self, register, left, through):
        n = self.number(register)
        word, carry = self.r[n], self.t
        out = word >> 31 if left else word & 1
        enters = (carry if through else out) << (0 if left else 31)
        self.r[n] = ((word << 1 if left else word >> 1) | enters) & WORD
        self.t = out

    def do_rotl(self, register):
        self.rotate(register, True, False)

    def do_rotr(self, register):
        self.rotate(register, False, False)

    def do_rotcl(self, register):
        self.rotate(register, True, True)

    def do_rotcr(self, register):
        self.rotate(register, False, True)

    # products, into MACL, and MACH for the long ones
    def product(self, first, second, size, signed):
        values = []
        for operand in (first, second):
            word = self.r[self.number(operand)] & ((1 << size) - 1)
            values.append(word - (1 << size) if signed and word >> (size - 1) else word)
        return values[0] * values[1] & 0xFFFFFFFFFFFFFFFF

    def do_mul_l(self, first, second):
        self.macl = self.product(first, second, 32, False) & WORD

    def do_muls_w(self, first, second):
        self.macl = self.product(first, second, 16, True) & WORD

    def do_mulu_w(self, first, second):
        self.macl = self.product(first, second, 16, False) & WORD

    def do_dmuls_l(self, first, second):
        found = self.product(first, second, 32, True)
        self.mach, self.macl = found >> 32, found & WORD

    def do_dmulu_l(self, first, second):
        found = self.product(first, second, 32, False)
        self.mach, self.macl = found >> 32, found & WORD

    def do_clrmac(self):
        self.mach = self.macl = 0

    # the steps of a division, as the manual gives them. DIV0U and DIV0S set SR's Q, M and T for the division of
    # unsigned or signed numbers, and each DIV1 Rm,Rn shifts T into Rn, adds or subtracts the divisor Rm, as Q and M
    # say, and sets T to the quotient's next bit
    def do_div0u(self):
        self.q = self.m = self.t = 0

    def do_div0s(self, source, target):
        self.q, self.m = self.r[self.number(target)] >> 31, self.r[self.number(source)] >> 31
        self.t = self.q ^ self.m

    def do_div1(self, source, target):
        n, divisor = self.number(target), self.r[self.number(source)]
        shifted = (self.r[n] << 1 | self.t) & WORD
        q = self.r[n] >> 31
        if self.q == self.m:
            self.r[n] = (shifted - divisor) & WORD
            carried = int(self.r[n] > shifted)
        else:
            self.r[n] = (shifted + divisor) & WORD
            carried = int(self.r[n] < shifted)
        self.q = q ^ carried ^ self.m
        self.t = int(self.q == self.m)

    def do_nop(self):
        pass

    def do_movca_l(self, source, target):
        # a store of R0 that claims its line: the line's other bytes take POISON
        moved = MOVED.fullmatch(target)
        if source != 'r0' or not moved or moved[1] or moved[3]:
            raise Unmodeled(f'movca.l {source},{target}')
        address = self.r[int(moved[2])]
        if address % 4:
            raise Unmodeled(f'a store of 4 bytes at {address:#x}, an address error on the console')
        line = address - address % LINE_BYTES
        for at in range(line, line + LINE_BYTES):
            self.memory[at] = POISON
            self.written.add(at)
            self.claimed.add(at)
        self.store(address, self.r[0], 4)

    def do_pref(self, target):
        # a prefetch of RAM changes only what the cache holds
        if self.r[self.number(target)] in QUEUES:
            raise Unmodeled(f'pref {target} of the store queues')

    # branches: BT and BF have no slot, and the others run theirs first. BRAF and BSRF go to Rn past the address
    # four bytes on from their own
    def do_bt(self, target):
        return ('now', int(target, 16)) if self.t else None

    def do_bf(self, target):
        return None if self.t else ('now', int(target, 16))

    def do_bt_s(self, target):
        return ('slot', int(target, 16)) if self.t else ('past', None)

    def do_bf_s(self, target):
        return ('past', None) if self.t else ('slot', int(target, 16))

    def do_bra(self, target):
        return ('slot', int(target, 16))

    def do_braf(self, target):
        return ('slot', (self.pc + 4 + self.r[self.number(target)]) & WORD)

    def do_bsr(self, target):
        return ('call', int(target, 16))

    def do_bsrf(self, target):
        return ('call', (self.pc + 4 + self.r[self.number(target)]) & WORD)

    def do_jmp(self, target):
        return ('slot', self.r[self.number(target)])

    def do_jsr(self, target):
        return ('call', self.r[self.number(target)])

    def do_rts(self):
        return ('return', self.pr)

    # the system registers LDS and STS move, from and to a register or the stack. LDS to FPSCR may swap the banks
    def system(self, name):
        if name not in ('pr', 'mach', 'macl', 'fpul', 'fpscr'):
            raise Unmodeled(f'a system register: {name}')
        return name

    def do_lds(self, source, target):
        setattr(self, self.system(target), self.r[self.number(source)])

    def do_sts(self, source, target):
        self.r[self.number(target)] = getattr(self, self.system(source))

    def do_lds_l(self, source, target):
        setattr(self, self.system(target), self.load(self.address(source, 4), 4))

    def do_sts_l(self, source, target):
        value = getattr(self, self.system(source))
        self.store(self.address(target, 4), value, 4)

    # floats. Each instruction but a move runs only under the game's FPSCR
    def game(self):
        if self.mode & FOLLOWED != GAME:
            raise Unmodeled(f"{self.pc:#x}: a float instruction under FPSCR H'{self.fpscr:X}, not the game's")

    def operation(self, operands, function):
        """FRn = function(FRn, FRm), of operands, FRm and FRn."""
        self.game()
        m, n = (self.number(operand) for operand in operands)
        self.front[n] = function(self.front[n], self.front[m])

    def do_fldi0(self, target):
        self.game()
        self.front[self.number(target)] = 0

    def do_fldi1(self, target):
        self.game()
        self.front[self.number(target)] = 0x3F800000

    def do_fneg(self, target):
        self.game()
        self.front[self.number(target)] ^= SIGN

    def do_fabs(self, target):
        self.game()
        self.front[self.number(target)] &= ~SIGN & WORD

    def do_fadd(self, *operands):
        self.operation(operands, fadd)

    def do_fsub(self, *operands):
        self.operation(operands, fsub)

    def do_fmul(self, *operands):
        self.operation(operands, fmul)

    def do_fdiv(self, *operands):
        self.operation(operands, fdiv)

    def do_fmac(self, f0, *operands):
        if f0 != 'fr0':
            raise Unmodeled(f'fmac {f0}')
        self.operation(operands, lambda n, m: fmac(self.front[0], m, n))

    def do_fsqrt(self, target):
        self.game()
        n = self.number(target)
        self.front[n] = fsqrt(self.front[n])

    def do_fcmp_gt(self, first, second):
        self.game()
        self.t = fcmp_gt(self.front[self.number(second)], self.front[self.number(first)])

    def do_fcmp_eq(self, first, second):
        self.game()
        self.t = fcmp_eq(self.front[self.number(second)], self.front[self.number(first)])

    def do_ftrc(self, source, target):
        self.game()
        if target != 'fpul':
            raise Unmodeled(f'ftrc {source},{target}')
        self.fpul = ftrc(self.front[self.number(source)])

    def do_float(self, source, target):
        self.game()
        if source != 'fpul':
            raise Unmodeled(f'float {source},{target}')
        self.front[self.number(target)] = to_float(self.fpul)

    def do_flds(self, source, target):
        if target != 'fpul':
            raise Unmodeled(f'flds {source},{target}')
        self.fpul = self.front[self.number(source)]

    def do_fsts(self, source, target):
        if source != 'fpul':
            raise Unmodeled(f'fsts {source},{target}')
        self.front[self.number(target)] = self.fpul

    def do_fsca(self, source, target):
        self.game()
        if source != 'fpul':
            raise Unmodeled(f'fsca {source},{target}')
        n = self.number(target)
        self.front[n], self.front[n + 1] = fsca(self.fpul)

    def do_fsrra(self, target):
        self.game()
        n = self.number(target)
        self.front[n] = fsrra(self.front[n])

    def do_fipr(self, first, second):
        self.game()
        m, n = self.number(first), self.number(second)
        self.front[n + 3] = fipr(self.front[m:m + 4], self.front[n:n + 4])

    def do_ftrv(self, matrix, vector):
        self.game()
        if matrix != 'xmtrx':
            raise Unmodeled(f'ftrv {matrix},{vector}')
        n = self.number(vector)
        self.front[n:n + 4] = ftrv(self.xmtrx, self.front[n:n + 4])

    def do_frchg(self):
        self.game()
        self.fr ^= 1

    def do_fschg(self):
        self.game()
        self.sz ^= 1

    def pair(self, register):
        """The bank and first float of the pair an FMOV names while SZ is set: DRn's, or XDn's, which objdump
        spells FRn+1."""
        n = self.number(register)
        if register.startswith('xd') or (register.startswith('fr') and n % 2):
            return self.xmtrx, n & ~1
        return self.front, n

    def do_fmov(self, source, target):
        if self.sz:
            if source.startswith('@'):
                bank, i = self.pair(target)
                address = self.address(source, 8)
                if address % 8:
                    raise Unmodeled(f'a load of 8 bytes at {address:#x}, an address error on the console')
                bank[i], bank[i + 1] = self.load(address, 4), self.load(address + 4, 4)
            elif target.startswith('@'):
                bank, i = self.pair(source)
                address = self.address(target, 8)
                if address % 8:
                    raise Unmodeled(f'a store of 8 bytes at {address:#x}, an address error on the console')
                self.store(address, bank[i], 4)
                self.store(address + 4, bank[i + 1], 4)
            else:
                (to, j), (bank, i) = self.pair(target), self.pair(source)
                to[j], to[j + 1] = bank[i], bank[i + 1]
        elif source.startswith('@'):
            self.front[self.number(target)] = self.load(self.address(source, 4), 4)
        elif target.startswith('@'):
            value = self.front[self.number(source)]
            self.store(self.address(target, 4), value, 4)
        else:
            self.front[self.number(target)] = self.front[self.number(source)]

    do_fmov_s = do_fmov
