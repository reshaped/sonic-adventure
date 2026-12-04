"""The crash screen's entries, engine/dc/crash.c's, run on a model of the SH-4, and the frame its hang watch reads.

The fixture compiles crash.c as make dc does and links it alone, with each name it takes from elsewhere at an address of
the fixture's. tests/sh4.py's SH-4 runs crash_install there, and the model below runs the instructions the trampolines
and the entries hold, from the vector the CPU enters, until the code reaches report, report_again, one of the copies of
Shinobi's two stubs crash_install makes at VBR, or one of the stubs themselves. It fails on any other instruction, on a
branch or a PC-relative load in a delay slot, on an FPU instruction under SR.FD, and on an access to memory it doesn't
map. tests/sh4.py's SH-4 also runs the hang watch, hang_vblank and crash_frame. check() runs the entries against any
link that holds them, as make dc's 1ST_READ.BIN does:

    PYTHONPATH=tools:tests python3 -c 'import test_crash; test_crash.check("build/dc/link/1st_read/final.elf")'
"""
import functools
import random
import re
import struct
import sys
import tempfile
import unittest
from pathlib import Path

import elf
import sh4
import test_ld

ROOT = Path(__file__).resolve().parents[1]
SOURCE = 'engine/dc/crash.c'
# Shinobi's masters, whose frame the hang watch reads
MASTERS = 'sdk/shinobi/syIntIsr.src'
# where the fixture links crash.c, and where it puts each name crash.c takes from elsewhere. Shinobi's stubs and
# syIntBrkRteRte lie past the link, where the model ends a run at either stub. each stub's bottom lies as far past its
# top as syIntIsr.src's does
ORIGIN = 0x8c010000
ELSEWHERE = {
    '_syIntExpISRTop': 0x8c100000, '_syIntExpISRBottom': 0x8c100034, '_syIntISRTop': 0x8c100040,
    '_syIntISRBottom': 0x8c100074, '_syIntBrkRteRte': 0x8c100080,
    '_syCacheOCWB': 0x8c1000c0, '_syCacheICI_P2_': 0x8c100100, '_syChainAddHandler': 0x8c100140,
    '_syFbrSwitchToFiber_ISR_START': 0x8c100180, '_stage_get_stage_act': 0x8c1001c0, '_game_mode': 0x8c100200,
    '__nj_vsync_count_': 0x8c100204, '_syIntIntStack': 0x8c100208, '_syIntLastStack': 0x8c10020c,
    '_syIntNestCount': 0x8c100210,
}
# VBR, as the boot ROM leaves it, and the room the model maps there: the vectors, the stubs' copies and the handler
# words
VBR = 0x8c00f400
VBR_BYTES = 0x800
# each trampoline crash_install copies, by the vector it lies at
TRAMPOLINES = {0x100: 'crash_exception_vector', 0x400: 'crash_exception_vector', 0x600: 'crash_interrupt_vector'}
# SR as crash_install and the hang watch find it: MD set and the mask at 3, which crash_install must put back. where a
# run of crash.c's C keeps its stack, past the fixture's names. a call through P2, as syCacheICI makes, sets the
# address's top three bits
RUN_SR = 0x40000030
RUN_STACK = 0x8c180000
P2 = 0xa0000000
# the end of RAM's first 64 KB, where the stubs' copies run
LOW_END = 0x8c010000
# the vectors the CPU enters, the register each one's code comes from, and the stub each goes on to, by crash.c's name
# for the place of its copy at VBR
VECTORS = {0x100: ('EXPEVT', 'EXCEPTION_STUB'), 0x400: ('EXPEVT', 'EXCEPTION_STUB'),
           0x600: ('INTEVT', 'INTERRUPT_STUB')}
# each copy's stub, by its first word and the word after its last
STUBS = {'EXCEPTION_STUB': ('_syIntExpISRTop', '_syIntExpISRBottom'),
         'INTERRUPT_STUB': ('_syIntISRTop', '_syIntISRBottom')}
REGISTERS = {'EXPEVT': 0xff000024, 'INTEVT': 0xff000028}
# the code the register a vector doesn't read holds: a bus event's, past CODES, whose handler word the model sets so
# that an entry that read it would end otherwise than its own code's word says
OTHER_CODE = 0xa00
# a code's handler word, VBR + HANDLERS + code / 8, as USER_VECT and the masters read it, for every code Shinobi
# gives a handler, 0x40 to 0x800, and the two codes past it the CPU raises
HANDLERS = 0x1c0
CODES = range(0x40, 0x840, 0x20)
# kept's words: R1, the code and the stub's copy, which every event writes, then the copies' addresses crash_install
# stores, and the FPSCR an event the screen takes found. saved's are PR, then R0 to R14
KEPT_R1, KEPT_CODE, KEPT_STUB, KEPT_EXCEPTION_STUB, KEPT_INTERRUPT_STUB, KEPT_FPSCR = 0, 1, 2, 3, 4, 5
# SR's bits as an event leaves them: MD, RB and BL set, and FD, M, Q, the interrupt mask and S as the stopped code had
# them. T is the model's t. FD disables the FPU, and an FPU instruction under it with BL set resets the console
SR_EVENT, SR_KEPT, SR_FD = 0x70000000, 0x000083f2, 0x00008000
# FPSCR's bits, and the value the entry gives it before C runs: Shinobi's masters' for a handler
FPSCR_BITS, GAME_FPSCR = 0x003fffff, 0x00040001
# the characters the screen has glyphs for, and its columns
GLYPHS = set('ABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789 ._-')
COLUMNS = 44
# the codes the CPU raises no event for: IRL's fifteenth, which requests no interrupt, and the SH-4's reserved
# interrupt codes
RESERVED = {0x3e0, 0x5c0, 0x5e0, 0x6e0, 0x780, 0x7a0, 0x7c0, 0x7e0}


