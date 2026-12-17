/* The two inclusive turns the player tests against a unit direction. */
#ifndef PLAYER_CONE_H
#define PLAYER_CONE_H
/* A surface can turn 61.875 degrees from the player's up and still
 * count as ground. Use the same limit against the reverse of motion
 * to decide whether the player hit a wall head on. */
#define FACING_TURN 0x2c00
/* A light dash can turn up to 67.5 degrees to reach a ring. */
#define RING_CONE 0x3000

#ifdef NONMATCHING
#include "system/util.h"

/* vector_angle drops the fraction of a Ninja angle unit. The first
 * excluded angle is limit + 1, so edge is the cosine of that angle.
 * A radian error of 8e-6 in shz_acosf moves the dot by at most 8e-6.
 * Leave room for the multiply and use the game's conversion in that
 * band. Most contacts and rings need just the dot and comparisons. */
ALWAYS_INLINE Bool player_in_cone(NJS_VECTOR *a, NJS_VECTOR *b, int limit,
                                  Float edge)
{
#ifdef DREAMCAST
    Float dot = njInnerProduct(a, b);

    if (dot > edge + 0.00001F) {
        return TRUE;
    }
    if (dot < edge - 0.00001F) {
        return FALSE;
    }
#else
    (void)edge;
#endif
    return vector_angle(a, b, NULL) <= limit;
}

/* The step and the head-on test both include the last facing angle. */
ALWAYS_INLINE Bool player_faces(NJS_VECTOR *a, NJS_VECTOR *b)
{
    return player_in_cone(a, b, FACING_TURN, 0.47131218F);
}

ALWAYS_INLINE Bool ring_in_cone(NJS_VECTOR *a, NJS_VECTOR *b)
{
    return player_in_cone(a, b, RING_CONE, 0.38259485F);
}
#endif
#endif
