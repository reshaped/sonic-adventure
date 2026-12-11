"""SH-4 regression tests for NONMATCHING retail SDK bugfixes:
- syRealloc overlapping forward/backward moves (sdk/shinobi/syMalloc.c)
- njDistancePL2PL largest-axis pivot (sdk/ninja/njDistancePL2PL.c)
- njReleaseTexture null-pointer and partial-failure handling
  (sdk/ninja/njReleaseTexture.c)
"""

import math
import struct
import unittest

import sh4
import test_ld
from support import REGION_CPP, ROOT, tree
from test_zam import STACK


def f32(value):
    return struct.unpack('<I', struct.pack('<f', float(value)))[0]


def to_float(word):
    return struct.unpack('<f', struct.pack('<I', word & 0xFFFFFFFF))[0]


SYREALLOC_HARNESS = r"""
#include <shinobi.h>
#include <stdint.h>
#include <stdlib.h>

static unsigned char heap_arena[4096] __attribute__((aligned(32)));

int test_syrealloc(void)
{
    unsigned char *a;
    unsigned char *b;
    unsigned char *c;
    unsigned char *moved;
    unsigned int i;

    syMallocInit(heap_arena, sizeof(heap_arena));

    /* Case 1: upward merge on a fresh heap (splits from the high end, so
     * a > b > c). Freeing a above b and growing b to 96 bytes shifts b upward
     * into the merged chunk (from < block + 1), exercising the backward copy. */
    a = (unsigned char *)malloc(64);
    b = (unsigned char *)malloc(64);
    c = (unsigned char *)malloc(64);
    if (!a || !b || !c || !((uintptr_t)a > (uintptr_t)b && (uintptr_t)b > (uintptr_t)c)) {
        return -1;
    }
    for (i = 0; i < 64; i++) {
        b[i] = (unsigned char)(0xA0 ^ i);
        c[i] = (unsigned char)(0x55 ^ i);
    }
    free(a);
    {
        uintptr_t b_addr = (uintptr_t)b;
        moved = (unsigned char *)realloc(b, 96);
        if (!moved || (uintptr_t)moved <= b_addr) {
            return -2;
        }
    }
    for (i = 0; i < 64; i++) {
        if (moved[i] != (unsigned char)(0xA0 ^ i)) {
            return -3;
        }
    }
    for (i = 0; i < 64; i++) {
        if (c[i] != (unsigned char)(0x55 ^ i)) {
            return -4;
        }
    }

    /* Case 2: shrink after upward move, checking no trailing corruption */
    moved = (unsigned char *)realloc(moved, 32);
    if (!moved) {
        return -5;
    }
    for (i = 0; i < 32; i++) {
        if (moved[i] != (unsigned char)(0xA0 ^ i)) {
            return -6;
        }
    }
    for (i = 0; i < 64; i++) {
        if (c[i] != (unsigned char)(0x55 ^ i)) {
            return -7;
        }
    }
    /* Verify c's allocator block header (32 bytes below c; unit count in word
     * +1 -> ((Uint32 *)c)[-7]) was not overwritten by Case 2's downward shrink
     * copy (retail copied kept instead of kept - 1 units, clobbering c's header). */
    if (((Uint32 *)c)[-7] != 3U) {
        return -19;
    }

    /* Case 2b: free a lower adjacent block and shrink hi; verify payload and
     * subsequent allocation integrity. */
    {
        unsigned char *hi = (unsigned char *)malloc(64);
        unsigned char *lo = (unsigned char *)malloc(64);
        unsigned char *guard_lo;
        uintptr_t hi_addr;
        unsigned char *down;

        if (!hi || !lo || (uintptr_t)hi <= (uintptr_t)lo) {
            return -20;
        }
        for (i = 0; i < 64; i++) {
            hi[i] = (unsigned char)(0x70 + i);
            lo[i] = (unsigned char)(0xEE);
        }
        hi_addr = (uintptr_t)hi;
        free(lo);
        down = (unsigned char *)realloc(hi, 32);
        if (!down) {
            return -21;
        }
        for (i = 0; i < 32; i++) {
            if (down[i] != (unsigned char)(0x70 + i)) {
                return -22;
            }
        }
        /* Re-allocate from the freed remainder to verify heap header integrity */
        guard_lo = (unsigned char *)malloc(32);
        if (!guard_lo || (uintptr_t)guard_lo == hi_addr) {
            return -23;
        }
        free(guard_lo);
        free(down);
    }

    /* Case 3: shrink a large block adjacent to the free tail by 1 unit (from <
     * block + 1 WITH genuine overlap!), then grow across a barrier. Verify
     * every payload byte arrives intact and barrier stays untouched. */
    {
        unsigned char *first = (unsigned char *)malloc(128);
        unsigned char *barrier = (unsigned char *)malloc(32);
        unsigned char *canary;
        if (!first || !barrier) {
            return -8;
        }
        for (i = 0; i < 128; i++) {
            first[i] = (unsigned char)(0x33 + i);
        }
        for (i = 0; i < 32; i++) {
            barrier[i] = (unsigned char)(0xC0 + i);
        }
        /* Shrink 128 bytes (5 units) -> 96 bytes (4 units): realloc frees first
         * into the free tail and splits 4 units from the top, shifting payload
         * upward by 1 unit (32 bytes) so source and destination genuinely
         * overlap (from < block + 1)! */
        moved = (unsigned char *)realloc(first, 96);
        if (!moved) {
            return -9;
        }
        for (i = 0; i < 96; i++) {
            if (moved[i] != (unsigned char)(0x33 + i)) {
                return -10;
            }
        }
        /* Grow moved across barrier into higher free space (from < block + 1) */
        moved = (unsigned char *)realloc(moved, 160);
        if (!moved) {
            return -11;
        }
        canary = (unsigned char *)malloc(32);
        if (!canary) {
            return -12;
        }
        for (i = 0; i < 96; i++) {
            if (moved[i] != (unsigned char)(0x33 + i)) {
                return -13;
            }
        }
        for (i = 0; i < 32; i++) {
            if (barrier[i] != (unsigned char)(0xC0 + i)) {
                return -14;
            }
        }
    }

    return 0;
}
"""


