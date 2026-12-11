/* the non-matching code's inline helpers for Ninja's matrix stack, transforms,
 * vector math and trig. zam_load_vec3, zam_load_vec4 and zam_store_vec3 serve
 * the rest of the non-matching code too. this header also defines
 * _builtin_fsrra and _builtin_fsca, SHC's intrinsics for FSRRA and FSCA.
 * ninja.h includes it under NONMATCHING and DREAMCAST, below its prototypes.
 *
 * each instruction the helpers run that GCC doesn't compile from C comes from
 * SH4ZAM. their dots and squared lengths are SH4ZAM's, which run FIPR, as
 * config/gcc.mk's SHZ_SH4_DOT_FIPR has them do.
 *
 * a function's helper is named zam_ and the function's name. in the
 * non-matching code, the function's own source defines it from the helper.
 * where C calls a function inline, a function-like macro of its name follows
 * the helper and calls it. that helper keeps the function's type and
 * contract. ZAM_ASSERT_COMPATIBLE checks the type. the macro expands only
 * where a ( follows the name. the function's address, its name in
 * parentheses and a call from assembly still reach the definition.
 *
 * njPushMatrix, njScale and njScaleV have no macro, so a C call reaches the
 * definition. inlined at the game's calls, each would add over 30 bytes a
 * call on average. each would save the call's 5 to 8 instructions. njPopMatrix
 * has its macro only where a source compiles for speed. at -Os GCC calls the
 * XMTRX load out of line, so there the macro would add bytes.
 *
 * njMultiMatrix, njSetMatrix and njGetMatrix have no helper. a C call reaches
 * the body in engine/dc/ninja, which make dc compiles in place of the shipped
 * one. a helper of njGetMatrix would inline SH4ZAM's unaligned store, with its
 * alignment test and both ways to store. a helper of njMultiMatrix or
 * njSetMatrix would inline an XMTRX entry where a call passes NULL first and
 * test the alignment too. njUnitMatrix, njCalcVector, njRotateX, njRotateY,
 * njRotateZ, njAddVector, njSubVector, njOuterProduct and njDistanceP2P inline
 * through macros below so overlays skip cross-image calls and discarding
 * callers dead-code-eliminate unused square roots.
 *
 * SH4ZAM's XMTRX product, and its turns of XMTRX by three angles at once or
 * about an axis, end on one FRCHG, which flips FPSCR's FR. GCC's code names no
 * bank (machine.h), so a function may return with FR flipped. njMultiMatrix
 * does, whether md is null or not, and src/system/present.c's replay flips FR
 * once for each product it makes. PORTS.md#sh4zam-and-the-runtime lists each
 * Ninja function that does. a function kmiExCallBackFunc calls must return
 * with FR as it got it (kamui.h), and longjmp needs the bank setjmp ran
 * under (setjmp.h). so one that runs an odd count of these must flip FR
 * back */
#ifndef NINJA_ZAM_H
#define NINJA_ZAM_H
#include <zam.h>
#include <assert.h>
#include <stdint.h>
#include <sh4zam/shz_matrix.h>
#include <sh4zam/shz_scalar.h>
#include <sh4zam/shz_trig.h>
#include <sh4zam/shz_vector.h>
#include <sh4zam/shz_xmtrx.h>

/* the matrix stack's room and depth, in matrices */
extern Sint32 _max_stack_size_;
extern Sint32 _stack_size_;

/* the helpers cast an NJS_MATRIX pointer to shz_mat4x4_t *, and a pointer
 * into a matrix to shz_vec4_t *. zam_store_vec3 converts an shz_vec3_t to an
 * NJS_POINT3 by value. each SH4ZAM type must have the size of what it stands
 * for, and the two the helpers point at no greater alignment. njtypes.h says
 * what keeps a caller's matrix 8-byte aligned */
