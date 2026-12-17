"""Follow a route through the video chip model, past both ring ends and across a recorder restart."""
import os
import shlex
import struct
import subprocess
import tempfile
import unittest
from pathlib import Path

import pictures
from support import ROOT, make, tree
from test_cli import run


class Build(unittest.TestCase):
    def test_only_dc_pictures_enables_the_two_recorders(self):
        probe = """\
include config/gcc.mk
objects := build/dc/engine/dc/overlay.o build/dc/engine/dc/owner.o build/dc/src/system/present.o
dc-disc dc-pictures: $(objects)
$(objects):
	@echo $(if $(filter -DOWNER_PICTURES,$(GCCFLAGS)),on,off)
"""
        with tree({'Makefile': probe, 'config/gcc.mk': (ROOT / 'config/gcc.mk').read_text()}) as root:
            for goal, state in [('dc-disc', 'off'), ('dc-pictures', 'on')]:
                with self.subTest(goal=goal):
                    code, output = make(root, goal)
                    self.assertEqual(code, 0, output)
                    self.assertEqual(output.splitlines(), [state, state, 'off'])


class Pictures(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        with tempfile.TemporaryDirectory() as scratch:
            root = Path(scratch)
            cc = shlex.split(os.environ.get('CC', 'cc'))
            flags = [*cc, '-O1', '-std=gnu17', '-DOWNER_PICTURES']
            # As in engine/mk/owner.mk, the harness includes the native C headers and the owner sees 32-bit longs.
            subprocess.run([*flags, '-Wall', '-Wextra', '-Werror', '-Iengine/dc', '-idirafter', 'sdk/include',
                            '-c', 'engine/tests/owner_slots.c', '-o', root / 'slots.o'], cwd=ROOT, check=True)
            subprocess.run([*flags, '-w', '-fno-strict-aliasing', '-Dlong=int', '-DOWNER_SLOTS',
                            '-Iengine/tests/host', '-Isdk/include', '-c', 'engine/dc/owner.c', '-o', root / 'owner.o'],
                           cwd=ROOT, check=True)
            subprocess.run([*cc, root / 'slots.o', root / 'owner.o', '-o', root / 'slots'], check=True)
            subprocess.run([root / 'slots'], timeout=10, check=True)
            subprocess.run([root / 'slots', root / 'capture', root / 'start', root / 'end', root / 'gates', root / 'queued'],
                           timeout=10, check=True)
            cls.gates = (root / 'gates').read_bytes()
            cls.queued = (root / 'queued').read_bytes()
            cls.start = (root / 'start').read_bytes()
            cls.end = (root / 'end').read_bytes()
            cls.data = (root / 'capture').read_bytes()

    def test_blank_before_render_end_holds_the_previous_picture(self):
        control, main, irq, events = pictures.decode(self.data)
        self.assertEqual((control, main, irq), (4, 81, 102))
        self.assertGreater(events[0].tick, events[-1].tick)
        self.assertEqual([(e.name, e.serial) for e in events[-6:]],
                         [('blank', 31), ('hold', 31), ('finish', 32), ('blank', 31), ('select', 32), ('result', 32)])
        self.assertTrue(events[-6].detail & 4)
        self.assertEqual(events[-2].slot, 3)
        self.assertEqual(events[-1].detail, 8)
        lines = list(pictures.report(self.data))
        self.assertIn('render end pending', lines[-7])
        self.assertIn('picture 32  slot 3  simulation 32  age 14', lines[-3])
        self.assertIn('pvr  late 0', lines[-2])
        self.assertEqual(lines[-1], '13 selections from 14 display checks, 0 overflows, 1 hold, longest run 1')

    def test_totals_survive_both_ring_wraps_and_stop_on_the_refusal(self):
        self.assertEqual(len(self.data), 2104)
        lines = list(pictures.summary(self.data))
        self.assertIn('steps 32  extra 0  requests 32  flips 32  first of pair 16', lines[1])
        self.assertIn('eligible frames 17  pairs 16  late pairs 0  ineligible 0', lines[2])
        self.assertIn('pvr 1', lines[3])
        self.assertIn('list completions 32  render starts 32  render ends 32', lines[4])
        self.assertIn('blanks 35  display checks 35  completed selections 32', lines[5])
        self.assertIn('holds 3  in 60 fps mode 2  with render end pending 1', lines[6])
        self.assertIn('whole recording 2', lines[-1])

    def test_30_fps_busy_checks_and_deliberate_skips(self):
        lines = list(pictures.report(self.gates))
        self.assertIn('blanks 7  display checks 4  completed selections 1', lines[5])
        self.assertIn('holds 3  in 60 fps mode 0  with render end pending 1', lines[6])
        self.assertIn('field skips 1  countdown skips 2  30 fps holds at the busy check 2', lines[7])
        self.assertIn('work at hold  TA 1  queued 1  render 1', lines[8])
        self.assertIn('whole recording 3', lines[9])
        self.assertIn('rate 30  busy check  TA', '\n'.join(lines))
        self.assertIn('rate 30  busy check  render', '\n'.join(lines))
        self.assertIn('1 selection from 4 display checks, 0 overflows, 3 holds, longest run 3', lines[-1])

    def test_an_interrupt_between_the_blank_and_its_decision(self):
        data = bytearray(self.gates)
        _, _, count = pictures.HEADER.unpack_from(data)
        # The final blank was published but its countdown skip is still to come.
        struct.pack_into('<I', data, 8, count - 1)
        struct.pack_into('<I', data, pictures.RINGS + 4 * (1 + pictures.FIELDS.index('skip')), 2)
        lines = list(pictures.report(data))
        self.assertIn('route totals unavailable, blank without its display decision', lines[0])
        self.assertIn('blank', lines[-2])

    def test_a_request_before_restart_can_reach_the_display_after_it(self):
        generation, counts = pictures.totals(self.start)
        self.assertEqual(generation, 3)
        self.assertEqual((counts['step'], counts['request'], counts['select']), (1, 0, 1))
        events = pictures.decode(self.start)[3]
        self.assertEqual((events[2].name, events[2].serial), ('select', 33))
        self.assertNotIn('age', next(line for line in pictures.report(self.start) if 'select    picture' in line))

    def test_deltas_exclude_the_previous_holds_and_keep_the_peak_separate(self):
        status, out, err = run('pictures', '--since', 'a', 'b', files={'a': self.start, 'b': self.end})
        self.assertEqual((status, err), (0, ''))
        self.assertIn('recording 3  changes since earlier dump', out)
        self.assertIn('steps 3  extra 1  requests 2  flips 2  first of pair 1', out)
        self.assertIn('eligible frames 1  pairs 1  late pairs 1  ineligible 0', out)
        self.assertIn('display checks 4  completed selections 0  overflows 1  unfinished 1', out)
        self.assertIn('holds 2  in 60 fps mode 2', out)
        self.assertIn('longest hold run in the whole recording 4', out)
        self.assertNotIn('recent history', out)
        history = list(pictures.report(self.end))
        self.assertIn('picture 35  slot 2  unfinished', '\n'.join(history))
        self.assertIn('1 selection from 9 display checks, 1 overflow, 1 unfinished, 6 holds', history[-1])

    def test_a_render_end_after_a_timeout_cannot_complete_the_picture(self):
        events = pictures.decode(self.end)[3]
        last = events[-1].serial
        decisions = [(e.name, e.detail) for e in events if e.serial == last and e.name in ('select', 'finish')]
        self.assertEqual(decisions, [('select', 2)])

    def test_only_one_selection_per_end_and_no_credit_for_the_next_render(self):
        events = pictures.decode(self.queued)[3]
        first, second, third = [e.serial for e in events if e.name == 'start']
        self.assertEqual([e.serial for e in events if e.name == 'finish'], [first, second, third])
        self.assertEqual([(e.serial, e.detail) for e in events if e.name == 'select'],
                         [(first, 0), (second, 0), (third, 0)])
        self.assertIn('completed selections 3  overflows 0  unfinished 0', list(pictures.summary(self.queued))[5])

    def test_endpoints_must_be_ordered_and_in_the_same_recording(self):
        with self.assertRaisesRegex(SystemExit, 'restart'):
            list(pictures.summary(self.start, self.data))
        with self.assertRaisesRegex(SystemExit, 'went backwards'):
            list(pictures.summary(self.start, self.end))
        armed = bytearray(self.start)
        struct.pack_into('<I', armed, 0, 11)
        with self.assertRaisesRegex(SystemExit, 'restart pending'):
            pictures.decode(armed)

    def test_a_route_needs_both_histories_even_when_the_counts_add_up(self):
        # Any zero-filled range could otherwise stand in for the start of recording zero.
        with self.assertRaisesRegex(SystemExit, 'no picture events'):
            list(pictures.summary(self.data, bytes(pictures.SIZE)))
        for index in (0, 1):
            with self.subTest(endpoint=index):
                pair = [bytearray(self.start), bytearray(self.end)]
                struct.pack_into('<I', pair[index], pictures.HEADER.size, 0)
                with self.assertRaisesRegex(SystemExit, 'expected sequence'):
                    list(pictures.summary(pair[1], pair[0]))

    def test_a_partial_total_leaves_the_incident_readable(self):
        for mark, writer in [('step', 'foreground'), ('hold', 'interrupt')]:
            with self.subTest(mark=mark):
                data = bytearray(self.end)
                offset = pictures.RINGS + 4 * (1 + pictures.FIELDS.index(mark))
                struct.pack_into('<I', data, offset, struct.unpack_from('<I', data, offset)[0] + 1)
                lines = list(pictures.report(data))
                self.assertIn(f'route totals unavailable, {writer} update in progress', lines[0])
                self.assertIn('picture 35  slot 2  unfinished', '\n'.join(lines))
                status, out, err = run('pictures', '--since', 'a', 'b', files={'a': self.start, 'b': bytes(data)})
                self.assertEqual((status, out), (1, ''))
                self.assertIn(f'{writer} update in progress', err)

    def test_original_dump_keeps_its_incident_report(self):
        old = self.data[:1932]
        self.assertEqual(pictures.decode(old), pictures.decode(self.data))
        self.assertTrue(list(pictures.report(old))[0].startswith('control 4'))
        with self.assertRaisesRegex(SystemExit, 'only incident rings'):
            list(pictures.summary(old))

    def test_a_foreground_store_interrupted_at_either_sequence_write(self):
        _, count, _ = pictures.HEADER.unpack_from(self.data)
        offset = pictures.HEADER.size + count % pictures.MAIN * pictures.RECORD.size
        for sequence in (count, count + 1):
            data = bytearray(self.data)
            struct.pack_into('<5I', data, offset, sequence, 0, 0, 0, 0)
            _, main, irq, events = pictures.decode(data)
            self.assertEqual((main, irq, len(events)), (82, 102, 95))
            self.assertEqual(events[-1].name, 'result')

    def test_rejects_truncation_and_a_bad_sequence_inside_the_ring(self):
        with self.assertRaisesRegex(SystemExit, 'expected .* bytes'):
            pictures.decode(self.data[:-1])
        data = bytearray(self.data)
        struct.pack_into('<I', data, pictures.HEADER.size, 0)
        with self.assertRaisesRegex(SystemExit, 'expected sequence'):
            pictures.decode(data)
