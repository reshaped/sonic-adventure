/* weighted_sum, weighted_sum_angles and squared_length for the non-matching
 * code. njMotSrc.c, njMotLinkSrc.c, njCameraMotion.c and njMotionE.c define
 * them for SHC as statics in inline assembly. each includes this under
 * DREAMCAST and NONMATCHING, then declares the ones it calls. each definition
 * has the type those declarations give, so no pointer is const.
 * weighted_sum_point has no SHC counterpart: the native slice's is a C
 * wrapper of its weighted_sum, in each file that calls it */
#ifndef NJMOTION_ZAM_H
#define NJMOTION_ZAM_H
#include <ninja.h>
#include <sg_xpt.h>

/* out = wa * a + wb * b + wc * c + wd * d, where a to d are three Floats
 * each. each component is a dot of the weights with that component of a to
 * d, and SH4ZAM's shz_vec4_dot3 takes the three by FIPR */
ALWAYS_INLINE shz_vec3_t weighted_dots(const Float *a, const Float *b,
                                       const Float *c, const Float *d, Float wa,
                                       Float wb, Float wc, Float wd)
{
    return shz_vec4_dot3(shz_vec4_init(wa, wb, wc, wd),
                         shz_vec4_init(a[0], b[0], c[0], d[0]),
                         shz_vec4_init(a[1], b[1], c[1], d[1]),
                         shz_vec4_init(a[2], b[2], c[2], d[2]));
}

ALWAYS_INLINE void weighted_sum(Float *a, Float *b, Float *c, Float *d,
                                Float wa, Float wb, Float wc, Float wd,
                                Float *out)
{
    shz_vec3_t sum = weighted_dots(a, b, c, d, wa, wb, wc, wd);

    out[0] = sum.x;
    out[1] = sum.y;
    out[2] = sum.z;
}

/* weighted_sum's three dots returned, not stored, for a caller that reads the
 * sum before its own store */
ALWAYS_INLINE NJS_POINT3 weighted_sum_point(Float *a, Float *b, Float *c,
                                            Float *d, Float wa, Float wb,
                                            Float wc, Float wd)
{
    return shz_vec3_to(NJS_POINT3, weighted_dots(a, b, c, d, wa, wb, wc, wd));
}

/* weighted_sum for Angles. each Angle is converted to a Float for its dot,
 * and each sum is truncated back */
ALWAYS_INLINE void weighted_sum_angles(Angle *a, Angle *b, Angle *c, Angle *d,
                                       Float wa, Float wb, Float wc, Float wd,
                                       Angle *out)
{
    shz_vec3_t sum = shz_vec4_dot3(
        shz_vec4_init(wa, wb, wc, wd),
        shz_vec4_init((Float)a[0], (Float)b[0], (Float)c[0], (Float)d[0]),
        shz_vec4_init((Float)a[1], (Float)b[1], (Float)c[1], (Float)d[1]),
        shz_vec4_init((Float)a[2], (Float)b[2], (Float)c[2], (Float)d[2]));

    out[0] = (Angle)sum.x;
    out[1] = (Angle)sum.y;
    out[2] = (Angle)sum.z;
}

ALWAYS_INLINE Float squared_length(Float x, Float y, Float z, Float w)
{
    return shz_mag_sqr4f(x, y, z, w);
}

#endif
