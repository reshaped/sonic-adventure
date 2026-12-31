"""Exercise the movie's archive and cast handling with a partial PVM load."""
import os
import shlex
import subprocess
import unittest

from support import REGION_CPP, ROOT, tree


MOVIE_FADE_SKIP_HARNESS = r"""
#include <assert.h>
#include <string.h>

#define main game_main
#include "modules/movie/movie.c"
#undef main

int cable_mode;
int display_mode;
int movie_display_mode;
int movie_display_frame;
int movie_display_count;
int movie_game_display_mode;
int cast_fade;
volatile Sint32 adxpd_internal_error;
PDS_PERIPHERAL *per_info[4];
static PDS_PERIPHERAL pad0;

static int press_at_frame;
static int bright_history[512];
static int bright_count;
static int last_bright;
static int stopped;
static int destroyed;

#if REGION <= REGION_JAPAN
OVS_LIB_OBJ mwg_gsc_libhdl;
OVS_LIB_OBJ mwg_sj_rbf_libhdl;
OVE_ERR ovLibEntryTbl(OVLIB lib)
{
    (void)lib;
    return OVE_ERR_OK;
}
#endif

void njSetVSyncFunction(void (*fn)(void)) { (void)fn; }
void njWaitVSync(void) {}
void njReleaseTextureAll(void) {}
void njExitPrint(void) {}
void njInitPrint(Uint32 *texture, Uint32 size, Uint32 attr)
{
    (void)texture;
    (void)size;
    (void)attr;
}
void njPrintSize(Uint16 size) { (void)size; }
void njInitVertexBuffer(Sint32 op, Sint32 om, Sint32 tp, Sint32 tm, Sint32 pt)
{
    (void)op;
    (void)om;
    (void)tp;
    (void)tm;
    (void)pt;
}
void text_style_init(Uint32 *texture, Uint32 size, Uint32 attr)
{
    (void)texture;
    (void)size;
    (void)attr;
}
void njChangeSystem(Int mode, Int frame, Int count)
{
    (void)mode;
    (void)frame;
    (void)count;
}
void movie_restore_display(int restore) { (void)restore; }
SDE_ERR sdMemBlkSetTransferMode(SDE_MEMBLK_TRANSFER_MODE mode)
{
    (void)mode;
    return 0;
}
void pad_enable(void) {}
void pad_scan(void)
{
    pad0.press = (movie_frame + 1 == press_at_frame) ? PDD_DGT_ST : 0;
}
Bool pad_quit_pressed(int port)
{
    (void)port;
    return FALSE;
}
void sbExitSystem(void) {}
void syBtExit(void) {}
void cast_load(void) {}
void cast_draw(int frame) { (void)frame; }
void cast_free(void) {}

static void stub_destroy(MWPLY ply)
{
    (void)ply;
    destroyed++;
}
static void stub_start_fname(MWPLY ply, Sint8 *fname)
{
    (void)ply;
    (void)fname;
}
static void stub_stop(MWPLY ply)
{
    (void)ply;
    stopped++;
}
static MWE_PLY_STAT stub_get_stat(MWPLY ply)
{
    (void)ply;
    assert(movie_frame < 460 && "stalled in FADE_DONE instead of skipping");
    return MWE_PLY_STAT_PLAYING;
}
static void stub_get_time(MWPLY ply, Sint32 *ncount, Sint32 *tscale)
{
    (void)ply;
    *ncount = (movie_frame + 1) * 2;
    *tscale = 60;
}
static void stub_set_out_vol(MWPLY ply, Sint32 vol)
{
    (void)ply;
    (void)vol;
}

static MWD_IF stub_vtbl = {
    .Destroy = stub_destroy,
    .StartFname = stub_start_fname,
    .Stop = stub_stop,
    .GetStat = stub_get_stat,
    .GetTime = stub_get_time,
    .SetOutVol = stub_set_out_vol,
};
static MW_PLY_OBJ stub_player = {&stub_vtbl};

void mwPlyInitSofdec(MWS_PLY_INIT_SFD *init) { (void)init; }
void mwPlyFinishSofdec(void) {}
Sint32 mwPlyCalcWorkSofdec(Sint32 ftype, Sint32 max_bps, Sint32 max_sx,
                           Sint32 max_sy, Sint32 nfb)
{
    (void)ftype;
    (void)max_bps;
    (void)max_sx;
    (void)max_sy;
    (void)nfb;
    return 64;
}
MWPLY mwPlyCreateSofdec(MWS_PLY_CPRM_SFD *cprm)
{
    (void)cprm;
    return &stub_player;
}
void mwPlySetFastHalfpel(MWPLY ply, Sint32 sw)
{
    (void)ply;
    (void)sw;
}
void mwPlySetDispPos(MWPLY ply, Float lx, Float ly)
{
    (void)ply;
    (void)lx;
    (void)ly;
}
void mwPlySetDispSize(MWPLY ply, Float sx, Float sy)
{
    (void)ply;
    (void)sx;
    (void)sy;
}
void mwPlyStartFrame(void) {}
void mwPlySetBright(MWPLY ply, Sint32 bright)
{
    (void)ply;
    last_bright = bright;
    if (bright_count < 512) {
        bright_history[bright_count++] = bright;
    }
}
void mwPlyExecServer(void) {}

int main(void)
{
    per_info[0] = &pad0;

    /* List 2 plays SA2_600.SFD (fade_frame = 378, FADE_OUT_FRAMES = 30).
     * Press Start ONCE at frame 388 (mid-FADE_OUT), with no second press and
     * PLAYEND never reached: brightness must descend monotonically to 0 and
     * exit at frame 408 without stalling in FADE_DONE. */
    press_at_frame = 388;
    bright_count = 0;
    stopped = destroyed = 0;
    assert(movie_main(2) == 0);
    assert(stopped == 1 && destroyed == 1);
    assert(movie_frame == 378 + FADE_OUT_FRAMES);
    assert(last_bright == 0);
    for (int i = 380; i < bright_count; i++) {
        assert(bright_history[i] <= bright_history[i - 1]);
    }

    /* List 7 (LIST_CAST, fade_frame = 300): single Start press at frame 310
     * during cast FADE_OUT exits once cast_fade reaches CAST_SOLID. */
    press_at_frame = 310;
    stopped = destroyed = 0;
    assert(movie_main(LIST_CAST) == 0);
    assert(stopped == 1 && destroyed == 1);
    assert(cast_fade == CAST_SOLID);
    assert(movie_frame == 300 + FADE_OUT_FRAMES);
    return 0;
}
"""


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

    def test_single_start_during_fade_out_skips_when_dark(self):
        cc = shlex.split(os.environ.get('CC', 'cc'))
        with tree({'fade_skip.c': MOVIE_FADE_SKIP_HARNESS}) as root:
            for region in ('REGION_JAPAN', 'REGION_EUROPE', 'REGION_US'):
                with self.subTest(region=region):
                    binary = root / f'fade_skip_{region}'
                    build = subprocess.run(
                        [*cc, '-std=gnu17', '-O2', '-DNONMATCHING', *REGION_CPP,
                         '-UREGION', f'-DREGION={region}', '-UNDEBUG',
                         '-I.', '-Isrc', '-Imodules', '-idirafter', 'sdk/include',
                         str(root / 'fade_skip.c'), '-o', str(binary)],
                        cwd=ROOT, stdout=subprocess.PIPE, stderr=subprocess.STDOUT, text=True)
                    self.assertEqual(build.returncode, 0, build.stdout[-2000:])
                    subprocess.run([str(binary)], check=True, timeout=10)
