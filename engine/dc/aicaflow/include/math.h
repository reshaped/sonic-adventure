/* the SDK's math.h, and what more of it the AICAflow sources the layer builds
 * take, which find it under this directory: the DSP's prefabs
 * (dsp_prefabs.c) and the splash's sound and picture (splash_audio.c,
 * splash.c). they work DSP coefficients out once, as they load, and the
 * splash's view each frame. the SDK's C library has no C99 math, and its
 * double functions take floats under -m4-single-only, so these run on the
 * runtime's float routines, which the main executable holds, or inline.
 * a call of fabsf runs SH4ZAM's shz_fabsf, as mathf.h's calls of acosf and
 * the others run SH4ZAM's.
 *
 * SH4ZAM's headers include math.h too, and mathf.h includes them, so this
 * declares the runtime's routines itself rather than include mathf.h.
 * shz_scalar.h includes math.h before it declares shz_fabsf, so fabsf is a
 * macro, which a call expands after both are in. the SDK's math.h comes
 * first, outside the guard: an includer that names this file by its path
 * finds it again through the search path, and that copy reaches the SDK's.
 * on the PC, in the layer's check, the C library's math.h has all of it */
#include_next <math.h>

#ifdef DREAMCAST
#ifndef AICAFLOW_SHINOBI_MATH_H
#define AICAFLOW_SHINOBI_MATH_H

#include <sh4zam/shz_scalar.h>

/* as sdk/include/mathf.h declares them */
float powf(float x, float y);
float _in_coss(float x);
float _in_exps(float x);
float _in_pows(float x, float y);

static inline double exp(double x)
{
    return _in_exps((float)x);
}

static inline double sin(double x)
{
    return _in_coss((float)(x - 1.5707963267948966));
}

static inline double pow(double x, double y)
{
    return _in_pows((float)x, (float)y);
}

static inline double fabs(double x)
{
    return x < 0.0 ? -x : x;
}

#define fabsf(...) shz_fabsf(__VA_ARGS__)

static inline float fminf(float a, float b)
{
    return a < b ? a : b;
}

static inline float fmaxf(float a, float b)
{
    return a > b ? a : b;
}

/* halves round away from zero, as C99's do */
static inline long lroundf(float x)
{
    return (long)(x < 0.0F ? x - 0.5F : x + 0.5F);
}

static inline long lround(double x)
{
    return lroundf((float)x);
}

#define isfinite(x) __builtin_isfinite(x)

#endif
#endif
