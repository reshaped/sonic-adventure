"""Read the Dreamcast picture trace built by make dc-pictures.

    python3 tools/pictures.py --locate build/dc/link/1st_read/final.elf
    python3 tools/pictures.py pictures.bin
    python3 tools/pictures.py --since start.bin end.bin

The first command gives the bounds for a debugger dump. The second
reads exactly that range. The third compares two dumps from one
recording. Times are timer 0 counts from the oldest retained event.
Equal timestamps across the two streams leave their order unknown.
"""

import argparse
import struct
import sys
from collections import namedtuple

import elf
from tool import content, fail, stoppable

HEADER = struct.Struct('<3I')
RECORD = struct.Struct('<5I')
MAIN, IRQ = 32, 64
RINGS = HEADER.size + (MAIN + IRQ) * RECORD.size
MASK = 0xffffffff
MARKS = ('', 'step', 'request', 'flip', 'result', 'blank', 'lists', 'start', 'finish', 'select', 'hold', 'skip')
RESULTS = ('unwanted', 'both', 'none', 'late', 'stopped', 'dropped', 'full', 'first', 'pvr', 'second', 'bitmap', 'spare')
# The low two bits of a hold record give the rate and the busy gate.
# The next three index these combinations of observed work.
PIPELINE = ('no TA, queue or render', 'TA', 'queued', 'TA and queued', 'render', 'TA and render',
            'queued and render', 'TA and queued and render')
# The original dump ends after the rings. New recordings append one
# generation word, counts for each mark and presenter result, and the
# remaining fields of owner.h's picture_totals.
FIELDS = (MARKS[1:] + RESULTS +
          ('extra_steps', 'first_flips', 'late_pairs', 'overflows', 'unfinished', 'fast_holds',
           'render_pending', 'field_skips', 'blocked') + PIPELINE + ('streak', 'longest'))
TRAILER = struct.Struct(f'<{1 + len(FIELDS)}I')
SIZE = RINGS + TRAILER.size
Event = namedtuple('Event', 'tick name serial slot detail')


def locate(path):
    image = elf.read(content(path), str(path))
    for symbol in image.symbols:
        if symbol.name == '_owner_pictures' and elf.names_definition(symbol):
            if symbol.size not in (RINGS, SIZE):
                fail(f'{path}: owner_pictures has {symbol.size} bytes, expected {RINGS} or {SIZE}')
            return f'dump binary memory pictures.bin {symbol.value:#x} {symbol.value + symbol.size:#x}'
    fail(f'{path}: no owner_pictures, run make dc-pictures')


def records(data, offset, capacity, count):
    """Read only published records. A halted writer can have invalidated the oldest one."""
    kinds = range(1, 5) if capacity == MAIN else range(5, len(MARKS))
    for index in range(max(0, count - capacity), count):
        position = offset + index % capacity * RECORD.size
        sequence, tick, mark, serial, detail = RECORD.unpack_from(data, position)
        if sequence != index + 1:
            if index == count - capacity and sequence in (count, count + 1):
                continue
            fail(f'offset {position}: expected sequence {index + 1}, got {sequence}')
        kind, slot = mark & 255, mark >> 8
        if kind not in kinds or slot > 3:
            fail(f'offset {position}: invalid mark {mark:#x}')
        yield Event(tick, MARKS[kind], serial, slot, detail)


def elapsed(tick, origin):
    """Signed separation for a capture shorter than half the timer period."""
    return ((tick - origin + (1 << 31)) & MASK) - (1 << 31)


def header(data):
    if len(data) not in (RINGS, SIZE):
        fail(f'expected {RINGS} or {SIZE} bytes from owner_pictures, got {len(data)}')
    control, main, irq = HEADER.unpack_from(data)
    if len(data) == SIZE and 8 <= control <= 11:
        fail('restart pending, let step 0 finish before dumping owner_pictures')
    if control > 4:
        fail(f'invalid control word {control:#x}')
    return control, main, irq


