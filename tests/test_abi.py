"""Host-compiler ABI checks for shared SDK, overlay and gameplay headers."""

import os
import re
import shlex
import subprocess
import sys
import tempfile
import unittest
from pathlib import Path

import regions
from support import ROOT, cwd

CC = shlex.split(os.environ.get('CC', 'cc'))
IS_CLANG = 'clang' in subprocess.run([*CC, '--version'], text=True, stdout=subprocess.PIPE,
                                     stderr=subprocess.STDOUT).stdout.lower()


def region_defines(region):
    with cwd(ROOT):
        old = os.environ.get('REGION')
        os.environ['REGION'] = region
        try:
            return [f'-D{macro}={value}' for macro, value in regions.defines()]
        finally:
            if old is None:
                os.environ.pop('REGION', None)
            else:
                os.environ['REGION'] = old


def check_c(source, region, extra_flags=(), includes=()):
    """Run CC -fsyntax-only on a C source string or file path for region."""
    std = '-std=gnu89' if isinstance(source, Path) else '-std=gnu11'
    flags = [
        *CC, '-fsyntax-only', std, '-Wall', '-Wextra',
        '-Wno-unused-parameter', '-Wno-unused-function', '-Wno-unused-variable',
        '-Wno-unknown-pragmas', '-Wno-missing-field-initializers',
        *region_defines(region),
        *(f'-I{ROOT / path}' for path in ('sdk/include', 'src', 'modules', 'sdk')),
        *(f'-I{inc}' for inc in includes),
        *extra_flags,
    ]
    if isinstance(source, Path):
        cmd = [*flags, str(source)]
        inp = None
    else:
        cmd = [*flags, '-x', 'c', '-']
        inp = source
    result = subprocess.run(cmd, input=inp, text=True, stdout=subprocess.PIPE, stderr=subprocess.STDOUT)
    return result.returncode, result.stdout


