"""Exercise the movie's archive and cast handling with a partial PVM load."""
import os
import shlex
import subprocess
import unittest

from support import ROOT, tree


class Cast(unittest.TestCase):
    def test_second_archive_and_recovery(self):
        texture = (ROOT / 'src/system/texture.c').read_text()
        cast = (ROOT / 'modules/movie/cast.c').read_text()
        start = texture.index('    memset(pvm_textures', texture.index('Sint32 texture_load_prs_file'))
        archive = '#ifdef NONMATCHING\n' + texture[start:texture.index('    return result;', start)]
        archive += '    return result;\n#endif\n'
        states = cast[cast.index('static int cast_count;'):cast.index('/* angle, in Angle units')]
        bind = cast[cast.index('static void cast_bind('):cast.index('    njSetPerspective', cast.index('void cast_load'))]
        load = cast[cast.index('    character = get_character();', cast.index('void cast_load')):]
        with tree({'archive.inc': archive, 'cast.inc': states + bind + load}) as root:
            cc = shlex.split(os.environ.get('CC', 'cc'))
            subprocess.run([*cc, '-std=gnu17', '-O2', '-DNONMATCHING', '-UNDEBUG', '-I', root,
                            'tests/cast.c', '-o', root / 'cast'], cwd=ROOT, check=True)
            subprocess.run([root / 'cast'], check=True)
