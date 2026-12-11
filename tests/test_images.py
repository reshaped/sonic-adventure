import os
import unittest
from pathlib import Path
from unittest import mock

import images
from images import binaries, files, motions
from support import MODULE, tree

ROOT = Path(__file__).resolve().parents[1]


class Images(unittest.TestCase):
    def test_tells_a_motion_file_by_its_sections_none_of_them_code(self):
        # hero's one section, D, holds no code, so hero is a motion file. 1ST_READ.BIN's splits.txt gives no section,
        # blank has no splits.txt at all, and sdk's code is PSG, after D, so each is a binary
        tables = {'config/jp/hero/splits.txt': ('D  0x0cc00000  0x0cc00100\n'
                                             'gen/hero/d_0cc00000.c  D  0x0cc00000  0x0cc00100\n'),
                  'config/jp/hero/symbols.txt': '', 'config/jp/blank/symbols.txt': '',
                  'config/jp/sdk/splits.txt': 'D  0x0cd00000  0x0cd00100\nPSG  0x0cd00100  0x0cd00200\n'}
        with tree(dict(MODULE, **tables)):
            self.assertEqual(motions(), ['hero'])
            self.assertEqual(binaries(), ['1st_read', 'blank', 'mod', 'sdk'])

    def test_takes_an_image_with_a_row_in_code_out_of_form_for_a_binary(self):
        # torn's row for P has no end, and loose places a source in P, which no row of its declares: each image's
        # Config refuses that row, so it must be a binary, whose Config the build reads
        tables = {'config/jp/torn/splits.txt': 'D  0x0cd00000  0x0cd00100\nP  0x0cd00100\n',
                  'config/jp/loose/splits.txt': ('D  0x0ce00000  0x0ce00100\n'
                                              'modules/loose/a.c  P  0x0ce00100  0x0ce00110\n')}
        with tree(dict(MODULE, **tables)):
            self.assertEqual(motions(), [])
            self.assertEqual(binaries(), ['1st_read', 'loose', 'mod', 'torn'])

    def test_gives_each_images_original_file(self):
        with tree(dict(MODULE, **{'config/jp/loader/splits.txt': '', 'config/jp/movie/splits.txt': '', 'config/jp/README.md': ''})):
            self.assertEqual(files(), {'1st_read': '1ST_READ.BIN', 'loader': 'LOADER.BIN', 'mod': 'SONICADV/MOD.PRS',
                                       'movie': 'SONICADV/MOVIE.BIN'})


# two regions, the earlier of which takes the later's tables where it has none
PARENTED = {'config/regions.txt': ('early  REGION_EARLY  Early  1.000  E-0001  1999-09-09  late\n'
                                   'late   REGION_LATE   Late   1.000  L-0001  1999-10-05  -\n'),
            'config/late/a/splits.txt': '', 'config/late/b/splits.txt': '', 'config/early/b/splits.txt': '',
            'config/early/c/splits.txt': ''}


class Parents(unittest.TestCase):
    def test_takes_an_image_s_tables_from_the_first_region_up_that_has_them(self):
        # early has b and c of its own, and takes a from late; d, which neither has, is its own to lack
        with tree(PARENTED), mock.patch.dict(os.environ, {'REGION': 'early'}):
            self.assertEqual(images.images(), ['a', 'b', 'c'])
            self.assertEqual([str(images.home(name)) for name in 'abcd'],
                             ['config/late/a', 'config/early/b', 'config/early/c', 'config/early/d'])

    def test_a_region_with_no_parent_has_its_own_tables_alone(self):
        with tree(PARENTED), mock.patch.dict(os.environ, {'REGION': 'late'}):
            self.assertEqual(images.images(), ['a', 'b'])
            self.assertEqual(str(images.home('c')), 'config/late/c')


class Elsewhere(unittest.TestCase):
    def test_gives_each_source_only_another_region_s_tables_place(self):
        # xx's rows place both.c and xx.c, and jp's both.c and jp.c. a section's row places no source
        section, row = 'P  0x0c000000  0x0c000100\n', '{}  P  0x0c000000  0x0c000040\n'
        with tree({'config/jp/a/splits.txt': section + row.format('src/both.c') + row.format('src/jp.c'),
                   'config/xx/a/splits.txt': section + row.format('src/both.c') + row.format('src/xx.c')}):
            self.assertEqual(images.elsewhere(), {'src/xx.c'})

    def test_a_parent_s_tables_an_image_takes_are_the_region_s_own(self):
        # early takes a from late, its parent, and has a b of its own, so of late's rows only b's are another's
        section, row = 'P  0x0c000000  0x0c000100\n', '{}  P  0x0c000000  0x0c000040\n'
        files = {'config/regions.txt': PARENTED['config/regions.txt'],
                 'config/late/a/splits.txt': section + row.format('src/a.c'),
                 'config/late/b/splits.txt': section + row.format('src/late.c'),
                 'config/early/b/splits.txt': section + row.format('src/early.c')}
        with tree(files), mock.patch.dict(os.environ, {'REGION': 'early'}):
            self.assertEqual(images.elsewhere(), {'src/late.c'})
        with tree(files), mock.patch.dict(os.environ, {'REGION': 'late'}):
            self.assertEqual(images.elsewhere(), {'src/early.c'})
            # and of a region the caller names, whatever the build's
            self.assertEqual(images.elsewhere('early'), {'src/late.c'})


