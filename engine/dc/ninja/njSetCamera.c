/* njSetCamera on SH4ZAM. make dc compiles this in place of
 * sdk/ninja/njSetCamera.c. It builds _nj_camera_matrix_ and the view matrix
 * directly with FSCA, FSQRT, and FSRRA with zero-length guards, avoiding
 * acosf and three matrix rotations */
#include <ninja.h>

#define NO_YAW_LENGTH2_MAX 1.0e-30F

extern NJS_MATRIX _nj_camera_matrix_;
extern NJS_MATRIX *_nj_base_matrix_ptr_;
extern NJS_MATRIX *_nj_current_matrix_ptr_;
extern Sint32 _stack_size_;

void njSetCamera(NJS_CAMERA *c)
{
    Float *m = _nj_camera_matrix_;
    shz_sincos_t z = zam_fsca((Angle)(0U - (Uint32)(Uint16)c->roll));
    Float vx = c->vx;
    Float vy = c->vy;
    Float vz = c->vz;
    Float xz_len2 = (vx * vx) + (vz * vz);
    Float len2 = xz_len2 + (vy * vy);
    Float xz_len;
    Float inv_len;
    Float cos_x;
    Float sin_x;
    Float cos_y;
    Float sin_y;
    Float *base;
    Angle half_ang;
    Float tan_half;

    if (len2 <= 0.0F) {
        vx = 0.0F;
        vy = 0.0F;
        vz = 1.0F;
        xz_len2 = 1.0F;
        len2 = 1.0F;
    }
    inv_len = shz_inv_sqrtf_fsrra(len2);
    if (xz_len2 > NO_YAW_LENGTH2_MAX) {
        Float inv_xz = shz_inv_sqrtf_fsrra(xz_len2);

        xz_len = xz_len2 * inv_xz;
        cos_y = vz * inv_xz;
        sin_y = -vx * inv_xz;
    } else {
        xz_len = xz_len2 > 0.0F ? shz_sqrtf_fsrra(xz_len2) : 0.0F;
        cos_y = 1.0F;
        sin_y = 0.0F;
    }
    cos_x = xz_len * inv_len;
    sin_x = vy * inv_len;
    m[0] = (z.cos * cos_y) - (z.sin * sin_x * sin_y);
    m[1] = (z.sin * cos_y) + (z.cos * sin_x * sin_y);
    m[2] = -cos_x * sin_y;
    m[3] = 0.0F;
    m[4] = -z.sin * cos_x;
    m[5] = z.cos * cos_x;
    m[6] = sin_x;
    m[7] = 0.0F;
    m[8] = (z.cos * sin_y) + (z.sin * sin_x * cos_y);
    m[9] = (z.sin * sin_y) - (z.cos * sin_x * cos_y);
    m[10] = cos_x * cos_y;
    m[11] = 0.0F;
    m[12] = (-c->px * m[0]) - (c->py * m[4]) - (c->pz * m[8]);
    m[13] = (-c->px * m[1]) - (c->py * m[5]) - (c->pz * m[9]);
    m[14] = (-c->px * m[2]) - (c->py * m[6]) - (c->pz * m[10]);
    m[15] = 1.0F;
    _nj_current_matrix_ptr_ = _nj_base_matrix_ptr_;
    _stack_size_ = 1;
    base = *_nj_base_matrix_ptr_;
    base[0] = -m[0];
    base[1] = -m[1];
    base[2] = m[2];
    base[3] = 0.0F;
    base[4] = -m[4];
    base[5] = -m[5];
    base[6] = m[6];
    base[7] = 0.0F;
    base[8] = -m[8];
    base[9] = -m[9];
    base[10] = m[10];
    base[11] = 0.0F;
    base[12] = -m[12];
    base[13] = -m[13];
    base[14] = m[14];
    base[15] = 1.0F;
    shz_xmtrx_load_unaligned_4x4(base);
    shz_xmtrx_store_unaligned_4x4(_nj_view_matrix_);
    half_ang = c->ang / 2;
    if (half_ang == 0) {
        half_ang = 1;
    }
    tan_half = njTan(half_ang);
    if (_nj_scr_aspect_x_ != 0.0F && tan_half != 0.0F) {
        _nj_screen_.dist =
            shz_divf(_nj_screen_.w, _nj_scr_aspect_x_ * tan_half * 2.0F);
    }
    _nj_near_clip_ = -c->n_clip;
    _nj_far_clip_ = -c->f_clip;
}
