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
# a collision_mesh's object and span, and a polygon's center, by word
OBJECT_WORD, SPAN_WORD, CENTER_WORD = 2, 10, 2
# a box_arena's states, past its boxes' pointers, and its making's boxes, past its table of meshes found, 64 sets of
# two, and a mesh_boxes' count, by byte. a polygon_box's unbounded, by byte, which its looks follow, and its size
STATES, MAKING_BOXES, COUNT = 4 * MESHES, 4 * MESHES + MESHES + 8 * 64 * 2 + 4, 4
UNBOUNDED, BOX = 14, 16
# enum boxes_state's BOXES_MAKING and BOXES_MADE, and GROUP_BOXES
MAKING, MADE, GROUP = 3, 4, 8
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
            if self.state(mesh) == until and (until == MADE or self.run.load(BLOCK + MAKING_BOXES, 4)):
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


if __name__ == '__main__':
    unittest.main()