class Stop(Exception):
    pass


class Machine:
    """The SH-4's registers and the memory the entries reach: each allocated section of a link, VBR's room, EXPEVT
    and INTEVT. sr is SR but T, which t holds. written holds each word the run stored to."""

    def __init__(self, regions, registers):
        self.regions = regions
        self.io = dict(registers)
        self.r = [0] * 16
        self.pr = self.dbr = self.t = self.sr = self.fpscr = 0
        self.vbr = VBR
        self.written = set()

    def place(self, address, size):
        for base, data in self.regions:
            if base <= address and address + size <= base + len(data):
                return data, address - base
        raise Stop(f'{address:#010x} is no memory of the model\'s')

    def read(self, address, size):
        if size == 4 and address in self.io:
            return self.io[address]
        if address % size:
            raise Stop(f'an address error at {address:#010x}')
        data, offset = self.place(address, size)
        return int.from_bytes(data[offset:offset + size], 'little')

    def write(self, address, value):
        if address % 4:
            raise Stop(f'an address error at {address:#010x}')
        data, offset = self.place(address, 4)
        data[offset:offset + 4] = (value & 0xffffffff).to_bytes(4, 'little')
        self.written.add(address)

    def run(self, pc, ends, steps=200):
        """Run from pc until it reaches an address of ends, and return that address."""
        for _ in range(steps):
            if pc in ends:
                return pc
            pc = self.step(pc)
        raise Stop(f'no end within {steps} instructions')

    def step(self, pc, slot=False):
        op = self.read(pc, 2)
        n, m, low = (op >> 8) & 15, (op >> 4) & 15, op & 0xff
        r = self.r
        top = op >> 12
        if slot and (top in (0x8, 0x9, 0xa, 0xb, 0xd) or op & 0xf0ff in (0x400b, 0x402b, 0x0003, 0x0023)):
            raise Stop(f'a branch or a PC-relative load in a delay slot at {pc:#010x}')
        if op == 0x0009:
            pass
        elif top == 0xd:
            r[n] = self.read((pc & ~3) + 4 + low * 4, 4)
        elif top == 0x9:
            value = self.read(pc + 4 + low * 2, 2)
            r[n] = value - 0x10000 if value & 0x8000 else value
        elif top == 0xa:
            target = pc + 4 + ((op & 0xfff) - 0x1000 if op & 0x800 else op & 0xfff) * 2
            self.step(pc + 2, True)
            return target
        elif top == 0x8 and n in (0x9, 0xb, 0xd, 0xf):
            target = pc + 4 + (low - 0x100 if low & 0x80 else low) * 2
            taken = self.t == (n in (0x9, 0xd))
            if n in (0xd, 0xf):
                self.step(pc + 2, True)
                return target if taken else pc + 4
            return target if taken else pc + 2
        elif op & 0xf0ff == 0x402b:
            target = r[n]
            self.step(pc + 2, True)
            return target
        elif op & 0xf0ff == 0x40fa:
            self.dbr = r[n]
        elif op & 0xf0ff == 0x00fa:
            r[n] = self.dbr
        elif op & 0xf0ff == 0x0022:
            r[n] = self.vbr
        elif op & 0xf0ff == 0x0002:
            r[n] = self.sr | self.t
        elif op & 0xf0ff == 0x400e:
            self.sr, self.t = r[n] & ~1, r[n] & 1
        elif op & 0xf0ff in (0x006a, 0x406a):
            if self.sr & SR_FD:
                raise Stop(f'an FPU instruction under SR.FD at {pc:#010x}')
            if op & 0xf000:
                self.fpscr = r[n] & FPSCR_BITS
            else:
                r[n] = self.fpscr
        elif op & 0xf0ff == 0x002a:
            r[n] = self.pr
        elif op & 0xf0ff == 0x4009:
            r[n] >>= 2
        elif op & 0xf0ff == 0x4001:
            self.t, r[n] = r[n] & 1, r[n] >> 1
        elif top == 0x2 and op & 15 == 2:
            self.write(r[n], r[m])
        elif top == 0x2 and op & 15 == 6:
            r[n] = (r[n] - 4) & 0xffffffff
            self.write(r[n], r[m])
        elif top == 0x2 and op & 15 == 8:
            self.t = int(r[n] & r[m] == 0)
        elif top == 0x2 and op & 15 == 9:
            r[n] &= r[m]
        elif top == 0x1:
            self.write((r[n] + (op & 15) * 4) & 0xffffffff, r[m])
        elif top == 0x5:
            r[n] = self.read((r[m] + (op & 15) * 4) & 0xffffffff, 4)
        elif top == 0x6 and op & 15 == 2:
            r[n] = self.read(r[m], 4)
        elif top == 0x6 and op & 15 == 3:
            r[n] = r[m]
        elif top == 0x0 and op & 15 == 0xe:
            r[n] = self.read((r[0] + r[m]) & 0xffffffff, 4)
        elif top == 0x3 and op & 15 == 0xc:
            r[n] = (r[n] + r[m]) & 0xffffffff
        elif top == 0x3 and op & 15 == 0:
            self.t = int(r[n] == r[m])
        else:
            raise Stop(f'the model runs no {op:#06x}, at {pc:#010x}')
        for index, value in enumerate(r):
            r[index] = value & 0xffffffff
        return pc + 2


