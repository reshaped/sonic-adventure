import os
import re
import signal
import subprocess
import sys
import unittest
from pathlib import Path
from unittest import mock

from support import ROOT, tree
import tool
from tool import publish, reused, run_child, spread


class Publish(unittest.TestCase):
    def test_a_link_at_a_temporary_files_name_writes_nothing_through_it(self):
        # links to keep.txt at the names a temporary file once took, which publish() leaves: its own is a name no
        # other file has, even in a directory that trees on other hosts share
        names = ['out.c.tmp', f'out.c.{os.getpid()}.tmp']
        with tree({'out.c': 'old', 'keep.txt': 'kept'}):
            for name in names:
                os.symlink('keep.txt', name)
            publish(Path('out.c'), 'new')
            publish(Path('out.c'), 'newer')
            self.assertEqual((Path('out.c').read_text(), Path('keep.txt').read_text()), ('newer', 'kept'))
            self.assertTrue(all(Path(name).is_symlink() for name in names))
            self.assertEqual(sorted(path.name for path in Path().iterdir()), sorted(['keep.txt', 'out.c', *names]))

    def test_a_path_it_cant_write_fails_naming_it(self):
        with tree({'out/a': ''}):
            with self.assertRaisesRegex(SystemExit, r': out: Is a directory$'):
                publish(Path('out'), 'text')
            self.assertEqual(sorted(path.name for path in Path().iterdir()), ['out'])


class RunChild(unittest.TestCase):
    def test_a_term_while_popen_starts_the_child_kills_it(self):
        # a tool that takes TERM after Popen has started sleep and before Popen returns, a window that load on the host
        # can widen
        late = ('import os, signal, subprocess\n'
                'from pathlib import Path\n'
                'import tool\n'
                'class Late(subprocess.Popen):\n'
                '    def __init__(self, *args, **options):\n'
                '        super().__init__(*args, **options)\n'
                "        Path('child').write_text(str(self.pid))\n"
                '        os.kill(os.getpid(), signal.SIGTERM)\n'
                'subprocess.Popen = Late\n'
                'tool.stoppable()\n'
                "tool.run_child(['sleep', '30'])\n")
        with tree({}):
            stopped = subprocess.run([sys.executable, '-c', late], env=dict(os.environ, PYTHONPATH=str(ROOT / 'tools')))
            self.assertEqual(stopped.returncode, 143)
            with self.assertRaises(ProcessLookupError):
                os.kill(int(Path('child').read_text()), 0)

    def test_a_ctrl_c_while_popen_starts_the_child_kills_it(self):
        # as above, with ^C, which raises KeyboardInterrupt once Popen returns. The tool takes Python's own handler
        # first: a shell starts a background job with ^C ignored, and Python then leaves it ignored, so the suite
        # run in the background would send a ^C that nothing takes
        late = ('import os, signal, subprocess\n'
                'from pathlib import Path\n'
                'import tool\n'
                'signal.signal(signal.SIGINT, signal.default_int_handler)\n'
                'class Late(subprocess.Popen):\n'
                '    def __init__(self, *args, **options):\n'
                '        super().__init__(*args, **options)\n'
                "        Path('child').write_text(str(self.pid))\n"
                '        os.kill(os.getpid(), signal.SIGINT)\n'
                'subprocess.Popen = Late\n'
                'try:\n'
                "    tool.run_child(['sleep', '30'])\n"
                'except KeyboardInterrupt:\n'
                "    Path('interrupted').touch()\n")
        with tree({}):
            subprocess.run([sys.executable, '-c', late], env=dict(os.environ, PYTHONPATH=str(ROOT / 'tools')))
            self.assertTrue(Path('interrupted').exists())
            with self.assertRaises(ProcessLookupError):
                os.kill(int(Path('child').read_text()), 0)

    def test_a_stop_kills_what_the_child_started_too(self):
        # a child that starts a grandchild, as sh-elf-gcc starts lto1, and a TERM once both run
        grand = ('import os, signal, subprocess, time\n'
                 'from pathlib import Path\n'
                 'import tool\n'
                 'tool.stoppable()\n'
                 'signal.signal(signal.SIGALRM, lambda *_: os.kill(os.getpid(), signal.SIGTERM))\n'
                 'signal.setitimer(signal.ITIMER_REAL, 1.0)\n'
                 "tool.run_child(['sh', '-c', 'sleep 30 & echo $! > grandchild; wait'])\n")
        with tree({}):
            stopped = subprocess.run([sys.executable, '-c', grand], env=dict(os.environ, PYTHONPATH=str(ROOT / 'tools')))
            self.assertEqual(stopped.returncode, 143)
            with self.assertRaises(ProcessLookupError):
                os.kill(int(Path('grandchild').read_text()), 0)

    def test_the_child_starts_with_no_stop_blocked(self):
        # a child that sends itself TERM, which kills it only where TERM isn't blocked
        done = run_child([sys.executable, '-c', 'import os, signal\nos.kill(os.getpid(), signal.SIGTERM)'])
        self.assertEqual(done.returncode, -signal.SIGTERM)


