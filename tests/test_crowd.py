"""Load Mystic Ruins dialogue on both localized discs."""
import os
import shlex
import subprocess
import sys
import unittest

from support import REGION_CPP, ROOT, tree


class Messages(unittest.TestCase):
    def test_only_missing_german_knuckles_lines_use_english(self):
        names = [f'mr_mes_{who}_{language}.bin' for language in 'jefsg' for who in 'slmkaeb']
        table = ''.join(f'#define TEXT_{i} "{name}"\n' for i, name in enumerate(names, 1))
        with tree({'adv02/crowd/text.inc': table}) as root:
            cc = shlex.split(os.environ.get('CC', 'cc'))
            program = root / 'messages'
            for region in ('REGION_US', 'REGION_EUROPE'):
                with self.subTest(region=region):
                    build = subprocess.run([*cc, '-std=gnu17', '-O2', '-DNONMATCHING', *REGION_CPP,
                                            '-UREGION', '-DREGION=' + region, '-UNDEBUG', '-Isrc', '-Imodules',
                                            '-I' + str(root), '-idirafter', 'sdk/include', '-ffunction-sections',
                                            '-fdata-sections',
                                            '-Wl,-dead_strip' if sys.platform == 'darwin' else '-Wl,--gc-sections',
                                            'tests/adv02/messages.c', '-o', program], cwd=ROOT,
                                           stdout=subprocess.PIPE, stderr=subprocess.STDOUT, text=True)
                    self.assertEqual(build.returncode, 0, build.stdout)
                    subprocess.run([program], check=True, timeout=10)