class Link:
    """A link's allocated sections and its names' addresses. A static's name is crash.c's where another file has one
    too: the locals that follow the file symbol before report_again's, which no other file defines."""

    def __init__(self, path):
        self.path = Path(path)
        found = elf.read(self.path.read_bytes(), str(path))
        self.sections = [(section.address, section.size, section.kind, section.data)
                         for section in elf.allocated_sections(found).values() if section.size]
        files, file, home = [], {}, None
        self.names = dict(ELSEWHERE)
        for symbol in found.symbols:
            if symbol.kind == elf.FILE_SYMBOL:
                file = {}
                files.append(file)
            elif elf.names_definition(symbol) and symbol.bind == elf.LOCAL:
                file.setdefault(symbol.name, symbol.value)
                home = file if symbol.name == '_report_again' else home
            elif elf.names_definition(symbol):
                self.names[symbol.name] = symbol.value
        self.names.update(home or {})

    def __getitem__(self, name):
        # a whole program's link may rename a static, as kept.lto_priv.0
        if name not in self.names:
            renamed = [found for found in self.names if found.startswith(name + '.')]
            if len(renamed) == 1:
                return self.names[renamed[0]]
        return self.names[name]

    def memory(self):
        """A copy of each section that holds the entries, their data or the causes, as (address, bytes)."""
        wanted = [self[name] for name in ('_crash_exception_entry', '_kept', '_saved', '_taken', '_causes')]
        return [(address, bytearray(size) if kind == elf.NOBITS else bytearray(data))
                for address, size, kind, data in self.sections
                if any(address <= place < address + size for place in wanted)]

    def word(self, regions, address):
        for base, data in regions:
            if base <= address < base + len(data):
                return int.from_bytes(data[address - base:address - base + 4], 'little')
        raise KeyError(hex(address))

    def text(self, regions, address):
        for base, data in regions:
            if base <= address < base + len(data):
                offset = address - base
                return data[offset:data.index(b'\0', offset)].decode('latin-1')
        raise KeyError(hex(address))


def trampoline(link, name):
    """The words of the trampoline name, as crash_install copies them."""
    regions = link.memory()
    start, end = link[f'_{name}'], link[f'_{name}_end']
    return [link.word(regions, address) for address in range(start, end, 4)]


@functools.lru_cache(maxsize=None)
def places():
    """Where crash_install copies each stub, as crash.c's EXCEPTION_STUB and INTERRUPT_STUB give it from VBR."""
    found = re.findall(r'^#define ((?:EXCEPTION|INTERRUPT)_STUB) (0x[0-9a-f]+)$', (ROOT / SOURCE).read_text(), re.M)
    return {name: int(value, 16) for name, value in found}


def spans(link):
    """Each span of VBR's room crash_install writes, (offset from VBR, bytes): the trampolines, then the copies."""
    found = [(vector, 4 * len(trampoline(link, name))) for vector, name in TRAMPOLINES.items()]
    return found + [(offset, link[STUBS[name][1]] - link[STUBS[name][0]]) for name, offset in sorted(places().items())]


class Run(sh4.Machine):
    """tests/sh4.py's SH-4, with the control registers crash.c reads and writes in control, by name, and SR's T in t.
    A call of an address of fakes returns at once. events notes it, as (its name in fakes, R4, and R5 or, for a draw,
    the text at R5), and notes each write of SR, as ('mask', the mask it sets), and each store to VBR's room, as
    ('vbr', its address)."""

    def __init__(self, image, fakes, control):
        super().__init__(image)
        self.fakes = fakes
        self.control = dict(control)
        self.events = []
        # the addresses a store to notes, as ('store', address)
        self.watched = set()

    def text(self, address):
        found = bytearray()
        while byte := self.load(address + len(found), 1, claims=False):
            found.append(byte)
        return found.decode('latin-1')

    def do_stc(self, source, target):
        self.r[self.number(target)] = self.control[source] | (self.t if source == 'sr' else 0)

    def do_ldc(self, source, target):
        if target != 'sr':
            raise sh4.Unmodeled(f'an LDC to {target}')
        value = self.r[self.number(source)]
        self.control['sr'], self.t = value & ~1, value & 1
        self.events.append(('mask', (value >> 4) & 15))

    def store(self, address, value, size):
        if VBR <= address < VBR + VBR_BYTES:
            self.events.append(('vbr', address))
        if address in self.watched:
            self.events.append(('store', address))
        super().store(address, value, size)

    def step(self, pc):
        # a fake runs as an RTS, and the word after it as that RTS's slot, a NOP. one named stop ends the run
        if pc in self.fakes:
            name = self.fakes[pc]
            if name == 'stop':
                raise Stop(f'a call of {pc:#010x}')
            self.events.append((name, self.r[4], self.text(self.r[5]) if name == 'draw' else self.r[5]))
            return 'return', self.pr
        return None if pc - 2 in self.fakes else super().step(pc)


def stub_word(top, index):
    """The word the model gives the stub at top's index'th word: the stub's own address's low half, then index."""
    return (top & 0xffff) << 16 | index


@functools.lru_cache(maxsize=None)
def image(path):
    """The link at path as tests/sh4.py reads it, with its .bss, which the program's start clears, as zeros."""
    test_ld.toolchain(('bin/sh-elf-objdump',))
    found = sh4.Image.linked(test_ld.TOOLCHAIN / 'bin/sh-elf-objdump', path)
    found.spans += [(address, bytes(size)) for address, size, kind, _ in Link(path).sections if kind == elf.NOBITS]
    return found


