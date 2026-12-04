#include <errno.h>
#include <mathf.h>
#ifdef DREAMCAST
#ifdef NONMATCHING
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
     * runtime's does. (0, 0) gives a 0 of y's sign, where the runtime gives
     * a NaN, and errno stays as it was. a NaN x or y gives a NaN, as the
     * runtime's does: make dc's >= holds for a NaN, as SHC's does, so the
     * large sum's test wants the sum to equal itself, which a NaN doesn't */
    {
        float sum = shz_fabsf(x) + shz_fabsf(y);

        if (sum < 0x1p-58F) {
            x *= 0x1p100F;
            y *= 0x1p100F;
        } else if (sum >= 0x1p58F && sum == sum) {
            union {
                float value;
                unsigned long bits;
            } across = {x}, up = {y};
            int x_infinite = across.bits << 1 == 0xff000000;
            int y_infinite = up.bits << 1 == 0xff000000;

            if (x_infinite || y_infinite) {
                across.bits =
                    (across.bits & 0x80000000) | (x_infinite ? 0x3f800000 : 0);
                up.bits =
                    (up.bits & 0x80000000) | (y_infinite ? 0x3f800000 : 0);
                x = across.value;
                y = up.value;
            } else {
                x *= 0x1p-100F;
                y *= 0x1p-100F;
            }
        }
        result = shz_atan2f(shz_fabsf(y), x);
        return __builtin_signbit(y) ? -result : result;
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
