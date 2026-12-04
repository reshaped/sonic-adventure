#include <ninja.h>
#include <sg_xpt.h>

Float njDistanceP2P(NJS_POINT3 *p1, NJS_POINT3 *p2)
{
#ifdef DREAMCAST
#ifdef NONMATCHING
    /* this side takes the root of SH4ZAM's squared distance */
    return shz_sqrtf_sh4(
        shz_vec3_distance_sqr(zam_load_vec3(p1), zam_load_vec3(p2)));
#endif
#endif
    return njSqrt(((p1->x - p2->x) * (p1->x - p2->x)) +
                  ((p1->y - p2->y) * (p1->y - p2->y)) +
                  ((p1->z - p2->z) * (p1->z - p2->z)));
}
