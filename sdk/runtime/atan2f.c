#include <errno.h>
#include <mathf.h>
#ifdef DREAMCAST
#ifdef NONMATCHING
#include <float_bits.h>
#include <sh4zam/shz_trig.h>
#endif
#endif

extern float _in_atan2s(float y, float x);

float atan2f(float y, float x)
{
    float result;

#ifdef DREAMCAST
#ifdef NONMATCHING
    /* this side returns SH4ZAM's arctangent of seven terms, within 1.0e-6
     * radians of atan2's. shz_atan2f squares |x| + |y|, which must be finite
     * and lie from 2e-18 to 5e17. so a sum below 2^-58 scales x and y by
     * 2^100 first, and one of 2^58 or more by 2^-100, which keeps their
     * angle. where x or y is an infinity, each infinity takes the place of 1
     * of its sign, and a finite partner that of 0 of its own: the axis's
     * angle, as the runtime gives, or the diagonal's for two infinities,
     * where the runtime gives a NaN. the test reads their bits, since GCC
     * tests an infinity of a float by a call of __unordsf2, and copies the
     * arctangent for each arm a float's test leads to. shz_atan2f counts a
     * y of -0 as +0, and gives pi for (-0, -1) where the runtime gives -pi.
     * so the angle is worked from |y| and takes y's sign bit, as the
     * runtime's does. (±0, ±0) gives a 0 of y's sign (including (±0, -0), where
     * IEEE 754 gives ±pi and the shipped SHC runtime gives a NaN), and errno
     * stays as it was. a NaN x or y is caught up front by float_is_nan and
     * returns a NaN, as the runtime's does */
    {
        float sum = shz_fabsf(x) + shz_fabsf(y);

        uint32_t x_bits = float_bits(x);
        uint32_t y_bits = float_bits(y);

        if (float_is_nan(x) || float_is_nan(y)) {
            return x + y;
        }
        if ((y_bits & ~FLOAT_SIGN) == 0U) {
            if ((x_bits & ~FLOAT_SIGN) != 0U && (x_bits & FLOAT_SIGN)) {
                return float_from_bits((y_bits & FLOAT_SIGN) |
                                       float_bits(SHZ_F_PI));
            }
            return float_from_bits(y_bits);
        }
        if (sum < 0x1p-58F) {
            x *= 0x1p100F;
            y *= 0x1p100F;
        } else if (sum >= 0x1p58F) {
            int x_infinite = (x_bits & ~FLOAT_SIGN) == FLOAT_EXPONENT;
            int y_infinite = (y_bits & ~FLOAT_SIGN) == FLOAT_EXPONENT;

            if (x_infinite || y_infinite) {
                x = float_from_bits((x_bits & FLOAT_SIGN) |
                                    (x_infinite ? 0x3f800000U : 0U));
                y = float_from_bits((y_bits & FLOAT_SIGN) |
                                    (y_infinite ? 0x3f800000U : 0U));
            } else {
                x *= 0x1p-100F;
                y *= 0x1p-100F;
            }
        }
        result = shz_atan2f(shz_fabsf(y), x);
        return (y_bits & FLOAT_SIGN)
                   ? float_from_bits(float_bits(result) ^ FLOAT_SIGN)
                   : result;
    }
#endif
#endif
    result = _in_atan2s(y, x);
    /* a NaN result sets errno to EDOM, and an infinite one ERANGE */
    /* @hack type: result's bits read through its address, which SHC forms from
     * R15 for each read (MOV R15,R3 at 0x8c11a5b6, MOV R15,R2 at 0x8c11a5c4);
     * as a union local, 27 of 29 words differ and the function is 4 bytes
     * shorter */
    if ((*(unsigned long *)&result & 0x7f800000) == 0x7f800000) {
        if (*(unsigned long *)&result & 0x007fffff) {
            errno = EDOM;
        } else {
            errno = ERANGE;
        }
    }
    return result;
}
