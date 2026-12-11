#include <ninja.h>
#include <sg_xpt.h>

#ifdef DREAMCAST
#ifdef NONMATCHING
/* faster: ninja_zam.h defines njDistanceP2P as an inline macro */
#undef njDistanceP2P
#endif
#endif
Float njDistanceP2P(NJS_POINT3 *p1, NJS_POINT3 *p2)
{
#ifdef DREAMCAST
#ifdef NONMATCHING
    /* faster: computes distance via inline SH4ZAM FIPR and FSQRT */
    return zam_njDistanceP2P(p1, p2);
#endif
#endif
    return njSqrt(((p1->x - p2->x) * (p1->x - p2->x)) +
                  ((p1->y - p2->y) * (p1->y - p2->y)) +
                  ((p1->z - p2->z) * (p1->z - p2->z)));
}
