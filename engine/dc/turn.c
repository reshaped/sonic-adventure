#include "engine/dc/turn.h"

#include <stdint.h>

#include <zam.h>
#include <sh4zam/shz_vector.h>

static void store(shz_vec3_t vec, float *out)
{
    out[0] = vec.x;
    out[1] = vec.y;
    out[2] = vec.z;
}

void zam_vec3_turn_x(int32_t ang, const float *in, float *out)
{
    store(shz_vec3_rotate_x_u16(shz_vec3_deref(in), (uint16_t)ang), out);
}

void zam_vec3_turn_y(int32_t ang, const float *in, float *out)
{
    store(shz_vec3_rotate_y_u16(shz_vec3_deref(in), (uint16_t)ang), out);
}

void zam_vec3_turn_z(int32_t ang, const float *in, float *out)
{
    store(shz_vec3_rotate_z_u16(shz_vec3_deref(in), (uint16_t)ang), out);
}

void zam_vec3_turn_yxz(int32_t x, int32_t y, int32_t z, const float *in,
                       float *out)
{
    store(shz_vec3_rotate_zxy_u16(shz_vec3_deref(in), (uint16_t)z, (uint16_t)x,
                                  (uint16_t)y),
          out);
}

void zam_vec3_turn_zxy(int32_t x, int32_t y, int32_t z, const float *in,
                       float *out)
{
    store(shz_vec3_rotate_yxz_u16(shz_vec3_deref(in), (uint16_t)y, (uint16_t)x,
                                  (uint16_t)z),
          out);
}

void zam_vec3_place_y(const float *pos, int32_t ang, const float *offset,
                      float *out)
{
    store(shz_vec3_add(
              shz_vec3_deref(pos),
              shz_vec3_rotate_y_u16(shz_vec3_deref(offset), (uint16_t)ang)),
          out);
}

void zam_vec3_place_xyz(const float *pos, int32_t x, int32_t y, int32_t z,
                        const float *offset, float *out)
{
    store(shz_vec3_add(shz_vec3_deref(pos),
                       shz_vec3_rotate_zyx_u16(shz_vec3_deref(offset),
                                               (uint16_t)z, (uint16_t)y,
                                               (uint16_t)x)),
          out);
}

void zam_vec3_place_yxz(const float *pos, int32_t x, int32_t y, int32_t z,
                        const float *offset, float *out)
{
    store(shz_vec3_add(shz_vec3_deref(pos),
                       shz_vec3_rotate_zxy_u16(shz_vec3_deref(offset),
                                               (uint16_t)z, (uint16_t)x,
                                               (uint16_t)y)),
          out);
}