PL2PL_STUBS = r"""
#include <ninja.h>

Bool njIsParalellPL2PL(NJS_PLANE *pl1, NJS_PLANE *pl2)
{
    Float cx = (pl1->vy * pl2->vz) - (pl2->vy * pl1->vz);
    Float cy = (pl1->vz * pl2->vx) - (pl2->vz * pl1->vx);
    Float cz = (pl1->vx * pl2->vy) - (pl2->vx * pl1->vy);
    return (cx * cx + cy * cy + cz * cz) < 1e-12F;
}

Float njDistanceP2PL(NJS_POINT3 *p, NJS_PLANE *pl, NJS_POINT3 *mp)
{
    (void)p;
    (void)pl;
    (void)mp;
    return 42.0F;
}
"""


RELEASE_HARNESS = r"""
#include <ninja.h>

static int calls;
static Uint32 seen[4];

Sint32 njReleaseTextureLN(Uint32 texaddr)
{
    if (calls < 4) {
        seen[calls] = texaddr;
    }
    calls++;
    return texaddr == 0xBADu ? -1 : 1;
}

int test_release_null(void)
{
    NJS_TEXLIST bad = { NULL, 3 };
    NJS_TEXLIST empty = { NULL, 0 };
    calls = 0;
    if (njReleaseTexture(NULL) >= 0) {
        return -1;
    }
    if (njReleaseTexture(&bad) >= 0) {
        return -2;
    }
    if (njReleaseTexture(&empty) != 1 || calls != 0) {
        return -3;
    }
    return 0;
}

int test_release_all_on_error(void)
{
    NJS_TEXNAME names[3] = {
        { NULL, 0, 0xBADu },
        { NULL, 0, 0x111u },
        { NULL, 0, 0x222u },
    };
    NJS_TEXLIST list = { names, 3 };
    Sint32 rc;

    calls = 0;
    rc = njReleaseTexture(&list);
    if (rc >= 0) {
        return -1;
    }
    if (calls != 3 || seen[0] != 0xBADu || seen[1] != 0x111u || seen[2] != 0x222u) {
        return -2;
    }
    return 0;
}
"""


