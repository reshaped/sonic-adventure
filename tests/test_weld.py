"""Exercise the same weld table from the character task and the event player."""
import os
import shlex
import subprocess
import sys
import unittest

from support import REGION_CPP, ROOT, tree


class Bindings(unittest.TestCase):
    def test_equipment_change_before_either_pose(self):
        # Only the idle voice tables need the disc. Neither reaches the executable.
        with tree({'player/player/idle_voice_lists.inc': '', 'player/player/idle_voices.inc': ''}) as root:
            cc = shlex.split(os.environ.get('CC', 'cc'))
            program = root / 'weld'
            build = subprocess.run([*cc, '-std=gnu17', '-O2', '-DNONMATCHING', *REGION_CPP, '-UNDEBUG',
                                    '-Isrc', '-Imodules', '-I' + str(root), '-idirafter', 'sdk/include',
                                    '-ffunction-sections', '-fdata-sections',
                                    '-Wl,-dead_strip' if sys.platform == 'darwin' else '-Wl,--gc-sections',
                                    'src/player/player.c', 'src/player/weld.c', 'tests/player/weld.c',
                                    '-lm', '-o', program], cwd=ROOT, stdout=subprocess.PIPE,
                                   stderr=subprocess.STDOUT, text=True)
            self.assertEqual(build.returncode, 0, build.stdout)
            subprocess.run([program], check=True, timeout=10)