_Static_assert(sizeof(shz_mat4x4_t) == sizeof(NJS_MATRIX));
_Static_assert(_Alignof(shz_mat4x4_t) <= _Alignof(NJS_MATRIX));
_Static_assert(sizeof(shz_vec3_t) == sizeof(NJS_POINT3));
_Static_assert(sizeof(shz_vec4_t) == 4 * sizeof(Float));
_Static_assert(_Alignof(shz_vec4_t) <= _Alignof(Float));

/* p's x, y and z as an SH4ZAM vector. all three must be set. the helper
 * reads them as p's members, where SH4ZAM's shz_vec3_from and
 * shz_vec3_deref read *p whole. read whole, GCC copies some callers'
 * vectors to the stack before it reads them, player_collide_world's among
 * them. and where GCC can't prove a member set, its warning names the
 * caller's variable. read whole, GCC misses some such members, and names
 * the others by the numbers of SH4ZAM's unnamed unions, which move whenever
 * a declaration is added above */
ALWAYS_INLINE shz_vec3_t zam_load_vec3(const NJS_POINT3 *p)
{
    return shz_vec3_init(p->x, p->y, p->z);
}

/* p's x, y and z, with w as the fourth component */
ALWAYS_INLINE shz_vec4_t zam_load_vec4(const NJS_POINT3 *p, Float w)
{
    return shz_vec4_init(p->x, p->y, p->z, w);
}

/* store v in p's x, y and z */
ALWAYS_INLINE void zam_store_vec3(NJS_POINT3 *p, shz_vec3_t v)
{
    *p = shz_vec3_to(NJS_POINT3, v);
}

/* _builtin_fsrra and zam_fsca run FSRRA and FSCA through SH4ZAM's SH-4 back
 * end, whatever the argument, as SHC's intrinsics run the instructions.
 * SH4ZAM's public entries take another path for a constant:
 * shz_inv_sqrtf_fsrra takes a constant's 1 / sqrt(n), and shz_sincosu16 a
 * constant Angle's sine and cosine, by GCC's builtins, which make dc folds
 * as it compiles, rounding to nearest, where the instruction gives its
 * approximation.
 *
 * the helpers' square roots, and those of the port's C that includes this
 * header, call shz_sqrtf_sh4, the back end's FSQRT. the public shz_sqrtf
 * tests __builtin_constant_p first. make dc's link weighs that test when it
 * inlines, and with it seven images' code grows by 692 bytes in all */
ALWAYS_INLINE Float _builtin_fsrra(Float n)
{
    return shz_inv_sqrtf_fsrra_sh4(n);
}

/* FSCA's sine and cosine of ang. FSCA reads only FPUL's low 16 bits, 65536
 * to a full turn, so the conversion to uint16_t changes no bit it reads. GCC
 * still writes an EXTU.W for the conversion ahead of some FSCAs */
ALWAYS_INLINE shz_sincos_t zam_fsca(Angle ang)
{
    return shz_sincosu16_sh4((uint16_t)ang);
}

ALWAYS_INLINE void _builtin_fsca(Angle ang, Float *sin, Float *cos)
{
    shz_sincos_t pair = zam_fsca(ang);

    *sin = pair.sin;
    *cos = pair.cos;
}

/* SH4ZAM's XMTRX entries take a stack slot as an shz_mat4x4_t. each slot
 * lies on 32, two whole lines of the operand cache: src/main.c aligns
 * matrix_stack to 32, njInitMatrix puts the stack's base there, and
 * njClearMatrix and njSetCamera put the top back on it. the push and the pop
 * move the top by whole matrices of 64 bytes, and src/system/present.c puts
 * back a top it read. so the push stores XMTRX by SH4ZAM's store of a matrix
 * on 32, whose MOVCA.Ls claim each slot's two lines without reading them from
 * memory. on a top off 32, a claimed line would hold bytes past the slot,
 * which the store leaves undefined. a build without NDEBUG traps on one.
 *
 * the push loads m by pairs where m is 8-byte aligned, as the shipped body
 * does. it loads single floats where m isn't */