class RetailFixes(unittest.TestCase):
    def test_syrealloc_overlapping_and_relocating_moves(self):
        test_ld.toolchain(('bin/sh-elf-gcc', 'bin/sh-elf-objdump'))
        with tree({
            'harness.c': SYREALLOC_HARNESS,
            'machine.h': '#define IMASK_ALL 15\n#define get_imask() 0\n#define set_imask(x) ((void)(x))\n',
        }) as root:
            test_ld.run(
                'bin/sh-elf-gcc',
                *test_ld.flags(),
                '-DNONMATCHING',
                *REGION_CPP,
                '-O2',
                f'-I{root}',
                '-Isdk/include',
                '-Isrc',
                '-I.',
                '-nostdlib',
                '-Wl,-e,_test_syrealloc',
                '-o',
                str(root / 'syrealloc.elf'),
                str(root / 'harness.c'),
                'sdk/shinobi/syMalloc.c',
                root=ROOT,
            )
            image = sh4.Image.linked(test_ld.TOOLCHAIN / 'bin/sh-elf-objdump', root / 'syrealloc.elf')
            run = sh4.Machine(image)
            run.r[15] = STACK
            run.call(image.symbols['test_syrealloc'])
            self.assertEqual(run.r[0], 0)

    def test_nj_distance_pl2pl_pivots_on_largest_axis(self):
        test_ld.toolchain(('bin/sh-elf-gcc', 'bin/sh-elf-objdump'))
        with tree({'stubs.c': PL2PL_STUBS}) as root:
            test_ld.run(
                'bin/sh-elf-gcc',
                *test_ld.flags(),
                '-DNONMATCHING',
                *REGION_CPP,
                '-DDREAMCAST',
                '-O2',
                '-Isdk/include',
                '-Isrc',
                '-I.',
                '-nostdlib',
                '-Wl,-e,_njDistancePL2PL',
                '-o',
                str(root / 'pl2pl.elf'),
                str(root / 'stubs.c'),
                'sdk/ninja/njDistancePL2PL.c',
                root=ROOT,
            )
            image = sh4.Image.linked(test_ld.TOOLCHAIN / 'bin/sh-elf-objdump', root / 'pl2pl.elf')

            def put_plane(run, addr, plane):
                for i, val in enumerate(plane):
                    run.store(addr + 4 * i, f32(val), 4)

            def get_line(run, addr):
                return tuple(to_float(run.load(addr + 4 * i, 4)) for i in range(6))

            # Planes whose intersection runs along (0, 1, 1) — retail divided by 0 here!
            cases = [
                ('x_eq_0_diag_yz', (2.0, 0.0, 0.0, 1.0, 0.0, 0.0), (0.0, 3.0, 0.0, 0.0, 1.0, -1.0)),
                ('pivot_x', (0.0, 1.0, 2.0, 0.0, 1.0, 0.0), (0.0, 0.0, 4.0, 0.0, 0.0, 1.0)),
                ('pivot_y', (3.0, 0.0, 0.0, 1.0, 0.0, 0.0), (0.0, 0.0, -2.0, 0.0, 0.0, 1.0)),
                ('pivot_z', (1.0, 0.0, 0.0, 1.0, 0.0, 0.0), (0.0, -5.0, 0.0, 0.0, 1.0, 0.0)),
                ('general_oblique', (1.0, 2.0, -1.0, 1.0, 2.0, 3.0), (-2.0, 1.0, 4.0, -2.0, 1.0, 1.0)),
            ]
            for name, pl1, pl2 in cases:
                with self.subTest(name=name):
                    run = sh4.Machine(image)
                    run.r[15] = STACK
                    put_plane(run, 0x10000, pl1)
                    put_plane(run, 0x10020, pl2)
                    run.call(image.symbols['njDistancePL2PL'], 0x10000, 0x10020, 0x10040)
                    dist = to_float(run.front[0])
                    self.assertEqual(dist, 0.0)
                    line = get_line(run, 0x10040)
                    for val in line:
                        self.assertTrue(math.isfinite(val), f'{name}: non-finite line {line}')
                    # Returned point must lie on both planes: n . (p - p0) == 0
                    p = line[:3]
                    r1 = pl1[3] * (p[0] - pl1[0]) + pl1[4] * (p[1] - pl1[1]) + pl1[5] * (p[2] - pl1[2])
                    r2 = pl2[3] * (p[0] - pl2[0]) + pl2[4] * (p[1] - pl2[1]) + pl2[5] * (p[2] - pl2[2])
                    self.assertAlmostEqual(r1, 0.0, delta=1e-4)
                    self.assertAlmostEqual(r2, 0.0, delta=1e-4)
                    if name == 'general_oblique':
                        # cross product is (-1, -7, 5): unique largest pivot is y -> py == 0.0
                        self.assertEqual(p[1], 0.0)

    def test_nj_release_texture_guards_null_and_continues_on_error(self):
        test_ld.toolchain(('bin/sh-elf-gcc', 'bin/sh-elf-objdump'))
        with tree({'harness.c': RELEASE_HARNESS}) as root:
            test_ld.run(
                'bin/sh-elf-gcc',
                *test_ld.flags(),
                '-DNONMATCHING',
                *REGION_CPP,
                '-DDREAMCAST',
                '-O2',
                '-Isdk/include',
                '-Isrc',
                '-I.',
                '-nostdlib',
                '-Wl,-e,_test_release_null',
                '-o',
                str(root / 'release.elf'),
                str(root / 'harness.c'),
                'sdk/ninja/njReleaseTexture.c',
                root=ROOT,
            )
            image = sh4.Image.linked(test_ld.TOOLCHAIN / 'bin/sh-elf-objdump', root / 'release.elf')
            for sym in ('test_release_null', 'test_release_all_on_error'):
                run = sh4.Machine(image)
                run.r[15] = STACK
                run.call(image.symbols[sym])
                self.assertEqual(run.r[0], 0, f'{sym} returned {run.r[0]}')


if __name__ == '__main__':
    unittest.main()
