"""The poses the pier and bridge submit to each picture at Emerald Coast."""
import re
import struct
import unittest
from itertools import product

import sh4
import test_ld
from support import REGION_CPP, ROOT, tree
from test_zam import fetched


def point(x, y, z):
    return struct.unpack('<3I', struct.pack('<3f', x, y, z))


# Order of the cases in coast.c. Counts include the two bridge ends and 24 joints in the editor.
#                         binds, translations, rotations, trees, models
PARTS = {
    'flying piece':       (1, 1, 2, 0, 1),
    'intact pier':        (1, 1, 3, 1, 0),
    'whole bridge':       (1, 52, 1, 51, 0),
    'end':                (1, 1, 1, 1, 0),
    'hidden end':         (1, 0, 0, 0, 0),
    'plank':              (1, 1, 2, 1, 0),
    'hidden plank':       (0, 0, 0, 0, 0),
}


class Coast(unittest.TestCase):
    def test_stage_texture_and_pose_on_each_step(self):
        test_ld.toolchain(('bin/sh-elf-gcc', 'bin/sh-elf-objdump'))
        fetched(self)
        # The intact pier shares its table with every broken piece. Only their addresses matter here.
        objects = re.findall(r'^extern (NJS_OBJECT beach_pier_\w+;)', (ROOT / 'modules/stg01/pier.c').read_text(), re.M)
        with tree({'parts.c': '#include <ninja.h>\n' + '\n'.join(objects)}) as root:
            path = root / 'coast.elf'
            # Run the host adapter on SH-4 so the draw reaches sa_present_live without a vertex buffer.
            test_ld.run('bin/sh-elf-gcc', *test_ld.flags(), *REGION_CPP, '-UDREAMCAST', '-DSA_DC_ENGINE=((sa_engine *)0)',
                        '-Iengine/include', '-Iengine', '-Isrc', '-Isdk/include', '-Imodules', '-I.', '-Os',
                        '-ffunction-sections', '-fdata-sections', '-nostdlib', '-Wl,--gc-sections,-e,_coast',
                        '-o', str(path), 'tests/stg01/coast.c', str(root / 'parts.c'), 'src/draw/model.c', '-lgcc',
                        root=ROOT)
            image = sh4.Image.linked(test_ld.TOOLCHAIN / 'bin/sh-elf-objdump', path)
            start = image.symbols['_bss_start']
            image.spans.append((start, bytes(image.symbols['end'] - start)))
            for step, later, skip, (index, name) in product(range(4), range(2), range(2), enumerate(PARTS)):
                with self.subTest(step=step, later=later, skip=skip, part=name):
                    cpu = sh4.Machine(image)
                    cpu.r[15] = 0x810000
                    cpu.call(image.symbols['coast'], step, later, skip, index)
                    calls = [cpu.load(image.symbols['calls'] + 4 * i, 4) for i in range(17)]
                    draws = not skip and (step == 0 or step == 1 and later)
                    binds, translations, rotations, trees, models = PARTS[name]
                    self.assertEqual(calls[0], binds)
                    if draws and translations:
                        self.assertEqual(calls[1:8], [1, 1, translations, rotations, trees, models, models])
                        self.assertEqual(tuple(calls[8:11]), point(10, 20, 30))
                        if models:
                            self.assertEqual(calls[11:13], [111, 217])
                    else:
                        self.assertEqual(calls[1:13], [0] * 12)
                    if models:
                        self.assertEqual(tuple(calls[13:16]), point(13, 24, 35))
                    self.assertEqual(calls[16], 0)
