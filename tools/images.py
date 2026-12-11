"""Image layout constants and config/ table discovery for each region.

Each region has a directory under config/<region>/ holding its SHA256SUMS,
compilers.mk, and per-image table directories. A region with a parent in
config/regions.txt inherits any image directory it does not override. Shared
config/ files live directly under config/.

images() lists every image for the active region. motions() selects images
without code sections, binaries() selects the rest, and files() maps each
image to its path under orig/.

Region-specific image layout constants (section boundaries, extents, event
aliases, linker section alignment overrides, disc directory and binary count)
are defined in LAYOUTS below, with eu inheriting from us. All ranges are
[start, end) in linked addresses.
"""

from pathlib import Path

from regions import DEFAULT, chain, chosen
from tables import SECTION, rows
from tool import fail

# Source directories for the matching build, plus engine/ for the ports.
ROOTS = ('src', 'sdk', 'modules', 'events', 'loader')
SOURCE_ROOTS = (*ROOTS, 'engine')

SHARED = Path('config')
CONFIG = SHARED / chosen()
SUMS = CONFIG / 'SHA256SUMS'

FIRST, LOADER, MOVIE, B_ROBO, B_E101_R, ADVERTISE = (
    '1st_read', 'loader', 'movie', 'b_robo', 'b_e101_r', 'advertise',
)

# 1ST_READ.BIN always links at 0x8C010000: 48 bytes of entry code/pool,
# library handles in DSGLH/DSGLE, and P starting at 0x8C0100A0.
FIRST_BASE = 0x8C010000
FIRST_P = 0x8C0100A0
# Empty sections after D and CSG in 1ST_READ.BIN, and the source whose object
# declares each (setting its alignment).
FIRST_EMPTY = {'D32': 'sdk/shinobi/strt1.src', 'CSG32': 'sdk/shinobi/strt1.src'}

# LOADER.BIN (Japan only) opens like 1ST_READ.BIN: its own code follows strt2
# and the rest of P and PSG is SDK code. strt1's tables sit at 0x8CE064F4 and
# 0x8CE1F72C.
LOADER_BASE = 0x8CE00000
LOADER_P = 0x8CE000A0
LOADER_PSG = 0x8CE06D00
LOADER_GAME_CODE = [(0x8CE001A0, 0x8CE003E4)]
LOADER_SDK_CODE = [
    (LOADER_BASE, 0x8CE00030), (LOADER_P, 0x8CE001A0),
    (0x8CE003E4, 0x8CE064F4), (LOADER_PSG, 0x8CE1F72C),
]
LOADER_EXTENTS = (
    ('DSGLH', LOADER_BASE, 0x8CE00080), ('DSGLE', 0x8CE00080, LOADER_P),
    ('D', 0x8CE06CC0, None), ('D32', LOADER_PSG, LOADER_PSG),
    ('R', LOADER_PSG, LOADER_PSG), ('R32', LOADER_PSG, LOADER_PSG),
    ('DSG', 0x8CE20340, None), ('DSG32', 0x8CE209C0, 0x8CE20A00),
    ('RSG', 0x8CE20A00, 0x8CE20A00), ('RSG32', 0x8CE20A00, 0x8CE20A00),
    ('B', 0x8CE20A00, 0x8CE5002C), ('B32', 0x8CE50040, 0x8CE50040),
    ('BSG', 0x8CE50040, 0x8CE7DD30), ('BSG32', 0x8CE7DD40, 0x8CE7E920),
)

# C runtime functions linked at the end of an event's P (counted as SDK code).
EVENT_RUNTIME = ('sscanf', 'strchr', '_fmtin', '_stf', '_calcfpow', '_calcint', '_packf')
EVENT_CONVERSIONS = ('_ftou', '_utof')
# Images that take none of 1ST_READ.BIN's symbols or addresses.
ALONE = (LOADER,)
# BSS sections: zeroed regardless of fill, and absent from 1ST_READ.BIN's file.
ZEROED = ('B', 'B32', 'BSG', 'BSG32')