ALWAYS_INLINE Bool zam_njPushMatrix(NJS_MATRIX *m)
{
    NJS_MATRIX *top = _nj_current_matrix_ptr_;

    if (_stack_size_ >= _max_stack_size_) {
        return FALSE;
    }
    assert((uintptr_t)top % 32 == 0);
    _stack_size_++;
    shz_xmtrx_store_aligned32_4x4((shz_mat4x4_t *)top);
    _nj_current_matrix_ptr_ = top + 1;
    if (m == NULL) {
        shz_xmtrx_store_aligned32_4x4((shz_mat4x4_t *)(top + 1));
    } else {
        shz_xmtrx_load_unaligned_4x4(*m);
    }
    return TRUE;
}

/* the pop refuses an n of the depth or more. the shipped body refuses the
 * depth alone, and takes the top below the stack's base for a greater n,
 * where the next push's MOVCA.Ls would claim lines the stack doesn't own.
 * the depth lies from 0 to the stack's room, below 2^31, so for an n below
 * 2^31 the depth less n is above 0 exactly where n is below the depth. for a
 * constant n, GCC drops the test of n's sign, and the test of the difference
 * takes one instruction more than the shipped body's DT, where a test of n
 * against the depth takes two */
ALWAYS_INLINE Bool zam_njPopMatrix(Uint32 n)
{
    Sint32 depth = (Sint32)((Uint32)_stack_size_ - n);

    if ((Sint32)n < 0 || depth <= 0) {
        return FALSE;
    }
    _stack_size_ = depth;
    _nj_current_matrix_ptr_ -= n;
    shz_xmtrx_load_4x4((const shz_mat4x4_t *)_nj_current_matrix_ptr_);
    return TRUE;
}
#ifndef __OPTIMIZE_SIZE__
ZAM_ASSERT_COMPATIBLE(njPopMatrix);
#define njPopMatrix(n) zam_njPopMatrix(n)
#endif

/* faster: inline NULL-matrix identity init directly into callers; non-NULL
 * matrices stay out of line to avoid bloating callers with 64-byte copies */
ALWAYS_INLINE void zam_njUnitMatrix(NJS_MATRIX *m)
{
    if (m == NULL) {
        shz_xmtrx_init_identity();
    } else {
        (njUnitMatrix)(m);
    }
}
ZAM_ASSERT_COMPATIBLE(njUnitMatrix);

/* with m in memory, the shipped body runs four FIPRs. each takes
 * (x, y, z, 1) first and a column of m second. SH4ZAM's transform of that
 * vector by m orders them the same way. the helper calls the SH-4 back end's
 * transform, which is always_inline. the public shz_mat4x4_transform_vec4
 * forwards to it but is only inline. GCC may leave a call of that one out of
 * line.
 *
 * m must be 8-byte aligned, as an shz_mat4x4_t is. a build without NDEBUG
 * traps on one that isn't */
ALWAYS_INLINE void zam_njTranslate(NJS_MATRIX *m, Float x, Float y, Float z)
{
    shz_vec4_t moved;

    if (m == NULL) {
        shz_xmtrx_translate(x, y, z);
        return;
    }
    assert((uintptr_t)m % 8 == 0);
    moved = shz_mat4x4_transform_vec4_sh4((const shz_mat4x4_t *)m,
                                          shz_vec4_init(x, y, z, 1.0F));
    shz_vec4_deref(&(*m)[12]) = moved;
}
ZAM_ASSERT_COMPATIBLE(njTranslate);
#define njTranslate(m, x, y, z) zam_njTranslate(m, x, y, z)

ALWAYS_INLINE void zam_njTranslateV(NJS_MATRIX *m, NJS_VECTOR *v)
{
    shz_vec3_t by = zam_load_vec3(v);

    zam_njTranslate(m, by.x, by.y, by.z);
}
ZAM_ASSERT_COMPATIBLE(njTranslateV);
#define njTranslateV(m, v) zam_njTranslateV(m, v)

