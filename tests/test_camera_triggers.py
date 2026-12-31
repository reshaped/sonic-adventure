"""Host regression tests for camera trigger sphere early-outs and Ice Cap Act 2
snowboard softlock fixes."""
import os
import re
import shlex
import subprocess
import sys
import unittest

from support import REGION_CPP, ROOT, tree

OVERSEAS = [re.sub(r'^-DREGION=.*', '-DREGION=REGION_US', flag) for flag in REGION_CPP]
SNOW_BOARD_VALUES = '\n'.join([
    '#define VALUE_1 SHAPE_RECTANGLE',
    '#define VALUE_2 (PUSH_FIRM(PUSH_ALL) | PUSH_ALL)',
    '#define VALUE_3 9.0F',
    '#define VALUE_4 20.0F',
    '#define VALUE_5 0.0F',
    '#define VALUE_6 10.0F',
    '#define VALUE_7 45.0F',
    '#define VALUE_8 80.0F',
    '#define VALUE_9 0',
    '#define VALUE_10 0xc000',
    '#define VALUE_11 0',
    '',
])


class CameraTriggers(unittest.TestCase):
    def run_harness(self, region_flags):
        camera = (ROOT / 'src/camera/camera.c').read_text()
        icecap = (ROOT / 'modules/stg08/icecap.c').read_text()

        test_height = next(line for line in camera.splitlines() if line.startswith('#define TEST_HEIGHT '))
        plane_def = next(line for line in camera.splitlines() if line.startswith('static NJS_PLANE collision_plane ='))
        camera_defs = f'{test_height}\n{plane_def}\n'

        col_start = camera.index('static Bool sphere_holds_player(struct camera_collision *collision)\n{')
        col_end = camera.index('/* at CAMERA_LEVEL_NORMAL, a press', col_start)
        push_start = camera.index('static Bool push_out_of_block(struct camera_collision *collision,\n'
                                  '                              NJS_POINT3 *pos)\n{', col_end)
        push_end = camera.index('void camera_ease(', push_start)
        camera_slice = camera[col_start:col_end] + '\n' + camera[push_start:push_end]

        modes_start = icecap.index('enum icecap_mode {')
        modes_end = icecap.index('struct icecap_vars {', modes_start)
        defines = '\n'.join(
            line for line in icecap.splitlines()
            if line.startswith(('#define MUSIC_DELAY ', '#define SE_ACT0_HELD ',
                                '#define SE_ACT1_HELD ', '#define VIEW_NARROW '))
        )
        act_start = icecap.index('static void icecap_act_start(struct task *task)\n{')
        act_end = icecap.index('\nstatic void icecap_act0_step(', act_start)
        icecap_start = f'{icecap[modes_start:modes_end]}\n{defines}\n{icecap[act_start:act_end]}\n'

        files = {
            'camera_defs.inc': camera_defs,
            'camera_slice.inc': camera_slice,
            'icecap_start.inc': icecap_start,
            'stg08/snow_board/values.inc': SNOW_BOARD_VALUES,
        }
        with tree(files) as root:
            cc = shlex.split(os.environ.get('CC', 'cc'))
            program = root / 'camera_triggers'
            build = subprocess.run(
                [*cc, '-std=gnu17', '-O2', '-DNONMATCHING', '-UNDEBUG', *region_flags,
                 '-Isrc', '-Imodules', '-I' + str(root), '-idirafter', 'sdk/include',
                 '-ffunction-sections', '-fdata-sections',
                 '-Wl,-dead_strip' if sys.platform == 'darwin' else '-Wl,--gc-sections',
                 'tests/camera_triggers.c', 'modules/stg08/snow_board.c', '-lm', '-o', program],
                cwd=ROOT, stdout=subprocess.PIPE, stderr=subprocess.STDOUT, text=True)
            self.assertEqual(build.returncode, 0, build.stdout[-2000:])
            run = subprocess.run([program], stdout=subprocess.PIPE, stderr=subprocess.STDOUT,
                                 text=True, timeout=10)
            self.assertEqual(run.returncode, 0, run.stdout)

    def test_camera_triggers_and_icecap_board_guards_jp(self):
        self.run_harness(REGION_CPP)

    def test_camera_triggers_and_icecap_board_guards_us(self):
        self.run_harness(OVERSEAS)


if __name__ == '__main__':
    unittest.main()
