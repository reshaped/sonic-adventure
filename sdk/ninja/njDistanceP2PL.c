#include <ninja.h>
#include <sg_xpt.h>

/* cp, if not null, receives the point of the plane nearest to p */
Float njDistanceP2PL(NJS_POINT3 *p, NJS_PLANE *pl, NJS_POINT3 *cp)
{
    /* @hack redundant: register on all four, which puts pl->vx and pl->vz in
     * FR6 and FR7 and d in FR4 (0x8c622538, 0x8c622550, 0x8c62255a); without
     * it, 13 of 85 words differ */
    register Float d;
    register Float side;
    register Float len2;
    register Float t;

#ifdef DREAMCAST
#ifdef NONMATCHING
    /* this side subtracts pl's point from p before SH4ZAM's dot, which gives
     * side, p's signed distance from pl times the length of pl's vector.
     * shz_divf_fsrra divides by len2, that length squared, by FSRRA of its
     * fourth power, a normal float for a vector from 2^-31.5 to 2^32 long. a
     * vector of 0 gives NaNs here, as below. each part of the step to cp
     * rounds before the sum takes it, by SH4ZAM's shz_opaquef, as the
     * shipped body's do: fused, a point along pl's vector from pl's point
     * would land a rounding off it, where the player's path step tests the
     * point for 0 */
    {
        shz_vec3_t point = zam_load_vec3(p);
        shz_vec3_t normal = shz_vec3_init(pl->vx, pl->vy, pl->vz);
        shz_vec3_t step;

        side = shz_vec3_dot(
            normal, shz_vec3_sub(point, shz_vec3_init(pl->px, pl->py, pl->pz)));
        len2 = shz_vec3_magnitude_sqr(normal);
        if (cp) {
            t = -shz_divf_fsrra(side, len2);
            step = shz_vec3_scale(normal, t);
            step = shz_vec3_init(shz_opaquef(step.x), shz_opaquef(step.y),
                                 shz_opaquef(step.z));
            zam_store_vec3(cp, shz_vec3_add(point, step));
        }
        return njAbs(side) * njInvertSqrt(len2);
    }
#endif
#endif
    d = (-pl->vx * pl->px) - (pl->vy * pl->py) - (pl->vz * pl->pz);
    side = (pl->vx * p->x) + (pl->vy * p->y) + (pl->vz * p->z) + d;
    len2 = (pl->vx * pl->vx) + (pl->vy * pl->vy) + (pl->vz * pl->vz);
    if (cp) {
        t = -side / len2;
        cp->x = (pl->vx * t) + p->x;
        cp->y = (pl->vy * t) + p->y;
        cp->z = (pl->vz * t) + p->z;
    }
    return njAbs(side) * njInvertSqrt(len2);
}
