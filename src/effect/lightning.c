/* lightning that plays its frames once, from its own pool */
#include <ninja.h>
#include <sg_xpt.h>
#include <stdlib.h>

#include "effect/hit.h"
#include "effect/particle.h"
#include "effect/pools.h"
#include "system/texlists.h" /* NOLINT(misc-include-cleaner) */

/* the frames it plays, and its size at a size of 1 */
#define LIGHTNING_FRAMES 8
#define LIGHTNING_SIZE 0.15F

/* EFF_REGULAR's mlightning01 to 08, its frames flipped top to bottom */
NJS_TEXLIST lightning_texlist = {
#include "effect/lightning/lightning_texlist.inc"
};
NJS_TEXANIM lightning_frames[LIGHTNING_FRAMES] = {
#include "effect/lightning/lightning_frames.inc"
};
static struct particle_anim lightning_anim = {
    &lightning_texlist, lightning_frames, LIGHTNING_FRAMES,
    NJD_COLOR_BLENDING_SRCALPHA, NJD_COLOR_BLENDING_ONE};

struct particle_pool_spec lightning_pool = {&lightning_anim, 0, NULL, NULL};

static void lightning_step(struct particle *particle,
                           struct particle_pool *pool)
{
    particle->frame = particle->time;
    if (particle->frame >= LIGHTNING_FRAMES) {
        particle->frame = LIGHTNING_FRAMES - 1;
        particle_kill(particle);
        return;
    }
    particle->time += 1.0F;
}

void lightning_create(NJS_POINT3 *pos, Float size)
{
    struct particle_pool *pool = lightning_pool.pool;
    struct particle *particle = particle_alloc(pool, lightning_step);

    if (particle != NULL) {
        particle->pos = *pos;
        particle->scale = size * LIGHTNING_SIZE;
        particle->time = 0.0F;
        particle->ang = 0;
        particle->color.a = 1.0F;
        particle->color.r = 1.0F;
        particle->color.g = 1.0F;
        particle->color.b = 1.0F;
    }
}