/* m need only be 4-byte aligned: shz_vec4_t aligns to 4 */
ALWAYS_INLINE void zam_njScale(NJS_MATRIX *m, Float sx, Float sy, Float sz)
{
    if (m == NULL) {
        shz_xmtrx_scale(sx, sy, sz);
        return;
    }
    shz_vec4_deref(&(*m)[0]) = shz_vec4_scale(shz_vec4_deref(&(*m)[0]), sx);
    shz_vec4_deref(&(*m)[4]) = shz_vec4_scale(shz_vec4_deref(&(*m)[4]), sy);
    shz_vec4_deref(&(*m)[8]) = shz_vec4_scale(shz_vec4_deref(&(*m)[8]), sz);
}

ALWAYS_INLINE void zam_njScaleV(NJS_MATRIX *m, NJS_VECTOR *v)
{
    shz_vec3_t by = zam_load_vec3(v);

    zam_njScale(m, by.x, by.y, by.z);
}

/* as in zam_njTranslate, m must be 8-byte aligned, and the transform is the
 * back end's */
ALWAYS_INLINE void zam_njCalcPoint(NJS_MATRIX *m, NJS_POINT3 *ps,
                                   NJS_POINT3 *pd)
{
    shz_vec4_t point = zam_load_vec4(ps, 1.0F);

    if (m == NULL) {
        point = shz_xmtrx_transform_vec4(point);
    } else {
        assert((uintptr_t)m % 8 == 0);
        point = shz_mat4x4_transform_vec4_sh4((const shz_mat4x4_t *)m, point);
    }
    zam_store_vec3(pd, point.xyz);
}
ZAM_ASSERT_COMPATIBLE(njCalcPoint);
#define njCalcPoint(m, ps, pd) zam_njCalcPoint(m, ps, pd)

/* faster: inline XMTRX vector transform directly into callers; non-NULL
 * matrices stay out of line */
ALWAYS_INLINE void zam_njCalcVector(NJS_MATRIX *m, NJS_VECTOR *vs,
                                    NJS_VECTOR *vd)
{
    if (m == NULL) {
        shz_vec3_t out = shz_xmtrx_transform_vec4(zam_load_vec4(vs, 0.0F)).xyz;

        if (_nj_matrix_flag_) {
            out = shz_vec3_normalize_safe(out);
        }
        zam_store_vec3(vd, out);
    } else {
        (njCalcVector)(m, vs, vd);
    }
}
ZAM_ASSERT_COMPATIBLE(njCalcVector);

ALWAYS_INLINE void zam_njAddVector(NJS_VECTOR *vd, NJS_VECTOR *vs)
{
    zam_store_vec3(vd, shz_vec3_add(zam_load_vec3(vs), zam_load_vec3(vd)));
}
ZAM_ASSERT_COMPATIBLE(njAddVector);

ALWAYS_INLINE void zam_njSubVector(NJS_VECTOR *vd, NJS_VECTOR *vs)
{
    zam_store_vec3(vd, shz_vec3_sub(zam_load_vec3(vd), zam_load_vec3(vs)));
}
ZAM_ASSERT_COMPATIBLE(njSubVector);

/* the helper reads m[12] to m[14] as Floats. at -Os, GCC would copy them as
 * one shz_vec3_t through the stack, by two calls of libgcc's __movmemSI12_i4.
 * it would do so in a caller whose *p stays in memory */
ALWAYS_INLINE void zam_njGetTranslation(NJS_MATRIX *m, NJS_POINT3 *p)
{
    if (m == NULL) {
        zam_store_vec3(p, shz_xmtrx_get_translation());
    } else {
        zam_store_vec3(p, shz_vec3_init((*m)[12], (*m)[13], (*m)[14]));
    }
}
ZAM_ASSERT_COMPATIBLE(njGetTranslation);
#define njGetTranslation(m, p) zam_njGetTranslation(m, p)

ALWAYS_INLINE Float zam_njInnerProduct(NJS_VECTOR *v1, NJS_VECTOR *v2)
{
    return shz_vec3_dot(zam_load_vec3(v1), zam_load_vec3(v2));
}
ZAM_ASSERT_COMPATIBLE(njInnerProduct);
#define njInnerProduct(v1, v2) zam_njInnerProduct(v1, v2)

