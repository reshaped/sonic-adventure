/* the rays of light E-105 gives off once it is beaten. in US they are an
 * object of their own after camera_sweep.c: their code starts on 32 past
 * zero fill, with a pool of its own */
#include <ninja.h>
#include <sg_xpt.h>

#include "effect/beam.h"
#include "stg12/camera_sweep.h"

/* every ray's params. shelter_ray_create sets the length before each */
static struct beam_params shelter_ray = {
    60, {0.3F, 1.8F}, {0xffffffff, 0x00ffffff}, 54, 0.0F, 1.1F,
};

void shelter_ray_create(NJS_POINT3 *pos, Float length)
{
    shelter_ray.length = length;
    beam_create(pos, &shelter_ray);
}
