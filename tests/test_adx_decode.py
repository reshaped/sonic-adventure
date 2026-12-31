"""AICAflow's decoding of ADX in SH-4 assembly beside the C it stands in for. In make dc's AICAFLOW builds,
ADXPD_ExecHndl decodes stereo blocks by sdk/sofdec/adx_dcda.c's adx_decode_ste_aicaflow, which decodes in AICAflow's
driver/sh4/src/adx_sh4.s where its two outputs each start on a line of the cache and no block of its pairs ends the
stream, and calls ADX_DecodeSteFloat otherwise. The assembly's sums are a FMUL and two FMACs in a fixed order, and the
port relies on GCC giving the C's sum the same three steps in that order, which no flag fixes.

With an SH-4 toolchain and AICAFLOW naming an AICAflow checkout, Decode compiles adx_dcda.c, as an AICAFLOW build
does, and adx_qtbl.c under make dc's flags, at their level and at -O2, links them with the assembly, as dc.mk has GNU
as assemble it, and runs the decoders in tests/sh4.py. Each case of blocks runs three times: by
adx_decode_ste_aicaflow with outputs that take the assembly, by it with outputs 2 bytes on, and by ADX_DecodeSteFloat.
The three return the same count of blocks, store the same samples and leave the same history, at blocks that saturate
and at a scale that ends the stream among them. The first run reaches the assembly where no block of the pairs ends
the stream, and the others never do. The assembly's stereo routine, called alone as GCC's code calls it, keeps R8 to
R15, FR12 to FR15, XMTRX and FPSCR, stores each byte of the cache lines MOVCA.L claims, and stores nothing outside its
outputs, its sums and its stack.

ADX_DecodeSteFloat is a warm row of config/1st_read/kernel.txt, with room in the image for its size and little more,
so Placed holds it to one size with and without AICAFLOW_ADX, and holds ADXPD_ExecHndl's object to calling
adx_decode_ste_aicaflow in its place."""

import os
import random
import struct
import subprocess
import unittest
from pathlib import Path

import sh4
import test_ld
from support import ROOT, tree
from test_zam import STACK

# where a run's input, its left or only output, its histories and the assembly's sums lie. the right output lies
# 0x2020 samples after the left, as in ADXT's ring
IBUF, OBUF, DELAY, SUMS = 0x100000, 0x200000, 0x300000, 0x301000
RIGHT = 0x2020 * 2
# a block's bytes and samples, and the bit of its scale that ends the stream
BLOCK, SAMPLES, END = 18, 32, 0x8000
# the bytes below the stack that a routine may push what it saves to
FRAME = 128
# ADX's coefficients for 500 Hz at 44100 Hz, others a file may hold, and none
COEFFICIENTS = ((7334, -3283), (7400, -3342), (6569, -2634), (0, 0))
# the levels GCC compiles the decoder at, after make dc's flags: theirs, and -O2
LEVELS = ((), ('-O2',))
# the cases the decoder runs at each level
CASES = 24
# the assembly, in an AICAflow checkout, and the definition dc.mk gives the decoder in an AICAFLOW build
ASSEMBLY, AICAFLOW_BUILD = 'driver/sh4/src/adx_sh4.s', '-DAICAFLOW_ADX'


def bits(value):
    """A float's bits, as a single float holds it."""
    return struct.unpack('<I', struct.pack('<f', value))[0]


class Decoding(sh4.Machine):
    """tests/sh4.py's machine, but that it keeps each address of entries it runs."""

    def __init__(self, image, entries):
        super().__init__(image)
        self.entries = entries
        self.entered = set()

    def step(self, pc):
        if pc in self.entries:
            self.entered.add(pc)
        return super().step(pc)


