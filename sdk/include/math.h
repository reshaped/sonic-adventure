/* C runtime double math, as far as the sources use it */
#ifndef MATH_H
#define MATH_H

double frexp(double value, int *exp);
double atan2(double y, double x);
double cos(double x);
/* sqrt is _builtin_sqrtf, SHC's float square root intrinsic, which is right
 * only where double is float. its callers are compiled with -fpu=single or
 * -double=float */
#ifdef NONMATCHING
#include <float_bits.h>
#define _builtin_sqrtf __builtin_sqrtf
static inline int float_bits_isinf_d(double x)
{
    if (sizeof(double) == sizeof(float)) {
        return float_is_inf((float)x);
    }
    {
        unsigned long long bits = 0ULL;
        __builtin_memcpy(&bits, &x, sizeof(bits));
        return (bits & 0x7fffffffffffffffULL) == 0x7ff0000000000000ULL;
    }
}
/* C99's INFINITY and bit-level isinf: SH4ZAM's shz_complex.inl.h reads both,
 * and bit inspection stays exact under -ffast-math without narrowing double */
#define INFINITY __builtin_inff()
#define isinf(x)                                                               \
    (sizeof(x) == sizeof(float) ? float_is_inf((float)(x))                     \
                                : float_bits_isinf_d((double)(x)))
/* C99 fpclassify() values, matching newlib for SH4ZAM */
#define FP_NAN 0
#define FP_INFINITE 1
#define FP_ZERO 2
#define FP_SUBNORMAL 3
#define FP_NORMAL 4
#endif
#define sqrt _builtin_sqrtf

#endif