def decode(data):
    control, main, irq = header(data)
    foreground = list(records(data, HEADER.size, MAIN, main))
    interrupts = list(records(data, HEADER.size + MAIN * RECORD.size, IRQ, irq))
    events = foreground + interrupts
    if not events:
        fail('no picture events')
    anchor = events[0].tick
    events.sort(key=lambda event: elapsed(event.tick, anchor))
    return control, main - len(foreground), irq - len(interrupts), events


def totals(data):
    """Check the two independent publication counts before using any totals."""
    _, main, irq = header(data)
    if len(data) == RINGS:
        fail('this recording has only incident rings, run make dc-pictures for route totals')
    generation, *words = TRAILER.unpack_from(data, RINGS)
    counts = dict(zip(FIELDS, words))
    for name, marks, published in (('foreground', MARKS[1:5], main), ('interrupt', MARKS[5:], irq)):
        if sum(counts[key] for key in marks) != published:
            raise ValueError(f'{name} update in progress, stop between records and dump again')
    if counts['blank'] != counts['select'] + counts['hold'] + counts['skip']:
        raise ValueError('blank without its display decision, stop between interrupts and dump again')
    if not counts['streak'] <= counts['longest'] <= counts['hold']:
        fail('inconsistent hold runs')
    return generation, counts


def summary(data, since=None):
    """A whole recording or the changes since another dump of it."""
    if since is not None:
        # A dump from the wrong address can have plausible counters.
        # Check both histories as the single-dump report does.
        decode(since)
        decode(data)
    generation, counts = totals(data)
    longest = counts.pop('longest')
    del counts['streak']
    if since is not None:
        earlier, start = totals(since)
        if earlier != generation:
            fail('the two dumps span a recorder restart')
        for name in counts:
            counts[name] -= start[name]
            if counts[name] < 0:
                fail(f'{name} went backwards, use two dumps in order from one recording')
    if sum(counts[key] for key in RESULTS) != counts['result']:
        fail('presenter results do not add up to the number of frames')
    checks = counts['select'] + counts['hold']
    completed = counts['select'] - counts['overflows'] - counts['unfinished']
    if (completed < 0 or counts['late_pairs'] > counts['both'] or counts['first_flips'] > counts['flip'] or
            counts['extra_steps'] > counts['step'] or counts['fast_holds'] + counts['blocked'] > counts['hold'] or
            counts['field_skips'] > counts['skip'] or sum(counts[key] for key in PIPELINE) != counts['hold'] or
            counts['render_pending'] > counts['hold']):
        fail('inconsistent picture totals')
    yield f'recording {generation}  ' + ('totals' if since is None else 'changes since earlier dump')
    yield (f"  steps {counts['step']}  extra {counts['extra_steps']}  requests {counts['request']}  "
           f"flips {counts['flip']}  first of pair {counts['first_flips']}")
    wanted = counts['result'] - counts['unwanted']
    yield (f"  eligible frames {wanted}  pairs {counts['both']}  late pairs {counts['late_pairs']}  "
           f"ineligible {counts['unwanted']}")
    yield '  held by presenter  ' + '  '.join(f'{name} {counts[name]}' for name in RESULTS[2:])
    yield (f"  list completions {counts['lists']}  render starts {counts['start']}  "
           f"render ends {counts['finish']}")
    yield (f"  blanks {counts['blank']}  display checks {checks}  completed selections {completed}  "
           f"overflows {counts['overflows']}  unfinished {counts['unfinished']}")
    yield (f"  holds {counts['hold']}  in 60 fps mode {counts['fast_holds']}  "
           f"with render end pending {counts['render_pending']}")
    yield (f"  field skips {counts['field_skips']}  countdown skips {counts['skip'] - counts['field_skips']}  "
           f"30 fps holds at the busy check {counts['blocked']}")
    if counts['hold']:
        yield '  work at hold  ' + '  '.join(f'{key} {counts[key]}' for key in PIPELINE if counts[key])
    # A maximum cannot be subtracted. An earlier run may still own the record.
    yield f'  longest hold run in the whole recording {longest}'