def _first(c, psg, csg, game, file_end, end, d, csg32, dsg32, b_end, b32_start, b32_end, bsg_end, bsg32_start, tails):
    """Build 1ST_READ.BIN's code ranges, code sections and section extents."""
    game_start, game_end = game
    return {
        'FIRST_C': c,
        'FIRST_PSG': psg,
        'FIRST_CSG': csg,
        'FIRST_GAME_CODE': [(game_start, game_end)],
        'FIRST_SDK_CODE': [
            (FIRST_BASE, 0x8C010030), (FIRST_P, game_start),
            (game_end, c), (psg, csg),
        ],
        'FIRST_FILE_END': file_end,
        'FIRST_END': end,
        'FIRST_CODE_SECTIONS': (('P', FIRST_P, c, 'C'), ('PSG', psg, csg, 'CSG')),
        'FIRST_TAILS': tails,
        # Sections bounded by strt1's tables at C and CSG, plus CSG32 (declared
        # by strt1.src between CSG and DSG). D and DSG end with None because
        # D32 and DSG32 align to 32 after them.
        'FIRST_EXTENTS': (
            ('DSGLH', FIRST_BASE, 0x8C010080), ('DSGLE', 0x8C010080, FIRST_P),
            ('D', d, None), ('D32', psg, psg),
            ('R', psg, psg), ('R32', psg, psg),
            ('CSG32', csg32, csg32), ('DSG', csg32, None), ('DSG32', dsg32, file_end),
            ('RSG', file_end, file_end), ('RSG32', file_end, file_end),
            ('B', file_end, b_end), ('B32', b32_start, b32_end),
            ('BSG', b32_end, bsg_end), ('BSG32', bsg32_start, end),
        ),
    }


# Linker section alignment overrides for SHC 5.1 R03 builds (US 1.005 and
# Europe 1.003), where the linked image aligns a section more strictly than
# the compiled object declares:
# - Event shared helpers and three stage/field sources start B on 8.
# - palette.src starts P on 32 (source declares ALIGN=16).
# - action.c and action_link.c start D on 32; text.c, hud.c, sai_textures.c
#   and card.c start D on 8 (matching Japan's R32 8-byte data alignment).
# - strt2.c opens D on 8 in US 1.005 and on 16 in Europe 1.003.
_US_SECTION_ALIGNMENTS = {
    ('events/shared/motion.c', 'B'): 8,
    ('events/shared/weld.c', 'B'): 8,
    ('events/shared/e101.c', 'B'): 8,
    ('modules/adv02/monkey_cage.c', 'B'): 8,
    ('modules/stg12/dat_0caa58d8.c', 'B'): 8,
    ('modules/stg03/buyon.c', 'B'): 8,
    ('src/draw/palette.src', 'P'): 32,
    ('sdk/shinobi/strt2.c', 'D'): 8,
    ('src/draw/action.c', 'D'): 32,
    ('src/draw/action_link.c', 'D'): 32,
    ('src/draw/text.c', 'D'): 8,
    ('src/hud/hud.c', 'D'): 8,
    ('src/enemy/sai_textures.c', 'D'): 8,
    ('src/save/card.c', 'D'): 8,
}

# Per-region image layout constants. Regions inherit from their parent in
# config/regions.txt (so eu overrides only what differs from us).
_JP = {
    **_first(
        c=0x8C1283CC, psg=0x8C6143E0, csg=0x8C6785EC,
        game=(0x8C0101A0, 0x8C11A580), file_end=0x8C688100, end=0x8C8FD160,
        d=0x8C1755E0, csg32=0x8C67F280, dsg32=0x8C6880C0,
        b_end=0x8C7DD484, b32_start=0x8C7DD4A0, b32_end=0x8C8BF4E0,
        bsg_end=0x8C8FB2A0, bsg32_start=0x8C8FB2A0,
        tails=(('D', 'D32'), ('CSG', 'CSG32'), ('DSG', 'DSG32')),
    ),
    # mpvasec's table at 0x8CEDC878
    'MOVIE_EXTENTS': (
        ('PSGSFD00', 0x8CEB0BE0, 0x8CEB25D2), ('PSGSFD01', 0x8CEB25D4, 0x8CEB2BE0),
        ('PSGSFD02', 0x8CEB2BE0, 0x8CEB8BE0), ('PSGSFD03', 0x8CEB8BE0, 0x8CEB8BE0),
    ),
    'B_ROBO_EXTENTS': (('D', 0x0C9095E0, 0x0C930954), ('R', 0x0C930954, 0x0C930954), ('B', 0x0C930958, 0x0C931E58)),
    'B_E101_R_EXTENTS': (('D', 0x0C907CC0, 0x0C92E754), ('B', 0x0C92E758, 0x0C92FD94), ('R', 0x0C92FD94, 0x0C92FD94)),
    'ADVERTISE_EXTENTS': (('B', 0x8C941F98, 0x8C9C5B28), ('DEND', 0x8C9C5B28, 0x8C9C5B30)),
    'EVENT_ALIASES': {'EV0054': 'EV0029', 'EV0111': 'EV0101', 'EV0177': 'EV0176', 'EV017B': 'EV017A'},
    'SECTION_ALIGNMENTS': {},
    'GEN_START': 8,
    'ZERO_TAILS': False,
    'PROGRAMS': 247,
    'DISC_DIR': 'SONICADV',
}

