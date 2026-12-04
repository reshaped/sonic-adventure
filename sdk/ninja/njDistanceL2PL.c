#include <ninja.h>
#include <sg_xpt.h>

Float njDistanceL2PL(NJS_LINE *l, NJS_PLANE *pl, NJS_POINT3 *cp)
{
    NJS_POINT3 p;
    /* @hack redundant: register on all four, which puts pl in R14 and l in
     * R13 (0x8c622342, 0x8c62234a), and d and side in FR4 (0x8c6223a6,
     * 0x8c6223ca); without it, 46 of 107 words differ */
    register Float d;
    register Float side;
    register Float slope;
    register Float t;

    /* a parallel line is as far from the plane as any point on it */
    if (njIsParalellL2PL(l, pl)) {
        p.x = l->px;
        p.y = l->py;
        p.z = l->pz;
        return njDistanceP2PL(&p, pl, cp);
    }
    /* any other line crosses the plane, so the distance is 0. cp, if not null,
     * receives the crossing point */
#ifdef DREAMCAST
#ifdef NONMATCHING
    /* this side subtracts pl's point from l's before SH4ZAM's dot, which gives
     * side. slope is what one step of l's vector adds to side. it is summed
     * as njIsParalellL2PL sums it, which found it not 0, where FIPR's sum
     * may be 0. a line all but parallel to pl has a slope of any size, below
     * the 2^-63 that shz_divf needs to take FSRRA of its square, so side
     * divides by slope by FDIV */
    if (cp != NULL) {
        shz_vec3_t origin = shz_vec3_init(l->px, l->py, l->pz);
        shz_vec3_t vector = shz_vec3_init(l->vx, l->vy, l->vz);

        side = shz_vec3_dot(
            shz_vec3_init(pl->vx, pl->vy, pl->vz),
            shz_vec3_sub(origin, shz_vec3_init(pl->px, pl->py, pl->pz)));
        slope = shz_opaquef(l->vx * pl->vx) + shz_opaquef(l->vy * pl->vy) +
                shz_opaquef(l->vz * pl->vz);
        t = -side / slope;
        zam_store_vec3(cp, shz_vec3_add(origin, shz_vec3_scale(vector, t)));
    }
    return 0.0F;
#endif
#endif
    if (cp != NULL) {
        d = (-pl->vx * pl->px) - (pl->vy * pl->py) - (pl->vz * pl->pz);
        side = (pl->vx * l->px) + (pl->vy * l->py) + (pl->vz * l->pz) + d;
        slope = (pl->vx * l->vx) + (pl->vy * l->vy) + (pl->vz * l->vz);
        t = -side / slope;
        cp->x = (l->vx * t) + l->px;
        cp->y = (l->vy * t) + l->py;
        cp->z = (l->vz * t) + l->pz;
    }
    return 0.0F;
}
