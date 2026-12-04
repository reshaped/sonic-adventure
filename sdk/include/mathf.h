/* C runtime float math, as far as the sources use it */
#ifndef MATHF_H
#define MATHF_H

float acosf(float x);
float asinf(float x);
float atan2f(float y, float x);
float ceilf(float x);
float floorf(float x);
float modff(float value, float *iptr);
float powf(float x, float y);
#ifdef DREAMCAST
#define sqrtf _builtin_sqrtf
#else
float sqrtf(float x);
#endif
#ifdef DREAMCAST
#ifdef NONMATCHING
#define _builtin_sqrtf __builtin_sqrtf
#include <zam.h>
#include <sh4zam/shz_scalar.h>

/* on this side, a C call of floorf or ceilf runs SH4ZAM's shz_floorf or
 * shz_ceilf inline. each rounds x toward zero by shz_truncf, FTRC and FLOAT,
 * then steps a whole one down or up where that moved x the other way.
 * shz_truncf returns a float of magnitude 2^23 or more as it is, since such
 * a float is an integer, its own floor and ceiling, and returns an infinity
 * as it is too. make dc compiles its >= under -mno-ieee, which holds for a
 * NaN as SHC's does (config/gcc.mk), so a NaN comes back as it is as well.
 * the runtime's floorf and ceilf give another result for a NaN and for an x
 * outside int32_t's range and below 2^32 in magnitude. for such an x they
 * return 2^31 - 128 where x is positive and -2^31 where it is negative:
 * their FTRC saturates, and FLOAT rounds 2^31 - 1 toward zero, as the
 * console's FPSCR.RM selects. the runtime's floorf gives the default NaN for
 * a NaN with its sign set. its ceilf does so for one with its sign clear.
 * neither shz_floorf nor shz_ceilf sets errno, which the runtime's set for a
 * NaN or an infinity. for a constant x, GCC folds the call to the exact
 * floor or ceiling.
 *
 * FLOAT's zero is +0, where the runtime's zero has x's sign, as C's does:
 * floorf(-0.0F) and ceilf(-0.5F) give -0 there and +0 here. the console runs
 * with FPSCR.DN set, so the FPU takes a denormal as a zero of its sign, and
 * a negative denormal floors to -0 there and to +0 here. a zero of either
 * sign converts to the same integer or Angle and compares alike. where the
 * game's calls multiply or add one, the results differ at most in a zero's
 * sign as well, which they convert, compare or add to a position alike */
ALWAYS_INLINE float zam_floorf(float x)
{
    return shz_floorf(x);
}
ZAM_ASSERT_COMPATIBLE(floorf);
#define floorf(x) zam_floorf(x)

ALWAYS_INLINE float zam_ceilf(float x)
{
    return shz_ceilf(x);
}
ZAM_ASSERT_COMPATIBLE(ceilf);
#define ceilf(x) zam_ceilf(x)
#endif
#endif

#endif