_US = {
    **_first(
        c=0x8C111194, psg=0x8C5FBB20, csg=0x8C66C2C0,
        game=(0x8C010180, 0x8C10B9A0), file_end=0x8C67C680, end=0x8C8EC040,
        d=0x8C160600, csg32=0x8C673400, dsg32=0x8C67C600,
        b_end=0x8C7AC8C8, b32_start=0x8C7AC8E0, b32_end=0x8C88E920,
        bsg_end=0x8C8E9EEC, bsg32_start=0x8C8E9F00,
        # In US/EU, C's last placement (_power.c) stops short of D's aligned start.
        tails=(('C', 'D'), ('D', 'D32'), ('CSG', 'CSG32'), ('DSG', 'DSG32')),
    ),
    # mpvasec's table at 0x8CEDC3C0
    'MOVIE_EXTENTS': (
        ('PSGSFD00', 0x8CEB0B80, 0x8CEB255E), ('PSGSFD01', 0x8CEB2560, 0x8CEB2B82),
        ('PSGSFD02', 0x8CEB2B84, 0x8CEB8B84), ('PSGSFD03', 0x8CEB8B84, 0x8CEB8B84),
    ),
    'B_ROBO_EXTENTS': (('D', 0x0C908EF8, 0x0C930268), ('R', 0x0C930268, 0x0C930268), ('B', 0x0C930268, 0x0C931760)),
    'B_E101_R_EXTENTS': (('D', 0x0C907778, 0x0C92E208), ('B', 0x0C92E208, 0x0C92F840), ('R', 0x0C92F840, 0x0C92F840)),
    'ADVERTISE_EXTENTS': (('B', 0x8C9610BC, 0x8C9E4C1C), ('DEND', 0x8C9E4C1C, 0x8C9E4C30)),
    # EV0054 and EV0111 are distinct images in US/EU.
    'EVENT_ALIASES': {'EV0177': 'EV0176', 'EV017B': 'EV017A'},
    'SECTION_ALIGNMENTS': _US_SECTION_ALIGNMENTS,
    # SHC 5.1 R03 starts data on 4 bytes and zero-pads code section tails to 32.
    'GEN_START': 4,
    'ZERO_TAILS': True,
    'PROGRAMS': 248,
    'DISC_DIR': 'SONICADV',
}

_EU = {
    **_US,
    **_first(
        c=0x8C1110D4, psg=0x8C5FBA60, csg=0x8C66C200,
        game=(0x8C010180, 0x8C10B8E0), file_end=0x8C67C5C0, end=0x8C8EBF80,
        d=0x8C160540, csg32=0x8C673340, dsg32=0x8C67C540,
        b_end=0x8C7AC808, b32_start=0x8C7AC820, b32_end=0x8C88E860,
        bsg_end=0x8C8E9E2C, bsg32_start=0x8C8E9E40,
        tails=_US['FIRST_TAILS'],
    ),
    'ADVERTISE_EXTENTS': (('B', 0x8C960AD8, 0x8C9E4634), ('DEND', 0x8C9E4634, 0x8C9E4648)),
    'SECTION_ALIGNMENTS': {**_US_SECTION_ALIGNMENTS, ('sdk/shinobi/strt2.c', 'D'): 16},
    'DISC_DIR': 'SONICAD',
}

LAYOUTS = {'jp': _JP, 'us': _US, 'eu': _EU}


def layout(region=None):
    """Return the image layout constants for region (or the active build's).

    Walks region's parent chain in config/regions.txt and fails if neither
    region nor any of its parents has a layout entry in LAYOUTS.
    """
    names = chain(region)
    for name in names:
        if name in LAYOUTS:
            return LAYOUTS[name]
    fail(f'{names[0]}: no image layout in tools/images.py (chain: {", ".join(names)})')


