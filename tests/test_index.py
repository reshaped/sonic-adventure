"""The collision index, src/collision/polygon.c's port code, as make dc links it, run in tests/sh4.py's reading of the
SH-4. A run skips where make dc's link is missing.

polygon.h and mesh.h send the game's calls of polygon_find_sides and polygon_find_heights to the indexed searches,
which must give the shipped searches' answers however far the index has come. A run makes a mesh in polygon.c's pools
as collision_mesh_update makes one, with doubles of the heap's and Kamui's calls, which lend the index a block and keep
the wait callback it sets. It runs that callback, as Kamui's waits would, until the mesh's boxes are whole. Each search
then runs twice from the same query: with the index, and with the index refused (which falls back to the unindexed
search: mesh.src for heights, and polygon_find_sides sharing index_look for sides). The two must leave the same query
and return the same result, and test_sides_levels_and_normals_match_triangle_planes independently checks found side
levels and unit normals against Python plane equations."""

import itertools
import math
import struct
import unittest

import sh4
from test_walk import STACK, bits, linked

# where the runs put a query, and the block syMalloc's double lends, on 32
QUERY, BLOCK = 0x8CE00000, 0x8CE80000
# the largest free block syMallocStat's double gives: more than the 32 KB the index takes, or too few for it
LARGEST, FEW = 0x10000, 0x800
# collision_box_arena where the heap had too few words, polygon.c's ARENA_REFUSED
REFUSED = 1
# the object the meshes are made for, which the searches compare and never read
OBJECT = 0x8CE70000
# polygon.c's MESHES, and the polygons a run's pool holds past its meshes', with the one it reserves
MESHES, SPARE = 192, 2
# a mesh's words, and a height query's and a sides query's
MESH_WORDS, HEIGHT_WORDS, SIDES_WORDS = 16, 19, 51
# a collision_mesh's object, polygons and span, and a polygon's center and center z, by word
OBJECT_WORD, POLYGONS_WORD, SPAN_WORD, CENTER_WORD, CENTER_Z_WORD = 2, 4, 10, 2, 4
# a box_arena's states, past its boxes' pointers, and its making's boxes, past its table of meshes found, 64 sets of
# two, and a mesh_boxes' count, first_z and last_z, by byte. a polygon_box's unbounded, by byte, which its looks
# follow, and its size
STATES, MAKING_BOXES = 4 * MESHES, 4 * MESHES + MESHES + 8 * 64 * 2 + 4
COUNT, FIRST_Z, LAST_Z = 4, 8, 12
UNBOUNDED, BOX = 14, 16
# enum boxes_state's BOXES_MAKING, BOXES_MADE and BOXES_REFUSED, GROUP_BOXES, and sizeof(struct polygon)
MAKING, MADE, BOXES_REFUSED, GROUP, POLYGON_BYTES = 3, 4, 5, 8, 64
# a query's words that no search writes before the run
STALE = 0xA5A5A5A5
# a surface's found by word in a height query: below's and above's
BELOW_FOUND, ABOVE_FOUND = 3, 11


class Returned(Exception):
    """A jump to a double from the function a run called, which returns from that function."""


class Lending(sh4.Machine):
    """A Machine whose calls of syMallocStat, syMalloc, syFree and kmSetWaitVsyncCallback run doubles. syMallocStat
    gives largest as the largest free block, and syMalloc lends BLOCK. lent keeps the bytes each syMalloc asks, freed
    each block syFree gives back, and callbacks the callback and argument each kmSetWaitVsyncCallback sets."""

    def __init__(self, image, largest):
        super().__init__(image)
        symbols = image.symbols
        self.largest = largest
        self.lent, self.freed, self.callbacks = [], [], []
        self.doubles = {symbols['syMallocStat']: self.malloc_stat, symbols['syMalloc']: self.malloc,
                        symbols['syFree']: self.free, symbols['kmSetWaitVsyncCallback']: self.set_callback}
        self.r[15] = STACK

    def malloc_stat(self):
        self.put(self.r[4], [self.largest])
        self.put(self.r[5], [self.largest])

    def malloc(self):
        self.lent.append(self.r[4])
        self.r[0] = BLOCK

    def free(self):
        self.freed.append(self.r[4])

    def set_callback(self):
        self.callbacks.append((self.r[4], self.r[5]))
        self.r[0] = 0

    def step(self, pc):
        double = self.doubles.get(pc)
        if double is None:
            return super().step(pc)
        double()
        if self.pr == sh4.RETURNED:
            raise Returned
        return 'now', self.pr

    def call(self, address, *arguments):
        try:
            return super().call(address, *arguments)
        except Returned:
            return self.r[0]


def single(value):
    """value rounded to a single float, as Python's float."""
    return struct.unpack('<f', struct.pack('<f', value))[0]


def word_float(word):
    """The single float whose bits are word."""
    return struct.unpack('<f', struct.pack('<I', word))[0]


def slope(x0, z0, rise):
    """The two triangles of a square of the slope from (x0, z0), 8 a side, a quarter off whole units."""
    a = (x0 - 0.25, 0.25 * x0 - 0.125 * z0 + rise, z0 - 0.25)
    b = (x0 + 7.75, 0.25 * x0 + 2 - 0.125 * z0 + rise, z0 - 0.25)
    c = (x0 - 0.25, 0.25 * x0 - 0.125 * z0 - 1 + rise, z0 + 7.75)
    d = (x0 + 7.75, 0.25 * x0 + 1 - 0.125 * z0 + rise, z0 + 7.75)
    return [(a, b, c), (b, d, c)]


# the mesh's triangles, each three corners (x, y, z). a slope over x and z from -24.25 to 23.75 under a roof
SLOPE = [triangle for x0, z0 in itertools.product(range(-24, 24, 8), repeat=2) for triangle in slope(x0, z0, 0)]
ROOF = [((-24, 40, -24), (-24, 40, 24), (24, 44, -24)), ((24, 44, -24), (-24, 40, 24), (24, 44, 24))]
# two planes that cross at x = 0, at y = 10, over z from 30 to 34. a point at x = 0 finds both at one level, with
# their own normals, so the search's order picks the one it keeps
CROSSING = [((-4, 8, 30), (4, 12, 30), (-4, 8, 34)), ((-4, 12, 30), (4, 8, 30), (-4, 12, 34))]
# walls across x and across z, for the looks along x and along z
WALLS = [((12.5, -5, -8), (12.5, 15, -8), (12.5, -5, 8)), ((-8, -5, -12.5), (8, -5, -12.5), (-8, 15, -12.5))]
# slivers whose normal's y is -h for each h here, h * h either side of the cutoffs: mesh.c's _mesh_edge_on_y2,
# H'38D1B717, which the first two don't pass and the last two do, and box_make's 0.01 squared
EDGE_ON = [word_float(word) for word in (0x3C23D709, 0x3C23D70A, 0x3C23D70B, 0x3C23D70C)]
SLIVERS = [((30 + 2 * i, 0, 0), (31 + 2 * i, 10, 0), (30 + 2 * i, 10, h)) for i, h in enumerate(EDGE_ON)]
TRIANGLES = SLOPE + ROOF + CROSSING + WALLS + SLIVERS
# another mesh of fewer triangles, for the same object: the slope 3 higher, less a row
RAISED = [triangle for x0, z0 in itertools.product(range(-24, 24, 8), range(-24, 16, 8))
          for triangle in slope(x0, z0, 3)]

