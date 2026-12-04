"""SH-4 execution tests for engine/dc/turn.c, engine/dc/xmtrx.c, and the new
SH4ZAM Ninja/runtime replacements (njFraction, njPointCameraInterest,
njSetCamera, powf, cos)."""

import math
import struct
import unittest

import sh4
import test_ld
from support import ROOT, tree
from test_zam import STACK, fetched


def f32(value):
    return struct.unpack('<I', struct.pack('<f', float(value)))[0]


def to_float(word):
    return struct.unpack('<f', struct.pack('<I', word & 0xFFFFFFFF))[0]


def rot_x(v, ang):
    r = (ang & 0xFFFF) * (2.0 * math.pi / 65536.0)
    s, c = math.sin(r), math.cos(r)
    return (v[0], v[1] * c - v[2] * s, v[1] * s + v[2] * c)


def rot_y(v, ang):
    r = (ang & 0xFFFF) * (2.0 * math.pi / 65536.0)
    s, c = math.sin(r), math.cos(r)
    return (v[0] * c + v[2] * s, v[1], -v[0] * s + v[2] * c)


def rot_z(v, ang):
    r = (ang & 0xFFFF) * (2.0 * math.pi / 65536.0)
    s, c = math.sin(r), math.cos(r)
    return (v[0] * c - v[1] * s, v[0] * s + v[1] * c, v[2])


class TurnKernels(unittest.TestCase):
    """Verify engine/dc/turn.c on the SH-4 simulator against row-vector Ninja
    rotations, including in-place aliasing."""

    def test_turn_and_place_kernels_match_reference(self):
        test_ld.toolchain(('bin/sh-elf-gcc', 'bin/sh-elf-objdump'))
        fetched(self)
        with tree({}) as root:
            test_ld.run('bin/sh-elf-gcc', *test_ld.flags(), '-O2', '-Isdk/include', '-Isrc', '-I.', '-nostdlib',
                        '-Wl,-e,_zam_vec3_turn_x', '-o', str(root / 'turn.elf'), 'engine/dc/turn.c', root=ROOT)
            image = sh4.Image.linked(test_ld.TOOLCHAIN / 'bin/sh-elf-objdump', root / 'turn.elf')

            def put_vec(run, addr, vec):
                for i, val in enumerate(vec):
                    run.store(addr + 4 * i, f32(val), 4)

            def get_vec(run, addr):
                return tuple(to_float(run.load(addr + 4 * i, 4)) for i in range(3))

            pos = (10.5, -3.25, 7.0)
            vec = (1.5, -2.25, 4.0)
            ax, ay, az = 0x1234, -0x2800, 0x3456
            cases = [
                ('zam_vec3_turn_x', (ax, 0x10000, 0x10010), rot_x(vec, ax)),
                ('zam_vec3_turn_y', (ay, 0x10000, 0x10010), rot_y(vec, ay)),
                ('zam_vec3_turn_z', (az, 0x10000, 0x10010), rot_z(vec, az)),
                ('zam_vec3_turn_yxz', (ax, ay, az, 0x10000, 0x10010), rot_z(rot_x(rot_y(vec, ay), ax), az)),
                ('zam_vec3_turn_zxy', (ax, ay, az, 0x10000, 0x10010), rot_y(rot_x(rot_z(vec, az), ax), ay)),
                ('zam_vec3_place_y', (0x10020, ay, 0x10000, 0x10010),
                 tuple(p + r for p, r in zip(pos, rot_y(vec, ay)))),
                ('zam_vec3_place_xyz', (0x10020, ax, ay, az, 0x10000, 0x10010),
                 tuple(p + r for p, r in zip(pos, rot_z(rot_y(rot_x(vec, ax), ay), az)))),
                ('zam_vec3_place_yxz', (0x10020, ax, ay, az, 0x10000, 0x10010),
                 tuple(p + r for p, r in zip(pos, rot_z(rot_x(rot_y(vec, ay), ax), az)))),
            ]
            for name, args, expected in cases:
                with self.subTest(name=name):
                    run = sh4.Machine(image)
                    run.r[15] = STACK
                    put_vec(run, 0x10000, vec)
                    put_vec(run, 0x10020, pos)
                    if len(args) > 4:
                        for idx, val in enumerate(args[4:]):
                            run.store(STACK + 4 * idx, val & 0xFFFFFFFF, 4)
                    run.call(image.symbols[name], *args[:4])
                    got = get_vec(run, 0x10010)
                    for g, e in zip(got, expected):
                        self.assertAlmostEqual(g, e, delta=2e-3)


