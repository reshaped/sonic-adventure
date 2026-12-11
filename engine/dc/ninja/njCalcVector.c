/* njCalcVector on SH4ZAM. make dc compiles this in place of
 * sdk/ninja/njCalcVector.c */
#include <ninja.h>

/* store v in vd, made unit length by SH4ZAM's FSRRA while _nj_matrix_flag_ is
 * set */
ALWAYS_INLINE void unit_store(shz_vec3_t v, NJS_VECTOR *vd)
{
    if (_nj_matrix_flag_) {
        v = shz_vec3_normalize_safe(v);
    }
    zam_store_vec3(vd, v);
}

/* transform vs by m in memory with SH4ZAM's shz_mat4x4_transform_vec3, an
 * FMUL and two FMACs for each column of m, where the shipped body runs a FIPR.
 * a part rounds once for each product, where FIPR rounds its sum once, and
 * lies within 2^-20 of the sum of the products' sizes, as tests/test_sh4.py's
 * CalcVector holds it. it loads m by single floats, and m lies on 8, as
 * njtypes.h aligns an NJS_MATRIX and SH4ZAM's type wants. FTRV transforms a
 * vector register in place. keeping this out of line lets the null m's path
 * load vs there and store vd from there */
static void __attribute__((noinline))
transform_by(NJS_MATRIX *m, NJS_VECTOR *vs, NJS_VECTOR *vd)
{
    assert((uintptr_t)m % 8 == 0);
    unit_store(
        shz_mat4x4_transform_vec3((const shz_mat4x4_t *)m, zam_load_vec3(vs)),
        vd);
}

/* vd = (vs, 0) times m, made unit length, to FSRRA's precision, while
 * _nj_matrix_flag_ is set. a null m selects the current matrix, in XMTRX. vd
 * may be vs */
#undef njCalcVector
void njCalcVector(NJS_MATRIX *m, NJS_VECTOR *vs, NJS_VECTOR *vd)
{
    if (m != NULL) {
        transform_by(m, vs, vd);
        return;
    }
    unit_store(shz_xmtrx_transform_vec4(zam_load_vec4(vs, 0.0F)).xyz, vd);
}