class Spread(unittest.TestCase):
    def setUp(self):
        patched = mock.patch.object(tool, 'jobs', return_value=3)
        patched.start()
        self.addCleanup(patched.stop)

    def test_gives_the_results_in_order_from_other_processes(self):
        found = spread(lambda item: (item * item, os.getpid()), range(50))
        self.assertEqual([square for square, _ in found], [item * item for item in range(50)])
        self.assertNotIn(os.getpid(), {process for _, process in found})

    def test_raises_what_the_first_failing_item_raised(self):
        def work(item):
            if item in (7, 30):
                tool.fail(f'item {item}')
            return item

        with self.assertRaisesRegex(SystemExit, r': item 7\Z'):
            spread(work, range(50))

    def test_a_term_stops_the_children_and_no_process_runs_on_as_the_tool(self):
        # each process's child holds a pipe's end, which reads as closed once all have ended. A process that left its
        # fork would print past the spread
        script = ('import os, sys\nimport tool\n'
                  'tool.stoppable()\ntool.jobs = lambda: 3\n'
                  'def work(item):\n    print("on", flush=True)\n    tool.run_child(["sleep", "60"])\n'
                  'try:\n    tool.spread(work, range(9))\nfinally:\n    print("past", os.getpid(), flush=True)\n')
        with subprocess.Popen([sys.executable, '-c', script], env={**os.environ, 'PYTHONPATH': str(ROOT / 'tools')},
                              stdout=subprocess.PIPE, stderr=subprocess.PIPE, text=True) as child:
            for _ in range(3):
                self.assertEqual(child.stdout.readline(), 'on\n')
            child.terminate()
            printed, errors = child.communicate(timeout=20)
        self.assertEqual((child.returncode, printed, errors), (128 + signal.SIGTERM, f'past {child.pid}\n', ''))


class Reused(unittest.TestCase):
    def test_works_out_again_only_what_reads_another_value_or_no_longer_stands(self):
        ran = []

        def work(item):
            ran.append(item)
            return item * 2

        def run(*given, **options):
            ran.clear()
            return reused({item: (Path(f'kept/{item}'), reads) for item, reads in given}, work, **options)

        with tree({}), mock.patch.object(tool, 'jobs', return_value=1):
            self.assertEqual((run((1, ['a']), (2, ['b'])), ran), ({1: 2, 2: 4}, [1, 2]))
            self.assertEqual((run((1, ['a']), (2, ['b'])), ran), ({1: 2, 2: 4}, []))
            self.assertEqual((run((1, ['a']), (2, ['c'])), ran), ({1: 2, 2: 4}, [2]))
            self.assertEqual((run((1, ['a']), (2, ['c']), stands=lambda item, found: item != 1), ran),
                             ({1: 2, 2: 4}, [1]))

    def test_a_record_cut_short_is_worked_out_again(self):
        # a record whose pickle ends early, as a host that stopped mid-write can leave one, or that stands() can't take
        def run():
            return reused({1: (Path('kept/1'), ['a'])}, lambda item: item * 2,
                          lambda item, found: found // 1 == found)

        with tree({}), mock.patch.object(tool, 'jobs', return_value=1):
            self.assertEqual(run(), {1: 2})
            record = Path('kept/1').read_bytes()
            Path('kept/1').write_bytes(record[:-3])
            self.assertEqual(run(), {1: 2})
            self.assertEqual(Path('kept/1').read_bytes(), record)


if __name__ == '__main__':
    unittest.main()