ALWAYS_INLINE Float zam_njScalor(NJS_VECTOR *v)
{
    return shz_sqrtf_sh4(shz_vec3_magnitude_sqr(zam_load_vec3(v)));
}
ZAM_ASSERT_COMPATIBLE(njScalor);
#define njScalor(v) zam_njScalor(v)

ALWAYS_INLINE Float zam_njScalor2(NJS_VECTOR *v)
{
    return shz_vec3_magnitude_sqr(zam_load_vec3(v));
}
ZAM_ASSERT_COMPATIBLE(njScalor2);
#define njScalor2(v) zam_njScalor2(v)

/* faster: inline cross product lets callers that discard the returned length
 * dead-code-eliminate the FIPR and FSQRT completely */
ALWAYS_INLINE Float zam_njOuterProduct(NJS_VECTOR *v1, NJS_VECTOR *v2,
                                       NJS_VECTOR *ov)
{
    shz_vec3_t out = shz_vec3_cross(zam_load_vec3(v1), zam_load_vec3(v2));

    zam_store_vec3(ov, out);
    return shz_sqrtf_sh4(shz_vec3_magnitude_sqr(out));
}
ZAM_ASSERT_COMPATIBLE(njOuterProduct);
#define njOuterProduct(v1, v2, ov) zam_njOuterProduct(v1, v2, ov)

/* faster: inline FIPR squared distance with FSQRT */
ALWAYS_INLINE Float zam_njDistanceP2P(NJS_POINT3 *p1, NJS_POINT3 *p2)
{
    return shz_sqrtf_sh4(
        shz_vec3_distance_sqr(zam_load_vec3(p1), zam_load_vec3(p2)));
}
ZAM_ASSERT_COMPATIBLE(njDistanceP2P);
#define njDistanceP2P(p1, p2) zam_njDistanceP2P(p1, p2)

/* the length returned is the squared length times FSRRA's 1 / sqrt of it, as
 * the shipped body computes it */
ALWAYS_INLINE Float zam_njUnitVector(NJS_VECTOR *v)
{
    shz_vec3_t unscaled = zam_load_vec3(v);
    Float squared = shz_vec3_magnitude_sqr(unscaled);
    Float scale = _builtin_fsrra(squared);

    zam_store_vec3(v, shz_vec3_scale(unscaled, scale));
    return squared * scale;
}
ZAM_ASSERT_COMPATIBLE(njUnitVector);
#define njUnitVector(v) zam_njUnitVector(v)

ALWAYS_INLINE Float zam_njSqrt(Float n)
{
    return n < 0.0F ? -shz_sqrtf_sh4(-n) : shz_sqrtf_sh4(n);
}
ZAM_ASSERT_COMPATIBLE(njSqrt);
#define njSqrt(n) zam_njSqrt(n)

ALWAYS_INLINE Float zam_njInvertSqrt(Float n)
{
    return n < 0.0F ? -_builtin_fsrra(-n) : _builtin_fsrra(n);
}
ZAM_ASSERT_COMPATIBLE(njInvertSqrt);
#define njInvertSqrt(n) zam_njInvertSqrt(n)

/* the shipped njSin and njCos run FSCA too, so a C call gets their bits */
ALWAYS_INLINE Float zam_njSin(Angle n)
{
    return zam_fsca(n).sin;
}
ZAM_ASSERT_COMPATIBLE(njSin);
#define njSin(n) zam_njSin(n)

ALWAYS_INLINE Float zam_njCos(Angle n)
{
    return zam_fsca(n).cos;
}
ZAM_ASSERT_COMPATIBLE(njCos);
#define njCos(n) zam_njCos(n)

/* FSCA's sine times SH4ZAM's shz_invf of its cosine: FSRRA of the cosine's
 * square, with the cosine's sign put back. that lies within 2^-20 of the
 * shipped body's FDIV, as SH4ZAM's shz_sincos_tanf takes it. FSCA's cosine is
 * 0 or of magnitude 9.5e-5 or more, which FSRRA's range of 2^-63 to 2^64
 * holds. at a quarter turn it is +0, so the tangent is an infinity of the
 * sine's sign, as FDIV gives */