@functools.lru_cache(maxsize=None)
def installed(path):
    """The link at path and the Run crash_install leaves there, from SR RUN_SR, with the words stub_word gives in each
    stub and in the word at its bottom, which crash_install leaves."""
    link = Link(path)
    run = Run(image(path), {link['_syCacheOCWB']: 'write back', P2 | link['_syCacheICI_P2_']: 'invalidate'},
              {'sr': RUN_SR, 'vbr': VBR})
    for top, bottom in STUBS.values():
        run.put(link[top], [stub_word(link[top], index) for index in range((link[bottom] - link[top]) // 4 + 1)])
    run.written = set()
    run.r[15] = RUN_STACK
    run.call(link['_crash_install'])
    return link, run


def enter(link, vector, code, handler, others, taken=0, seed=0):
    """Install the trampolines at VBR and store the stubs' copies' addresses as crash_install does, which the Entries
    tests hold, give code's word handler and every other code's word others, set taken, and enter vector with code in
    its register, another in the other one, and registers, SR and FPSCR of seed. It returns the machine, its first
    registers, PR, SR and FPSCR, and where the run ended."""
    regions = link.memory()
    room = bytearray(VBR_BYTES)
    for place, name in TRAMPOLINES.items():
        for index, word in enumerate(trampoline(link, name)):
            struct.pack_into('<I', room, place + index * 4, word)
    for each in (*CODES, OTHER_CODE):
        struct.pack_into('<I', room, HANDLERS + each // 8, handler if each == code else others)
    regions.append((VBR, room))
    machine = Machine(regions, {address: OTHER_CODE for address in REGISTERS.values()})
    machine.io[REGISTERS[VECTORS[vector][0]]] = code
    machine.write(link['_taken'], taken)
    copies = {name: VBR + offset for name, offset in places().items()}
    machine.write(link['_kept'] + 4 * KEPT_EXCEPTION_STUB, copies['EXCEPTION_STUB'])
    machine.write(link['_kept'] + 4 * KEPT_INTERRUPT_STUB, copies['INTERRUPT_STUB'])
    chosen = random.Random(seed)
    machine.r = [chosen.getrandbits(32) for _ in range(16)]
    machine.pr, machine.dbr, machine.t = chosen.getrandbits(32), chosen.getrandbits(32), chosen.getrandbits(1)
    machine.sr, machine.fpscr = SR_EVENT | chosen.getrandbits(32) & SR_KEPT, chosen.getrandbits(32) & FPSCR_BITS
    machine.written = set()
    first = list(machine.r), machine.pr, machine.sr, machine.fpscr
    ends = {link['_report'], link['_report_again'], *copies.values(), *(link[top] for top, _ in STUBS.values())}
    return machine, first, machine.run(VBR + vector, ends)


def failures(link):
    """What the entries of link do otherwise than crash.c says, for each vector, code and handler, as text. An event
    that goes on to Shinobi may find DBR and SR's T changed: the trampoline keeps R0 in DBR, the stub reads neither, and
    the event kept T in SSR. One the screen takes reaches C under SR.BL, with the FPU on and the game's FPSCR, and
    keeps the FPSCR it found."""
    found = []
    kept, saved = link['_kept'], link['_saved']
    stack_end = link['_own_stack'] + 1024 * 4
    brk = link['_syIntBrkRteRte']
    copies = places()
    for vector, (_, stub) in VECTORS.items():
        for code in CODES:
            for handler, others in ((brk, 0x8c123456), (0x8c123456, brk), (0, brk)):
                for taken in (0, 1):
                    where = f'vector {vector:#x}, code {code:#x}, handler {handler:#x}, taken {taken}'
                    try:
                        machine, (registers, pr, sr, fpscr), end = enter(link, vector, code, handler, others, taken,
                                                                        code)
                    except Stop as stop:
                        found.append(f'{where}: {stop}')
                        continue
                    kept_words = {kept + 4 * index for index in range(3)}
                    if handler != brk:
                        if end >= LOW_END:
                            found.append(f'{where}: went on to {end:#x}, past RAM\'s first 64 KB')
                        elif end != VBR + copies[stub]:
                            found.append(f'{where}: went to {end:#x}, not to the stub\'s copy at VBR + {stub}')
                        elif machine.r != registers or machine.pr != pr:
                            found.append(f'{where}: reached the stub\'s copy with registers changed')
                        elif machine.sr != sr or machine.fpscr != fpscr:
                            found.append(f'{where}: reached the stub\'s copy with SR or FPSCR changed')
                        elif not machine.written <= kept_words:
                            found.append(f'{where}: wrote past kept')
                        continue
                    kept_words.add(kept + 4 * KEPT_FPSCR)
                    if end != link['_report_again' if taken else '_report']:
                        found.append(f'{where}: went to {end:#x}, not to the report')
                    elif machine.r[15] != stack_end:
                        found.append(f'{where}: reached the report with R15 {machine.r[15]:#x}')
                    elif machine.sr != sr & ~SR_FD:
                        found.append(f'{where}: reached the report with SR {machine.sr:#x}, not {sr & ~SR_FD:#x}')
                    elif machine.fpscr != GAME_FPSCR:
                        found.append(f'{where}: reached the report with FPSCR {machine.fpscr:#x}')
                    elif machine.read(kept + 4 * KEPT_CODE, 4) != code:
                        found.append(f'{where}: kept another code')
                    elif machine.read(kept + 4 * KEPT_FPSCR, 4) != fpscr:
                        found.append(f'{where}: kept another FPSCR')
                    elif taken and not machine.written <= kept_words:
                        found.append(f'{where}: wrote past kept')
                    elif not taken and [machine.read(saved + 4 * index, 4) for index in range(16)] != \
                            [pr, *registers[:15]]:
                        found.append(f'{where}: saved other than PR and R0 to R14')
                    elif not machine.written <= kept_words | {saved + 4 * index for index in range(16)}:
                        found.append(f'{where}: wrote past kept and saved')
    return found


def pushed(source):
    """The words syIntMasterISR_2 pushes for an event, from its ?nested_entry, where the outermost event's run joins
    the nested ones', on: each register by its word's place below the frame's top, the first 1."""
    found = {}
    for line in source.split('\n?nested_entry:\n', 1)[1].splitlines():
        push = re.fullmatch(r'\s+(?:STC|STS|MOV)\.L\s+(\w+),@-R15\s*', line)
        if not push:
            break
        found[push[1]] = len(found) + 1
    return found


def stub_bytes(source, top, bottom):
    """The bytes of syIntIsr.src's stub from the label top to the label bottom, two an instruction and four a word."""
    body = source.split(f'\n{top}:\n', 1)[1].split(f'\n{bottom}:\n', 1)[0]
    lines = [line.split(';', 1)[0].strip() for line in body.splitlines()]
    return sum(4 if line.startswith('.DATA.L') else 2 for line in lines if line and not line.endswith(':'))


def frame_words(source):
    """crash.c's FRAME_ names, by their values."""
    return {name: int(value) for name, value in re.findall(r'^#define FRAME_(\w+) (\d+)$', source, re.M)}


def check(path):
    """Run failures() against the link at path, print each, and exit with 1 where there is one."""
    found = failures(Link(path))
    for failure in found:
        print(failure)
    if found:
        sys.exit(1)
    print(f'{path}: each of {len(CODES)} codes at each of {len(VECTORS)} vectors goes where crash.c says')


# the directory the fixture lies in while the tests run
FIXTURE = []


def fixture():
    """The fixture's link, built once: crash.c compiled as make dc does and linked alone, at ORIGIN."""
    test_ld.toolchain(test_ld.TOOLS + ('bin/sh-elf-objdump',))
    if not FIXTURE:
        temporary = tempfile.TemporaryDirectory()
        root = Path(temporary.name)
        test_ld.run('bin/sh-elf-gcc', *test_ld.flags(), '-Isdk/include', '-Isrc', '-I.', '-c', '-o',
                    str(root / 'crash.o'), SOURCE, root=ROOT)
        defined = [f'--defsym={name}={address:#x}' for name, address in ELSEWHERE.items()]
        test_ld.run('bin/sh-elf-ld', '-m', 'shlelf', f'-Ttext={ORIGIN:#x}', '-e', f'{ORIGIN:#x}', *defined, '-o',
                    str(root / 'crash.elf'), str(root / 'crash.o'), root=ROOT)
        FIXTURE.append(temporary)
    return Path(FIXTURE[0].name) / 'crash.elf'


class Entries(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        cls.path = fixture()
        cls.link = Link(cls.path)

    def test_takes_each_code_whose_handler_is_syIntBrkRteRte_and_sends_every_other_on_untouched(self):
        self.assertEqual(failures(self.link), [])

    def test_sends_each_event_it_leaves_to_shinobi_on_to_a_stub_below_0x8c010000(self):
        # a stub stores R0 in a word of its own and loads it back by a PC-relative MOV.L. a recompiler that takes a word
        # of a code page as a constant, as one may past RAM's first 64 KB, gives that MOV.L the word from before the
        # store. the run ends at the copy or at the stub in 1ST_READ, wherever the entry jumps
        brk = self.link['_syIntBrkRteRte']
        for vector, (_, stub) in VECTORS.items():
            for code in (0x160, 0x320, 0x360, 0x400):
                _, _, end = enter(self.link, vector, code, 0x8c123456, brk)
                self.assertLess(end, LOW_END, f'vector {vector:#x}, code {code:#x}')
                self.assertEqual(end, VBR + places()[stub], f'vector {vector:#x}, code {code:#x}')

    def test_copies_each_stub_whole_below_0x8c010000_and_each_span_clear_of_the_others_and_the_handler_words(self):
        # the handler words lie from VBR + HANDLERS + 0x40 / 8, code 0x40's, to below VBR + HANDLERS + 0xc00 / 8, past
        # the bus events' last, as sdk/shinobi/syChain.c keys them
        taken = set(range(HANDLERS + 0x40 // 8, HANDLERS + 0xc00 // 8))
        self.assertEqual(set(places()), set(STUBS))
        for name, offset in sorted(places().items()):
            top, bottom = STUBS[name]
            length = self.link[bottom] - self.link[top]
            self.assertEqual(length, stub_bytes((ROOT / MASTERS).read_text(), top, bottom), name)
            self.assertEqual(offset % 4, 0, name)
            self.assertLessEqual(VBR + offset + length, LOW_END, name)
        for offset, length in spans(self.link):
            self.assertTrue(length, hex(offset))
            self.assertFalse(set(range(offset, offset + length)) & taken, hex(offset))
            taken |= set(range(offset, offset + length))

    def test_installs_the_trampolines_and_the_stubs_copies_and_writes_nothing_else_of_vbr_s_room(self):
        link, run = installed(self.path)
        wanted = {}
        for vector, name in TRAMPOLINES.items():
            wanted.update({VBR + vector + 4 * index: word for index, word in enumerate(trampoline(link, name))})
        for name, offset in places().items():
            top, bottom = STUBS[name]
            wanted.update({VBR + offset + 4 * index: stub_word(link[top], index)
                           for index in range((link[bottom] - link[top]) // 4)})
        written = {at for at in run.written if VBR <= at < VBR + VBR_BYTES}
        self.assertEqual(written, {at + i for at in wanted for i in range(4)})
        self.assertEqual({at: run.load(at, 4) for at in wanted}, wanted)
        self.assertEqual(run.words(link['_kept'] + 4 * KEPT_EXCEPTION_STUB, 2),
                         [VBR + places()['EXCEPTION_STUB'], VBR + places()['INTERRUPT_STUB']])

    def test_writes_each_span_back_and_invalidates_the_instruction_cache_with_every_interrupt_masked(self):
        _, run = installed(self.path)
        events = run.events
        masks = [at for at, event in enumerate(events) if event[0] == 'mask']
        stores = [at for at, event in enumerate(events) if event[0] == 'vbr']
        backs = [at for at, event in enumerate(events) if event[0] == 'write back']
        invalidations = [at for at, event in enumerate(events) if event[0] == 'invalidate']
        # the mask is 15 from before the first store to past the invalidation, and then the caller's again
        self.assertEqual([events[at][1] for at in masks], [15, (RUN_SR >> 4) & 15])
        self.assertEqual(len(invalidations), 1)
        self.assertLess(masks[0], min(stores))
        self.assertLess(max(stores + backs), invalidations[0])
        self.assertLess(invalidations[0], masks[1])
        # each span is written back whole, after its last store
        self.assertEqual(sorted(events[at][1:] for at in backs),
                         sorted((VBR + offset, length) for offset, length in spans(self.link)))
        for at in backs:
            start, length = events[at][1:]
            self.assertFalse([later for later in stores if later > at and start <= events[later][1] < start + length])

    def test_names_each_code_the_cpu_raises_in_capitals_that_fit_a_line(self):
        regions = self.link.memory()
        table = self.link['_causes']
        names = {code: self.link.word(regions, table + 4 * (code // 0x20)) for code in CODES}
        named = {code: self.link.text(regions, address) for code, address in names.items() if address}
        self.assertEqual(set(CODES) - set(named), RESERVED)
        for code, name in named.items():
            self.assertLessEqual(len(name), COLUMNS, hex(code))
            self.assertLessEqual(set(name), GLYPHS, hex(code))
        self.assertEqual(
            [named[code] for code in (0x0e0, 0x100, 0x120, 0x160, 0x180, 0x1a0, 0x320, 0x360, 0x3a0, 0x6c0, 0x800)],
            ['ADDRESS ERROR ON A READ', 'ADDRESS ERROR ON A WRITE', 'FPU EXCEPTION', 'TRAPA', 'ILLEGAL INSTRUCTION',
             'ILLEGAL INSTRUCTION IN A DELAY SLOT', 'IRL INTERRUPT AT LEVEL 6', 'IRL INTERRUPT AT LEVEL 4',
             'IRL INTERRUPT AT LEVEL 2', 'DMA ADDRESS ERROR', 'FPU DISABLED'])


class Watch(unittest.TestCase):
    """The hang watch, hang_vblank as the vblank's chain calls it and crash_frame as a frame's end does, run on
    tests/sh4.py's SH-4 from the fixture's link. Shinobi's syIntIntStack is null where a test lays no frame, so each
    vblank stops the PC SPC holds. A draw of the report notes its line and text, and draws nothing."""

    # the vblanks with no frame's end and no flip that make a hang, crash.c's CRASH_HANG, and PCs the vblanks stop
    HANG = 1800
    STALL = 10
    TSTR = 0xffd80004
    TCOR1 = 0xffd80014
    TCNT1 = 0xffd80018
    TCR1 = 0xffd8001c
    TCOR2 = 0xffd80020
    TCNT2 = 0xffd80024
    TCR2 = 0xffd80028
    IPRA = 0xffd00004
    TUNI2_VECT = VBR + HANDLERS + 0x440 // 8
    PCS = [0x8c020000 + 0x100 * n for n in range(5)]

    def start(self, draw='draw'):
        """A Run of the fixture for the watch, where a draw is the fake draw names."""
        path = fixture()
        self.link = Link(path)
        draws = [name for name in self.link.names if name == '_draw' or name.startswith('_draw.')]
        fakes = {self.link[name]: draw for name in draws}
        fakes.update({self.link['_syChainAddHandler']: 'join', self.link['_stage_get_stage_act']: 'stage'})
        banks = {f'r{n}_bank': 0 for n in range(8)}
        self.run = Run(image(path), fakes, {'sr': RUN_SR, 'vbr': VBR, 'spc': 0, 'ssr': 0, 'sgr': 0, **banks})
        for name in ('_game_mode', '__nj_vsync_count_', '_syIntIntStack', '_syIntLastStack', '_syIntNestCount'):
            self.run.put(self.link[name], [0])
        self.run.put(self.TUNI2_VECT, [self.link['_syIntBrkRteRte']])
        self.run.put(0xffd80000, [0] * 12)
        self.run.put(0xffd00000, [0] * 4)

    def setUp(self):
        self.start()

    def call(self, name, *arguments):
        """Call name with arguments, and return the lines it draws, as (line, text)."""
        self.run.r[15] = RUN_STACK
        self.run.events = []
        self.run.call(self.link[name], *arguments)
        return [event[1:] for event in self.run.events if event[0] == 'draw']

    def vblank(self, pc, flip=False):
        """The lines a vblank that stops pc draws, after the game asks a flip where flip is set."""
        if flip:
            count = self.link['__nj_vsync_count_']
            self.run.put(count, [self.run.load(count, 4) + 1])
        self.run.control['spc'] = pc
        return self.call('_hang_vblank', 0)

    def idle(self, pcs):
        """Run a vblank for each of pcs until one draws, and return how many ran and what the last drew."""
        for count, pc in enumerate(pcs, 1):
            drawn = self.vblank(pc)
            if drawn:
                return count, dict(drawn)
        return len(pcs), {}

    def test_reports_on_the_1800th_idle_vblank_and_sees_the_latest_different_pcs_the_latest_first(self):
        a, b, c, d, e = self.PCS
        self.call('_crash_frame')
        self.assertEqual(self.vblank(a), [])
        count, lines = self.idle([a, b, a, c, d] + [e] * self.HANG)
        self.assertEqual(count, self.HANG)
        self.assertEqual(lines[0], f'HANG {self.HANG:08x}')
        self.assertIn(f'SEEN {e:08x} {d:08x} {c:08x} {a:08x}', lines.values())

    def test_a_frame_s_end_or_a_flip_is_the_game_running(self):
        a, b, c, _, _ = self.PCS
        self.call('_crash_frame')
        self.assertEqual(self.idle([a] * self.HANG), (self.HANG, {}))
        # a flip with no frame's end, as the movie player's
        self.assertEqual(self.vblank(b, flip=True), [])
        self.assertEqual(self.idle([b] * (self.HANG - 1)), (self.HANG - 1, {}))
        count, lines = self.idle([c])
        self.assertEqual(lines[0], f'HANG {self.HANG:08x}')
        self.assertIn(f'SEEN {c:08x} {b:08x}', lines.values())
        # a frame's end after the report
        self.call('_crash_frame')
        self.assertEqual(self.idle([a] * self.HANG), (self.HANG, {}))

    def test_shows_three_callers_to_a_line_and_24_at_most(self):
        # a JSR's address, and a stack at SGR of count words that each return past its slot, and then zeros
        call, stack = 0x8c030000, 0x8c040000
        for count, rows in ((3, [3, 0]), (4, [3, 1]), (25, [3] * 8 + [0])):
            with self.subTest(count=count):
                self.start()
                self.run.store(call, 0x400b, 2)
                self.run.put(stack, [call + 4] * count + [0] * (512 - count))
                self.run.control['sgr'] = stack
                self.call('_crash_frame')
                _, lines = self.idle([self.PCS[0]] * (self.HANG + 1))
                seen = next(line for line, text in lines.items() if text.startswith('SEEN'))
                callers = [lines[line].split() for line in sorted(lines) if line > seen]
                self.assertEqual([len(row) // 2 for row in callers], rows)
                self.assertEqual([word for row in callers for word in row[1::2]], [f'{call + 4:08x}'] * min(count, 24))

    def test_reports_sr_pc_pr_and_r0_to_r14_from_the_outermost_event_s_frame(self):
        # a frame at syIntIntStack's top whose word -n is 0x11000000 + n, but SSR, with RB set, so that the frame holds
        # R0 to R7, and SPC, the PC the vblank stopped
        top, pc = RUN_STACK - 0x800, self.PCS[0]
        words = {n: 0x11000000 + n for n in range(1, 26)}
        words.update({1: 0x20000000, 2: pc})
        for n, word in words.items():
            self.run.put(top - 4 * n, [word])
        self.run.put(self.link['_syIntIntStack'], [top])
        self.run.put(self.link['_syIntNestCount'], [1])
        self.call('_crash_frame')
        _, lines = self.idle([pc] * (self.HANG + 1))
        self.assertIn(f'PC {pc:08x} PR {words[3]:08x} SR {words[1]:08x}', lines.values())
        rows = [lines[line].split() for line in sorted(lines) if re.fullmatch(r'R[0-9a-f]( [0-9a-f]{8})+', lines[line])]
        self.assertEqual([row[0] for row in rows], ['R0', 'R4', 'R8', 'Rc'])
        # Rn is word -(22 - n), where Frame holds that the master pushes it
        self.assertEqual([word for row in rows for word in row[1:]], [f'{words[22 - n]:08x}' for n in range(15)])

    def test_crash_frame_writes_the_frames_word_alone_once_it_has_joined_the_chain(self):
        self.call('_crash_frame')
        self.run.written = set()
        self.call('_crash_frame')
        self.assertEqual({at & -4 for at in self.run.written if not RUN_STACK - 0x1000 <= at < RUN_STACK},
                         {self.link['_frames']})

    def test_port_stop_masks_every_interrupt_before_it_writes_stopped(self):
        self.start(draw='stop')
        what = RUN_STACK + 0x100
        self.run.put(what, [int.from_bytes(b'LOST', 'little'), 0])
        stopped = self.link['_stopped']
        self.run.watched = set(range(stopped, stopped + 16 * 4))
        with self.assertRaises(Stop):
            self.call('_port_stop', what, 0, 1)
        kinds = [event[0] for event in self.run.events if event[0] in ('mask', 'store')]
        self.assertEqual(kinds[0], 'mask')
        self.assertIn('store', kinds)

    def test_crash_frame_arms_tmu2_watchdog_at_priority_15_when_free(self):
        # Not armed until the first vblank confirms the handler joined the chain
        self.call('_crash_frame')
        self.assertEqual(self.run.load(self.TUNI2_VECT, 4), self.link['_syIntBrkRteRte'])
        self.assertEqual(self.run.load(self.TSTR, 1) & 0x04, 0)
        self.assertEqual(self.vblank(self.PCS[0]), [])
        self.assertEqual(self.run.load(self.TUNI2_VECT, 4), self.link['_stall_tick'])
        self.assertEqual(self.run.load(self.TCOR2, 4), 48827)
        self.assertEqual(self.run.load(self.TCNT2, 4), 48827)
        self.assertEqual(self.run.load(self.TCR2, 2), 0x0024)
        self.assertEqual(self.run.load(self.IPRA, 2) & 0x00f0, 0x00f0)
        self.assertEqual(self.run.load(self.TSTR, 1) & 0x04, 0x04)
        # Simulating src/system/timer.c's timer_start() on TMU1 leaves TMU2 intact
        tstr = self.run.load(self.TSTR, 1)
        self.run.store(self.TSTR, tstr & ~0x02, 1)
        self.run.store(self.TCR1, 0, 2)
        self.run.store(self.TCOR1, 12500000, 4)
        self.run.store(self.TCNT1, 12500000, 4)
        self.run.store(self.TSTR, tstr | 0x02, 1)
        self.assertEqual(self.run.load(self.TSTR, 1) & 0x04, 0x04)
        self.assertEqual(self.run.load(self.TCR2, 2), 0x0024)
        self.assertEqual(self.run.load(self.IPRA, 2) & 0x00f0, 0x00f0)
        # crash_stop() cleanly disarms TMU2 before sbExitSystem / LOADER.BIN
        self.call('_crash_stop')
        self.assertEqual(self.run.load(self.TSTR, 1) & 0x04, 0)
        self.assertEqual(self.run.load(self.TCR2, 2), 0)
        self.assertEqual(self.run.load(self.IPRA, 2) & 0x00f0, 0)
        self.assertEqual(self.run.load(self.TUNI2_VECT, 4), self.link['_syIntBrkRteRte'])

    def test_crash_frame_leaves_tmu2_alone_when_busy_or_claimed(self):
        # already running
        self.run.store(self.TSTR, 0x04, 1)
        self.call('_crash_frame')
        self.assertEqual(self.vblank(self.PCS[0]), [])
        self.assertEqual(self.run.load(self.TUNI2_VECT, 4), self.link['_syIntBrkRteRte'])
        # already claimed by another handler
        self.start()
        self.run.put(self.TUNI2_VECT, [0x8c055550])
        self.call('_crash_frame')
        self.assertEqual(self.vblank(self.PCS[0]), [])
        self.assertEqual(self.run.load(self.TUNI2_VECT, 4), 0x8c055550)
        self.assertEqual(self.run.load(self.TSTR, 1) & 0x04, 0)

    def test_stall_tick_clears_unf_resets_on_vblank_and_reports_on_10th_tick(self):
        pc = self.PCS[0]
        self.call('_crash_frame')
        self.assertEqual(self.vblank(pc), [])
        # 9 ticks without a vblank: no report yet, UNF cleared every time
        for _ in range(self.STALL - 1):
            self.run.store(self.TCR2, 0x0124, 2)
            self.run.control['spc'] = pc
            self.assertEqual(self.call('_stall_tick'), [])
            self.assertEqual(self.run.load(self.TCR2, 2) & 0x0100, 0)
        # a single vblank resets the stall counter on the next tick
        self.assertEqual(self.vblank(pc), [])
        self.run.store(self.TCR2, 0x0124, 2)
        self.run.control['spc'] = pc
        self.assertEqual(self.call('_stall_tick'), [])
        for _ in range(self.STALL - 1):
            self.run.store(self.TCR2, 0x0124, 2)
            self.run.control['spc'] = pc
            self.assertEqual(self.call('_stall_tick'), [])
        # 10th consecutive stalled tick reports STALL
        self.run.store(self.TCR2, 0x0124, 2)
        self.run.control['spc'] = pc
        lines = dict(self.call('_stall_tick'))
        self.assertEqual(self.run.load(self.TCR2, 2) & 0x0100, 0)
        self.assertEqual(lines[0], f'STALL {self.STALL:08x}')
        self.assertIn(f'PC {pc:08x}', lines[1])


class Frame(unittest.TestCase):
    def test_reads_sr_pc_pr_and_r0_to_r14_where_the_master_pushes_them(self):
        words = pushed((ROOT / MASTERS).read_text())
        frame = frame_words((ROOT / SOURCE).read_text())
        self.assertEqual(len(words), 25)
        self.assertEqual({name: words[name] for name in ('SSR', 'SPC', 'PR')},
                         {name: frame[name] for name in ('SSR', 'SPC', 'PR')})
        # crash.c reads Rn at frame[n - FRAME_R0]
        self.assertEqual([words[f'R{n}'] for n in range(15)], [frame['R0'] - n for n in range(15)])

    def test_the_outermost_event_pushes_its_frame_at_syIntIntStack_s_top(self):
        source = (ROOT / MASTERS).read_text()
        self.assertRegex(source, r'MOV\.L\s+_syIntIntStack,R15\n\?nested_entry:\n')

    def test_reads_the_pushes_up_to_the_first_other_instruction(self):
        source = '\n?nested_entry:\n        STC.L       SSR,@-R15\n        MOV.L       R0,@-R15\n        NOP\n' \
                 '        MOV.L       R1,@-R15\n'
        self.assertEqual(pushed(source), {'SSR': 1, 'R0': 2})


if __name__ == '__main__':
    unittest.main()
