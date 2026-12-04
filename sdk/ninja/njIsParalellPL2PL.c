#include <ninja.h>
#include <sg_xpt.h>

#define SQUARE(n) ((n) * (n))

/* true when pl1 is parallel to pl2: when the cross product of their normals
 * has a squared length of exactly 0 */
Bool njIsParalellPL2PL(NJS_PLANE *pl1, NJS_PLANE *pl2)
{
#ifdef DREAMCAST
#ifdef NONMATCHING
    /* this side has each product round before the difference takes it, by
     * SH4ZAM's shz_opaquef, as R10's code has it. make dc would fuse one
     * product into the difference: for normals the same or a power of two
     * apart, the difference would then be the other product's rounding, not
     * 0, and the test would fail */
    return SQUARE(shz_opaquef(pl1->vx * pl2->vy) -
                  shz_opaquef(pl1->vy * pl2->vx)) +
               SQUARE(shz_opaquef(pl1->vy * pl2->vz) -
                      shz_opaquef(pl1->vz * pl2->vy)) +
               SQUARE(shz_opaquef(pl1->vz * pl2->vx) -
                      shz_opaquef(pl1->vx * pl2->vz)) ==
           0.0F;
#endif
#endif
    if (SQUARE((pl1->vx * pl2->vy) - (pl1->vy * pl2->vx)) +
            SQUARE((pl1->vy * pl2->vz) - (pl1->vz * pl2->vy)) +
            SQUARE((pl1->vz * pl2->vx) - (pl1->vx * pl2->vz)) ==
        0.0F) {
        return true;
    }
    return false;
}