class Extents(unittest.TestCase):
    def test_follow_one_another_in_link_order(self):
        # each starts where the one before it ends, or past it; one with no end is followed by its X32, and an X32
        # after an end starts there, rounded up to 32. Check every region's layout.
        for region in images.LAYOUTS:
            for image, extents in images.extents_of(images.layout(region)).items():
                with self.subTest(region=region, image=image):
                    for name, start, end in extents:
                        if end is not None:
                            self.assertLessEqual(start, end, name)
                    for (name, start, end), (later, after, _) in zip(extents, extents[1:]):
                        self.assertLessEqual(start if end is None else end, after, later)
                        self.assertTrue(end is not None or later == f'{name}32', name)
                        if end is not None and later == f'{name}32':
                            self.assertEqual(after, -(-end // 32) * 32, later)


class Aliases(unittest.TestCase):
    def test_each_repeats_a_configured_event_by_its_hash(self):
        # Each region's event aliases repeat another configured event's hash in that region's SHA256SUMS.
        for region in images.LAYOUTS:
            with self.subTest(region=region), mock.patch.dict(os.environ, {'REGION': region}):
                spec = images.layout(region)
                disc_dir = spec['DISC_DIR']
                aliases = spec['EVENT_ALIASES']
                hashes = dict(reversed(line.split('  '))
                              for line in (ROOT / f'config/{region}/SHA256SUMS').read_text().splitlines())
                events = {
                    path.name.upper()
                    for directory in images.homes(region) if (ROOT / directory).is_dir()
                    for path in (ROOT / directory).iterdir()
                    if path.is_dir() and path.name.startswith('ev')
                }
                for alias, event in aliases.items():
                    self.assertNotIn(alias, events)
                    self.assertIn(event, events)
                    self.assertEqual(hashes[f'orig/{disc_dir}/{alias}.PRS'],
                                     hashes[f'orig/{disc_dir}/{event}.PRS'], alias)


class Layouts(unittest.TestCase):
    def test_eu_inherits_shared_constants_from_us(self):
        us, eu = images.layout('us'), images.layout('eu')
        self.assertEqual(eu['DISC_DIR'], 'SONICAD')
        self.assertEqual(us['DISC_DIR'], 'SONICADV')
        self.assertEqual(eu['MOVIE_EXTENTS'], us['MOVIE_EXTENTS'])
        self.assertEqual(eu['EVENT_ALIASES'], us['EVENT_ALIASES'])
        self.assertEqual(eu['SECTION_ALIGNMENTS'][('sdk/shinobi/strt2.c', 'D')], 16)
        self.assertEqual(us['SECTION_ALIGNMENTS'][('sdk/shinobi/strt2.c', 'D')], 8)

    def test_switching_region_updates_disc_paths_and_make_meta(self):
        with mock.patch.dict(os.environ, {'REGION': 'eu'}):
            with tree({'config/regions.txt': (ROOT / 'config/regions.txt').read_text(),
                       'config/us/1st_read/splits.txt': '', 'config/us/movie/splits.txt': '',
                       'config/us/mod/splits.txt': '', 'config/eu/1st_read/splits.txt': ''}):
                got = images.files()
                self.assertEqual(got['movie'], 'SONICAD/MOVIE.BIN')
                self.assertEqual(got['mod'], 'SONICAD/MOD.PRS')
                meta = images.make_meta()
                self.assertIn('dir:SONICAD', meta)
                self.assertIn('disc:SONICAD/MOVIE.BIN', meta)

    def test_rejects_parentless_region_with_no_layout(self):
        with tree(PARENTED), mock.patch.dict(os.environ, {'REGION': 'late'}):
            with self.assertRaisesRegex(SystemExit, r'late: no image layout in tools/images\.py'):
                images.layout()

    def test_distinguishes_eu_layout_overrides_from_original_byte_differences(self):
        # EU overrides 14 image layout directories on top of US, while 250 of 255 primary disc files differ in bytes
        eu_overrides = sorted(p.name for p in (ROOT / 'config/eu').iterdir() if p.is_dir())
        self.assertEqual(len(eu_overrides), 14)
        def orig_hashes(region, disc_dir):
            found = {}
            for line in (ROOT / f'config/{region}/SHA256SUMS').read_text().splitlines():
                digest, path = line.split('  ', 1)
                if path.startswith('orig/'):
                    found[path[5:].replace(f'{disc_dir}/', 'DIR/')] = digest
            return found
        us_hashes = orig_hashes('us', images.layout('us')['DISC_DIR'])
        eu_hashes = orig_hashes('eu', images.layout('eu')['DISC_DIR'])
        aliases = {f'DIR/{a}.PRS' for a in images.layout('us')['EVENT_ALIASES']}
        primary = sorted(set(us_hashes) - aliases)
        self.assertEqual(len(primary), 255)
        differ = [p for p in primary if us_hashes[p] != eu_hashes[p]]
        self.assertEqual(len(differ), 250)

    def test_make_meta_reports_dir_disc_aliases_and_motions_in_one_call(self):
        tables = {'config/jp/hero/splits.txt': ('D  0x0cc00000  0x0cc00100\n'
                                                'gen/hero/d_0cc00000.c  D  0x0cc00000  0x0cc00100\n'),
                  'config/jp/hero/symbols.txt': ''}
        with tree(dict(MODULE, **tables)):
            meta = images.make_meta()
            self.assertIn('dir:SONICADV', meta)
            self.assertIn('disc:1ST_READ.BIN', meta)
            self.assertIn('disc:SONICADV/MOD.PRS', meta)
            self.assertIn('motion:SONICADV/HERO.PRS', meta)
            self.assertIn('alias:SONICADV/EV0054.PRS', meta)


if __name__ == '__main__':
    unittest.main()