class SharedBoundaries(unittest.TestCase):
    def test_sofdec_init_create_and_work_size_abi_match_caller_and_providers(self):
        # JP: 16-byte init record, 36-byte create record (under 32-bit Sint32)
        jp_probe = r"""
#include <sofdec.h>
_Static_assert(sizeof(Sint32) == 4, "32-bit Sint32");
_Static_assert(sizeof(MWS_PLY_INIT_SFD) == 16, "JP MWS_PLY_INIT_SFD is 16 bytes");
_Static_assert(__builtin_offsetof(MWS_PLY_INIT_SFD, ftype) == 0, "ftype");
_Static_assert(__builtin_offsetof(MWS_PLY_INIT_SFD, disp_latency) == 12, "disp_latency");
_Static_assert(__builtin_offsetof(MWS_PLY_CPRM_SFD, opt) == 0, "opt");
_Static_assert(__builtin_offsetof(MWS_PLY_CPRM_SFD, ftype) == 4, "ftype");
_Static_assert(__builtin_offsetof(MWS_PLY_CPRM_SFD, dtype) == 8, "dtype");
"""
        status, out = check_c(jp_probe, 'jp', extra_flags=('-Dlong=int',))
        self.assertEqual(status, 0, out)

        # US & EU: 32-byte Sofdec 1.12 init record with reserved tail, create record,
        # and distinct 5-scalar mwPlyCalcWorkSofdec vs 1-pointer mwPlyCalcWorkCprmSfd
        later_probe = r"""
#include <sofdec.h>
_Static_assert(sizeof(Sint32) == 4, "32-bit Sint32");
_Static_assert(sizeof(MWS_PLY_INIT_SFD) == 32, "US/EU MWS_PLY_INIT_SFD is 32 bytes");
_Static_assert(__builtin_offsetof(MWS_PLY_INIT_SFD, mode) == 0, "mode");
_Static_assert(__builtin_offsetof(MWS_PLY_INIT_SFD, frame) == 4, "frame");
_Static_assert(__builtin_offsetof(MWS_PLY_INIT_SFD, count) == 8, "count");
_Static_assert(__builtin_offsetof(MWS_PLY_INIT_SFD, latency) == 12, "latency");
_Static_assert(__builtin_offsetof(MWS_PLY_INIT_SFD, rsv) == 16, "rsv");
_Static_assert(__builtin_offsetof(MWS_PLY_CPRM_SFD, ftype) == 0, "ftype");
_Static_assert(__builtin_offsetof(MWS_PLY_CPRM_SFD, max_bps) == 4, "max_bps");
_Static_assert(__builtin_offsetof(MWS_PLY_CPRM_SFD, max_width) == 8, "max_width");
_Static_assert(__builtin_offsetof(MWS_PLY_CPRM_SFD, max_height) == 12, "max_height");
_Static_assert(__builtin_offsetof(MWS_PLY_CPRM_SFD, nfrm_pool_wk) == 16, "nfrm_pool_wk");
Sint32 (*calc_scalars)(Sint32, Sint32, Sint32, Sint32, Sint32) = mwPlyCalcWorkSofdec;
Sint32 (*calc_cprm)(MWS_PLY_CPRM_SFD *) = mwPlyCalcWorkCprmSfd;
"""
        with tempfile.TemporaryDirectory() as tmp:
            mwsfd_text = (ROOT / 'modules/movie/sdk/mwsfd.c').read_text()
            for rel_inc in re.findall(r'#include\s+"([^"]+\.inc)"', mwsfd_text):
                inc = Path(tmp) / rel_inc
                inc.parent.mkdir(parents=True, exist_ok=True)
                inc.write_text('0\n')
            sub_inc = Path(tmp) / 'movie/sdk/mwsfdsub/text.inc'
            sub_inc.parent.mkdir(parents=True, exist_ok=True)
            subprocess.run([sys.executable, '-B', str(ROOT / 'tools/data.py'), '--texts',
                            'modules/movie/sdk/mwsfdsub.c', str(sub_inc)],
                           cwd=ROOT, check=True)
            for region in ('us', 'eu'):
                with self.subTest(region=region):
                    status, out = check_c(later_probe, region, extra_flags=('-Dlong=int',))
                    self.assertEqual(status, 0, out)
                    # Compile both caller and providers against the same <sofdec.h>
                    for rel in ('modules/movie/movie.c', 'modules/movie/sdk/mwsfd.c', 'modules/movie/sdk/mwsfdsub.c'):
                        status, out = check_c(ROOT / rel, region,
                                              extra_flags=('-include', str(ROOT / 'engine/native/intrinsics.h'),
                                                           '-Wno-pointer-to-int-cast', '-Wno-int-to-pointer-cast'),
                                              includes=(tmp,))
                        self.assertEqual(status, 0, f'{region} {rel}:\n{out}')
                    # Regional movie symbol tables must bind 0x8ced02ba to mwPlyCalcWorkSofdec
                    symbols = (ROOT / f'config/{region}/movie/symbols.txt').read_text()
                    self.assertRegex(symbols, r'(?m)^0x8ced02ba\s+mwPlyCalcWorkSofdec\b')
                    self.assertNotRegex(symbols, r'(?m)^0x8ced02ba\s+mwPlyCalcWorkCprmSfd\b')

    def test_alertwnd_and_sycblcheck_share_owning_headers_between_caller_and_provider(self):
        probe = r"""
#include <stddef.h>
#include <shinobi.h>
#include "alertwnd/alertwnd.h"
_Static_assert(ALERTWND_CARD_NOTICE == 0, "card notice index");
_Static_assert(ALERTWND_PAL_CHOICE == 1, "pal choice index");
_Static_assert(ALERTWND_SCREEN_COUNT == 2, "screen count");
_Static_assert(sizeof(struct alertwnd_screen) == 3 * sizeof(int (*)(void)), "3 function pointers");
_Static_assert(offsetof(struct alertwnd_screen, start) == 0, "start");
_Static_assert(offsetof(struct alertwnd_screen, end) == sizeof(int (*)(void)), "end");
_Static_assert(offsetof(struct alertwnd_screen, step) == 2 * sizeof(int (*)(void)), "step");
_Static_assert(SYE_CBL_NTSC == 0 && SYE_CBL_VGA == 1 && SYE_CBL_PAL == 2, "SYE_CBL");
SYE_CBL (*check_fn)(void) = syCblCheck;
SYE_CBL_BROADCAST (*broadcast_fn)(void) = syCblCheckBroadcast;
"""
        with tempfile.TemporaryDirectory() as tmp:
            inc = Path(tmp) / 'alertwnd/card_notice/text.inc'
            inc.parent.mkdir(parents=True)
            subprocess.run([sys.executable, '-B', str(ROOT / 'tools/data.py'), '--texts',
                            'modules/alertwnd/card_notice.c', str(inc)],
                           cwd=ROOT, check=True)
            for region in ('us', 'eu'):
                sdcs_inc = Path(tmp) / 'sofdec/mw_sdcs/text.inc'
                sdcs_inc.parent.mkdir(parents=True, exist_ok=True)
                subprocess.run([sys.executable, '-B', str(ROOT / 'tools/data.py'), '--texts',
                                'sdk/sofdec/mw_sdcs.c', str(sdcs_inc)],
                               cwd=ROOT, env={**os.environ, 'REGION': region}, check=True)
                with self.subTest(region=region):
                    status, out = check_c(probe, region)
                    self.assertEqual(status, 0, out)
                    main_flags = ('-Wno-pointer-to-int-cast', '-Wno-int-to-pointer-cast',
                                  *(['-Wno-error=return-mismatch'] if IS_CLANG else []))
                    for rel in ('src/main.c', 'modules/alertwnd/card_notice.c', 'sdk/shinobi/sg_syBrd.c',
                                'sdk/shinobi/sd_pstm_reset_prm_mw.c', 'sdk/shinobi/sd_pstm_set_base_vol_mw.c',
                                'sdk/shinobi/sd_pstm_set_vol_mw.c', 'sdk/shinobi/sd_pstm_set_drct_lev_mw.c',
                                'sdk/shinobi/sd_pstm_set_fx_ch_mw.c', 'sdk/shinobi/sd_pstm_set_fx_lev_mw.c',
                                'sdk/shinobi/sd_pstm_set_pitch_mw.c', 'sdk/sofdec/mw_sdcs.c'):
                        status, out = check_c(ROOT / rel, region,
                                              extra_flags=('-include', str(ROOT / 'engine/native/intrinsics.h'),
                                                           *main_flags),
                                              includes=(tmp,))
                        self.assertEqual(status, 0, f'{region} {rel}:\n{out}')

    def test_display_mode_and_big_swim_have_single_owning_declarations(self):
        probe = r"""
#include "main.h"
#include "player/big.h"
_Static_assert(DISPLAY_MODE_NTSC == 0, "NTSC");
_Static_assert(DISPLAY_MODE_PAL50 == 1, "PAL50");
_Static_assert(DISPLAY_MODE_VGA == 2, "VGA");
_Static_assert(sizeof(display_mode) == 4, "32-bit int storage");
_Static_assert(BIG_REEL == 35, "BIG_REEL");
_Static_assert(BIG_SWIM == 48, "BIG_SWIM");
"""
        for region, addr in (('us', '0x8c754c04'), ('eu', '0x8c754b44')):
            with self.subTest(region=region):
                status, out = check_c(probe, region)
                self.assertEqual(status, 0, out)
                symbols = (ROOT / f'config/{region}/1st_read/symbols.txt').read_text()
                self.assertRegex(symbols, rf'(?m)^{addr}\s+display_mode\b')
                self.assertNotIn('dat_8c754c04', symbols)


if __name__ == '__main__':
    unittest.main()
