"""Validate the SH4ZAM splash's unpacked PVM archive, decoded 512x256 RGB565
texel payload, and load/draw/release lifecycle."""

import ctypes
import hashlib
import shutil
import struct
import subprocess
import tempfile
import unittest
from pathlib import Path

from support import ROOT

EXPECTED_PVM_BYTES = 64 + 512 * 256 * 2
EXPECTED_TEXELS_SHA256 = '43e8f121bd91745ee43fa1dd81093f0c5b0792a8d948afd8aff67648aab0d4f4'

STUBS = """
#include <ninja.h>
#include <sg_xpt.h>
#include <stdlib.h>

int stub_loads = 0;
int stub_releases = 0;
int stub_draws = 0;
int stub_set_tex = 0;
int stub_fail_load = 0;

void *syMalloc(Uint32 nbytes) { return malloc(nbytes); }
void syFree(void *ap) { free(ap); }
Sint32 njSetTexture(NJS_TEXLIST *texlist)
{
    (void)texlist;
    stub_set_tex++;
    return 1;
}
void njDrawSprite2D(NJS_SPRITE *sp, Int n, Float pri, Uint32 attr)
{
    (void)sp; (void)n; (void)pri; (void)attr;
    stub_draws++;
}
Sint32 njLoadTexturePvmMemory(Uint8 *addr, NJS_TEXLIST *texlist)
{
    (void)addr;
    stub_loads++;
    if (stub_fail_load) {
        return -1;
    }
    if (texlist != NULL && texlist->textures != NULL) {
        texlist->textures[0].texaddr = 0x5348345aU;
    }
    return 1;
}
Sint32 njReleaseTexture(NJS_TEXLIST *texlist)
{
    (void)texlist;
    stub_releases++;
    return 1;
}
"""


class Sh4zamSplash(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        cc = shutil.which('clang') or shutil.which('cc') or shutil.which('gcc')
        if not cc:
            raise unittest.SkipTest('no host C compiler found')
        directory = tempfile.TemporaryDirectory()
        cls.addClassCleanup(directory.cleanup)
        stubs = Path(directory.name) / 'stubs.c'
        stubs.write_text(STUBS)
        library = Path(directory.name) / 'splash.so'
        cmd = [
            cc, '-shared', '-fPIC', '-std=c89', '-O2',
            f'-I{ROOT}', f'-I{ROOT / "sdk/include"}', f'-I{ROOT / "src"}',
            str(ROOT / 'engine/dc/sh4zam_splash.c'), str(stubs),
            '-o', str(library),
        ]
        subprocess.run(cmd, check=True)
        cls.lib = ctypes.CDLL(str(library))
        cls.lib.sh4zam_splash_pvm_size.restype = ctypes.c_uint32
        cls.lib.sh4zam_splash_build_pvm.argtypes = [ctypes.c_void_p, ctypes.c_uint32]
        cls.lib.sh4zam_splash_build_pvm.restype = ctypes.c_int
        cls.lib.sh4zam_splash_load.restype = ctypes.c_int
        cls.lib.sh4zam_splash_draw.restype = None
        cls.lib.sh4zam_splash_release.restype = None

    def test_pvm_header_and_texel_payload(self):
        size = self.lib.sh4zam_splash_pvm_size()
        self.assertEqual(size, EXPECTED_PVM_BYTES)

        # Reject NULL and undersized buffers without writing past or inside.
        self.assertEqual(self.lib.sh4zam_splash_build_pvm(None, size), 0)
        fill = b'\xa5' * (size + 16)
        buf = ctypes.create_string_buffer(fill, len(fill))
        self.assertEqual(self.lib.sh4zam_splash_build_pvm(buf, size - 1), 0)
        self.assertEqual(buf.raw, fill)

        # Passing capacity larger than SPLASH_PVM_BYTES must still leave bytes
        # past SPLASH_PVM_BYTES untouched and zero reserved PVMH padding bytes.
        self.assertEqual(self.lib.sh4zam_splash_build_pvm(buf, len(fill)), 1)
        raw = buf.raw
        self.assertEqual(raw[size:], fill[size:])
        raw = raw[:size]

        # PVMH chunk (48 bytes total, padded for 32-byte-aligned texels at offset 64).
        self.assertEqual(raw[0:4], b'PVMH')
        pvmh_size, status, count, entry_num, global_index = struct.unpack_from('<IHHHI', raw, 4)
        self.assertEqual(pvmh_size, 40)
        self.assertEqual(status, 0x0008)
        self.assertEqual(count, 1)
        self.assertEqual(entry_num, 0)
        self.assertEqual(global_index, 0x5348345a)
        self.assertEqual(raw[18:48], bytes(30))

        # PVRT chunk (512x256 linear RGB565 rectangle texture).
        self.assertEqual(raw[48:52], b'PVRT')
        pvrt_size, tex_type, width, height = struct.unpack_from('<IIHH', raw, 52)
        self.assertEqual(pvrt_size, 8 + 512 * 256 * 2)
        self.assertEqual(tex_type, 0x0901)
        self.assertEqual((width, height), (512, 256))

        texels = raw[64:]
        # Right padding columns (384..511) must be pure black on every row.
        pad_row = bytes((512 - 384) * 2)
        for y in range(256):
            start = (y * 512 + 384) * 2
            self.assertEqual(texels[start:start + len(pad_row)], pad_row)

        self.assertEqual(hashlib.sha256(texels).hexdigest(), EXPECTED_TEXELS_SHA256)

    def test_load_draw_release_lifecycle(self):
        loads = ctypes.c_int.in_dll(self.lib, 'stub_loads')
        releases = ctypes.c_int.in_dll(self.lib, 'stub_releases')
        draws = ctypes.c_int.in_dll(self.lib, 'stub_draws')
        set_tex = ctypes.c_int.in_dll(self.lib, 'stub_set_tex')
        fail_load = ctypes.c_int.in_dll(self.lib, 'stub_fail_load')

        loads.value = releases.value = draws.value = set_tex.value = fail_load.value = 0
        self.lib.sh4zam_splash_release()
        self.lib.sh4zam_splash_draw()
        self.assertEqual((loads.value, releases.value, draws.value, set_tex.value), (0, 0, 0, 0))

        # Failed upload leaves splash unloaded.
        fail_load.value = 1
        self.assertEqual(self.lib.sh4zam_splash_load(), 0)
        self.lib.sh4zam_splash_draw()
        self.assertEqual((loads.value, draws.value), (1, 0))

        # Successful upload, idempotent reload, draw, idempotent release, second cycle.
        fail_load.value = 0
        self.assertEqual(self.lib.sh4zam_splash_load(), 1)
        self.assertEqual(self.lib.sh4zam_splash_load(), 1)
        self.lib.sh4zam_splash_draw()
        self.assertEqual((loads.value, draws.value, set_tex.value), (2, 1, 1))

        self.lib.sh4zam_splash_release()
        self.lib.sh4zam_splash_release()
        self.lib.sh4zam_splash_draw()
        self.assertEqual((releases.value, draws.value), (1, 1))

        # Second cycle (attract loop return).
        self.assertEqual(self.lib.sh4zam_splash_load(), 1)
        self.lib.sh4zam_splash_draw()
        self.lib.sh4zam_splash_release()
        self.assertEqual((loads.value, releases.value, draws.value), (3, 2, 2))


if __name__ == '__main__':
    unittest.main()
