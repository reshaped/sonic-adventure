#include "engine/dc/turn.h"

#include <stdint.h>

#include <zam.h>
#include <sh4zam/shz_vector.h>

static shz_vec3_t load(const NJS_VECTOR *in)
{
    return shz_vec3_init(in->x, in->y, in->z);
}

static void store(shz_vec3_t vec, NJS_VECTOR *out)
{
    out->x = vec.x;
    out->y = vec.y;
    out->z = vec.z;
}

void zam_vec3_turn_x(int32_t ang, const NJS_VECTOR *in, NJS_VECTOR *out)
{
    store(shz_vec3_rotate_x_u16(load(in), (uint16_t)ang), out);
}

void zam_vec3_turn_y(int32_t ang, const NJS_VECTOR *in, NJS_VECTOR *out)
{
    store(shz_vec3_rotate_y_u16(load(in), (uint16_t)ang), out);
}

void zam_vec3_turn_z(int32_t ang, const NJS_VECTOR *in, NJS_VECTOR *out)
{
    store(shz_vec3_rotate_z_u16(load(in), (uint16_t)ang), out);
}

void zam_vec3_turn_yxz(int32_t x, int32_t y, int32_t z, const NJS_VECTOR *in,
                       NJS_VECTOR *out)
{
    store(shz_vec3_rotate_zxy_u16(load(in), (uint16_t)z, (uint16_t)x,
                                  (uint16_t)y),
          out);
}

void zam_vec3_turn_zxy(int32_t x, int32_t y, int32_t z, const NJS_VECTOR *in,
                       NJS_VECTOR *out)
{
    store(shz_vec3_rotate_yxz_u16(load(in), (uint16_t)y, (uint16_t)x,
                                  (uint16_t)z),
          out);
}

void zam_vec3_place_y(const NJS_POINT3 *pos, int32_t ang,
                      const NJS_POINT3 *offset, NJS_POINT3 *out)
{
    store(shz_vec3_add(load(pos),
                       shz_vec3_rotate_y_u16(load(offset), (uint16_t)ang)),
          out);
}

void zam_vec3_place_xyz(const NJS_POINT3 *pos, int32_t x, int32_t y, int32_t z,
                        const NJS_POINT3 *offset, NJS_POINT3 *out)
{
    store(shz_vec3_add(load(pos),
                       shz_vec3_rotate_zyx_u16(load(offset), (uint16_t)z,
                                               (uint16_t)y, (uint16_t)x)),
          out);
}

void zam_vec3_place_yxz(const NJS_POINT3 *pos, int32_t x, int32_t y, int32_t z,
                        const NJS_POINT3 *offset, NJS_POINT3 *out)
{
    store(shz_vec3_add(load(pos),
                       shz_vec3_rotate_zxy_u16(load(offset), (uint16_t)z,
                                               (uint16_t)x, (uint16_t)y)),
          out);
}