def extents_of(spec):
    """Return the {image: extents} mapping for a region layout dict."""
    return {
        FIRST: spec['FIRST_EXTENTS'],
        LOADER: LOADER_EXTENTS,
        MOVIE: spec['MOVIE_EXTENTS'],
        B_ROBO: spec['B_ROBO_EXTENTS'],
        B_E101_R: spec['B_E101_R_EXTENTS'],
        ADVERTISE: spec['ADVERTISE_EXTENTS'],
    }


# Bind the active region's layout constants as module-level names.
_ACTIVE_REGION = chosen()
_ACTIVE = layout(_ACTIVE_REGION)
globals().update(_ACTIVE)
EXTENTS = extents_of(_ACTIVE)
# Original disc paths that differ from <DISC_DIR>/<IMAGE>.PRS.
FILES = {FIRST: '1ST_READ.BIN', LOADER: 'LOADER.BIN', MOVIE: f'{DISC_DIR}/MOVIE.BIN'}


def special_files(region=None):
    """Return {image: orig_relative_path} overrides for region (or active)."""
    target = chosen() if region is None else region
    if target == _ACTIVE_REGION:
        return FILES
    disc_dir = layout(target)['DISC_DIR']
    return {FIRST: '1ST_READ.BIN', LOADER: 'LOADER.BIN', MOVIE: f'{disc_dir}/MOVIE.BIN'}


def homes(region=None):
    """Return config/ directories searched for region, most specific first."""
    return [SHARED / name for name in chain(region)]


def home(image, region=None):
    """Return the config/ directory holding image's tables for region."""
    dirs = homes(region)
    for directory in dirs:
        candidate = directory / image
        if candidate.is_dir():
            return candidate
    return dirs[0] / image


def images(region=None):
    """Return every image name described for region (or active), sorted."""
    dirs = homes(region)
    if not dirs[0].is_dir():
        fail(f"{dirs[0]}/: not found; run tools from the repository's root")
    return sorted({
        path.name
        for directory in dirs if directory.is_dir()
        for path in directory.iterdir() if path.is_dir()
    })


def motions(region=None):
    """Return motion file image names (images with sections and no P code), sorted."""
    found = []
    for name in images(region):
        splits = home(name, region) / 'splits.txt'
        if not splits.is_file():
            continue
        rowed = [row for _, row in rows(splits)]
        sections = [row[0] for row in rowed if SECTION.fullmatch(row[0])]
        placed = [row[1] for row in rowed if not SECTION.fullmatch(row[0]) and len(row) > 1]
        if sections and not any(section.startswith('P') for section in sections + placed):
            found.append(name)
    return found


def elsewhere(region=None):
    """Return source paths placed only by regions other than region."""
    own = {
        home(path.parent.name, region) / 'splits.txt'
        for directory in homes(region)
        for path in directory.glob('*/splits.txt')
    }

    def placed(tables):
        return {
            row[0] for table in tables if table.is_file()
            for _, row in rows(table)
            if len(row) >= 4 and '/' in row[0]
        }

    return placed(set(SHARED.glob('*/*/splits.txt')) - own) - placed(own)


def binaries(region=None):
    """Return binary image names (every image except motion files), sorted."""
    return sorted(set(images(region)) - set(motions(region)))


def files(region=None):
    """Return {image: orig_relative_path} for every image of region (or active)."""
    spec = layout(region)
    disc_dir = spec['DISC_DIR']
    special = special_files(region)
    return {name: special.get(name, f'{disc_dir}/{name.upper()}.PRS') for name in images(region)}


def make_meta(region=None):
    """Return tagged tokens for Makefile's DISC_DIR, DISC, ALIASES and MOTIONS in one pass."""
    spec = layout(region)
    disc_dir = spec['DISC_DIR']
    special = special_files(region)
    all_images = images(region)
    motion_set = set(motions(region))
    paths = {name: special.get(name, f'{disc_dir}/{name.upper()}.PRS') for name in all_images}
    return [
        f'dir:{disc_dir}',
        *(f'disc:{paths[name]}' for name in all_images if name not in motion_set),
        *(f'alias:{disc_dir}/{alias}.PRS' for alias in spec['EVENT_ALIASES']),
        *(f'motion:{paths[name]}' for name in sorted(motion_set)),
    ]
