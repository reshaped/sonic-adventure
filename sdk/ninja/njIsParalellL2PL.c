#include <ninja.h>
#include <sg_xpt.h>

/* true when l is parallel to pl: when the dot product of l's direction and pl's
 * normal is exactly 0 */
Bool njIsParalellL2PL(NJS_LINE *l, NJS_PLANE *pl)
{
#ifdef DREAMCAST
#ifdef NONMATCHING
    /* this side has each product round before the sum takes it, by SH4ZAM's
     * shz_opaquef, as R10's code has it. make dc would fuse the products
     * into the sum: for a direction whose products with pl's normal cancel,
     * as (b, -a, 0)'s with (a, b, c) do, the sum would then be a rounding,
     * not 0, and the test would fail */
    return shz_opaquef(l->vx * pl->vx) + shz_opaquef(l->vy * pl->vy) +
               shz_opaquef(l->vz * pl->vz) ==
           0.0F;
#endif
#endif
    if ((l->vx * pl->vx) + (l->vy * pl->vy) + (l->vz * pl->vz) == 0.0F) {
        return true;
    }
    return false;
}
