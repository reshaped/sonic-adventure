/* njPointCameraInterest on SH4ZAM. make dc compiles this in place of
 * sdk/ninja/njPointCamereInterest.c. It computes the direction, roll/pitch/yaw
 * basis, _nj_camera_matrix_, and lx/ly directly with FSCA, FSQRT, and FSRRA
 * with zero-length guards so coinciding camera and target never produce NaN */
#include <ninja.h>

#define NO_YAW_LENGTH2_MAX 1.0e-30F

extern NJS_MATRIX _nj_camera_matrix_;

void njPointCameraInterest(NJS_CAMERA *c, Float x, Float y, Float z)
{
    shz_vec3_t dir = shz_vec3_init(x - c->px, y - c->py, z - c->pz);
    Float len2 = shz_vec3_magnitude_sqr(dir);
    Float xz_len2;
    Float xz_len;
    Float inv_len;
    Float cos_pitch;
    Float sin_pitch;
    Float cos_yaw;
    Float sin_yaw;
    shz_sincos_t roll;
    Float *m = _nj_camera_matrix_;

    if (len2 > 0.0F) {
        dir = shz_vec3_scale(dir, shz_inv_sqrtf_fsrra(len2));
    } else {
        dir = shz_vec3_init(0.0F, 0.0F, 1.0F);
    }
    c->vx = dir.x;
    c->vy = dir.y;
    c->vz = dir.z;
    xz_len2 = (dir.x * dir.x) + (dir.z * dir.z);
    len2 = xz_len2 + (dir.y * dir.y);
    inv_len = shz_inv_sqrtf_fsrra(len2);
    if (xz_len2 > NO_YAW_LENGTH2_MAX) {
        Float inv_xz = shz_inv_sqrtf_fsrra(xz_len2);

        xz_len = xz_len2 * inv_xz;
        cos_yaw = dir.z * inv_xz;
        sin_yaw = dir.x * inv_xz;
    } else {
        xz_len = xz_len2 > 0.0F ? shz_sqrtf_fsrra(xz_len2) : 0.0F;
        cos_yaw = 1.0F;
        sin_yaw = 0.0F;
    }
    cos_pitch = xz_len * inv_len;
    sin_pitch = -dir.y * inv_len;
    roll = zam_fsca(c->roll);
    /* _nj_camera_matrix_ = Rz(roll) * Rx(pitch) * Ry(yaw), matching
     * njRotateY(yaw), njRotateX(pitch), njRotateZ(roll) on the unit matrix */
    m[0] = (roll.cos * cos_yaw) + (roll.sin * sin_pitch * sin_yaw);
    m[1] = roll.sin * cos_pitch;
    m[2] = (-roll.cos * sin_yaw) + (roll.sin * sin_pitch * cos_yaw);
    m[3] = 0.0F;
    m[4] = (-roll.sin * cos_yaw) + (roll.cos * sin_pitch * sin_yaw);
    m[5] = roll.cos * cos_pitch;
    m[6] = (roll.sin * sin_yaw) + (roll.cos * sin_pitch * cos_yaw);
    m[7] = 0.0F;
    m[8] = cos_pitch * sin_yaw;
    m[9] = -sin_pitch;
    m[10] = cos_pitch * cos_yaw;
    m[11] = 0.0F;
    m[12] = 0.0F;
    m[13] = 0.0F;
    m[14] = 0.0F;
    m[15] = 1.0F;
    /* lx = (-1, 0, 0) * m, ly = (0, 1, 0) * m */
    c->lx.x = -m[0];
    c->lx.y = -m[1];
    c->lx.z = -m[2];
    c->ly.x = m[4];
    c->ly.y = m[5];
    c->ly.z = m[6];
}