def blocks(rolled, count):
    """count blocks: small scales, or any scale, at which the sums saturate, with the scale's two spare bits set now
    and then. One case in three ends the stream at one of its blocks. Returns the bytes and that block's index, or
    count."""
    limit = rolled.choice((0x200, 0x2000))
    ended = rolled.randrange(count) if count and rolled.randrange(3) == 0 else count
    data = bytearray()
    for index in range(count):
        scale = rolled.randrange(limit) | rolled.choice((0, 0, 0x2000, 0x6000)) | (END if index == ended else 0)
        data += scale.to_bytes(2, 'big') + bytes(rolled.randrange(256) for _ in range(BLOCK - 2))
    return bytes(data), ended


def decoder_source(checkout):
    if not checkout:
        raise unittest.SkipTest('set AICAFLOW to run the assembly comparison')
    assembly = Path(checkout).resolve() / ASSEMBLY
    if not assembly.is_file():
        raise FileNotFoundError(assembly)
    return assembly


class Checkout(unittest.TestCase):
    def test_assembly_path_survives_changing_directory(self):
        with tree({f'AICAflow/{ASSEMBLY}': '', f'with spaces/{ASSEMBLY}': '', 'game/test': ''}) as root:
            os.chdir(root / 'game')
            for path in (root / 'AICAflow', '../AICAflow', '../with spaces'):
                assembly = decoder_source(path)
                with tree({}):
                    self.assertTrue(assembly.is_file())
            with self.assertRaises(unittest.SkipTest):
                decoder_source(None)
            with self.assertRaises(FileNotFoundError):
                decoder_source('../missing')


