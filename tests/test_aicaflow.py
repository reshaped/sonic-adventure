"""Run the port against a controllable clock and backend with the real driver headers."""
import os
import shlex
import subprocess
import sys
import tempfile
import unittest
from pathlib import Path

from support import REGION_CPP, ROOT


@unittest.skipUnless(os.environ.get('AICAFLOW'), 'set AICAFLOW to test the port')
class Audio(unittest.TestCase):
    def fixture(self, name, region='REGION_JAPAN'):
        driver = Path(os.environ['AICAFLOW']).resolve() / 'driver'
        includes = ['-I' + str(driver / sub) for sub in ('host/shim', 'sh4/include', 'include', 'format/include', '.')]
        with tempfile.TemporaryDirectory() as temp:
            binary = Path(temp) / name
            cc = shlex.split(os.environ.get('CC', 'cc'))
            subprocess.run([*cc, '-O2', '-std=gnu17', '-DNONMATCHING', '-DAICAFLOW_REPORT', *REGION_CPP,
                            '-UREGION', '-DREGION=' + region, '-I.', '-Iengine/tests/host', *includes,
                            '-idirafter', 'sdk/include', '-ffunction-sections', '-fdata-sections',
                            '-Wl,-dead_strip' if sys.platform == 'darwin' else '-Wl,--gc-sections',
                            f'tests/aicaflow/{name}.c', '-o', binary], cwd=ROOT, check=True)
            subprocess.run([binary], check=True, timeout=10)

    def test_streams(self):
        for region in ('REGION_JAPAN', 'REGION_US', 'REGION_EUROPE'):
            self.fixture('stream', region)

    def test_driver(self):
        self.fixture('driver')

    def test_effects(self):
        self.fixture('effects')


class Timer(unittest.TestCase):
    def test_rate_decrease_and_increase_rescale_remainder_monotonically(self):
        source = (ROOT / 'engine/dc/aicaflow/aicaflow_shinobi.c').read_text()
        state = source[source.index('static Uint32 timer_last;'):source.index('int afx_shinobi_init(void)')]
        gettime = source[source.index('uint64_t afx_host_timer_ms_gettime64(void)'):
                         source.index('void afx_host_thd_sleep(')]
        harness = (
            '#include <assert.h>\n'
            '#include <stdint.h>\n'
            'typedef uint32_t Uint32;\n'
            'typedef int32_t Sint32;\n'
            'typedef uint32_t KMDWORD;\n'
            '#define IMASK_ALL 15\n'
            'static int get_imask(void) { return 0; }\n'
            'static void set_imask(int m) { (void)m; }\n'
            'static Uint32 fake_now;\n'
            'volatile KMDWORD owner_counts_per_4ms = 3750U;\n'
            'static Uint32 syTmrGetCount(void) { return fake_now; }\n'
            'static Uint32 syTmrDiffCount(Uint32 a, Uint32 b) { return b - a; }\n'
            + state + gettime +
            'int main(void)\n'
            '{\n'
            '    /* start at 240 MHz (k = 3750) with 10 blocks + 3500 remainder = 43 ms */\n'
            '    timer_k = 3750U;\n'
            '    fake_now = 10U * 3750U + 3500U;\n'
            '    assert(afx_host_timer_ms_gettime64() == 43ULL);\n'
            '    assert(timer_rest == 3500U);\n'
            '    /* drop k to 3125 with zero new counts: rescaled remainder stays 3 ms, no +1 ms jump */\n'
            '    owner_counts_per_4ms = 3125U;\n'
            '    assert(afx_host_timer_ms_gettime64() == 43ULL);\n'
            '    assert(timer_blocks == 10ULL && timer_rest == 2916U);\n'
            '    /* advance 209 counts at k = 3125 to cross 44 ms cleanly */\n'
            '    fake_now += 209U;\n'
            '    assert(afx_host_timer_ms_gettime64() == 44ULL);\n'
            '    /* accumulate 2344 remainder (3 ms) at k = 3125 (= 47 ms), then step up to k = 3750 */\n'
            '    fake_now += 2344U;\n'
            '    assert(afx_host_timer_ms_gettime64() == 47ULL);\n'
            '    owner_counts_per_4ms = 3750U;\n'
            '    assert(afx_host_timer_ms_gettime64() == 47ULL);\n'
            '    /* remaining 938 counts at 3750 reach 48 ms without backward or premature step */\n'
            '    fake_now += 937U;\n'
            '    assert(afx_host_timer_ms_gettime64() == 47ULL);\n'
            '    fake_now += 1U;\n'
            '    assert(afx_host_timer_ms_gettime64() == 48ULL);\n'
            '    return 0;\n'
            '}\n'
        )
        with tempfile.TemporaryDirectory() as temp:
            src = Path(temp) / 'timer_rescale.c'
            binary = Path(temp) / 'timer_rescale'
            src.write_text(harness)
            cc = shlex.split(os.environ.get('CC', 'cc'))
            subprocess.run([*cc, '-O2', '-std=gnu17', '-UNDEBUG', str(src), '-o', str(binary)],
                           cwd=ROOT, check=True)
            subprocess.run([str(binary)], check=True, timeout=10)