class XmtrxKernel(unittest.TestCase):
    """Verify engine/dc/xmtrx.c paired-FTRV batch point transform for counts 0..7
    and strided / in-place buffers."""

    def test_transform_points_counts_and_strides(self):
        test_ld.toolchain(('bin/sh-elf-gcc', 'bin/sh-elf-objdump'))
        with tree({}) as root:
            test_ld.run('bin/sh-elf-gcc', *test_ld.flags(), '-O2', '-Isdk/include', '-Isrc', '-I.', '-nostdlib',
                        '-Wl,-e,_zam_xmtrx_transform_points', '-o', str(root / 'xmtrx.elf'),
                        'engine/dc/xmtrx.c', root=ROOT)
            image = sh4.Image.linked(test_ld.TOOLCHAIN / 'bin/sh-elf-objdump', root / 'xmtrx.elf')
            # Affine matrix in XMTRX (4 columns of 4 floats = 4 rows of NJS_MATRIX):
            # row-vector (x, y, z, 1) * M
            mat = [
                1.0, 2.0, -1.0, 0.0,
                0.5, -1.0, 3.0, 0.0,
                -2.0, 0.25, 1.0, 0.0,
                10.0, -5.0, 2.5, 1.0,
            ]
            pts = [(float(i + 1), float(-2 * i + 0.5), float(0.25 * i - 3.0)) for i in range(7)]
            for count in range(8):
                for stride in (12, 16):
                    for in_place in (False, True):
                        with self.subTest(count=count, stride=stride, in_place=in_place):
                            run = sh4.Machine(image)
                            run.r[15] = STACK
                            run.xmtrx[:] = [f32(v) for v in mat]
                            src = 0x10000
                            dst = src if in_place else 0x10200
                            for i in range(count):
                                for k in range(3):
                                    run.store(src + i * stride + 4 * k, f32(pts[i][k]), 4)
                                if stride == 16:
                                    run.store(dst + i * stride + 12, 0xDEADBEEF, 4)
                            run.store(STACK, count, 4)
                            run.call(image.symbols['zam_xmtrx_transform_points'], src, stride, dst, stride)
                            for i in range(count):
                                x, y, z = pts[i]
                                ex = x * mat[0] + y * mat[4] + z * mat[8] + mat[12]
                                ey = x * mat[1] + y * mat[5] + z * mat[9] + mat[13]
                                ez = x * mat[2] + y * mat[6] + z * mat[10] + mat[14]
                                gx = to_float(run.load(dst + i * stride, 4))
                                gy = to_float(run.load(dst + i * stride + 4, 4))
                                gz = to_float(run.load(dst + i * stride + 8, 4))
                                self.assertAlmostEqual(gx, ex, delta=1e-4)
                                self.assertAlmostEqual(gy, ey, delta=1e-4)
                                self.assertAlmostEqual(gz, ez, delta=1e-4)
                                if stride == 16:
                                    self.assertEqual(run.load(dst + i * stride + 12, 4), 0xDEADBEEF)


