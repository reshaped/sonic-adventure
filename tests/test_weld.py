"""Exercise the same weld table from the character task and the event player."""
import os
import shlex
import subprocess
import sys
import unittest

from support import REGION_CPP, ROOT, tree


class Bindings(unittest.TestCase):
    def test_equipment_change_before_either_pose(self):
        self.run_weld()
        self.run_weld('-DREAL_POSE', 'src/draw/pose.c')

    def test_suspended_player_releases_welds_on_field_change(self):
        self.run_weld('-DREAL_TASKS', 'src/system/task.c', 'src/player/target.c')

    def run_weld(self, *extra):
        # Only the idle voice tables need the disc. Neither reaches the executable.
        files = {'player/player/idle_voice_lists.inc': '', 'player/player/idle_voices.inc': ''}
        files.update({f'draw/pose/{name}.inc': '' for name in ('axes', 'axis_points', 'axis_colors')})
        with tree(files) as root:
            cc = shlex.split(os.environ.get('CC', 'cc'))
            program = root / 'weld'
            flags = [*cc, '-std=gnu17', '-O2', '-DNONMATCHING', *REGION_CPP, '-UNDEBUG',
                     '-Isrc', '-Imodules', '-I' + str(root), '-idirafter', 'sdk/include',
                     '-ffunction-sections', '-fdata-sections',
                     '-Wl,-dead_strip' if sys.platform == 'darwin' else '-Wl,--gc-sections',
                     'src/player/player.c', 'src/player/weld.c', 'tests/player/weld.c']
            build = subprocess.run([*flags, *extra, '-lm', '-o', program], cwd=ROOT, stdout=subprocess.PIPE,
                                   stderr=subprocess.STDOUT, text=True)
            self.assertEqual(build.returncode, 0, build.stdout[-2000:])
            subprocess.run([program], check=True, timeout=10)
