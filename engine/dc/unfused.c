/* polygon_normal for make dc, which compiles this with each product and sum
 * rounded on its own, outside the link-time compile (config/gcc.mk's
 * GCC_UNFUSED). src/collision/polygon.c's tests call it in place of their
 * twin, triangle_normal.
 *
 * a component is a difference of two products, as the normal's z,
 * (uy * vx) - (ux * vy). where the products are equal, as on a face that
 * holds the z axis's direction, two FMULs round them alike, and the z is
 * exactly 0, as the shipped code's is. an FMAC would take one product
 * unrounded and leave the other's rounding error there, a z of about 1e-10
 * whose sign a turn about the normal then reads */
#include <sg_xpt.h>

#include "collision/polygon.h"

void polygon_normal_unfused(const char *v0, const char *v1, const char *v2,
                            NJS_VECTOR *normal)
{
    const NJS_POINT3 *p0 = (const NJS_POINT3 *)v0;
    const NJS_POINT3 *p1 = (const NJS_POINT3 *)v1;
    const NJS_POINT3 *p2 = (const NJS_POINT3 *)v2;
    Float ux = p1->x - p0->x;
    Float uy = p1->y - p0->y;
    Float uz = p1->z - p0->z;
    Float vx = p0->x - p2->x;
    Float vy = p0->y - p2->y;
    Float vz = p0->z - p2->z;

    normal->x = (uz * vy) - (uy * vz);
    normal->y = (ux * vz) - (uz * vx);
    normal->z = (uy * vx) - (ux * vy);
}