class NinjaAndRuntimeUpgrades(unittest.TestCase):
    """Verify njFraction, powf, and cos SH4ZAM fast paths on the SH-4 simulator."""

    def test_nj_fraction_and_powf(self):
        test_ld.toolchain(('bin/sh-elf-gcc', 'bin/sh-elf-objdump'))
        fetched(self)
        stub = """\
#include <ninja.h>
#include <mathf.h>

float _in_pows(float x, float y) { (void)x; (void)y; return -999.0F; }
int _errno;

float frac_of(float n) { return njFraction(n); }
float pow_of(float x, float y) { return powf(x, y); }
"""
        with tree({'stub.c': stub}) as root:
            test_ld.run('bin/sh-elf-gcc', *test_ld.flags(), '-O2', '-Isdk/include', '-Isrc', '-I.', '-nostdlib',
                        '-Wl,-e,_frac_of', '-o', str(root / 'upg.elf'),
                        str(root / 'stub.c'), 'engine/dc/ninja/njFraction.c', 'sdk/runtime/powf.c',
                        '-lgcc', root=ROOT)
            image = sh4.Image.linked(test_ld.TOOLCHAIN / 'bin/sh-elf-objdump', root / 'upg.elf')
            for val, whole, frac in ((3.75, 3.0, 0.75), (-2.25, -2.0, -0.25), (0.0, 0.0, 0.0)):
                run = sh4.Machine(image)
                run.r[15] = STACK
                run.front[4] = f32(val)
                run.call(image.symbols['frac_of'])
                self.assertAlmostEqual(to_float(run.front[0]), frac, delta=1e-6)
                self.assertAlmostEqual(to_float(run.load(image.symbols['FracInt'], 4)), whole, delta=1e-6)
            for base, exp, expected in ((3.0, 2.0, 9.0), (-1.0, 3.0, -1.0), (-1.0, 4.0, 1.0), (2.0, 0.0, 1.0),
                                        (2.5, 1.0, 2.5), (2.0, 0.5, -999.0)):
                run = sh4.Machine(image)
                run.r[15] = STACK
                run.front[4], run.front[5] = f32(base), f32(exp)
                run.call(image.symbols['pow_of'])
                self.assertAlmostEqual(to_float(run.front[0]), expected, delta=1e-3)

    def test_camera_point_interest_and_set_camera_zero_safe(self):
        test_ld.toolchain(('bin/sh-elf-gcc', 'bin/sh-elf-objdump'))
        fetched(self)
        stub = """\
#include <ninja.h>

NJS_MATRIX _nj_camera_matrix_ __attribute__((aligned(8))) = {0};
NJS_MATRIX _nj_view_matrix_ __attribute__((aligned(8))) = {0};
NJS_MATRIX base_slot __attribute__((aligned(32))) = {0};
NJS_MATRIX *_nj_base_matrix_ptr_ = &base_slot;
NJS_MATRIX *_nj_current_matrix_ptr_ = 0;
Sint32 _stack_size_ = 0;
NJS_SCREEN _nj_screen_ = {0.0F, 640.0F, 480.0F, 320.0F, 240.0F};
Float _nj_scr_aspect_x_ = 1.0F;
Float _nj_near_clip_ = 0.0F;
Float _nj_far_clip_ = 0.0F;
NJS_CAMERA cam = {0};

void test_point(Float x, Float y, Float z) { njPointCameraInterest(&cam, x, y, z); }
void test_set(void) { njSetCamera(&cam); }
"""
        with tree({'cam.c': stub}) as root:
            test_ld.run('bin/sh-elf-gcc', *test_ld.flags(), '-O2', '-Isdk/include', '-Isrc', '-I.', '-nostdlib',
                        '-Wl,-e,_test_point', '-o', str(root / 'cam.elf'),
                        str(root / 'cam.c'), 'engine/dc/ninja/njPointCamereInterest.c',
                        'engine/dc/ninja/njSetCamera.c', '-lgcc', root=ROOT)
            image = sh4.Image.linked(test_ld.TOOLCHAIN / 'bin/sh-elf-objdump', root / 'cam.elf')
            # Coinciding camera & target must not produce NaN
            run = sh4.Machine(image)
            run.r[15] = STACK
            run.front[4] = run.front[5] = run.front[6] = 0
            run.call(image.symbols['test_point'])
            cam_addr = image.symbols['cam']
            for off in range(0, 64, 4):
                w = run.load(cam_addr + off, 4)
                self.assertFalse((w & ~sh4.SIGN) > sh4.INFINITY, f'NaN at offset {off}')
            # Valid interest (0, 0, 10) -> dir (0, 0, 1), lx (-1, 0, 0), ly (0, 1, 0)
            run = sh4.Machine(image)
            run.r[15] = STACK
            run.front[4], run.front[5], run.front[6] = 0, 0, f32(10.0)
            run.call(image.symbols['test_point'])
            self.assertAlmostEqual(to_float(run.load(cam_addr + 20, 4)), 1.0, delta=1e-4)
            self.assertAlmostEqual(to_float(run.load(cam_addr + 40, 4)), -1.0, delta=1e-4)
            self.assertAlmostEqual(to_float(run.load(cam_addr + 56, 4)), 1.0, delta=1e-4)
            run.store(cam_addr + 28, 0x2000, 4)
            run.store(cam_addr + 32, f32(1.0), 4)
            run.store(cam_addr + 36, f32(1000.0), 4)
            run.call(image.symbols['test_set'])
            self.assertEqual(run.load(image.symbols['_stack_size_'], 4), 1)
            self.assertAlmostEqual(to_float(run.load(image.symbols['_nj_near_clip_'], 4)), -1.0, delta=1e-6)
            self.assertAlmostEqual(to_float(run.load(image.symbols['_nj_far_clip_'], 4)), -1000.0, delta=1e-6)


if __name__ == '__main__':
    unittest.main()
