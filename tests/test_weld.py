"""Exercise the same weld table from the character task and the event player."""
import os
import re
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

    def test_cutscene_finger_swap_rebinds_across_regions(self):
        for region in ('REGION_JAPAN', 'REGION_EUROPE', 'REGION_US'):
            with self.subTest(region=region):
                self.run_weld('-UREGION', f'-DREGION={region}')

    def test_event_scripts_route_finger_swaps_through_rig_helper(self):
        text_defs = ''.join(f'#define TEXT_{i} ""\n' for i in range(1, 200))
        files = {f'{ev}/script/text.inc': text_defs for ev in ('ev001b', 'ev0026', 'ev006a', 'ev00f5')}
        for inc in ('ev0026/script/ev0026_sonic_points.inc',
                    'ev0026/script/ev0026_tails_points_0.inc',
                    'ev0026/script/ev0026_tails_points_1.inc',
                    'ev006a/script/ev006a_tails_points_0.inc',
                    'ev006a/script/ev006a_e102_points.inc',
                    'ev006a/script/ev006a_tails_points_1.inc'):
            files[inc] = '{0},'
        expected = {
            'ev001b': (1, 1, 1),
            'ev0026': (1, 0, 1),
            'ev006a': (1, 1, 1),
            'ev00f5': (1, 1, 1),
        }
        cc = shlex.split(os.environ.get('CC', 'cc'))
        with tree(files) as root:
            for region in ('REGION_JAPAN', 'REGION_EUROPE', 'REGION_US'):
                for ev, (play_installs, play_restores, end_restores) in expected.items():
                    with self.subTest(region=region, event=ev):
                        source = f'events/{ev}/script.c'
                        common = [*cc, '-std=gnu17', *REGION_CPP, '-UREGION', f'-DREGION={region}',
                                  '-Isrc', '-Ievents', '-I' + str(root), '-idirafter', 'sdk/include']
                        syntax = subprocess.run([*common, '-DNONMATCHING', '-fsyntax-only', source], cwd=ROOT,
                                                stdout=subprocess.PIPE, stderr=subprocess.STDOUT, text=True)
                        self.assertEqual(syntax.returncode, 0, syntax.stdout[-2000:])
                        expanded = subprocess.run([*common, '-DNONMATCHING', '-E', '-P', source], cwd=ROOT,
                                                  stdout=subprocess.PIPE, stderr=subprocess.STDOUT, text=True,
                                                  check=True).stdout
                        normalized = ' '.join(expanded.split())
                        self.assertIsNone(re.search(r'dat_8c1e0958[^;]*sibling\s*=', normalized))
                        play, end = normalized.split('case EVENT_END:', 1)
                        install_re = (
                            r'player_rig_set_link\(\s*&dat_8c1e0958(?:\.|->)sibling,\s*&?\(?'
                            + ev + r'_sonic_fingers\s*\)?\s*\)'
                        )
                        restore_re = (
                            r'player_rig_set_link\(\s*&dat_8c1e0958(?:\.|->)sibling,\s*&?\(?sonic_fingers_minus_z\s*\)?\s*\)'
                        )
                        self.assertEqual(len(re.findall(install_re, play)), play_installs)
                        self.assertEqual(len(re.findall(restore_re, play)), play_restores)
                        self.assertEqual(len(re.findall(restore_re, end)), end_restores)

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