def quantity(count, unit):
    return f"{count} {unit}{'' if count == 1 else 's'}"


def report(data):
    control, lost_main, lost_irq, events = decode(data)
    if len(data) == SIZE:
        try:
            yield from summary(data)
        except ValueError as error:
            yield f'route totals unavailable, {error}'
        yield 'recent history'
    yield f'control {control}   overwritten  main {lost_main}  irq {lost_irq}'
    yield '  counts   event     detail'
    requested = {e.serial: e for e in events if e.name == 'request'}
    selected = held = run = longest = overflow = unfinished = 0
    for tick, name, serial, slot, detail in events:
        if name == 'step':
            text = f'simulation {serial}  step {detail}'
        elif name == 'result':
            reason = detail & 255
            if reason >= len(RESULTS):
                fail(f'invalid presenter result {reason}')
            text = f'{RESULTS[reason]}  late {detail >> 8}'
        elif name == 'blank':
            text = f'previous {serial}  pending {detail:#x}'
            if detail & 4:
                text += '  render end pending'
        elif name == 'skip':
            text = 'field' if detail else 'countdown'
        elif name == 'hold':
            text = f'previous {serial}  rate {60 if detail & 1 else 30}'
            if len(data) == SIZE:
                if detail >> 2 >= len(PIPELINE):
                    fail(f'invalid hold state {detail}')
                if detail & 2:
                    text += '  busy check'
                text += f'  {PIPELINE[detail >> 2]}'
            held += 1
            run += 1
            longest = max(longest, run)
        else:
            text = f'picture {serial}  slot {slot}'
            if name == 'request':
                text += f'  simulation {detail}'
            elif name == 'flip':
                text += '  first of pair' if detail else '  wait for blank'
            elif name == 'lists':
                text += f'  mask {detail:#x}'
            elif name == 'start':
                text += f'  field {detail}'
            elif name == 'finish':
                text += f'  render {detail}'
            elif name == 'select':
                run = 0
                if detail == 1:
                    text += '  overflow'
                    overflow += 1
                elif detail == 2:
                    text += '  unfinished'
                    unfinished += 1
                elif detail == 0:
                    selected += 1
                else:
                    fail(f'invalid selection status {detail}')
                if serial in requested:
                    request = requested[serial]
                    text += f'  simulation {request.detail}  age {elapsed(tick, request.tick)}'
        yield f'{elapsed(tick, events[0].tick):8}   {name:9} {text}'
    checks = selected + held + overflow + unfinished
    missing = f'{unfinished} unfinished, ' if unfinished else ''
    yield (f"{quantity(selected, 'selection')} from {quantity(checks, 'display check')}, "
           f"{quantity(overflow, 'overflow')}, {missing}{quantity(held, 'hold')}, longest run {longest}")


def main(argv):
    parser = argparse.ArgumentParser(prog='pictures', description=__doc__.split('\n')[0])
    mode = parser.add_mutually_exclusive_group()
    mode.add_argument('--locate', action='store_true', help='print the dump command for the linked ELF')
    mode.add_argument('--since', metavar='START', help='show just the changes since an earlier dump')
    parser.add_argument('path', metavar='FILE', help='owner_pictures dump, or final.elf with --locate')
    args = parser.parse_args(argv)
    if args.locate:
        print(locate(args.path))
    elif args.since:
        try:
            print(*summary(content(args.path), content(args.since)), sep='\n')
        except ValueError as error:
            fail(error)
    else:
        print(*report(content(args.path)), sep='\n')


if __name__ == '__main__':
    stoppable()
    main(sys.argv[1:])
