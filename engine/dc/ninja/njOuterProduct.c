/* njOuterProduct on SH4ZAM. make dc compiles this in place of
 * sdk/ninja/njOuterProduct.c */
#include <ninja.h>

/* ov = v1 x v2, by SH4ZAM's cross product. v1 and v2 are read whole before ov
 * is written, so ov may be either. returns the length of ov */
#undef njOuterProduct
Float njOuterProduct(NJS_VECTOR *v1, NJS_VECTOR *v2, NJS_VECTOR *ov)
{
    return zam_njOuterProduct(v1, v2, ov);
}