# the points the searches run at: a grid over the slope, with points a hair either side of whole units, under,
# within and over its window of heights. then points at the crossing's tie, inside each sliver, past either end of
# the mesh's window along z, and three the boxes take no search at: a NaN, and points past BOX_FAR
GRID = [(x, y, z) for x, z in itertools.product((-25.5, -16.0, -15.999, -3.0001, -3.0, 0.5, 7.75, 12.5, 23.9),
                                                (-24.25, -12.5, -8.0001, -0.25, 4.0, 15.999, 23.75))
        for y in (-30.0, 5.0, 42.0)]
TIES = [(0.0, y, z) for y in (9.0, 11.0) for z in (30.5, 31.0, 33.0)]
INSIDE = [(30.25 + 2 * i, y, h * 0.25) for i, h in enumerate(EDGE_ON) for y in (-1.0, 12.0)]
ENDS = [(0.5, 5.0, z) for z in (-60.0, -36.0, -33.5, 40.0, 41.5, 60.0)]
ASIDE = [(math.nan, 5.0, 0.0), (0.0, 5.0, 32001.0), (40000.0, 5.0, 0.0)]
POINTS = GRID + TIES + INSIDE + ENDS + ASIDE
SEARCHES = (('polygon_find_heights_indexed', HEIGHT_WORDS), ('polygon_find_sides_indexed', SIDES_WORDS))


def made(corners):
    """The center and radius collision_mesh_update gives a triangle: its corners' sum times 0.3333, and the greatest
    squared distance of a corner from it, rounded up to a single float."""
    third = single(0.3333)
    center = [single(single(sum(single(corner[k]) for corner in corners)) * third) for k in range(3)]
    radius = max(sum((single(corner[k]) - center[k]) ** 2 for k in range(3)) for corner in corners)
    return center, math.nextafter(single(radius), math.inf)


