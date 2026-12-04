/* njOuterProduct on SH4ZAM. make dc compiles this in place of
 * sdk/ninja/njOuterProduct.c */
#include <ninja.h>

/* ov = v1 x v2, by SH4ZAM's cross product. v1 and v2 are read whole before ov
 * is written, so ov may be either. returns the length of ov */
Float njOuterProduct(NJS_VECTOR *v1, NJS_VECTOR *v2, NJS_VECTOR *ov)
{
    shz_vec3_t out = shz_vec3_cross(zam_load_vec3(v1), zam_load_vec3(v2));

    zam_store_vec3(ov, out);
    return shz_sqrtf_sh4(shz_vec3_magnitude_sqr(out));
}
