#include <ninja.h>
#include <sg_xpt.h>

/* cp, if not null, receives the point of the line nearest to p */
Float njDistanceP2L(NJS_POINT3 *p, NJS_LINE *l, NJS_POINT3 *cp)
{
    /* @hack redundant: register on t, which puts p in R14 and l in R13
     * (0x8c622426, 0x8c62242a); without it, the two trade and 41 of 133 words
     * differ */
    register Float t;

#ifdef DREAMCAST
#ifdef NONMATCHING
    /* this side subtracts l's point from p before SH4ZAM's dot.
     * shz_divf_fsrra divides by the squared length of l's vector by FSRRA of
     * that length's fourth power, a normal float for a vector from 2^-31.5 to
     * 2^32 long. a vector of 0 gives NaNs here, as below */
    {
        shz_vec3_t point = zam_load_vec3(p);
        shz_vec3_t origin = shz_vec3_init(l->px, l->py, l->pz);
        shz_vec3_t vector = shz_vec3_init(l->vx, l->vy, l->vz);
        shz_vec3_t near;

        t = shz_divf_fsrra(shz_vec3_dot(vector, shz_vec3_sub(point, origin)),
                           shz_vec3_magnitude_sqr(vector));
        near = shz_vec3_add(origin, shz_vec3_scale(vector, t));
        if (cp) {
            zam_store_vec3(cp, near);
            /* p may be cp, which then holds near, 0 from it, as in the
             * shipped body */
            point = zam_load_vec3(p);
        }
        return shz_sqrtf_sh4(shz_vec3_distance_sqr(point, near));
    }
#endif
#endif
    t = ((l->vx * (p->x - l->px)) + (l->vy * (p->y - l->py)) +
         (l->vz * (p->z - l->pz))) /
        ((l->vx * l->vx) + (l->vy * l->vy) + (l->vz * l->vz));
    if (cp) {
        cp->x = (l->vx * t) + l->px;
        cp->y = (l->vy * t) + l->py;
        cp->z = (l->vz * t) + l->pz;
        return njSqrt(((p->x - cp->x) * (p->x - cp->x)) +
                      ((p->y - cp->y) * (p->y - cp->y)) +
                      ((p->z - cp->z) * (p->z - cp->z)));
    }
    return njSqrt(
        ((p->x - (l->vx * t) - l->px) * (p->x - (l->vx * t) - l->px)) +
        ((p->y - (l->vy * t) - l->py) * (p->y - (l->vy * t) - l->py)) +
        ((p->z - (l->vz * t) - l->pz) * (p->z - (l->vz * t) - l->pz)));
}