class Index(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        cls.image = linked()

    def start(self, largest=LARGEST, polygons=len(TRIANGLES) + SPARE):
        """A run with polygon.c's pools and list as collision_mesh_init leaves them, and no block lent."""
        self.symbols = self.image.symbols
        self.run = Lending(self.image, largest)
        self.run.put(self.symbols['collision_box_arena'], [0])
        self.call('polygon_pool_init', self.symbols['polygon_pool'], polygons)
        self.call('collision_mesh_pool_init_indexed', self.symbols['mesh_pool'], MESHES)

    def call(self, name, *arguments):
        return self.run.call(self.symbols[name], *arguments)

    def make(self, triangles):
        """Make the mesh of triangles for OBJECT, as collision_mesh_update makes one. Returns its address."""
        run = self.run
        mesh = self.call('collision_mesh_alloc')
        run.put(mesh + 4 * OBJECT_WORD, [OBJECT] + [0] * 6)
        self.call('collision_mesh_clear_buckets')
        span = 0.0
        for corners in triangles:
            center, radius = made(corners)
            # the center's z less the root model's, which is 0 here
            run.front[4] = bits(center[2])
            polygon = self.call('polygon_alloc')
            self.assertNotEqual(polygon, 0)
            run.put(polygon + 4 * CENTER_WORD,
                    [bits(value) for value in (*center, radius, *itertools.chain(*corners))] + [0])
            span = max(span, *(abs(single(a[2]) - single(b[2])) for a, b in itertools.combinations(corners, 2)))
        self.call('collision_mesh_take_buckets_indexed', mesh)
        run.put(mesh + 4 * SPAN_WORD, [bits(span)])
        return mesh

    def place(self, mesh):
        return (mesh - self.symbols['mesh_pool']) // (4 * MESH_WORDS)

    def state(self, mesh):
        return self.run.load(BLOCK + STATES + self.place(mesh), 1)

    def wait(self, mesh, until=MADE):
        """Run the callback Kamui holds, as its waits do, until the mesh's boxes reach until: MADE, or MAKING with
        their words taken."""
        callback, argument = self.run.callbacks[-1]
        for _ in range(2 * len(TRIANGLES) + 8):
            if self.state(mesh) == until and (until != MAKING or self.run.load(BLOCK + MAKING_BOXES, 4)):
                return
            self.run.call(callback, argument)
        self.fail(f'the boxes are {self.state(mesh)}, not {until}')

    def search(self, name, words, point, refused=False):
        """What the search name returns for OBJECT at point, and the words of its query, words long, with the index
        held, or refused."""
        run = self.run
        arena = self.symbols['collision_box_arena']
        held = run.load(arena, 4)
        if refused:
            run.put(arena, [REFUSED])
        run.put(QUERY, [bits(value) for value in point] + [STALE] * (words - 3))
        found = self.call(name, QUERY, OBJECT, 0)
        run.put(arena, [held])
        return found, run.words(QUERY, words)

    def same(self, points):
        """Assert that each search gives the shipped search's answer at each point."""
        for point, (name, words) in itertools.product(points, SEARCHES):
            with self.subTest(point=point, search=name):
                self.assertEqual(self.search(name, words, point), self.search(name, words, point, refused=True))

    def test_the_searches_give_the_shipped_answers_with_the_boxes_whole(self):
        self.start()
        mesh = self.make(TRIANGLES)
        self.search(*SEARCHES[0], GRID[0])
        self.wait(mesh)
        self.same(POINTS)

    def test_waiting_for_boxes_keeps_the_same_wall_and_angles_at_the_limit_of_reach(self):
        self.start()
        mesh = self.make([WALLS[0]] * 16)  # Enough polygons for the index, all on the same plane.
        # At x = 0xc34f7d12 the shipped squares give 220 squared and FIPR gives one float more.
        # At x = 0xc34f5f8d the two trade places. Bracket both decisions by one float in x.
        cases = [
            ((-2, 7, -4), 1),
            ((word_float(0xc34f7d11), -4, -5.99), 1),
            ((word_float(0xc34f7d12), -4, -5.99), 1),
            ((word_float(0xc34f7d13), -4, -5.99), 0),
            ((word_float(0xc34f5f8c), 2.4, -7), 1),
            ((word_float(0xc34f5f8d), 2.4, -7), 0),
            ((word_float(0xc34f5f8e), 2.4, -7), 0),
        ]
        cold = {}
        for point, expected in cases:
            with self.subTest(point=point):
                found, words = cold[point] = self.search(*SEARCHES[1], point)
                self.assertEqual(found, expected)
                self.assertEqual(words[11], expected)  # SIDE_PLUS_X
                if found:
                    self.assertEqual(words[13:15], [0, 0xffffc000])  # ang_x and ang_z turn up to +x.
                    for value, want in zip(words[15:19], (12.5, 1, 0, 0)):
                        self.assertAlmostEqual(word_float(value), want, delta=1e-4)
        self.wait(mesh)
        for point, result in cold.items():
            with self.subTest(point=point):
                self.assertEqual(self.search(*SEARCHES[1], point), result)

    def test_sides_levels_and_normals_match_triangle_planes(self):
        # Independently verify index_look's found flags, plane levels, and unit normals along all three axes (X, Y, Z)
        # so the sides test is not solely comparing index_look against itself.
        self.start()
        mesh = self.make(TRIANGLES)
        self.search(*SEARCHES[0], GRID[0])
        self.wait(mesh)
        # Query at (-2.0, 7.0, -4.0):
        # - SIDE_PLUS_X (1): above the slope at z = -4 (max y = 6.5 < 7.0), inside WALLS[0]
        #   ((7+5)/20 + (-4+8)/16 = 0.85 <= 1), hits x = 12.5, normal = (+1, 0, 0)
        # - SIDE_MINUS_Z (4): above the slope at x = -2 (max y = 2.5 < 7.0), inside WALLS[1]
        #   ((-2+8)/16 + (7+5)/20 = 0.975 <= 1), hits z = -12.5, normal = (0, 0, +1)
        # - SIDE_BELOW (2): hits slope(-8, -8, 0)
        # - SIDE_ABOVE (3): hits ROOF[0]
        px, py, pz = -2.0, 7.0, -4.0
        found, words = self.search(*SEARCHES[1], (px, py, pz))
        self.assertTrue(found)

        def side_data(idx):
            base = 3 + idx * 8
            return (words[base], word_float(words[base + 4]),
                    (word_float(words[base + 5]), word_float(words[base + 6]), word_float(words[base + 7])))

        def plane_from(tri):
            (x0, y0, z0), (x1, y1, z1), (x2, y2, z2) = tri
            ux, uy, uz = x1 - x0, y1 - y0, z1 - z0
            vx, vy, vz = x2 - x0, y2 - y0, z2 - z0
            nx, ny, nz = uy * vz - uz * vy, uz * vx - ux * vz, ux * vy - uy * vx
            mag = math.sqrt(nx * nx + ny * ny + nz * nz)
            return (nx / mag, ny / mag, nz / mag), (x0, y0, z0)

        # SIDE_PLUS_X -> WALLS[0] at x = 12.5
        s_found, s_level, s_norm = side_data(1)
        self.assertTrue(s_found)
        self.assertAlmostEqual(s_level, 12.5, delta=1e-4)
        self.assertAlmostEqual(s_norm[0], 1.0, delta=1e-4)
        self.assertAlmostEqual(s_norm[1], 0.0, delta=1e-4)
        self.assertAlmostEqual(s_norm[2], 0.0, delta=1e-4)
        # SIDE_MINUS_Z -> WALLS[1] at z = -12.5
        s_found, s_level, s_norm = side_data(4)
        self.assertTrue(s_found)
        self.assertAlmostEqual(s_level, -12.5, delta=1e-4)
        self.assertAlmostEqual(s_norm[0], 0.0, delta=1e-4)
        self.assertAlmostEqual(s_norm[1], 0.0, delta=1e-4)
        self.assertAlmostEqual(s_norm[2], 1.0, delta=1e-4)
        # SIDE_BELOW -> slope(-8, -8, 0)[0]
        n_below, p0 = plane_from(slope(-8, -8, 0)[0])
        exp_below = p0[1] - (n_below[0] * (px - p0[0]) + n_below[2] * (pz - p0[2])) / n_below[1]
        s_found, s_level, s_norm = side_data(2)
        self.assertTrue(s_found)
        self.assertAlmostEqual(s_level, exp_below, delta=1e-3)
        for k in range(3):
            self.assertAlmostEqual(s_norm[k], n_below[k], delta=1e-3)
        # SIDE_ABOVE -> ROOF[0]
        n_above, p0 = plane_from(ROOF[0])
        exp_above = p0[1] - (n_above[0] * (px - p0[0]) + n_above[2] * (pz - p0[2])) / n_above[1]
        s_found, s_level, s_norm = side_data(3)
        self.assertTrue(s_found)
        self.assertAlmostEqual(s_level, exp_above, delta=1e-3)
        for k in range(3):
            self.assertAlmostEqual(s_norm[k], n_above[k], delta=1e-3)
        # No wall at SIDE_MINUS_X (0) or SIDE_PLUS_Z (5)
        self.assertFalse(side_data(0)[0])
        self.assertFalse(side_data(5)[0])

    def test_the_searches_read_the_whole_boxes(self):
        # with every box's looks taken away, the indexed search finds no floor where the shipped one finds one: the
        # whole boxes decide what it reads
        self.start()
        mesh = self.make(TRIANGLES)
        self.search(*SEARCHES[0], GRID[0])
        self.wait(mesh)
        head = self.run.load(BLOCK + 4 * self.place(mesh), 4)
        count = self.run.load(head + COUNT, 2)
        for box in range(count + (count + GROUP - 1) // GROUP):
            # unbounded and looks
            self.run.store(head + BOX * (box + 1) + UNBOUNDED, 0, 2)
        point = (0.5, 5.0, 4.0)
        found, words = self.search(*SEARCHES[0], point, refused=True)
        self.assertTrue(found and words[BELOW_FOUND])
        found, words = self.search(*SEARCHES[0], point)
        self.assertFalse(found or words[BELOW_FOUND] or words[ABOVE_FOUND])

    def test_heights_window_edges_units_and_extremes(self):
        # Across three groups of boxes, polygon_find_heights_indexed matches the shipped search around every window end
        # and unit edge, and leaves off-point polygons unread unless the tested end falls inside their unit of z.
        def float_ulps(val):
            word = bits(val)
            if (word & 0x7FFFFFFF) == 0:
                return (word_float(0x80800001), word_float(0x80800000), word_float(0x80000001), -0.0, 0.0,
                        word_float(0x00000001), word_float(0x00800000), word_float(0x00800001))
            step = -1 if word & 0x80000000 else 1
            return tuple(word_float(word + k * step) for k in range(-2, 3))

        def flat_hit(y, z0, z2):
            return ((-8.0, y, z0), (8.0, y, z0), (0.0, y + 0.5, z2))

        def flat_off(y, z0, z2):
            return ((32.0, y, z0), (48.0, y, z0), (40.0, y + 0.5, z2))

        tris = [
            flat_hit(14.0, -18.0, -15.75),
            flat_off(0.75, -20.5, -17.5),
            flat_hit(0.5, -23.0, -20.75),
            flat_hit(1.5, -2.0, word_float(0x3F7FEC53)),      # exact center.z == -1.0
            flat_off(1.75, -5.0, -2.75),                      # fractional in (-5, -4)
            flat_hit(1.0, -6.0, word_float(0xC0401898)),      # exact center.z == -5.0
            flat_off(1.25, -13.5, -11.25),                    # shares whole -16..-1's bucket with -8.25, after it
            flat_off(13.0, -9.0, -6.75),
            flat_off(12.5, 12.0, 14.25),                      # fractional in (12, 13)
            flat_hit(12.0, 11.0, word_float(0x41600EC0)),     # exact center.z == 12.0
            flat_off(11.0, 8.0, 10.25),
            flat_hit(3.5, 3.5, 5.75),
            flat_hit(3.0, 0.0, word_float(0x404004EB)),       # exact center.z == 1.0
            flat_off(2.75, -0.5, 2.125),                      # fractional in (0, 1)
            ((-8.0, 2.0, -1.75), (8.0, 3.0, -1.75), (0.0, 2.5, 3.5)),    # exact center.z == +0.0, crosses tris[15]
            ((-8.0, 3.0, -1.75), (8.0, 2.0, -1.75), (0.0, 2.5, 3.5)),    # center.z set to -0.0 below
            ((-4.0, -2.0, -0.0), (4.0, -2.0, -0.0), (-4.0, 8.0, -0.0)),  # vertical wall, center.z set to -0.0 below
            flat_off(2.25, -1.0, 1.25),                       # fractional in (-1, 0)
            flat_hit(15.0, 26.0, 28.25),
            flat_hit(4.0, 20.5, 22.75),
            flat_off(3.75, 16.5, 19.5),
        ]
        self.start(polygons=len(tris) + SPARE)
        run = self.run
        mesh = self.make(tris)
        pool = self.symbols['polygon_pool']

        # Put -0.0F in center.z on tris[15] and tris[16] before boxes are made, keeping +0.0F on tris[14].
        for slot in (15, 16):
            run.put(pool + slot * POLYGON_BYTES + 4 * CENTER_Z_WORD, [bits(-0.0)])
        poly = run.load(mesh + 4 * POLYGONS_WORD, 4)
        ordered = []
        while poly:
            cz_word = run.load(poly + 4 * CENTER_Z_WORD, 4)
            ordered.append(((poly - pool) // POLYGON_BYTES, cz_word, word_float(cz_word)))
            poly = run.load(poly, 4)
        self.assertEqual(len(ordered), 21)
        center_words = {w for _, w, _ in ordered}
        for exact in (-5.0, -1.0, -0.0, 0.0, 1.0, 12.0):
            self.assertIn(bits(exact), center_words)

        self.search(*SEARCHES[0], (0.0, 5.0, 0.0))
        self.wait(mesh)
        self.assertEqual(self.state(mesh), MADE)

        head = run.load(BLOCK + 4 * self.place(mesh), 4)
        self.assertEqual(run.load(head + FIRST_Z, 4), ordered[0][1])
        self.assertEqual(run.load(head + LAST_Z, 4), ordered[-1][1])
        natural_span = word_float(run.load(mesh + 4 * SPAN_WORD, 4))
        first_z, last_z = ordered[0][2], ordered[-1][2]

        def check_heights(points):
            seen = set()
            for x, y, z in points:
                key = (bits(x), bits(y), bits(z))
                if key in seen:
                    continue
                seen.add(key)
                point = (x, y, z)
                with self.subTest(point=point, span=word_float(run.load(mesh + 4 * SPAN_WORD, 4))):
                    self.assertEqual(self.search(*SEARCHES[0], point),
                                     self.search(*SEARCHES[0], point, refused=True))

        def search_reading_polygons(point):
            read_slots = set()
            base_load = run.load

            def tracking_load(address, size, claims=True):
                if claims and pool <= address < pool + POLYGON_BYTES * (len(tris) + SPARE):
                    read_slots.add((address - pool) // POLYGON_BYTES)
                return base_load(address, size, claims)

            run.load = tracking_load
            try:
                got = self.search(*SEARCHES[0], point)
            finally:
                run.load = base_load
            self.assertEqual(got, self.search(*SEARCHES[0], point, refused=True))
            return got, read_slots

        # Queries past first_z and last_z read no polygon from polygon_pool: mesh_boxes holds both ends, and
        # center_under stops on units[0] or units[count - 1] + 1 without dereferencing polygon.
        _, slots = search_reading_polygons((0.0, 5.0, single(math.floor(first_z) - natural_span)))
        self.assertEqual(slots, set())
        _, slots = search_reading_polygons((0.0, 5.0, single(math.floor(last_z) + 1.0 + natural_span)))
        self.assertEqual(slots, set())

        key_indices = (0, 2, 5, 6, 7, 8, 9, 10, 11, 12, 13, 14, 15, 16, 17, 18, 19, 20)
        targets = []
        narrow_targets = []
        for idx in key_indices:
            cz = ordered[idx][2]
            u = math.floor(cz)
            targets.extend((float(u), cz, float(u + 1)))
            narrow_targets.extend((float(u), single(u + 0.125), cz, float(u + 1)))

        nat_z = []
        for t in (first_z, last_z, *targets):
            nat_z.extend(float_ulps(single(t + natural_span)))
            nat_z.extend(float_ulps(single(t - natural_span)))
        check_heights([(x, 5.0, z) for z in nat_z for x in (0.0, 40.0)])

        # A span narrower than z2 - center.z keeps pos.z over each hitting triangle while low crosses its unit.
        narrow_span = 1.0
        run.put(mesh + 4 * SPAN_WORD, [bits(narrow_span)])
        narrow_z = []
        for t in (first_z, last_z, *narrow_targets):
            narrow_z.extend(float_ulps(single(t + narrow_span)))
            narrow_z.extend(float_ulps(single(t - narrow_span)))
        check_heights([(x, 5.0, z) for z in narrow_z for x in (0.0, 40.0)])

        # Skip and forward walk to high == 20.0 in Group 2 leaves off-point [17..18] and unreached [19..20] unread.
        run.put(mesh + 4 * SPAN_WORD, [bits(7.5)])
        (found, _), skip_fwd_slots = search_reading_polygons((0.0, 5.0, 12.5))
        self.assertTrue(found)
        self.assertIn(ordered[16][0], skip_fwd_slots)
        for unread_idx in (0, 17, 18, 19, 20):
            self.assertNotIn(ordered[unread_idx][0], skip_fwd_slots)
        # Forward walk to high == 18.0 == unit + 1 of [18] (unit 17) leaves [18] unread.
        run.put(mesh + 4 * SPAN_WORD, [bits(5.5)])
        (found, _), fwd_unit_end_slots = search_reading_polygons((0.0, 5.0, 12.5))
        self.assertTrue(found)
        self.assertIn(ordered[16][0], fwd_unit_end_slots)
        for unread_idx in (0, 17, 18, 19, 20):
            self.assertNotIn(ordered[unread_idx][0], fwd_unit_end_slots)
        # Skip loop at low == 18.0 == unit + 1 of [18] (unit 17), at low == 17.0 == unit of [18], and at low == 0.0 ==
        # unit + 1 of Group 1's first polygon [8] (unit -1) leaves those off-point boxes unread.
        for skip_span, pz, hit_idx, unread in ((4.0, 22.0, 19, (0, 16, 17, 18, 20)),
                                               (4.5, 21.5, 19, (0, 16, 17, 18, 20)),
                                               (2.0, 2.0, 13, (*range(9), 12))):
            run.put(mesh + 4 * SPAN_WORD, [bits(skip_span)])
            (found, _), skip_slots = search_reading_polygons((0.0, 5.0, pz))
            self.assertTrue(found)
            self.assertIn(ordered[hit_idx][0], skip_slots)
            for unread_idx in unread:
                self.assertNotIn(ordered[unread_idx][0], skip_slots)
        # Forward walk from at == 0 to high == 20.0 in Group 2 leaves Group 2's unread polygons untouched.
        run.put(mesh + 4 * SPAN_WORD, [bits(21.25)])
        (found, _), fwd_slots = search_reading_polygons((0.0, 5.0, -1.25))
        self.assertTrue(found)
        self.assertIn(ordered[7][0], fwd_slots)
        for unread_idx in (0, 16, 17, 18, 19, 20):
            self.assertNotIn(ordered[unread_idx][0], fwd_slots)
        # Backward walk to low == 17.0 in Group 2 leaves off-point [18] (unit 17) and unreached [16..17] unread.
        run.put(mesh + 4 * SPAN_WORD, [bits(5.0)])
        (found, _), bwd_edge_slots = search_reading_polygons((0.0, 5.0, 22.0))
        self.assertTrue(found)
        self.assertIn(ordered[19][0], bwd_edge_slots)
        for unread_idx in (0, 16, 17, 18):
            self.assertNotIn(ordered[unread_idx][0], bwd_edge_slots)
        # Backward walk from at == 20 to low == -6.0 in Group 0 leaves Group 0's off-point and unreached boxes unread.
        run.put(mesh + 4 * SPAN_WORD, [bits(27.25)])
        (found, _), bwd_multi_slots = search_reading_polygons((0.0, 5.0, 21.25))
        self.assertTrue(found)
        self.assertIn(ordered[19][0], bwd_multi_slots)
        for unread_idx in range(8):
            self.assertNotIn(ordered[unread_idx][0], bwd_multi_slots)
        # When high == 12.5 lies inside (12, 13) of [17], center_under reads [17] to stop.
        wide_span = 28.0
        run.put(mesh + 4 * SPAN_WORD, [bits(wide_span)])
        _, straddle_slots = search_reading_polygons((0.0, 5.0, single(12.5 - wide_span)))
        self.assertIn(ordered[17][0], straddle_slots)

        wide_z = []
        for t in (first_z, last_z, *targets):
            wide_z.extend(float_ulps(single(t + wide_span)))
            wide_z.extend(float_ulps(single(t - wide_span)))
        check_heights([(x, 5.0, z) for z in wide_z for x in (0.0, 40.0)])

        # At low == first_z with high > last_z (span 25.0) and at high == last_z with low > first_z (span 24.0),
        # (0.0, 2.75, pos.z) has the crossing +-0.0 pair at y == 2.5 as its highest floor, so walk direction picks
        # opposite winning normals.
        for tie_span, edge_z in ((25.0, single(first_z + 25.0)), (24.0, single(last_z - 24.0))):
            run.put(mesh + 4 * SPAN_WORD, [bits(tie_span)])
            check_heights([(0.0, 2.75, z) for z in float_ulps(edge_z)])

        # With span 0, low and high equal pos.z without rounding against span.
        run.put(mesh + 4 * SPAN_WORD, [bits(0.0)])
        zero_z = [z for t in (first_z, last_z, -5.0, -4.0, -1.0, -0.0, 0.0, 1.0, 2.0, 12.0, 13.0,
                              ordered[6][2], ordered[8][2], ordered[12][2], ordered[17][2])
                  for z in float_ulps(t)]
        check_heights([(x, 5.0, z) for z in zero_z for x in (0.0, 40.0)])

        run.put(mesh + 4 * SPAN_WORD, [bits(natural_span)])
        extreme_z = [z for base in (-40000.0, -32768.0, -32000.0, 32000.0, 32767.0, 40000.0)
                     for z in float_ulps(base)]
        check_heights([(0.0, 5.0, z) for z in extreme_z])

        # A mesh with polygons at z == -40000.0 and z == 40000.0 refuses boxes and falls back to mesh_find_heights.
        far_tris = [flat_hit(2.0, -40005.0, -39995.0), flat_hit(3.0, 39995.0, 40005.0), *tris[:16]]
        self.start(polygons=len(far_tris) + SPARE)
        run = self.run
        far_mesh = self.make(far_tris)
        self.search(*SEARCHES[0], (0.0, 5.0, 0.0))
        self.wait(far_mesh, BOXES_REFUSED)
        for z in (-40000.0, 0.0, 40000.0):
            got = self.search(*SEARCHES[0], (0.0, 5.0, z))
            self.assertEqual(got, self.search(*SEARCHES[0], (0.0, 5.0, z), refused=True))
            if abs(z) == 40000.0:
                self.assertTrue(got[0] and got[1][BELOW_FOUND])

        # A BOXES_MADE mesh whose span (50000.0) pushes low < -40000.0 and high > 40000.0 inside the indexed walk.
        span_tris = [((-8.0, 1.0, -25000.0), (8.0, 1.0, -25000.0), (0.0, 1.5, 25000.0)), *tris[:17]]
        self.start(polygons=len(span_tris) + SPARE)
        run = self.run
        span_mesh = self.make(span_tris)
        self.search(*SEARCHES[0], (0.0, 5.0, 0.0))
        self.wait(span_mesh)
        self.assertEqual(self.state(span_mesh), MADE)
        for z in (-20000.0, -15000.0, 0.0, 15000.0, 20000.0):
            with self.subTest(wide_box_z=z):
                self.assertEqual(self.search(*SEARCHES[0], (0.0, 5.0, z)),
                                 self.search(*SEARCHES[0], (0.0, 5.0, z), refused=True))

    def test_the_searches_give_the_shipped_answers_as_the_boxes_are_made(self):
        self.start()
        mesh = self.make(TRIANGLES)
        self.same(POINTS[::7])
        self.wait(mesh, MAKING)
        self.same(POINTS[::11])

    def test_a_mesh_made_again_while_its_boxes_are_made_takes_none_of_them(self):
        # the update frees a mesh and makes another in its place while the callback makes the first's boxes
        self.start()
        mesh = self.make(TRIANGLES)
        self.search(*SEARCHES[0], GRID[0])
        self.wait(mesh, MAKING)
        self.call('collision_mesh_free_indexed', mesh)
        self.assertEqual(self.make(RAISED), mesh)
        self.search(*SEARCHES[0], GRID[0])
        self.wait(mesh)
        self.same(GRID + ENDS)

    def test_after_the_pools_are_linked_again_neither_search_finds_the_mesh(self):
        # collision_mesh_link_pools frees every mesh, though each keeps its object
        self.start()
        mesh = self.make(TRIANGLES)
        self.search(*SEARCHES[0], GRID[0])
        self.wait(mesh)
        self.call('collision_mesh_link_pools')
        for point, (name, words) in itertools.product(GRID[::5], SEARCHES):
            with self.subTest(point=point, search=name):
                found, query = self.search(name, words, point)
                self.assertEqual((found, query), self.search(name, words, point, refused=True))
                self.assertFalse(found)

    def test_a_lent_block_sets_the_callback_and_its_release_frees_it_and_takes_the_callback_off(self):
        self.start()
        self.make(TRIANGLES)
        self.assertEqual(self.run.lent, [32768])
        self.assertEqual(self.run.callbacks, [(self.symbols['index_idle'], 0)])
        self.call('collision_index_release')
        self.call('collision_index_release')
        self.assertEqual(self.run.freed, [BLOCK])
        self.assertEqual(self.run.callbacks[1:], [(0, 0)])
        self.assertEqual(self.run.load(self.symbols['collision_box_arena'], 4), 0)

    def test_a_heap_too_small_lends_nothing_and_its_release_frees_nothing(self):
        self.start(FEW)
        self.make(TRIANGLES)
        self.assertEqual((self.run.lent, self.run.callbacks), ([], []))
        self.assertEqual(self.run.load(self.symbols['collision_box_arena'], 4), REFUSED)
        self.call('collision_index_release')
        self.assertEqual((self.run.freed, self.run.callbacks), ([], []))
        self.assertEqual(self.run.load(self.symbols['collision_box_arena'], 4), 0)

    def test_diagonal_seam_hits_on_flat_ceiling_and_sloped_quads(self):
        # Super Sonic falls straight down onto Chaos 7's 80x80 sea_floor quad centered at (px, 0, pz), landing dead on
        # the shared diagonal seam between its two triangles
        near_list = QUERY + 0x400
        for px, pz in ((0.0, 0.0), (128.5, -9061.9), (94.51, -9194.29), (4714.13, -3487.91), (49.12, 0.85)):
            with self.subTest(kind='floor', px=px, pz=pz):
                self.start(polygons=4)
                self.run.store(self.symbols['debug_hidden'], 0xFF, 1)
                self.run.put(self.symbols['_stack_size_'], [0, 0])
                quad = [
                    ((px - 40.0, 0.0, pz - 40.0), (px - 40.0, 0.0, pz + 40.0), (px + 40.0, 0.0, pz - 40.0)),
                    ((px - 40.0, 0.0, pz + 40.0), (px + 40.0, 0.0, pz + 40.0), (px + 40.0, 0.0, pz - 40.0)),
                ]
                mesh = self.make(quad)
                p0 = self.run.load(mesh + 16, 4)
                p1 = self.run.load(p0, 4)
                self.run.put(near_list, [p0, p1])
                self.run.put(mesh + 28, [near_list, 0, 2])
                self.run.put(QUERY, [bits(5.0), bits(px), bits(4.0), bits(pz), 0, bits(-0.62), 0] + [0] * 26)
                self.assertEqual(self.call('polygon_sweep', QUERY, OBJECT, 0), 1)
                self.assertAlmostEqual(word_float(self.run.load(QUERY + 0x4C, 4)), 1.0, delta=1e-5)
                self.assertAlmostEqual(word_float(self.run.load(QUERY + 0x64, 4)), 5.0, delta=1e-4)
                found, words = self.search('polygon_find_sides_indexed', SIDES_WORDS, (px, 4.0, pz))
                self.assertTrue(found and words[3 + 8 * 2])
                self.assertEqual((found, words),
                                 self.search('polygon_find_sides_indexed', SIDES_WORDS, (px, 4.0, pz), refused=True))

        # Flat ceiling quad (normal (0, -1, 0)) and sloped quad (h2 > 1e-12) swept through their shared diagonal center
        cases = (
            ('ceiling',
             [((-40.0, 10.0, -40.0), (40.0, 10.0, -40.0), (-40.0, 10.0, 40.0)),
              ((-40.0, 10.0, 40.0), (40.0, 10.0, -40.0), (40.0, 10.0, 40.0))],
             (0.0, 6.0, 0.0), (0.0, 0.62, 0.0), -1.0),
            ('sloped',
             [((-40.0, -10.0, -40.0), (-40.0, 0.0, 40.0), (40.0, 0.0, -40.0)),
              ((-40.0, 0.0, 40.0), (40.0, 10.0, 40.0), (40.0, 0.0, -40.0))],
             (0.0, 3.5, 0.0), (0.0, -1.0, 0.0), None),
        )
        for kind, quad, pos, speed, want_ny in cases:
            with self.subTest(kind=kind):
                self.start(polygons=4)
                self.run.store(self.symbols['debug_hidden'], 0xFF, 1)
                self.run.put(self.symbols['_stack_size_'], [0, 0])
                mesh = self.make(quad)
                p0 = self.run.load(mesh + 16, 4)
                p1 = self.run.load(p0, 4)
                self.run.put(near_list, [p0, p1])
                self.run.put(mesh + 28, [near_list, 0, 2])
                self.run.put(QUERY, [bits(5.0), *(bits(v) for v in pos), *(bits(v) for v in speed)] + [0] * 26)
                self.assertEqual(self.call('polygon_sweep', QUERY, OBJECT, 0), 1)
                if want_ny is not None:
                    self.assertAlmostEqual(word_float(self.run.load(QUERY + 0x4C, 4)), want_ny, delta=1e-5)

    def test_moved_unturned_model_heights_match_pretranslated_unit_model(self):
        # An EVAL_UNIT model whose corners are moved with sh4.fadd has the corners strip_next_moved writes, and runs
        # strip_next_plain and strip_spans_xz where an EVAL_UNTURNED model runs strip_next_moved_spanning.
        self.start(polygons=4)
        run = self.run
        prints = []

        def record_print():
            text, at = bytearray(), run.r[5]
            while True:
                byte = run.load(at, 1)
                if not byte:
                    break
                text.append(byte)
                at += 1
            prints.append((run.r[4], text.decode('ascii')))

        run.doubles[self.symbols['njPrintC']] = record_print
        run.store(self.symbols['debug_hidden'], 0xFF, 1)
        matrix_stack = 0x8CE10000
        self.call('njInitMatrix', matrix_stack, 8, 0)

        tx, ty, tz = 137.35, -24.75, -412.625
        offset_bits = (bits(tx), bits(ty), bits(tz))
        vertices = []

        def add_points(*coords):
            start = len(vertices)
            vertices.extend(coords)
            return list(range(start, start + len(coords)))

        # NJD_MESHSET_3 (0x0000): 3 corners per triangle
        tri_far = add_points((-30.0, 2.0, -30.0), (-22.0, 3.5, -30.0), (-30.0, 2.5, -22.0))
        tri_mid = add_points((-4.0, 1.0, -4.0), (-4.0, 2.0, 4.0), (4.0, 3.0, -4.0))
        tri_hi = add_points((20.0, 18.0, -4.0), (28.0, 18.0, -4.0), (20.0, 18.0, 4.0))
        mesh3 = tri_far + tri_mid + tri_hi

        # NJD_MESHSET_4 (0x4000): 4 corners per strip
        quad_far = add_points((-30.0, 22.0, 10.0), (-30.0, 22.0, 18.0), (-22.0, 22.0, 10.0), (-22.0, 22.0, 18.0))
        quad_mid = add_points((-4.0, 14.0, -4.0), (-4.0, 15.0, 4.0), (4.0, 16.0, -4.0), (4.0, 17.0, 4.0))
        mesh4 = quad_far + quad_mid

        # NJD_MESHSET_N (0x8000): strips of 0, 2, 4, and 5 corners
        deg2 = add_points((0.0, 0.0, 0.0), (1.0, 0.0, 1.0))
        strip_n_a = add_points((10.0, 3.0, 10.0), (10.0, 3.5, 18.0), (18.0, 4.0, 10.0), (18.0, 4.5, 18.0))
        strip_n_b = add_points((-4.0, 6.0, 8.0), (-4.0, 6.5, 16.0), (2.0, 7.0, 8.0), (2.0, 7.5, 16.0),
                               (8.0, 8.0, 8.0))
        meshn = [0, 2, *deg2, 4, *strip_n_a, 5, *strip_n_b]

        # NJD_MESHSET_TRIMESH (0xC000): 0x8000 (NJD_TRIMESH_END) marks a reversed strip
        tri_rev_a = add_points((-18.0, 4.0, 8.0), (-10.0, 5.0, 8.0), (-18.0, 4.5, 16.0), (-10.0, 5.5, 16.0))
        tri_plain = add_points((-16.0, 0.0, -6.0), (-16.0, 0.5, 2.0), (-8.0, 1.5, -6.0), (-8.0, 2.0, 2.0))
        tri_rev_b = add_points((6.0, -2.0, -16.0), (12.0, -1.0, -16.0), (6.0, -1.5, -8.0), (12.0, -0.5, -8.0),
                               (18.0, 0.5, -16.0))
        deg1 = add_points((0.0, 0.0, 0.0))
        rev_end = [0x8000 | 1, *deg1]
        trimesh = [0x8000 | 4, *tri_rev_a, 4, *tri_plain, 0x8000 | 5, *tri_rev_b, *rev_end]

        # Each unreversed meshset follows 0x8000 | 1 (reversed = TRUE), so every kind must clear *reversed.
        meshset_specs = (
            (0xC000, 4, trimesh),
            (0x0000, 3, mesh3),
            (0xC000, 1, rev_end),
            (0x4000, 2, mesh4),
            (0xC000, 1, rev_end),
            (0x8000, 4, meshn),
        )

        def write_objects(base, pts, specs):
            cursor = base
            meshsets_addr = cursor
            cursor += 24 * len(specs)
            for idx, (kind, nb_mesh, indices) in enumerate(specs):
                meshes_addr = cursor
                for k, half in enumerate(indices):
                    run.store(meshes_addr + 2 * k, half & 0xFFFF, 2)
                cursor += (2 * len(indices) + 3) & ~3
                run.put(meshsets_addr + 24 * idx, [(nb_mesh << 16) | kind, meshes_addr, 0, 0, 0, 0])

            moved_pts = cursor
            run.put(moved_pts, [bits(c) for pt in pts for c in pt])
            cursor += 12 * len(pts)

            unit_pts = cursor
            run.put(unit_pts, [sh4.fadd(bits(c), ob) for pt in pts for c, ob in zip(pt, offset_bits)])
            cursor += 12 * len(pts)

            moved_model, unit_model = cursor, cursor + 40
            moved_obj, unit_obj = cursor + 80, cursor + 132
            run.put(moved_model, [moved_pts, 0, len(pts), meshsets_addr, 0, len(specs), 0, 0, 0, 0])
            run.put(unit_model, [unit_pts, 0, len(pts), meshsets_addr, 0, len(specs), 0, 0, 0, 0])
            one = bits(1.0)
            run.put(moved_obj, [0x6, moved_model, *offset_bits, 0, 0, 0, one, one, one, 0, 0])
            run.put(unit_obj, [0x7, unit_model, 0, 0, 0, 0, 0, 0, one, one, one, 0, 0])
            return moved_obj, unit_obj

        def query_model(obj, point):
            run.put(QUERY, [bits(v) for v in point] + [STALE] * (HEIGHT_WORDS - 3))
            found = self.call('polygon_find_model_heights', QUERY, obj)
            return found, run.words(QUERY, HEIGHT_WORDS)

        moved_obj, unit_obj = write_objects(0x8CE20000, vertices, meshset_specs)

        # World-space bounds of the central [-4, 4] x [-4, 4] strips, and SPAN_ROOM around each edge
        low_x = word_float(sh4.fadd(bits(-4.0), offset_bits[0]))
        high_x = word_float(sh4.fadd(bits(4.0), offset_bits[0]))
        low_z = word_float(sh4.fadd(bits(-4.0), offset_bits[2]))
        high_z = word_float(sh4.fadd(bits(4.0), offset_bits[2]))
        width_sum = (high_x - low_x) + (high_z - low_z)

        def ulps(val):
            word = bits(val)
            rank = -(word & 0x7FFFFFFF) if word & 0x80000000 else word
            return tuple(word_float((0x80000000 | -r) if r < 0 else r) for r in range(rank - 2, rank + 3))

        room_hx = single((width_sum + abs(high_x) + abs(tz)) / 65536.0)
        room_lx = single((width_sum + abs(low_x) + abs(tz)) / 65536.0)
        room_hz = single((width_sum + abs(tx) + abs(high_z)) / 65536.0)
        room_lz = single((width_sum + abs(tx) + abs(low_z)) / 65536.0)

        local_hits = (
            ((-28.0, 10.0, -28.0), True, False),  # NJD_MESHSET_3 tri_far
            ((-1.0, 5.0, -1.0), True, True),      # NJD_MESHSET_3 tri_mid (below) + NJD_MESHSET_4 quad_mid (above)
            ((2.0, 5.0, 2.0), False, True),       # NJD_MESHSET_4 quad_mid second triangle
            ((22.0, 5.0, -2.0), False, True),     # NJD_MESHSET_3 tri_hi
            ((-26.0, 5.0, 14.0), False, True),    # NJD_MESHSET_4 quad_far
            ((14.0, 10.0, 14.0), True, False),    # NJD_MESHSET_N strip_n_a
            ((1.0, 10.0, 11.0), True, False),     # NJD_MESHSET_N strip_n_b
            ((-14.0, 10.0, 12.0), True, False),   # NJD_MESHSET_TRIMESH tri_rev_a
            ((-12.0, 10.0, -2.0), True, False),   # NJD_MESHSET_TRIMESH tri_plain after NJD_TRIMESH_END
            ((11.0, 10.0, -12.0), True, False),   # NJD_MESHSET_TRIMESH tri_rev_b
        )
        for (lx, ly, lz), want_below, want_above in local_hits:
            point = (single(tx + lx), single(ty + ly), single(tz + lz))
            with self.subTest(hit=point):
                got_moved = query_model(moved_obj, point)
                got_unit = query_model(unit_obj, point)
                self.assertEqual(got_moved, got_unit)
                found, words = got_moved
                self.assertEqual(found, 1)
                self.assertEqual(bool(words[BELOW_FOUND]), want_below)
                self.assertEqual(bool(words[ABOVE_FOUND]), want_above)

        margin_queries = (
            [(x, single(ty + 5.0), single(tz)) for x in (*ulps(high_x), *ulps(single(high_x + room_hx)),
                                                         *ulps(low_x), *ulps(single(low_x - room_lx)))]
            + [(single(tx), single(ty + 5.0), z) for z in (*ulps(high_z), *ulps(single(high_z + room_hz)),
                                                           *ulps(low_z), *ulps(single(low_z - room_lz)))]
            + [
                (single(tx - 60.0), single(ty + 5.0), single(tz)),        # outside model_spans_xz in x
                (single(tx), single(ty + 5.0), single(tz + 60.0)),        # outside model_spans_xz in z
                (single(tx + 8.0), single(ty + 5.0), single(tz + 2.0)),   # inside model bounds, misses all strips
                (-0.0, single(ty + 5.0), single(tz)),
                (math.nan, single(ty + 5.0), single(tz)),
                (single(tx), single(ty + 5.0), math.inf),
            ]
        )
        for point in margin_queries:
            with self.subTest(margin=point):
                self.assertEqual(query_model(moved_obj, point), query_model(unit_obj, point))

        # Slanted edges where EDGE_SIDE rounds to a hit 1 Float ULP past high_x, requiring SPAN_ROOM > 0: one around
        # world (tx, tz) and one whose local corners cancel (tx, tz) to near world (0, 0), where |pos.x| + |pos.z| in
        # SPAN_ROOM is near 0 rather than |tx| + |tz|.
        slant_pts = [(4.0, 2.0, -4.13), (-1000.0, 2.0, 1000.0), (-1000.0, 2.0, -1007.9)]
        slant_moved, slant_unit = write_objects(0x8CE24000, slant_pts, ((0x0000, 1, [0, 1, 2]),))
        slant_hit = (word_float(sh4.fadd(bits(4.0), offset_bits[0]) + 1), single(ty + 5.0),
                     word_float(sh4.fadd(bits(-4.13), offset_bits[2]) + 1))

        zero_pts = [(-137.23, 2.0, 412.615), (-137.6, 2.0, 412.465), (-137.6, 2.0, 412.8461)]
        zero_moved, zero_unit = write_objects(0x8CE28000, zero_pts, ((0x0000, 1, [0, 1, 2]),))
        zero_hx = word_float(sh4.fadd(bits(-137.23), offset_bits[0]))
        zero_lx = word_float(sh4.fadd(bits(-137.6), offset_bits[0]))
        zero_lz = word_float(sh4.fadd(bits(412.465), offset_bits[2]))
        zero_hz = word_float(sh4.fadd(bits(412.8461), offset_bits[2]))
        zero_hit = (word_float(bits(zero_hx) + 1), single(ty + 5.0),
                    word_float(sh4.fadd(bits(412.615), offset_bits[2]) - 5))

        for (m_obj, u_obj), point in (((slant_moved, slant_unit), slant_hit),
                                      ((zero_moved, zero_unit), zero_hit),
                                      ((zero_moved, zero_unit), (0.0, single(ty + 5.0), 0.0))):
            with self.subTest(span_room_hit=point):
                got_moved = query_model(m_obj, point)
                got_unit = query_model(u_obj, point)
                self.assertEqual(got_moved, got_unit)
                self.assertEqual(got_moved[0], 1)
                self.assertTrue(got_moved[1][BELOW_FOUND])

        zero_wsum = (zero_hx - zero_lx) + (zero_hz - zero_lz)
        z_room_hx = single((zero_wsum + abs(zero_hx)) / 65536.0)
        z_room_lx = single((zero_wsum + abs(zero_lx)) / 65536.0)
        z_room_hz = single((zero_wsum + abs(zero_hz)) / 65536.0)
        z_room_lz = single((zero_wsum + abs(zero_lz)) / 65536.0)
        zero_margins = (
            [(x, single(ty + 5.0), 0.0) for x in (*ulps(zero_hx), *ulps(single(zero_hx + z_room_hx)),
                                                  *ulps(zero_lx), *ulps(single(zero_lx - z_room_lx)))]
            + [(0.0, single(ty + 5.0), z) for z in (*ulps(zero_hz), *ulps(single(zero_hz + z_room_hz)),
                                                    *ulps(zero_lz), *ulps(single(zero_lz - z_room_lz)))]
        )
        for point in zero_margins:
            with self.subTest(zero_margin=point):
                self.assertEqual(query_model(zero_moved, point), query_model(zero_unit, point))

        # A strip count over STRIP_POINTS (1024) prints one warning when debug_hidden >= 0, clamps the strip to 1024
        # corners (so index 1025, the next strip's count 3, is not read as full_pts[3] covering (2, 2)), and advances
        # strip.indices by 1 + STRIP_POINTS to the second strip.
        full_pts = [(-4.0, 2.0, -4.0), (-4.0, 2.0, 4.0), (4.0, 2.0, -4.0), (4.0, 9.0, 4.0),
                    (20.0, 6.0, 20.0), (20.0, 6.0, 26.0), (26.0, 6.0, 20.0)]
        overflow_indices = [1025, 0, 1, 2, *([0] * 1019), 1, 2, 3, 4, 5, 6]
        over_moved, over_unit = write_objects(0x8CE30000, full_pts, ((0xC000, 2, overflow_indices),))
        run.store(self.symbols['debug_hidden'], 0, 1)
        for (lx, lz), want_hit in (((0.0, 0.0), 1), ((22.0, 22.0), 1), ((2.0, 2.0), 0)):
            point = (single(tx + lx), single(ty + 10.0), single(tz + lz))
            with self.subTest(overflow=point):
                prints.clear()
                got_moved = query_model(over_moved, point)
                self.assertEqual(prints, [(0x00020012, 'WARNING: STRIP buf is FULL')])
                prints.clear()
                got_unit = query_model(over_unit, point)
                self.assertEqual(prints, [(0x00020012, 'WARNING: STRIP buf is FULL')])
                self.assertEqual(got_moved, got_unit)
                self.assertEqual(got_moved[0], want_hit)
                self.assertEqual(bool(got_moved[1][BELOW_FOUND]), bool(want_hit))
                self.assertFalse(got_moved[1][ABOVE_FOUND])


if __name__ == '__main__':
    unittest.main()
