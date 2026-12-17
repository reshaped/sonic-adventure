"""Run the river and light dash steps without loading a stage."""
import os
import shlex
import subprocess
import unittest

from support import REGION_CPP, ROOT, tree


class Movement(unittest.TestCase):
    def test_scroll_and_dash(self):
        river = (ROOT / 'modules/adv02/mystic_ruins.c').read_text()
        dash = (ROOT / 'src/player/sonic.c').read_text()
        start = river.index('static void scroll_destroy(struct task *task)\n{')
        motion = river[start:river.index('static void station_cycle_init', start)]
        start = dash.index('static void sonic_light_dash', dash.index('/* move him on a light dash'))
        motion += dash[dash.index('#define RING_STEPS'):dash.index('#define DASH_STEP_MOST')].split('/*')[0]
        motion += dash[dash.index('#define DASH_STEP_MOST'):].splitlines()[0] + '\n'
        motion += dash[start:dash.index('/* a hit, or ground', start)]
        with tree({'steps.inc': motion}) as root:
            cc = shlex.split(os.environ.get('CC', 'cc'))
            subprocess.run([*cc, '-std=gnu17', '-O2', '-DNONMATCHING', *REGION_CPP, '-UNDEBUG',
                            '-Isrc', '-I' + str(root), '-idirafter', 'sdk/include', 'tests/stage_motion.c',
                            '-lm', '-o', root / 'steps'], cwd=ROOT, check=True)
            subprocess.run([root / 'steps'], check=True)