ALWAYS_INLINE Float zam_njTan(Angle n)
{
    return shz_sincos_tanf(zam_fsca(n));
}
ZAM_ASSERT_COMPATIBLE(njTan);
#define njTan(n) zam_njTan(n)

/* n rounded toward zero by SH4ZAM's shz_truncf, FTRC and FLOAT, where the
 * shipped body takes the runtime's floorf of n's magnitude, negated for n
 * below 0. shz_truncf returns a float of magnitude 2^23 or more, an
 * integer, as it is, and an infinity, and a NaN too, since make dc's >=
 * holds for one under -mno-ieee. the shipped body differs in three ways: it
 * gives -0 for n between -1 and 0, where FLOAT gives +0; the runtime's
 * floorf gives 2^31 - 128 for a magnitude from 2^31 to 2^32 (mathf.h); and
 * it sets errno for a NaN or an infinity. the game's calls convert the
 * result to an integer, compare it, or multiply or add it, so they read a
 * zero of either sign alike. they pass a stride, a scale, a count or a
 * frame, far below 2^31, and none reads errno */
ALWAYS_INLINE Float zam_njRoundOff(Float n)
{
    return shz_truncf(n);
}
ZAM_ASSERT_COMPATIBLE(njRoundOff);
#define njRoundOff(n) zam_njRoundOff(n)

/* the axes of njRotateX, njRotateY and njRotateZ, which engine/dc/ninja's
 * rotations turn about */
enum zam_axis { ZAM_X, ZAM_Y, ZAM_Z };

/* XMTRX = R * XMTRX, where R turns by ang about axis. SH4ZAM runs FSCA for
 * ang's sine and cosine, then two FTRVs. their products replace two of
 * XMTRX's columns, as the shipped bodies do with a null m */
ALWAYS_INLINE void zam_turn(enum zam_axis axis, Angle ang)
{
    switch (axis) {
    case ZAM_X:
        shz_xmtrx_rotate_x_u16((uint16_t)ang);
        break;
    case ZAM_Y:
        shz_xmtrx_rotate_y_u16((uint16_t)ang);
        break;
    case ZAM_Z:
        shz_xmtrx_rotate_z_u16((uint16_t)ang);
        break;
    }
}

/* faster: inline XMTRX single-axis turns directly into callers; non-NULL
 * matrices call out-of-line implementations in engine/dc/ninja/ */
ALWAYS_INLINE void zam_njRotateX(NJS_MATRIX *m, Angle ang)
{
    if (m == NULL) {
        zam_turn(ZAM_X, ang);
    } else {
        (njRotateX)(m, ang);
    }
}
ZAM_ASSERT_COMPATIBLE(njRotateX);

ALWAYS_INLINE void zam_njRotateY(NJS_MATRIX *m, Angle ang)
{
    if (m == NULL) {
        zam_turn(ZAM_Y, ang);
    } else {
        (njRotateY)(m, ang);
    }
}
ZAM_ASSERT_COMPATIBLE(njRotateY);

ALWAYS_INLINE void zam_njRotateZ(NJS_MATRIX *m, Angle ang)
{
    if (m == NULL) {
        zam_turn(ZAM_Z, ang);
    } else {
        (njRotateZ)(m, ang);
    }
}
ZAM_ASSERT_COMPATIBLE(njRotateZ);

#ifndef NINJA_ZAM_OUT_OF_LINE
#define njUnitMatrix(m) zam_njUnitMatrix(m)
#define njCalcVector(m, vs, vd) zam_njCalcVector(m, vs, vd)
#define njAddVector(vd, vs) zam_njAddVector(vd, vs)
#define njSubVector(vd, vs) zam_njSubVector(vd, vs)
#define njRotateX(m, ang) zam_njRotateX(m, ang)
#define njRotateY(m, ang) zam_njRotateY(m, ang)
#define njRotateZ(m, ang) zam_njRotateZ(m, ang)
#endif

