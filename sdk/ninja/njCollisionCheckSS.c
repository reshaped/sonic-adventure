#include <ninja.h>
#include <sg_xpt.h>

Int njCollisionCheckSS(NJS_SPHERE *sphere1, NJS_SPHERE *sphere2)
{
    Float distance;

#ifdef DREAMCAST
#ifdef NONMATCHING
    /* this side compares the squares, with no root. a sum of the radii above
     * 0 exceeds the centers' distance exactly when its square exceeds their
     * squared distance. a sum of 0 or less, or a NaN, exceeds no distance */
    {
        Float reach = sphere1->r + sphere2->r;

        return reach > 0.0F && reach * reach > shz_vec3_distance_sqr(
                                                   zam_load_vec3(&sphere1->c),
                                                   zam_load_vec3(&sphere2->c));
    }
#endif
#endif
    distance =
        njSqrt(((sphere1->c.x - sphere2->c.x) * (sphere1->c.x - sphere2->c.x)) +
               ((sphere1->c.y - sphere2->c.y) * (sphere1->c.y - sphere2->c.y)) +
               ((sphere1->c.z - sphere2->c.z) * (sphere1->c.z - sphere2->c.z)));
    return sphere1->r + sphere2->r > distance;
}
