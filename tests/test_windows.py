"""Tests for tools/windows.py: turn/place kernel window checker."""

import unittest

import windows


class CheckWindow(unittest.TestCase):
    def check(self, source):
        found = windows.windows('src/sample.c', source)
        return ([line for w in found if 'guarded' in w.marks for line in windows.problems(w)]
                + windows.strays('src/sample.c', source, found))

    def test_valid_guarded_turn_window_passes(self):
        source = (
            'void f(Angle ax, Angle ay, Angle az, NJS_VECTOR *v) {\n'
            '#ifdef NONMATCHING\n'
            '    zam_vec3_turn_yxz(ax, ay, az, v, v);\n'
            '#else\n'
            '    njPushMatrix(&_unit_matrix_);\n'
            '    TURN(njRotateZ, az);\n'
            '    TURN(njRotateX, ax);\n'
            '    TURN(njRotateY, ay);\n'
            '    njCalcVector(NULL, v, v);\n'
            '    njPopMatrix(1);\n'
            '#endif\n'
            '}\n'
        )
        self.assertEqual(self.check(source), [])

    def test_swapped_angles_fail(self):
        source = (
            'void f(Angle ax, Angle ay, Angle az, NJS_VECTOR *v) {\n'
            '#ifdef NONMATCHING\n'
            '    zam_vec3_turn_yxz(az, ax, ay, v, v);\n'
            '#else\n'
            '    njPushMatrix(&_unit_matrix_);\n'
            '    TURN(njRotateZ, az);\n'
            '    TURN(njRotateX, ax);\n'
            '    TURN(njRotateY, ay);\n'
            '    njCalcVector(NULL, v, v);\n'
            '    njPopMatrix(1);\n'
            '#endif\n'
            '}\n'
        )
        errors = self.check(source)
        self.assertTrue(errors)

    def test_wrong_kernel_for_rotation_order_fails(self):
        source = (
            'void f(Angle ax, Angle ay, Angle az, NJS_VECTOR *v) {\n'
            '#ifdef NONMATCHING\n'
            '    zam_vec3_turn_zxy(ax, ay, az, v, v);\n'
            '#else\n'
            '    njPushMatrix(&_unit_matrix_);\n'
            '    TURN(njRotateZ, az);\n'
            '    TURN(njRotateX, ax);\n'
            '    TURN(njRotateY, ay);\n'
            '    njCalcVector(NULL, v, v);\n'
            '    njPopMatrix(1);\n'
            '#endif\n'
            '}\n'
        )
        errors = self.check(source)
        self.assertTrue(errors)

    def test_unbraced_if_before_guard_fails(self):
        source = (
            'void f(int cond, Angle ay, NJS_VECTOR *v) {\n'
            '    if (cond)\n'
            '#ifdef NONMATCHING\n'
            '        zam_vec3_turn_y(ay, v, v);\n'
            '#else\n'
            '        njPushMatrix(&_unit_matrix_);\n'
            '        TURN(njRotateY, ay);\n'
            '        njCalcVector(NULL, v, v);\n'
            '        njPopMatrix(1);\n'
            '#endif\n'
            '}\n'
        )
        errors = self.check(source)
        self.assertTrue(errors)


if __name__ == '__main__':
    unittest.main()