class Decode(unittest.TestCase):
    """adx_dcda.c at each level, linked with adx_qtbl.c and AICAflow's assembly, run in tests/sh4.py."""

    @classmethod
    def setUpClass(cls):
        assembly = decoder_source(os.environ.get('AICAFLOW'))
        test_ld.toolchain(('bin/sh-elf-gcc', 'bin/sh-elf-as', 'bin/sh-elf-objdump'))
        work = tree({})
        root = work.__enter__()
        cls.addClassCleanup(work.__exit__, None, None, None)
        # the assembly's object, as dc.mk builds it
        test_ld.run('bin/sh-elf-as', *test_ld.flags('GAS_CHECKS'), '--little', '-o', str(root / 'adx_sh4.o'),
                    str(assembly), root=ROOT)
        cls.linked = []
        for level in LEVELS:
            name = ''.join(level) or 'flags'
            objects = []
            for source in ('adx_dcda', 'adx_qtbl'):
                objects.append(str(root / f'{source}{name}.o'))
                test_ld.run('bin/sh-elf-gcc', *test_ld.flags(), AICAFLOW_BUILD, *level, '-Isdk/include', '-Isdk', '-c',
                            '-o', objects[-1], f'sdk/sofdec/{source}.c', root=ROOT)
            elf = root / f'adx{name}.elf'
            test_ld.run('bin/sh-elf-gcc', *test_ld.flags(), '-nostdlib', '-Wl,-e,_adx_decode_ste_aicaflow',
                        '-Wl,--no-warn-rwx-segments', '-o', str(elf), *objects, str(root / 'adx_sh4.o'), root=ROOT)
            cls.linked.append((name, sh4.Image.linked(test_ld.TOOLCHAIN / 'bin/sh-elf-objdump', elf)))

    @staticmethod
    def machine(image):
        run = Decoding(image, frozenset((image.symbols['afx_adx_sh4_stereo'],)))
        run.r[15] = STACK
        return run

    @staticmethod
    def stored(run, address, size):
        """The size bytes a run left at address: a byte of each that a store wrote, and None of each other."""
        return [run.memory.get(at) for at in range(address, address + size)]

    def decoded(self, image, decoder, data, count, out, delays, k0, k1, ibuf=IBUF, right=RIGHT):
        """One call of decoder on count blocks of data, its left output at out: the count it returns, each
        output's bytes, each history after it, and the machine."""
        run = self.machine(image)
        for i, byte in enumerate(data):
            run.store(ibuf + i, byte, 1)
        for i, sample in enumerate(delays):
            run.store(DELAY + 2 * i, sample, 2)
        # ibuf, nblk, obufl and delayl in registers, and obufr, delayr, k0 and k1 on the stack
        run.put(STACK, [out + right, DELAY + 4, k0, k1])
        run.written.clear()
        returned = run.call(image.symbols[decoder], ibuf, count, out, DELAY)
        size = count // 2 * SAMPLES * 2
        return (returned, [self.stored(run, at, size) for at in (out, out + right)],
                [run.load(DELAY + 2 * i, 2) for i in range(4)], run)

    def test_the_assembly_gives_the_c_s_samples_and_histories(self):
        rolled = random.Random(91)
        found = []
        for name, image in self.linked:
            stereo = image.symbols['afx_adx_sh4_stereo']
            for case in range(CASES):
                count = rolled.choice((1, 2, 3, 4, 5, 8)) if case else 0
                data, ended = blocks(rolled, count)
                delays = [rolled.randrange(0x10000) for _ in range(4)]
                k0, k1 = rolled.choice(COEFFICIENTS)
                said = f'at {name}, case {case}'
                # each decodes whole pairs alone, and passes a block that lacks its pair. the assembly decodes
                # pairs none of which ends the stream
                whole = count - count % 2
                expected = ended if ended < whole else count
                reached = set() if ended < whole else {stereo}
                try:
                    fast = self.decoded(image, 'adx_decode_ste_aicaflow', data, count, OBUF, delays, k0, k1)
                    aside = self.decoded(image, 'adx_decode_ste_aicaflow', data, count, OBUF + 2, delays, k0, k1)
                    plain = self.decoded(image, 'ADX_DecodeSteFloat', data, count, OBUF, delays, k0, k1)
                except sh4.Unmodeled as error:
                    found.append(f'{said}: {error}')
                    continue
                if aside[:3] != plain[:3]:
                    found.append(f'{said}: outputs off the boundary give other than ADX_DecodeSteFloat gives')
                if aside[3].entered:
                    found.append(f'{said}: outputs off the boundary reach the assembly')
                if fast[3].entered != reached:
                    found.append(f"{said}: outputs on the assembly's boundary reach "
                                 f'{sorted(map(hex, fast[3].entered))}')
                if plain[3].entered:
                    found.append(f'{said}: ADX_DecodeSteFloat reaches the assembly')
                if (fast[0], plain[0]) != (expected, expected):
                    found.append(f'{said}: adx_decode_ste_aicaflow returns {fast[0]} and the C {plain[0]}, '
                                 f'for {expected}')
                if fast[1] != plain[1]:
                    found.append(f"{said}: the outputs' bytes differ")
                if fast[2] != plain[2]:
                    found.append(f'{said}: the assembly leaves the histories {fast[2]} and the C {plain[2]}')
                # each sample ahead of the block that ends the stream is one both stored
                sizes = [min(expected + 1 - i, whole) // 2 * SAMPLES * 2 for i in range(2)]
                if any(None in output[:size] for run in (fast, plain) for output, size in zip(run[1], sizes)):
                    found.append(f'{said}: a sample of a decoded block is left unwritten')
                if fast[3].claimed:
                    found.append(f'{said}: the assembly leaves bytes of a cache line it claimed unwritten, from '
                                 f'{min(fast[3].claimed):#x}')
        self.assertEqual(found[:5], [])

    def test_each_buffer_alignment(self):
        for name, image in self.linked:
            for end in (0, 1, 3):
                data = bytearray(3 * BLOCK)
                if end < 3:
                    data[end * BLOCK] = 128
                for offset in (0, 1):
                    for left in (0, 2):
                        for right in (0, 2):
                            args = (data, 3, OBUF + left, [-32768, 32767] * 2, 4096, -2048,
                                    IBUF + offset, RIGHT + right - left)
                            fast = self.decoded(image, 'adx_decode_ste_aicaflow', *args)
                            plain = self.decoded(image, 'ADX_DecodeSteFloat', *args)
                            self.assertEqual(fast[:3], plain[:3], name)
                            self.assertEqual(bool(fast[3].entered), end == 3 and not (offset or left or right))

    def alone(self, count, seed):
        """Call the stereo routine alone on count pairs of blocks. Returns what the call breaks."""
        rolled = random.Random(seed)
        image = self.linked[0][1]
        run = self.machine(image)
        for i in range(count * 2 * BLOCK):
            run.store(IBUF + i, rolled.randrange(0x20 if i % BLOCK == 0 else 0x100), 1)
        k0, k1 = COEFFICIENTS[0]
        sums = [bits(float(rolled.randrange(-0x8000, 0x8000) * 65536)) for _ in range(4)]
        run.put(SUMS, [*sums, bits(k0 / 4096), bits(k1 / 4096)])
        run.r = [0xDEAD0000 + n for n in range(15)] + [STACK]
        run.banks = [[bits(float(1000 + 16 * bank + n)) for n in range(16)] for bank in range(2)]
        kept = (run.r[8:], run.banks[0][12:], run.banks[1][:], run.fpscr)
        # data, pairs, left and right, and sums on the stack
        run.put(STACK, [SUMS])
        run.written.clear()
        try:
            run.call(image.symbols['afx_adx_sh4_stereo'], IBUF, count, OBUF, OBUF + RIGHT)
        except sh4.Unmodeled as error:
            return [str(error)]
        found = []
        if (run.r[8:], run.banks[0][12:], run.banks[1], run.fpscr) != kept:
            found.append('changes a register of R8 to R15, FR12 to FR15 or XMTRX, or FPSCR')
        size = count * SAMPLES * 2
        outputs = [range(at, at + size) for at in (OBUF, OBUF + RIGHT)]
        allowed = (*outputs, range(SUMS, SUMS + 16), range(STACK - FRAME, STACK))
        stray = sorted(at for at in run.written if not any(at in span for span in allowed))
        if stray:
            found.append(f'stores at {[hex(at) for at in stray[:4]]}, outside its outputs, its sums and its stack')
        if run.claimed:
            found.append(f'leaves bytes of a cache line it claimed unwritten, from {min(run.claimed):#x}')
        if any(at not in run.written for span in outputs for at in span):
            found.append('leaves a sample unwritten')
        return found

    def test_the_routine_alone_keeps_the_registers_gcc_s_code_keeps_and_stores_in_its_own_memory(self):
        for count in (0, 1, 3):
            with self.subTest(count=count):
                self.assertEqual(self.alone(count, 93 + count), [])


class Placed(unittest.TestCase):
    """The decoder's objects, with AICAFLOW_ADX and without, as make dc compiles them."""

    @classmethod
    def setUpClass(cls):
        test_ld.toolchain(('bin/sh-elf-gcc', 'bin/sh-elf-nm'))
        work = tree({})
        cls.root = work.__enter__()
        cls.addClassCleanup(work.__exit__, None, None, None)

    def symbols(self, source, *defines):
        """The object of sdk/sofdec's source under make dc's flags and defines: each symbol's kind and size."""
        obj = self.root / f'{source}{"".join(defines)}.o'
        test_ld.run('bin/sh-elf-gcc', *test_ld.flags(), *defines, '-Isdk/include', '-Isdk', '-c', '-o', str(obj),
                    f'sdk/sofdec/{source}.c', root=ROOT)
        listed = subprocess.run([str(test_ld.TOOLCHAIN / 'bin/sh-elf-nm'), '-S', str(obj)], stdout=subprocess.PIPE,
                                check=True, text=True).stdout
        found = {}
        for line in listed.splitlines():
            words = line.split()
            found[words[-1]] = (words[-2], int(words[1], 16) if len(words) == 4 else None)
        return found

    def test_adx_decode_ste_float_is_one_size_with_and_without_the_assembly(self):
        # compiled with the choice of decoder inside it, it took 0x370 bytes for 0x1f4, ran past the next warm
        # row's place, and stopped the link
        plain, built = self.symbols('adx_dcda'), self.symbols('adx_dcda', AICAFLOW_BUILD)
        self.assertEqual(built['_ADX_DecodeSteFloat'], plain['_ADX_DecodeSteFloat'])
        self.assertEqual(built['_adx_decode_ste_aicaflow'][0], 'T')
        self.assertNotIn('_adx_decode_ste_aicaflow', plain)
        self.assertNotIn('_afx_adx_sh4_stereo', plain)

    def test_the_expander_calls_the_choice_of_decoder_in_an_aicaflow_build_alone(self):
        plain, built = self.symbols('adx_xpnd'), self.symbols('adx_xpnd', AICAFLOW_BUILD)
        self.assertEqual(plain['_ADX_DecodeSteFloat'][0], 'U')
        self.assertNotIn('_adx_decode_ste_aicaflow', plain)
        self.assertEqual(built['_adx_decode_ste_aicaflow'][0], 'U')
        self.assertNotIn('_ADX_DecodeSteFloat', built)

    def test_dreamcast_q16_to_pcm_saturates_at_both_limits_in_sh4(self):
        test_ld.toolchain(('bin/sh-elf-gcc', 'bin/sh-elf-objdump'))
        harness = self.root / 'q16_sat.c'
        harness.write_text(
            '#include "sdk/sofdec/adx_dcda.c"\n'
            'Sint16 dcda_pcm(Float x) { return adx_q16_to_pcm(x); }\n')
        harness_us = self.root / 'q16_sat_us.c'
        harness_us.write_text(
            '#include "sdk/sofdec/adx_dcd2.c"\n'
            'Sint16 dcd2_pcm(Float x) { return adx_q16_to_pcm(x); }\n')
        qtbl = self.root / 'qtbl_sat.o'
        test_ld.run('bin/sh-elf-gcc', *test_ld.flags(), '-Isdk/include', '-Isdk', '-c',
                    '-o', str(qtbl), 'sdk/sofdec/adx_qtbl.c', root=ROOT)
        dcda_o = self.root / 'q16_sat.o'
        test_ld.run('bin/sh-elf-gcc', *test_ld.flags(), '-I.', '-Isdk/include', '-Isdk', '-c',
                    '-o', str(dcda_o), str(harness), root=ROOT)
        dcd2_o = self.root / 'q16_sat_us.o'
        test_ld.run('bin/sh-elf-gcc', *test_ld.flags(), '-UREGION', '-DREGION=3',
                    '-I.', '-Isdk/include', '-Isdk', '-c',
                    '-o', str(dcd2_o), str(harness_us), root=ROOT)
        elf = self.root / 'q16_sat.elf'
        test_ld.run('bin/sh-elf-gcc', *test_ld.flags(), '-nostdlib', '-Wl,-e,_dcda_pcm',
                    '-o', str(elf), str(dcda_o), str(dcd2_o), str(qtbl), root=ROOT)
        image = sh4.Image.linked(test_ld.TOOLCHAIN / 'bin/sh-elf-objdump', elf)
        cases = (
            (0.0, 0),
            (32767.0 * 65536.0, 32767),
            (2147483648.0, 32767),
            (1.0e30, 32767),
            (-32768.0 * 65536.0, -32768),
            (-2147483648.0 * 2.0, -32768),
            (-1.0e30, -32768),
        )
        for fn in ('dcda_pcm', 'dcd2_pcm'):
            for sample, expected in cases:
                with self.subTest(fn=fn, sample=sample):
                    run = sh4.Machine(image)
                    run.r[15] = STACK
                    run.banks[0][4] = bits(sample)
                    raw = run.call(image.symbols[fn])
                    pcm = struct.unpack('<h', struct.pack('<H', raw & 0xFFFF))[0]
                    self.assertEqual(pcm, expected)
