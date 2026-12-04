"""Ninja's near clip of a 3D line, sdk/ninja/njNearClippingLine.c, as make dc links it, run in tests/sh4.py's reading
of the SH-4. A run skips where make dc's link is missing.

njNearClippingLine keeps a point whose z is at or above _nj_near_clip_, and cuts a crossing where the points lie on
opposite sides of the plane. A return of 2 has njDrawLine3D draw both ends of out, so the port returns 2 only where it
wrote both: a crossing and a kept point, or two kept points. A line with one point on the plane and the other below
it makes no crossing. A NaN z orders with nothing, though make dc's >= may hold for one, as SHC's does, so the port
tests for one apart. The port returns 0 for each such line, where the disc's body returns 2 and has an end of out drawn
as the last line left it."""

import itertools
import unittest

import sh4
from test_walk import STACK, bits, linked

# where the runs put in and out, each an NJS_POINT3COL on 32, its two points at POINTS, their colors at COLORS and
# their texture coordinates at UVS
IN, OUT = 0x8C800000, 0x8C800100
POINTS, COLORS, UVS = 0x20, 0x40, 0x60
# ninja.h's flag for a textured line
USE_TEXTURE = 0x80000000
# the near plane the runs set, and a z below it, on it and above it, as bits, and the console's NaN
NEAR = 1.0
BELOW, ON, ABOVE, NAN = bits(0.5), bits(NEAR), bits(4.0), sh4.NAN
# the word each of out's points, colors and texture coordinates holds before a run, which no write of the clip gives
STALE = 0xA5A5A5A5
# in's two points but their z, their colors and their texture coordinates, each u in a word's low half
XY = (bits(1.0), bits(2.0)), (bits(3.0), bits(4.0))
COLOR = 0xFF102030, 0x80405060
UV = 0x00200010, 0x00400030


class NearLine(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        cls.image = linked()

    def clip(self, z0, z1, attr):
        """What njNearClippingLine returns for a line whose points' z are the bits z0 and z1, textured under attr's
        USE_TEXTURE, and the words it leaves in out's points, colors and, where textured, texture coordinates."""
        symbols = self.image.symbols
        run = sh4.Machine(self.image)
        run.r[15] = STACK
        run.put(symbols['_nj_near_clip_'], [bits(NEAR)])
        textured = bool(attr & USE_TEXTURE)
        run.put(IN, [IN + POINTS, IN + COLORS, IN + UVS if textured else 0, 2])
        run.put(IN + POINTS, [*XY[0], z0, *XY[1], z1])
        run.put(IN + COLORS, COLOR)
        run.put(IN + UVS, UV)
        run.put(OUT, [OUT + POINTS, OUT + COLORS, OUT + UVS if textured else 0, 2])
        run.put(OUT + POINTS, [STALE] * 6)
        run.put(OUT + COLORS, [STALE] * 2)
        run.put(OUT + UVS, [STALE] * 2)
        kept = run.call(symbols['njNearClippingLine'], IN, OUT, attr)
        uvs = run.words(OUT + UVS, 2) if textured else []
        return kept, run.words(OUT + POINTS, 6) + run.words(OUT + COLORS, 2) + uvs

    def test_a_line_it_keeps_has_both_ends_of_out_written(self):
        for (z0, z1), attr in itertools.product(itertools.product((BELOW, ON, ABOVE, NAN), repeat=2), (0, USE_TEXTURE)):
            with self.subTest(z0=hex(z0), z1=hex(z1), attr=hex(attr)):
                kept, words = self.clip(z0, z1, attr)
                if NAN in (z0, z1):
                    self.assertEqual(kept, 0)
                if kept:
                    self.assertEqual(kept, 2)
                    self.assertNotIn(STALE, words)

    def test_it_keeps_a_line_with_a_point_above_the_plane_or_both_on_it(self):
        for z0, z1 in itertools.product((BELOW, ON, ABOVE), repeat=2):
            with self.subTest(z0=hex(z0), z1=hex(z1)):
                expected = 0 if (z0, z1) in ((BELOW, BELOW), (BELOW, ON), (ON, BELOW)) else 2
                self.assertEqual(self.clip(z0, z1, 0)[0], expected)
                self.assertEqual(self.clip(z0, z1, USE_TEXTURE)[0], expected)


if __name__ == '__main__':
    unittest.main()