/* m = R * m, as the shipped bodies turn a matrix in memory. m's two rows the
 * turn changes stand in for XMTRX's columns of the same numbers. the helper
 * puts those columns back after. the turn's FTRVs multiply XMTRX's other two
 * columns by zeros. so a NaN, an infinity or a zero's sign there still
 * reaches m, as in the shipped bodies */
ALWAYS_INLINE void zam_turn_rows(NJS_MATRIX *m, enum zam_axis axis, Angle ang)
{
    unsigned first = axis == ZAM_X ? 1 : 0;
    unsigned second = axis == ZAM_Z ? 1 : 2;
    shz_vec4_t *row_first = &shz_vec4_deref(&(*m)[4 * first]);
    shz_vec4_t *row_second = &shz_vec4_deref(&(*m)[4 * second]);
    shz_vec4_t keep_first = shz_xmtrx_read_col(first);
    shz_vec4_t keep_second = shz_xmtrx_read_col(second);

    shz_xmtrx_write_col(first, *row_first);
    shz_xmtrx_write_col(second, *row_second);
    zam_turn(axis, ang);
    *row_first = shz_xmtrx_read_col(first);
    *row_second = shz_xmtrx_read_col(second);
    shz_xmtrx_write_col(first, keep_first);
    shz_xmtrx_write_col(second, keep_second);
}

/* v turned by ang about axis: what njCalcVector gives, and njCalcPoint with
 * no move, on the unit matrix that njRotateX, njRotateY or njRotateZ(NULL,
 * ang) turns. SH4ZAM runs FSCA for ang's sine and cosine, and turns v by
 * FMULs and FMACs in registers, where the shipped calls turn XMTRX by FTRVs
 * and read it by FIPRs, each of which rounds its sum once. so a part lies
 * within 2^-20 of the largest of the turned vector's, not on its bits. a turn
 * of 0 gives v, as a window that skips the turn does, but for a zero's sign.
 * XMTRX and the matrix stack stay as they are */
ALWAYS_INLINE shz_vec3_t zam_turned(enum zam_axis axis, shz_vec3_t v, Angle ang)
{
    shz_sincos_t pair = zam_fsca(ang);

    switch (axis) {
    case ZAM_X:
        return shz_vec3_rotate_x_(v, pair);
    case ZAM_Y:
        return shz_vec3_rotate_y_(v, pair);
    default:
        return shz_vec3_rotate_z_(v, pair);
    }
}

/* XMTRX = Ry * Rx * Rz * XMTRX, where Rz turns by angz about z, Rx by angx
 * about x and Ry by angy about y: njRotateZ, njRotateX and njRotateY of a
 * null m, in that order. SH4ZAM's fused turn runs three FSCAs, and three
 * FTRVs of the turns' product, where the three calls run two FTRVs each. a
 * float lies within 2^-18 of the largest of its row's, not on its bits. its
 * last FRCHG makes the result XMTRX, so FPSCR.FR comes back flipped, as
 * njRotateXYZ's and njRotateZXY's does. where all three angles are 0, XMTRX
 * stays as it is and FR as it was. one 0 among others turns by 0, where the
 * calls skip a turn of 0, so an infinity in XMTRX can meet the turn's zero
 * there and give a NaN */
ALWAYS_INLINE void zam_turn_zxy(Angle angz, Angle angx, Angle angy)
{
    if ((angz | angx | angy) != 0) {
        shz_xmtrx_rotate_zxy_u16((uint16_t)angz, (uint16_t)angx,
                                 (uint16_t)angy);
    }
}

/* Out-of-line SH4ZAM vector turn/place and paired-FTRV point batch kernels
 * implemented in engine/dc/turn.c and engine/dc/xmtrx.c. Included from their
 * canonical headers so GCC checks every caller against the exact prototype
 * the definition compiles with. */
#include "../../engine/dc/turn.h"
#include "../../engine/dc/xmtrx.h"

#endif
