#if REGION <= REGION_JAPAN
/* the motion steps and the shape steps, their interpolations, linear and along
 * a Catmull-Rom spline, and their tables, with njInitShape and
 * njSetMotionCallback */
#include <ninja.h>
#include <sg_xpt.h>
#ifdef DREAMCAST
#ifdef NONMATCHING
#include "ninja/njmotion_zam.h"
#endif
#endif

/* an Angle's full turn, and half of it */
enum { TURN = 65536, HALF_TURN = TURN / 2 };

/* set *index to the last of count keys whose keyframe is at most the motion's
 * frame. the frame is truncated and compared unsigned. *index is 0 where no
 * keyframe after the first is at most the frame. the keys must be in frame
 * order, and count at least 1. keys holds NJS_MKEY_F or NJS_MKEY_A, both 16
 * bytes with the keyframe first */
static void find_motion_key(void *keys, Uint32 count, Uint32 *index)
{
    Uint32 low = 0;
    Uint32 frame = (Sint32)_nj_motion_data_info_.frame;
    Uint32 middle;
    Uint32 key;

    while (count - low - 1 > 0) {
        middle = (count + low) >> 1;
        key = ((const NJS_MKEY_F *)keys)[middle].keyframe;
        if (frame >= key) {
            low = middle;
        } else {
            count = middle;
        }
    }
    *index = low;
}
#else
/* the motion steps and the shape steps, their interpolations, linear and along
 * a Catmull-Rom spline, and their tables, with njInitShape and
 * njSetMotionCallback. the March 1999 Ninja's: each interpolation divides by
 * the span between its keys, and the steps find their key inline */
#include <ninja.h>
#include <sg_xpt.h>
#ifdef DREAMCAST
#ifdef NONMATCHING
/* faster: include SH4ZAM FIPR dot/weight helpers for US/EU motion */
#include "ninja/njmotion_zam.h"
#endif
#endif

/* the node steps, by the count of factors in an entry; the shape node steps,
 * by _nj_mot_shape_data_cnt_; and the interpolations of each table: the
 * straight line, then the curve */
#define NODE_STEPS 5
#define SHAPE_STEPS 4
#define INTERPOLATIONS 2
/* half a turn and a whole turn, as Angles count them */
#define HALF_TURN 0x8000
#define TURN 0x10000
/* the squared length a blended normal must pass to be scaled to length 1 */
#define MIN_LENGTH2 0.00001F
/* the floats a key's vertex takes: a point's or a normal's three */
#define SHAPE_VECTOR 3
#endif

#if REGION <= REGION_JAPAN
/* find_motion_key for shape keys, at the shape motion's frame */
static void find_shape_motion_key(NJS_MKEY_P *keys, Uint32 count, Uint32 *index)
{
    Uint32 low = 0;
    Uint32 frame = (Sint32)_nj_shape_data_info_.frame;
    Uint32 middle;
    Uint32 key;

    while (count - low - 1 > 0) {
        middle = (count + low) >> 1;
        key = keys[middle].keyframe;
        if (frame >= key) {
            low = middle;
        } else {
            count = middle;
        }
    }
    *index = low;
}
#else
static void linear_floats(NJS_MKEY_F *keys, Uint32 index, Uint32 nb,
                          Float *out);
static void linear_angles(NJS_MKEY_A *keys, Uint32 index, Uint32 nb,
                          Angle *out);
static void overhauser_floats(NJS_MKEY_F *keys, Uint32 index, Uint32 nb,
                              Float *out);
static void overhauser_angles(NJS_MKEY_A *keys, Uint32 index, Uint32 nb,
                              Angle *out);
static void spline_shape(NJS_OBJECT *object);
static void linear_shape(NJS_OBJECT *object);
static void motion_data0(NJS_OBJECT *object);
static void motion_data1(NJS_OBJECT *object);
static void motion_data2(NJS_OBJECT *object);
static void motion_data3(NJS_OBJECT *object);
static void motion_data4(NJS_OBJECT *object);
static void shape_data0(NJS_OBJECT *object);
static void shape_data1(NJS_OBJECT *object);
static void shape_data2(NJS_OBJECT *object);
static void linear_angles_short(NJS_MKEY_A *keys, Uint32 index, Uint32 nb,
                                Angle *out);

/* the member exports these names. each step does for an NJS_OBJECT what its
 * chunk counterpart, named with Cnk after nj, does for a chunk object. where a
 * chunk step works on the current matrix, these pass _nj_motion_data_info_.m
 * to njTranslate, njRotateXYZ, njRotateZXY and njScale.
 *
 * _nj_motion_data_func_table_ holds the node steps, indexed by the count of
 * factors in an entry. _nj_shape_data_func_table_ holds the shape node steps,
 * indexed by _nj_mot_shape_data_cnt_. the steps at SHAPE_POINTS and
 * SHAPE_NORMALS take an entry of one factor. the step at their sum takes an
 * entry of two.
 *
 * each interpolation table holds a straight line at 0 and an Overhauser curve
 * at 1. the angle tables hold overhauser_angles at 1, where the chunk angle
 * tables hold the straight line twice.
 * _nj_motion_int_a_func_table_old_'s straight line is linear_angles_short,
 * which blends as njCnkLinearMotionAOld does */
/* NOLINTBEGIN(misc-use-internal-linkage) */
void (*_nj_motion_data_func_table_[NODE_STEPS])(NJS_OBJECT *object) = {
    motion_data0, motion_data1, motion_data2, motion_data3, motion_data4,
};
void (*_nj_shape_data_func_table_[SHAPE_STEPS])(NJS_OBJECT *object) = {
    shape_data0, shape_data1, shape_data1, shape_data2};
void (*_nj_motion_int_f_func_table_[INTERPOLATIONS])(NJS_MKEY_F *keys,
                                                     Uint32 index, Uint32 nb,
                                                     Float *out) = {
    linear_floats, overhauser_floats};
void (*_nj_motion_int_a_func_table_[INTERPOLATIONS])(NJS_MKEY_A *keys,
                                                     Uint32 index, Uint32 nb,
                                                     Angle *out) = {
    linear_angles, overhauser_angles};
void (*_nj_shape_int_func_table_[INTERPOLATIONS])(NJS_OBJECT *object) = {
    linear_shape, spline_shape};
void (*_nj_motion_int_a_func_table_old_[INTERPOLATIONS])(
    NJS_MKEY_A *keys, Uint32 index, Uint32 nb,
    Angle *out) = {linear_angles_short, overhauser_angles};
/* NOLINTEND(misc-use-internal-linkage) */
#endif

#if REGION <= REGION_JAPAN
/* interpolate key index's three values linearly toward the next key's, into
 * out. the key after the last is the first. the weight t is the motion's frame
 * less the key's keyframe. where span, the next keyframe less the key's, is
 * above 0, t is then multiplied by an approximate 1 / span: FSRRA's
 * 1 / sqrt(span), squared */
static void linear_vector(NJS_MKEY_F *keys, Uint32 index, Uint32 count,
                          Float *out)
{
    NJS_MKEY_F *key = &keys[index];
    NJS_MKEY_F *next = keys;
    Float *a;
    Float *b;
    Float t;
    Float rest;
    Float inverse;
    Float x;
    Float y;
    Float z;
    Float term;
    Sint32 span;

    if (index + 1 < count) {
        next = key + 1;
    }
    t = _nj_motion_data_info_.frame - (Float)(Sint32)key->keyframe;
    span = (Sint32)next->keyframe - (Sint32)key->keyframe;
    if (span > 0) {
        inverse = (Float)span;
        inverse = _builtin_fsrra(inverse);
        inverse *= inverse;
        t *= inverse;
    }
    rest = 1.0F;
    rest -= t;
    a = key->key;
    b = next->key;
    x = *a++ * rest;
    term = *b++;
    term *= t;
    x += term;
    y = *a++;
    y *= rest;
    term = *b++;
    term *= t;
    y += term;
    z = *a;
    z *= rest;
    term = *b;
    term *= t;
    z += term;
    out += 3;
    *--out = z;
    *--out = y;
    *--out = x;
}
#else
/* the interpolations, as njCnkMotSrc's njCnkLinearMotionF and
 * njCnkOverhauserMotionF are. an angle is blended as a float, then truncated
 * toward 0 */
static void linear_floats(NJS_MKEY_F *keys, Uint32 index, Uint32 nb, Float *out)
{
#ifdef DREAMCAST
#ifdef NONMATCHING
    /* faster: branch wrap avoids __udivsi3 modulo and shz_divf_fsrra replaces
     * FDIV; span > 0 guarantees a positive denominator */
    {
        NJS_MKEY_F *key = &keys[index];
        NJS_MKEY_F *next = &keys[index + 1 < nb ? index + 1 : 0];
        Sint32 span = (Sint32)(next->keyframe - key->keyframe);
        Float t = _nj_motion_data_info_.frame - (Float)key->keyframe;
        Float s;

        if (span > 0) {
            t = shz_divf_fsrra(t, (Float)span);
        }
        s = 1.0F - t;
        out[0] = (key->key[0] * s) + (next->key[0] * t);
        out[1] = (key->key[1] * s) + (next->key[1] * t);
        out[2] = (key->key[2] * s) + (next->key[2] * t);
        return;
    }
#endif
#endif
    /* @hack spelling: the divisor picked from an array of 1 and the span,
     * where a conditional would do */
    Float divisor[2] = {1.0F, 1.0F};
    NJS_MKEY_F *key = &keys[index];
    NJS_MKEY_F *next = &keys[(index + 1) % nb];
    Float t;
    Float s;

    divisor[1] = (Float)(next->keyframe - key->keyframe);
    t = (_nj_motion_data_info_.frame - (Float)key->keyframe) /
        divisor[(Sint32)(next->keyframe - key->keyframe) > 0];
    s = 1.0F - t;
    out[0] = (key->key[0] * s) + (next->key[0] * t);
    out[1] = (key->key[1] * s) + (next->key[1] * t);
    out[2] = (key->key[2] * s) + (next->key[2] * t);
}
#endif

#if REGION <= REGION_JAPAN
/* linear_vector for angles, each blended as a Float and truncated */
static void linear_angles(NJS_MKEY_A *keys, Uint32 index, Uint32 count,
                          Angle *out)
{
    NJS_MKEY_A *key = &keys[index];
    NJS_MKEY_A *next = keys;
    Float t;
    Float rest;
    Float inverse;
    Sint32 span;

    if (index + 1 < count) {
        next = key + 1;
    }
    t = _nj_motion_data_info_.frame - (Float)(Sint32)key->keyframe;
    span = (Sint32)next->keyframe - (Sint32)key->keyframe;
    if (span > 0) {
        inverse = (Float)span;
        inverse = _builtin_fsrra(inverse);
        inverse *= inverse;
        t *= inverse;
    }
    rest = 1.0F - t;
    out[0] = (Angle)(((Float)key->key[0] * rest) + ((Float)next->key[0] * t));
    out[1] = (Angle)(((Float)key->key[1] * rest) + ((Float)next->key[1] * t));
    out[2] = (Angle)(((Float)key->key[2] * rest) + ((Float)next->key[2] * t));
}

/* NOLINTBEGIN(clang-diagnostic-undefined-internal) */
static void weighted_sum(Float *a, Float *b, Float *c, Float *d, Float wa,
                         Float wb, Float wc, Float wd, Float *out);
static void weighted_sum_angles(Angle *a, Angle *b, Angle *c, Angle *d,
                                Float wa, Float wb, Float wc, Float wd,
                                Angle *out);
/* NOLINTEND(clang-diagnostic-undefined-internal) */

#ifdef NONMATCHING
#ifdef DREAMCAST
#else
/* njmotion_zam.h's weighted_sum_point for the native slice, whose
 * weighted_sum asm2c.py writes: the sum goes through a local */
static NJS_POINT3 weighted_sum_point(Float *a, Float *b, Float *c, Float *d,
                                     Float wa, Float wb, Float wc, Float wd)
{
    NJS_POINT3 sum;

    weighted_sum(a, b, c, d, wa, wb, wc, wd, &sum.x);
    return sum;
}
#endif
#endif

#ifdef NONMATCHING
#else
/* clang-format off */
#ifdef DREAMCAST
/* set out to wa * a + wb * b + wc * c + wd * d, where a to d are three Floats
 * each. the weights arrive in FV4. each component of out is one FIPR of them
 * with that component of a to d. SHC expands the body at each call. size=44
 * is its length in bytes. without it, SHC can write a literal pool ahead of
 * the expansion, behind a BRA that skips the pool, and the use-assembler-pools
 * patch refuses a pool so guarded */
/* @asm open: no inspect rule reads FV4 kept across its three FIPR FV4,FV0 */
#pragma inline_asm(weighted_sum(size=44))
static void weighted_sum(Float *a, Float *b, Float *c, Float *d, Float wa,
                         Float wb, Float wc, Float wd, Float *out)
{
        MOV.L       @R15,R1
        FMOV.S      @R4+,FR0
        FMOV.S      @R5+,FR1
        FMOV.S      @R6+,FR2
        FMOV.S      @R7+,FR3
        FIPR        FV4,FV0
        FMOV.S      FR3,FR8
        FMOV.S      @R4+,FR0
        FMOV.S      @R5+,FR1
        FMOV.S      @R6+,FR2
        FMOV.S      @R7+,FR3
        FIPR        FV4,FV0
        FMOV.S      FR3,FR9
        FMOV.S      @R4+,FR0
        FMOV.S      @R5+,FR1
        FMOV.S      @R6+,FR2
        FMOV.S      @R7+,FR3
        FIPR        FV4,FV0
        ADD         #12,R1
        FMOV.S      FR3,@-R1
        FMOV.S      FR9,@-R1
        FMOV.S      FR8,@-R1
}

/* weighted_sum for angles. each angle is converted to a Float for its FIPR,
 * and each sum is truncated back. size=104 is the body's length, for the reason
 * weighted_sum gives */
/* @asm open: no inspect rule reads FV4 kept across its three FIPR FV4,FV0 */
#pragma inline_asm(weighted_sum_angles(size=104))
static void weighted_sum_angles(Angle *a, Angle *b, Angle *c, Angle *d,
                                Float wa, Float wb, Float wc, Float wd,
                                Angle *out)
{
        MOV.L       @R15,R1
        MOV.L       @R4+,R0
        LDS         R0,FPUL
        FLOAT       FPUL,FR0
        MOV.L       @R5+,R0
        LDS         R0,FPUL
        FLOAT       FPUL,FR1
        MOV.L       @R6+,R0
        LDS         R0,FPUL
        FLOAT       FPUL,FR2
        MOV.L       @R7+,R0
        LDS         R0,FPUL
        FLOAT       FPUL,FR3
        FIPR        FV4,FV0
        FMOV.S      FR3,FR8
        MOV.L       @R4+,R0
        LDS         R0,FPUL
        FLOAT       FPUL,FR0
        MOV.L       @R5+,R0
        LDS         R0,FPUL
        FLOAT       FPUL,FR1
        MOV.L       @R6+,R0
        LDS         R0,FPUL
        FLOAT       FPUL,FR2
        MOV.L       @R7+,R0
        LDS         R0,FPUL
        FLOAT       FPUL,FR3
        FIPR        FV4,FV0
        FMOV.S      FR3,FR9
        MOV.L       @R4,R0
        LDS         R0,FPUL
        FLOAT       FPUL,FR0
        MOV.L       @R5,R0
        LDS         R0,FPUL
        FLOAT       FPUL,FR1
        MOV.L       @R6,R0
        LDS         R0,FPUL
        FLOAT       FPUL,FR2
        MOV.L       @R7,R0
        LDS         R0,FPUL
        FLOAT       FPUL,FR3
        FIPR        FV4,FV0
        ADD         #12,R1
        FTRC        FR3,FPUL
        STS         FPUL,R0
        MOV.L       R0,@-R1
        FTRC        FR9,FPUL
        STS         FPUL,R0
        MOV.L       R0,@-R1
        FTRC        FR8,FPUL
        STS         FPUL,R0
        MOV.L       R0,@-R1
}
#endif
/* clang-format on */
#endif
#else
static void linear_angles(NJS_MKEY_A *keys, Uint32 index, Uint32 nb, Angle *out)
{
#ifdef DREAMCAST
#ifdef NONMATCHING
    /* faster: branch wrap avoids __udivsi3 modulo and shz_divf_fsrra replaces
     * FDIV; span > 0 guarantees a positive denominator */
    {
        NJS_MKEY_A *key = &keys[index];
        NJS_MKEY_A *next = &keys[index + 1 < nb ? index + 1 : 0];
        Sint32 span = (Sint32)(next->keyframe - key->keyframe);
        Float t = _nj_motion_data_info_.frame - (Float)key->keyframe;
        Float s;

        if (span > 0) {
            t = shz_divf_fsrra(t, (Float)span);
        }
        s = 1.0F - t;
        out[0] = (Angle)(((Float)key->key[0] * s) + ((Float)next->key[0] * t));
        out[1] = (Angle)(((Float)key->key[1] * s) + ((Float)next->key[1] * t));
        out[2] = (Angle)(((Float)key->key[2] * s) + ((Float)next->key[2] * t));
        return;
    }
#endif
#endif
    /* @hack spelling: the divisor picked from an array of 1 and the span,
     * where a conditional would do */
    Float divisor[2] = {1.0F, 1.0F};
    NJS_MKEY_A *key = &keys[index];
    NJS_MKEY_A *next = &keys[(index + 1) % nb];
    Float t;
    Float s;

    divisor[1] = (Float)(next->keyframe - key->keyframe);
    t = (_nj_motion_data_info_.frame - (Float)key->keyframe) /
        divisor[(Sint32)(next->keyframe - key->keyframe) > 0];
    s = 1.0F - t;
    out[0] = (Angle)(((Float)key->key[0] * s) + ((Float)next->key[0] * t));
    out[1] = (Angle)(((Float)key->key[1] * s) + ((Float)next->key[1] * t));
    out[2] = (Angle)(((Float)key->key[2] * s) + ((Float)next->key[2] * t));
}
#endif

#if REGION <= REGION_JAPAN
/* interpolate key index's three values along a Catmull-Rom spline, into out.
 * the spline runs through the key before key index, the key and the two after
 * it, and t is as linear_vector forms it. the key before the first is the last,
 * and each key past the last is the first */
static void cubic_vector(NJS_MKEY_F *keys, Uint32 index, Uint32 count,
                         Float *out)
{
    NJS_MKEY_F *key;
    NJS_MKEY_F *before;
    NJS_MKEY_F *next;
    NJS_MKEY_F *after;
    Float t;
    Float square;
    Float cube;
    Float inverse;
    Float wa;
    Float wb;
    Float wc;
    Float wd;
    Float *pa;
    Float *pb;
    Float *pc;
    Float *pd;
    Sint32 span;

    key = &keys[index];
    before = &keys[count - 1];
    if (index > 0) {
        before = key - 1;
    }
    next = keys;
    after = keys;
    if (index + 1 < count) {
        next = key + 1;
    }
    if (index + 2 < count) {
        after = next + 1;
    }
    t = _nj_motion_data_info_.frame - (Float)(Sint32)key->keyframe;
    span = (Sint32)next->keyframe - (Sint32)key->keyframe;
    if (span > 0) {
        inverse = (Float)span;
        inverse = _builtin_fsrra(inverse);
        inverse *= inverse;
        t *= inverse;
    }
    square = t * t;
    cube = square * t;
    wa = ((2.0F * square) - t - cube) * 0.5F;
    wb = (1.5F * cube) - (2.5F * square) + 1.0F;
    wc = (0.5F * t) - (1.5F * cube) + (2.0F * square);
    wd = (cube - square) * 0.5F;
    /* @hack spelling: the four keys' values passed through pa to pd; passed
     * directly, SHC saves R11 as well, the function runs 4 bytes long and 108
     * of 118 words differ */
    pa = before->key;
    pb = key->key;
    pc = next->key;
    pd = after->key;
    weighted_sum(pa, pb, pc, pd, wa, wb, wc, wd, out);
}
#else
static void overhauser_floats(NJS_MKEY_F *keys, Uint32 index, Uint32 nb,
                              Float *out)
{
#ifdef DREAMCAST
#ifdef NONMATCHING
    /* faster: branch wraps avoid __udivsi3 modulos, shz_divf_fsrra replaces
     * FDIV, and weighted_sum evaluates the spline with FIPR */
    {
        Uint32 next_idx = index + 1 < nb ? index + 1 : 0;
        NJS_MKEY_F *before = &keys[index > 0 ? index - 1 : nb - 1];
        NJS_MKEY_F *key = &keys[index];
        NJS_MKEY_F *next = &keys[next_idx];
        NJS_MKEY_F *after = &keys[next_idx + 1 < nb ? next_idx + 1 : 0];
        Sint32 span = (Sint32)(next->keyframe - key->keyframe);
        Float t = _nj_motion_data_info_.frame - (Float)key->keyframe;
        Float t2;
        Float t3;
        Float w0;
        Float w1;
        Float w2;
        Float w3;

        if (span > 0) {
            t = shz_divf_fsrra(t, (Float)span);
        }
        t2 = t * t;
        t3 = t * t2;
        w0 = ((2.0F * t2) - t - t3) * 0.5F;
        w1 = (1.5F * t3) - (2.5F * t2) + 1.0F;
        w2 = (0.5F * t) - (1.5F * t3) + (2.0F * t2);
        w3 = (t3 - t2) * 0.5F;
        weighted_sum(before->key, key->key, next->key, after->key, w0, w1, w2,
                     w3, out);
        return;
    }
#endif
#endif
    /* @hack spelling: the divisor picked from an array of 1 and the span,
     * where a conditional would do */
    Float divisor[2] = {1.0F, 1.0F};
    NJS_MKEY_F *before = &keys[(index + nb - 1) % nb];
    NJS_MKEY_F *key = &keys[index];
    NJS_MKEY_F *next = &keys[(index + 1) % nb];
    NJS_MKEY_F *after = &keys[(index + 2) % nb];
    Float t;
    Float t2;
    Float t3;
    /* the Catmull-Rom weights of before, key, next and after */
    Float w0;
    Float w1;
    Float w2;
    Float w3;

    divisor[1] = (Float)(next->keyframe - key->keyframe);
    t = (_nj_motion_data_info_.frame - (Float)key->keyframe) /
        divisor[(Sint32)(next->keyframe - key->keyframe) > 0];
    t2 = t * t;
    t3 = t * t2;
    w0 = ((2.0F * t2) - t - t3) * 0.5F;
    w1 = (1.5F * t3) - (2.5F * t2) + 1.0F;
    w2 = (0.5F * t) - (1.5F * t3) + (2.0F * t2);
    w3 = (t3 - t2) * 0.5F;
    out[0] = (w0 * before->key[0]) + (w1 * key->key[0]) + (w2 * next->key[0]) +
             (w3 * after->key[0]);
    out[1] = (w0 * before->key[1]) + (w1 * key->key[1]) + (w2 * next->key[1]) +
             (w3 * after->key[1]);
    out[2] = (w0 * before->key[2]) + (w1 * key->key[2]) + (w2 * next->key[2]) +
             (w3 * after->key[2]);
}
#endif

#if REGION <= REGION_JAPAN
/* cubic_vector for angles, each blended as a Float and truncated */
static void cubic_angles(NJS_MKEY_A *keys, Uint32 index, Uint32 count,
                         Angle *out)
{
    NJS_MKEY_A *key;
    NJS_MKEY_A *before;
    NJS_MKEY_A *next;
    NJS_MKEY_A *after;
    Float t;
    Float square;
    Float cube;
    Float inverse;
    Float wa;
    Float wb;
    Float wc;
    Float wd;
    Angle *pa;
    Angle *pb;
    Angle *pc;
    Angle *pd;
    Sint32 span;

    key = &keys[index];
    before = &keys[count - 1];
    if (index > 0) {
        before = key - 1;
    }
    next = keys;
    after = keys;
    if (index + 1 < count) {
        next = key + 1;
    }
    if (index + 2 < count) {
        after = next + 1;
    }
    t = _nj_motion_data_info_.frame - (Float)(Sint32)key->keyframe;
    span = (Sint32)next->keyframe - (Sint32)key->keyframe;
    if (span > 0) {
        inverse = (Float)span;
        inverse = _builtin_fsrra(inverse);
        inverse *= inverse;
        t *= inverse;
    }
    square = t * t;
    cube = square * t;
    wa = ((2.0F * square) - t - cube) * 0.5F;
    wb = (1.5F * cube) - (2.5F * square) + 1.0F;
    wc = (0.5F * t) - (1.5F * cube) + (2.0F * square);
    wd = (cube - square) * 0.5F;
    /* @hack spelling: the four keys' values passed through pa to pd, as in
     * cubic_vector; passed directly, SHC saves R11 as well, the function runs 4
     * bytes long and 138 of 148 words differ */
    pa = before->key;
    pb = key->key;
    pc = next->key;
    pd = after->key;
    weighted_sum_angles(pa, pb, pc, pd, wa, wb, wc, wd, out);
}
#else
static void overhauser_angles(NJS_MKEY_A *keys, Uint32 index, Uint32 nb,
                              Angle *out)
{
#ifdef DREAMCAST
#ifdef NONMATCHING
    /* faster: branch wraps avoid __udivsi3 modulos, shz_divf_fsrra replaces
     * FDIV, and weighted_sum_angles evaluates the spline with FIPR */
    {
        Uint32 next_idx = index + 1 < nb ? index + 1 : 0;
        NJS_MKEY_A *before = &keys[index > 0 ? index - 1 : nb - 1];
        NJS_MKEY_A *key = &keys[index];
        NJS_MKEY_A *next = &keys[next_idx];
        NJS_MKEY_A *after = &keys[next_idx + 1 < nb ? next_idx + 1 : 0];
        Sint32 span = (Sint32)(next->keyframe - key->keyframe);
        Float t = _nj_motion_data_info_.frame - (Float)key->keyframe;
        Float t2;
        Float t3;
        Float w0;
        Float w1;
        Float w2;
        Float w3;

        if (span > 0) {
            t = shz_divf_fsrra(t, (Float)span);
        }
        t2 = t * t;
        t3 = t * t2;
        w0 = ((2.0F * t2) - t - t3) * 0.5F;
        w1 = (1.5F * t3) - (2.5F * t2) + 1.0F;
        w2 = (0.5F * t) - (1.5F * t3) + (2.0F * t2);
        w3 = (t3 - t2) * 0.5F;
        weighted_sum_angles(before->key, key->key, next->key, after->key, w0,
                            w1, w2, w3, out);
        return;
    }
#endif
#endif
    /* @hack spelling: the divisor picked from an array of 1 and the span,
     * where a conditional would do */
    Float divisor[2] = {1.0F, 1.0F};
    NJS_MKEY_A *before = &keys[(index + nb - 1) % nb];
    NJS_MKEY_A *key = &keys[index];
    NJS_MKEY_A *next = &keys[(index + 1) % nb];
    NJS_MKEY_A *after = &keys[(index + 2) % nb];
    Float t;
    Float t2;
    Float t3;
    /* the Catmull-Rom weights of before, key, next and after */
    Float w0;
    Float w1;
    Float w2;
    Float w3;

    divisor[1] = (Float)(next->keyframe - key->keyframe);
    t = (_nj_motion_data_info_.frame - (Float)key->keyframe) /
        divisor[(Sint32)(next->keyframe - key->keyframe) > 0];
    t2 = t * t;
    t3 = t * t2;
    w0 = ((2.0F * t2) - t - t3) * 0.5F;
    w1 = (1.5F * t3) - (2.5F * t2) + 1.0F;
    w2 = (0.5F * t) - (1.5F * t3) + (2.0F * t2);
    w3 = (t3 - t2) * 0.5F;
    out[0] = (Angle)((w0 * (Float)before->key[0]) + (w1 * (Float)key->key[0]) +
                     (w2 * (Float)next->key[0]) + (w3 * (Float)after->key[0]));
    out[1] = (Angle)((w0 * (Float)before->key[1]) + (w1 * (Float)key->key[1]) +
                     (w2 * (Float)next->key[1]) + (w3 * (Float)after->key[1]));
    out[2] = (Angle)((w0 * (Float)before->key[2]) + (w1 * (Float)key->key[2]) +
                     (w2 * (Float)next->key[2]) + (w3 * (Float)after->key[2]));
}
#endif

#if REGION <= REGION_JAPAN
void njMotionIntTranslate(NJS_OBJECT *obj)
{
    struct nj_motion_info *info = &_nj_motion_data_info_;
    Uint32 factor = info->factor;
    NJS_MKEY_F *keys = info->p[factor];
    Float *pos = obj->pos;
    Uint32 index;
    Uint32 count;
    Float value[3];
    Float x;
    Float y;
    Float z;

    if (keys) {
        count = info->nb[factor];
        find_motion_key(keys, count, &index);
        _nj_motion_int_f_func_(keys, index, count, value);
        pos = value;
    }
    x = *pos++;
    y = *pos++;
    z = *pos;
    njTranslate(info->m, x, y, z);
    info->factor = factor + 1;
}
#else
void njMotionIntTranslate(NJS_OBJECT *object)
{
    NJS_MKEY_F *keys;
    Uint32 nb;
    Uint32 frame;
    Uint32 lower;
    Uint32 upper;
    Uint32 middle;
    Float value[3];

    keys = _nj_motion_data_info_.p[_nj_motion_data_info_.factor];
    if (keys) {
        nb = _nj_motion_data_info_.nb[_nj_motion_data_info_.factor];
        lower = 0;
        upper = nb;
        frame = (Uint32)_nj_motion_data_info_.frame;
        while (upper - lower > 1) {
            middle = (lower + upper) >> 1;
            if (frame >= keys[middle].keyframe) {
                lower = middle;
            } else {
                upper = middle;
            }
        }
        _nj_motion_int_f_func_(keys, lower, nb, value);
        njTranslate(_nj_motion_data_info_.m, value[0], value[1], value[2]);
    } else {
        njTranslate(_nj_motion_data_info_.m, object->pos[0], object->pos[1],
                    object->pos[2]);
    }
    _nj_motion_data_info_.factor++;
}
#endif

#if REGION <= REGION_JAPAN
void njMotionIntScale(NJS_OBJECT *obj)
{
    struct nj_motion_info *info = &_nj_motion_data_info_;
    Uint32 factor = info->factor;
    NJS_MKEY_F *keys = info->p[factor];
    Float *scl = obj->scl;
    Uint32 index;
    Uint32 count;
    Float value[3];
    Float x;
    Float y;
    Float z;

    if (keys) {
        count = info->nb[factor];
        find_motion_key(keys, count, &index);
        _nj_motion_int_f_func_(keys, index, count, value);
        scl = value;
    }
    x = *scl++;
    y = *scl++;
    z = *scl;
    njScale(info->m, x, y, z);
    info->factor = factor + 1;
}
#else
void njMotionIntScale(NJS_OBJECT *object)
{
    NJS_MKEY_F *keys;
    Uint32 nb;
    Uint32 frame;
    Uint32 lower;
    Uint32 upper;
    Uint32 middle;
    Float value[3];

    keys = _nj_motion_data_info_.p[_nj_motion_data_info_.factor];
    if (keys) {
        nb = _nj_motion_data_info_.nb[_nj_motion_data_info_.factor];
        lower = 0;
        upper = nb;
        frame = (Uint32)_nj_motion_data_info_.frame;
        while (upper - lower > 1) {
            middle = (lower + upper) >> 1;
            if (frame >= keys[middle].keyframe) {
                lower = middle;
            } else {
                upper = middle;
            }
        }
        _nj_motion_int_f_func_(keys, lower, nb, value);
        njScale(_nj_motion_data_info_.m, value[0], value[1], value[2]);
    } else {
        njScale(_nj_motion_data_info_.m, object->scl[0], object->scl[1],
                object->scl[2]);
    }
    _nj_motion_data_info_.factor++;
}
#endif

#if REGION <= REGION_JAPAN
void njMotionIntRotateXYZ(NJS_OBJECT *obj)
{
    struct nj_motion_info *info = &_nj_motion_data_info_;
    Uint32 factor = info->factor;
    NJS_MKEY_A *keys = info->p[factor];
    Angle *ang = obj->ang;
    Uint32 index;
    Uint32 count;
    Angle value[3];
    Angle x;
    Angle y;
    Angle z;

    if (keys) {
        count = info->nb[factor];
        find_motion_key(keys, count, &index);
        _nj_motion_int_a_func_(keys, index, count, value);
        ang = value;
    }
    x = ang[0];
    y = ang[1];
    z = ang[2];
    njRotateXYZ(info->m, x, y, z);
    info->factor = factor + 1;
}
#else
void njMotionIntRotateXYZ(NJS_OBJECT *object)
{
    NJS_MKEY_A *keys;
    Uint32 nb;
    Uint32 frame;
    Uint32 lower;
    Uint32 upper;
    Uint32 middle;
    Angle value[3];

    keys = _nj_motion_data_info_.p[_nj_motion_data_info_.factor];
    if (keys) {
        nb = _nj_motion_data_info_.nb[_nj_motion_data_info_.factor];
        lower = 0;
        upper = nb;
        frame = (Uint32)_nj_motion_data_info_.frame;
        while (upper - lower > 1) {
            middle = (lower + upper) >> 1;
            if (frame >= keys[middle].keyframe) {
                lower = middle;
            } else {
                upper = middle;
            }
        }
        _nj_motion_int_a_func_(keys, lower, nb, value);
        njRotateXYZ(_nj_motion_data_info_.m, value[0], value[1], value[2]);
    } else {
        njRotateXYZ(_nj_motion_data_info_.m, object->ang[0], object->ang[1],
                    object->ang[2]);
    }
    _nj_motion_data_info_.factor++;
}
#endif

#if REGION <= REGION_JAPAN
void njMotionIntRotateZXY(NJS_OBJECT *obj)
{
    struct nj_motion_info *info = &_nj_motion_data_info_;
    Uint32 factor = info->factor;
    NJS_MKEY_A *keys = info->p[factor];
    Angle *ang = obj->ang;
    Uint32 index;
    Uint32 count;
    Angle value[3];
    Angle x;
    Angle y;
    Angle z;

    if (keys) {
        count = info->nb[factor];
        find_motion_key(keys, count, &index);
        _nj_motion_int_a_func_(keys, index, count, value);
        ang = value;
    }
    x = ang[0];
    y = ang[1];
    z = ang[2];
    njRotateZXY(info->m, x, y, z);
    info->factor = factor + 1;
}
#else
void njMotionIntRotateZXY(NJS_OBJECT *object)
{
    NJS_MKEY_A *keys;
    Uint32 nb;
    Uint32 frame;
    Uint32 lower;
    Uint32 upper;
    Uint32 middle;
    Angle value[3];

    keys = _nj_motion_data_info_.p[_nj_motion_data_info_.factor];
    if (keys) {
        nb = _nj_motion_data_info_.nb[_nj_motion_data_info_.factor];
        lower = 0;
        upper = nb;
        frame = (Uint32)_nj_motion_data_info_.frame;
        while (upper - lower > 1) {
            middle = (lower + upper) >> 1;
            if (frame >= keys[middle].keyframe) {
                lower = middle;
            } else {
                upper = middle;
            }
        }
        _nj_motion_int_a_func_(keys, lower, nb, value);
        njRotateZXY(_nj_motion_data_info_.m, value[0], value[1], value[2]);
    } else {
        njRotateZXY(_nj_motion_data_info_.m, object->ang[0], object->ang[1],
                    object->ang[2]);
    }
    _nj_motion_data_info_.factor++;
}
#endif

#if REGION <= REGION_JAPAN
/* set four[0] to four[3] to the points or normals of four keys: the one before
 * key index, the key and the two after it. the key before the first is the
 * last, and each key past the last is the first. returns t, the weight of the
 * next key, as linear_vector forms it at the shape motion's frame */
static Float sample_shape_cubic(NJS_MKEY_P *keys, Uint32 index, Uint32 count,
                                NJS_POINT3 **four)
{
    NJS_MKEY_P *before;
    NJS_MKEY_P *key;
    NJS_MKEY_P *next;
    NJS_MKEY_P *after;
    Float t;
    Float inverse;
    Sint32 span;
    NJS_POINT3 *data;

    key = &keys[index];
    before = &keys[count - 1];
    if (index > 0) {
        before = key - 1;
    }
    next = keys;
    if (index + 1 < count) {
        next = key + 1;
    }
    after = keys;
    if (index + 2 < count) {
        after = next + 1;
    }
    t = _nj_shape_data_info_.frame - (Float)(Sint32)key->keyframe;
    span = (Sint32)next->keyframe - (Sint32)key->keyframe;
    if (span > 0) {
        inverse = (Float)span;
        inverse = _builtin_fsrra(inverse);
        inverse *= inverse;
        t *= inverse;
    }
    /* @hack spelling: each key's data stored through data, which SHC loads
     * into R4 and stores from there (0x8c65627c to 0x8c65628c); stored
     * directly, it takes R3 and R2, and 8 of 56 words differ */
    four += 4;
    data = after->key;
    *--four = data;
    data = next->key;
    *--four = data;
    data = key->key;
    *--four = data;
    data = before->key;
    *--four = data;
    return t;
}
#else
/* the shape steps' key readers, as njCnkGetSplineKFdata
 * and njCnkGetLinearKFdata are */
static Float spline_key_data(NJS_MKEY_P *keys, Uint32 index, Uint32 nb,
                             void **out)
{
#ifdef DREAMCAST
#ifdef NONMATCHING
    /* faster: branch wraps avoid __udivsi3 modulos and shz_divf_fsrra replaces
     * FDIV; span > 0 guarantees a positive denominator */
    {
        Uint32 next_idx = index + 1 < nb ? index + 1 : 0;
        NJS_MKEY_P *before = &keys[index > 0 ? index - 1 : nb - 1];
        NJS_MKEY_P *key = &keys[index];
        NJS_MKEY_P *next = &keys[next_idx];
        NJS_MKEY_P *after = &keys[next_idx + 1 < nb ? next_idx + 1 : 0];
        Sint32 span = (Sint32)(next->keyframe - key->keyframe);
        Float t = _nj_shape_data_info_.frame - (Float)key->keyframe;

        if (span > 0) {
            t = shz_divf_fsrra(t, (Float)span);
        }
        out[0] = before->key;
        out[1] = key->key;
        out[2] = next->key;
        out[3] = after->key;
        return t;
    }
#endif
#endif
    /* @hack spelling: the divisor picked from an array of 1 and the span,
     * where a conditional would do */
    Float divisor[2] = {1.0F, 1.0F};
    NJS_MKEY_P *before = &keys[(index + nb - 1) % nb];
    NJS_MKEY_P *key = &keys[index];
    NJS_MKEY_P *next = &keys[(index + 1) % nb];
    NJS_MKEY_P *after = &keys[(index + 2) % nb];
    Float t;

    divisor[1] = (Float)(next->keyframe - key->keyframe);
    t = (_nj_shape_data_info_.frame - (Float)key->keyframe) /
        divisor[(Sint32)(next->keyframe - key->keyframe) > 0];
    out[0] = before->key;
    out[1] = key->key;
    out[2] = next->key;
    out[3] = after->key;
    return t;
}
#endif

#if REGION <= REGION_JAPAN
/* set pair[0] and pair[1] to the points or normals of key index and the next
 * key. the key after the last is the first. returns t, the weight of the next
 * key, as linear_vector forms it at the shape motion's frame */
static Float sample_shape_linear(NJS_MKEY_P *keys, Uint32 index, Uint32 count,
                                 NJS_POINT3 **pair)
{
    NJS_MKEY_P *key = &keys[index];
    NJS_MKEY_P *next = keys;
    Float t;
    Float inverse;
    Sint32 span;
    NJS_POINT3 *data;

    if (index + 1 < count) {
        next = key + 1;
    }
    t = _nj_shape_data_info_.frame - (Float)(Sint32)key->keyframe;
    span = (Sint32)next->keyframe - (Sint32)key->keyframe;
    if (span > 0) {
        inverse = (Float)span;
        inverse = _builtin_fsrra(inverse);
        inverse *= inverse;
        t *= inverse;
    }
    /* @hack spelling: each key's data stored through data, into R4 as in
     * sample_shape_cubic (0x8c6562c6 to 0x8c6562cc); stored directly, it takes
     * R3 and R2, and 4 of 31 words differ */
    pair += 2;
    data = next->key;
    *--pair = data;
    data = key->key;
    *--pair = data;
    return t;
}
#else
static Float linear_key_data(NJS_MKEY_P *keys, Uint32 index, Uint32 nb,
                             void **out)
{
#ifdef DREAMCAST
#ifdef NONMATCHING
    /* faster: branch wrap avoids __udivsi3 modulo and shz_divf_fsrra replaces
     * FDIV; span > 0 guarantees a positive denominator */
    {
        NJS_MKEY_P *key = &keys[index];
        NJS_MKEY_P *next = &keys[index + 1 < nb ? index + 1 : 0];
        Sint32 span = (Sint32)(next->keyframe - key->keyframe);
        Float t = _nj_shape_data_info_.frame - (Float)key->keyframe;

        if (span > 0) {
            t = shz_divf_fsrra(t, (Float)span);
        }
        out[0] = key->key;
        out[1] = next->key;
        return t;
    }
#endif
#endif
    /* @hack spelling: the divisor picked from an array of 1 and the span,
     * where a conditional would do */
    Float divisor[2] = {1.0F, 1.0F};
    NJS_MKEY_P *key = &keys[index];
    NJS_MKEY_P *next = &keys[(index + 1) % nb];
    Float t;

    divisor[1] = (Float)(next->keyframe - key->keyframe);
    t = (_nj_shape_data_info_.frame - (Float)key->keyframe) /
        divisor[(Sint32)(next->keyframe - key->keyframe) > 0];
    out[0] = key->key;
    out[1] = next->key;
    return t;
}
#endif

#if REGION <= REGION_JAPAN
/* NOLINTNEXTLINE(clang-diagnostic-undefined-internal) */
static Float squared_length(Float x, Float y, Float z, Float w);

#ifdef NONMATCHING
#else
/* clang-format off */
#ifdef DREAMCAST
/* returns x * x + y * y + z * z + w * w, by one FIPR. SHC expands the body at
 * each call. size=4 is its length in bytes, for the reason weighted_sum
 * gives */
/* @asm operand: fipr-registers, each FIPR FV4,FV4, at 0x8c656306 in
 * linear_normal and 0x8c656408 in cubic_normal, squares the blended normal in
 * the registers it is in */
#pragma inline_asm(squared_length(size=4))
static Float squared_length(Float x, Float y, Float z, Float w)
{
        FIPR        FV4,FV4
        FMOV.S      FR7,FR0
}
#endif
/* clang-format on */
#endif

/* blend a and b, t of the way to b, into out. out is scaled to unit length by
 * FSRRA's approximate 1 / sqrt. a blend whose squared length is not above
 * 0.00001 becomes (0, 0, 1) */
static void linear_normal(Float *a, Float *b, Float *out, Float t)
{
    Float rest;
    Float x;
    Float y;
    Float z;
    Float term;
    Float length;

    rest = 1.0F - t;
    /* @hack spelling: Float pointers walk the a, b and out points' x, y and z,
     * which gives the FMOV.S @R4+ and @R5+ loads (0x8c6562e2 to 0x8c6562fa) and
     * the FMOV.S @-R14 stores (0x8c656326 to 0x8c65632a); with NJS_POINT3
     * parameters read and stored by member, 42 of 50 words differ and the
     * section is 8 bytes longer */
    x = *a++;
    x *= rest;
    term = *b++;
    term *= t;
    x += term;
    y = *a++;
    y *= rest;
    term = *b++;
    term *= t;
    y += term;
    z = *a;
    z *= rest;
    term = *b;
    term *= t;
    z += term;
    length = squared_length(x, y, z, 0.0F);
    if (length > 0.00001F) {
        length = _builtin_fsrra(length);
        x *= length;
        y *= length;
        z *= length;
    } else {
        x = 0.0F;
        y = 0.0F;
        z = 1.0F;
    }
    out += 3;
    *--out = z;
    *--out = y;
    *--out = x;
}
#else
/* the shape steps' blends, as njCnkInterpolatesNormal and
 * njCnkInterpolatesF3 are */
/* @hack type: out a Float *, where an NJS_VECTOR * would do */
static void blend_normal(NJS_VECTOR *v1, NJS_VECTOR *v2, Float *out, Float rate)
{
#ifdef DREAMCAST
#ifdef NONMATCHING
    /* faster: keep blended normal in registers and use FIPR squared_length */
    {
        Float s = 1.0F - rate;
        Float x = (s * v1->x) + (v2->x * rate);
        Float y = (v1->y * s) + (v2->y * rate);
        Float z = (v1->z * s) + (v2->z * rate);
        Float length2 = squared_length(x, y, z, 0.0F);

        if (length2 > MIN_LENGTH2) {
            Float scale = _builtin_fsrra(length2);

            out[0] = x * scale;
            out[1] = y * scale;
            out[2] = z * scale;
        } else {
            out[0] = 0.0F;
            out[1] = 0.0F;
            out[2] = 1.0F;
        }
        return;
    }
#endif
#endif
    Float s = 1.0F - rate;
    Float length2;

    /* @hack spelling: s first in x's product, where v1->x * s as in y's and
     * z's would do */
    out[0] = (s * v1->x) + (v2->x * rate);
    out[1] = (v1->y * s) + (v2->y * rate);
    out[2] = (v1->z * s) + (v2->z * rate);
    length2 = (out[0] * out[0]) + (out[1] * out[1]) + (out[2] * out[2]);
    if (length2 > MIN_LENGTH2) {
        /* @hack spelling: length2 reused for 1 over its square root, where a
         * scale of its own would do */
        length2 = _builtin_fsrra(length2);
        out[0] *= length2;
        out[1] *= length2;
        out[2] *= length2;
    } else {
        out[0] = 0.0F;
        out[1] = 0.0F;
        out[2] = 1.0F;
    }
}
#endif

#if REGION <= REGION_JAPAN
/* blend a and b, t of the way to b, into out */
static void linear_point(Float *a, Float *b, Float *out, Float t)
{
    Float rest;
    Float x;
    Float y;
    Float z;
    Float term;

    /* @hack spelling: Float pointers walk the a, b and out points' x, y and z,
     * which gives the FMOV.S @R4+ and @R5+ loads (0x8c656336 to 0x8c656354) and
     * the FMOV.S @-R6 stores (0x8c65635a to 0x8c656360); with NJS_POINT3
     * parameters read and stored by member, 16 of 22 words differ and the
     * section is 4 bytes longer */
    out += 3;
    rest = 1.0F - t;
    x = *a++;
    x *= rest;
    term = *b++;
    term *= t;
    x += term;
    y = *a++;
    y *= rest;
    term = *b++;
    term *= t;
    y += term;
    z = *a;
    z *= rest;
    term = *b;
    term *= t;
    z += term;
    *--out = z;
    *--out = y;
    *--out = x;
}
#else
static void blend_point(NJS_POINT3 *p1, NJS_POINT3 *p2, NJS_POINT3 *out,
                        Float rate)
{
    Float s = 1.0F - rate;

    /* @hack spelling: s first in x's product, where p1->x * s as in y's and
     * z's would do */
    out->x = (s * p1->x) + (p2->x * rate);
    out->y = (p1->y * s) + (p2->y * rate);
    out->z = (p1->z * s) + (p2->z * rate);
}
#endif

#if REGION <= REGION_JAPAN
#ifdef NONMATCHING
/* cubic_normal inlines into the two morph loops that call it. its weights
 * depend on t alone, so each loop computes them once. without always_inline,
 * GCC calls it for each normal, and each call computes them again */
ALWAYS_INLINE void cubic_normal(Float *a, Float *b, Float *c, Float *d,
                                Float *out, Float t);
#endif

/* set out to the Catmull-Rom spline through a, b, c and d at t, which runs from
 * b at 0 to c at 1. out is scaled to unit length as linear_normal scales it */
static void cubic_normal(Float *a, Float *b, Float *c, Float *d, Float *out,
                         Float t)
{
    Float square;
    Float cube;
    Float wa;
    Float wb;
    Float wc;
    Float wd;
    Float x;
    Float y;
    Float z;
    Float length;
#ifdef NONMATCHING
    NJS_POINT3 blend;
#else
    Float *sum;
#endif

    square = t * t;
    cube = square * t;
    wa = ((2.0F * square) - t - cube) * 0.5F;
    wb = (1.5F * cube) - (2.5F * square) + 1.0F;
    wc = (0.5F * t) - (1.5F * cube) + (2.0F * square);
    wd = (cube - square) * 0.5F;
#ifdef NONMATCHING
    /* the sum stays in registers: nothing reads out before the stores below */
    blend = weighted_sum_point(a, b, c, d, wa, wb, wc, wd);
    x = blend.x;
    y = blend.y;
    z = blend.z;
#else
    weighted_sum(a, b, c, d, wa, wb, wc, wd, out);
    /* @hack spelling: a Float pointer walks the out point's x, y and z up, and
     * out steps back down from past z, which gives the FMOV.S @R4+ loads
     * (0x8c6563fa to 0x8c656402) and the FMOV.S @-R14 stores (0x8c656428 to
     * 0x8c65642c); with an NJS_POINT3 out read and stored by member, 68 of 108
     * words differ and the section is 8 bytes longer */
    sum = out;
    x = *sum++;
    y = *sum++;
    z = *sum;
#endif
    length = squared_length(x, y, z, 0.0F);
    if (length > 0.00001F) {
        length = _builtin_fsrra(length);
        x *= length;
        y *= length;
        z *= length;
    } else {
        x = 0.0F;
        y = 0.0F;
        z = 1.0F;
    }
    out += 3;
    *--out = z;
    *--out = y;
    *--out = x;
}

#ifdef NONMATCHING
/* faster: inline cubic_point into the morph loops so the Catmull-Rom weights
 * are hoisted out of the per-vertex loop, matching cubic_normal */
ALWAYS_INLINE void cubic_point(Float *a, Float *b, Float *c, Float *d,
                               Float *out, Float t);
#endif

/* set out to the Catmull-Rom spline through a, b, c and d at t, which runs from
 * b at 0 to c at 1 */
static void cubic_point(Float *a, Float *b, Float *c, Float *d, Float *out,
                        Float t)
{
    Float square;
    Float cube;
    Float wa;
    Float wb;
    Float wc;
    Float wd;

    square = t * t;
    cube = square * t;
    wa = ((2.0F * square) - t - cube) * 0.5F;
    wb = (1.5F * cube) - (2.5F * square) + 1.0F;
    wc = (0.5F * t) - (1.5F * cube) + (2.0F * square);
    wd = (cube - square) * 0.5F;
    weighted_sum(a, b, c, d, wa, wb, wc, wd, out);
}

/* where the shape motion's current factor has keys, fill four and *t as
 * sample_shape_cubic does, and add SHAPE_POINTS to *found */
static void get_cubic_points(Sint32 *found, Float *t, NJS_POINT3 **four)
{
    Uint32 index;
    Uint32 factor = _nj_shape_data_info_.factor;
    NJS_MKEY_P *keys = _nj_shape_data_info_.p[factor];
    /* @hack redundant: register on count, which keeps count in R14 and keys
     * in R13 (MOV.L @(R0,R6),R14 at 0x8c6564ec); without it, the two trade
     * registers, found and four trade stack slots, and 11 of 41 words differ */
    register Uint32 count;

    if (keys) {
        count = _nj_shape_data_info_.nb[factor];
        find_shape_motion_key(keys, count, &index);
        *t = sample_shape_cubic(keys, index, count, four);
        *found += SHAPE_POINTS;
    }
}

/* get_cubic_points for normals, which adds SHAPE_NORMALS to *found */
static void get_cubic_normals(Sint32 *found, Float *t, NJS_POINT3 **four)
{
    Uint32 index;
    Uint32 factor = _nj_shape_data_info_.factor;
    NJS_MKEY_P *keys = _nj_shape_data_info_.p[factor];
    /* @hack redundant: register on count, as in get_cubic_points; without
     * it, 11 of 39 words differ */
    register Uint32 count;

    if (keys) {
        count = _nj_shape_data_info_.nb[factor];
        find_shape_motion_key(keys, count, &index);
        *t = sample_shape_cubic(keys, index, count, four);
        *found += SHAPE_NORMALS;
    }
}
#else
/* the shape steps' curves. spline_normal blends four normals as spline_point
 * blends four points. it then scales the blend to length 1, as blend_normal
 * does */
#ifdef NONMATCHING
/* faster: inline spline_normal into the morph loops so the Catmull-Rom weights
 * are hoisted out of the per-vertex loop */
ALWAYS_INLINE void spline_normal(NJS_VECTOR *p0, NJS_VECTOR *p1, NJS_VECTOR *p2,
                                 NJS_VECTOR *p3, Float t, Float *out);
#endif
/* @hack type: out a Float *, where an NJS_VECTOR * would do */
static void spline_normal(NJS_VECTOR *p0, NJS_VECTOR *p1, NJS_VECTOR *p2,
                          NJS_VECTOR *p3, Float t, Float *out)
{
#ifdef DREAMCAST
#ifdef NONMATCHING
    /* faster: evaluate Catmull-Rom blend and squared length via FIPR in
     * registers without round-tripping through out */
    {
        Float t2 = t * t;
        Float t3 = t * t2;
        Float w0 = ((2.0F * t2) - t - t3) * 0.5F;
        Float w1 = (1.5F * t3) - (2.5F * t2) + 1.0F;
        Float w2 = (0.5F * t) - (1.5F * t3) + (2.0F * t2);
        Float w3 = (t3 - t2) * 0.5F;
        NJS_POINT3 blend =
            weighted_sum_point(&p0->x, &p1->x, &p2->x, &p3->x, w0, w1, w2, w3);
        Float length2 = squared_length(blend.x, blend.y, blend.z, 0.0F);

        if (length2 > MIN_LENGTH2) {
            Float scale = _builtin_fsrra(length2);

            out[0] = blend.x * scale;
            out[1] = blend.y * scale;
            out[2] = blend.z * scale;
        } else {
            out[0] = 0.0F;
            out[1] = 0.0F;
            out[2] = 1.0F;
        }
        return;
    }
#endif
#endif
    Float t2 = t * t;
    Float t3 = t * t2;
    /* the Catmull-Rom weights of p0, p1, p2 and p3 */
    Float w0 = ((2.0F * t2) - t - t3) * 0.5F;
    Float w1 = (1.5F * t3) - (2.5F * t2) + 1.0F;
    Float w2 = (0.5F * t) - (1.5F * t3) + (2.0F * t2);
    Float w3 = (t3 - t2) * 0.5F;
    Float length2;
    Float scale;

    out[0] = (p0->x * w0) + (p1->x * w1) + (p2->x * w2) + (p3->x * w3);
    out[1] = (p0->y * w0) + (p1->y * w1) + (p2->y * w2) + (p3->y * w3);
    out[2] = (p0->z * w0) + (p1->z * w1) + (p2->z * w2) + (p3->z * w3);
    length2 = (out[0] * out[0]) + (out[1] * out[1]) + (out[2] * out[2]);
    if (length2 > MIN_LENGTH2) {
        scale = _builtin_fsrra(length2);
        out[0] *= scale;
        out[1] *= scale;
        out[2] *= scale;
    } else {
        out[0] = 0.0F;
        out[1] = 0.0F;
        out[2] = 1.0F;
    }
}
#endif

#if REGION <= REGION_JAPAN
/* set the first count points of _nj_shape_buf_ by cubic_point, each from the
 * same point of four[0] to four[3] at t, and set model->points to them. count
 * must be at least 1 */
static void cubic_morph_points(NJS_MODEL *model, Sint32 count, Float t,
                               NJS_POINT3 **four)
{
    NJS_POINT3 *out = (NJS_POINT3 *)_nj_shape_buf_;
    NJS_POINT3 *buffer = out;
    NJS_POINT3 *a = four[0];
    NJS_POINT3 *b = four[1];
    NJS_POINT3 *c = four[2];
    NJS_POINT3 *d = four[3];
    Sint32 left = count;

    do {
        cubic_point(&a->x, &b->x, &c->x, &d->x, &out->x, t);
        a++;
        b++;
        c++;
        d++;
        out++;
    } while (--left != 0);
    model->points = buffer;
}

/* cubic_morph_points for normals, each set by cubic_normal, with
 * model->normals set to them */
static void cubic_morph_normals(NJS_MODEL *model, Sint32 count, Float t,
                                NJS_POINT3 **four)
{
    NJS_POINT3 *out = (NJS_POINT3 *)_nj_shape_buf_;
    NJS_POINT3 *buffer = out;
    NJS_POINT3 *a = four[0];
    NJS_POINT3 *b = four[1];
    NJS_POINT3 *c = four[2];
    NJS_POINT3 *d = four[3];
    Sint32 left = count;

    do {
        cubic_normal(&a->x, &b->x, &c->x, &d->x, &out->x, t);
        a++;
        b++;
        c++;
        d++;
        out++;
    } while (--left != 0);
    model->normals = buffer;
}

/* cubic_morph_normals, but into the count points of _nj_shape_buf_ that
 * follow those cubic_morph_points sets */
static void cubic_morph_normals_after_points(NJS_MODEL *model, Sint32 count,
                                             Float t, NJS_POINT3 **four)
{
    /* @hack spelling: the float index walks the buffer's NJS_POINT3 members to
     * the normals after count points, which loads the buffer pointer into R0
     * (MOV.L
     * @R2,R0 at 0x8c656660); as (NJS_POINT3 *)_nj_shape_buf_ + count, 3 of 52
     * words differ */
    NJS_POINT3 *out = (NJS_POINT3 *)&_nj_shape_buf_[count * 3];
    NJS_POINT3 *buffer = out;
    NJS_POINT3 *a = four[0];
    NJS_POINT3 *b = four[1];
    NJS_POINT3 *c = four[2];
    NJS_POINT3 *d = four[3];
    Sint32 left = count;

    do {
        cubic_normal(&a->x, &b->x, &c->x, &d->x, &out->x, t);
        a++;
        b++;
        c++;
        d++;
        out++;
    } while (--left != 0);
    model->normals = buffer;
}
#else
#ifdef NONMATCHING
/* faster: inline spline_point into the morph loops so the Catmull-Rom weights
 * are hoisted out of the per-vertex loop */
ALWAYS_INLINE void spline_point(NJS_POINT3 *p0, NJS_POINT3 *p1, NJS_POINT3 *p2,
                                NJS_POINT3 *p3, Float t, NJS_POINT3 *out);
#endif
/* set out to the point at t on the curve from p1 to p2, as
 * njCnkInterpolatesSF3 does */
static void spline_point(NJS_POINT3 *p0, NJS_POINT3 *p1, NJS_POINT3 *p2,
                         NJS_POINT3 *p3, Float t, NJS_POINT3 *out)
{
#ifdef DREAMCAST
#ifdef NONMATCHING
    /* faster: evaluate Catmull-Rom blend via FIPR weighted_sum */
    {
        Float t2 = t * t;
        Float t3 = t * t2;
        Float w0 = ((2.0F * t2) - t - t3) * 0.5F;
        Float w1 = (1.5F * t3) - (2.5F * t2) + 1.0F;
        Float w2 = (0.5F * t) - (1.5F * t3) + (2.0F * t2);
        Float w3 = (t3 - t2) * 0.5F;

        weighted_sum(&p0->x, &p1->x, &p2->x, &p3->x, w0, w1, w2, w3, &out->x);
        return;
    }
#endif
#endif
    Float t2 = t * t;
    Float t3 = t * t2;
    /* the Catmull-Rom weights of p0, p1, p2 and p3 */
    Float w0 = ((2.0F * t2) - t - t3) * 0.5F;
    Float w1 = (1.5F * t3) - (2.5F * t2) + 1.0F;
    Float w2 = (0.5F * t) - (1.5F * t3) + (2.0F * t2);
    Float w3 = (t3 - t2) * 0.5F;

    out->x = (p0->x * w0) + (p1->x * w1) + (p2->x * w2) + (p3->x * w3);
    out->y = (p0->y * w0) + (p1->y * w1) + (p2->y * w2) + (p3->y * w3);
    out->z = (p0->z * w0) + (p1->z * w1) + (p2->z * w2) + (p3->z * w3);
}
#endif

#if REGION <= REGION_JAPAN
/* the cubic shape step, which draws the node's model with _nj_draw_model_sub_.
 * where the shape motion has keys for the model's points, normals or both, it
 * morphs them into _nj_shape_buf_ for the draw, the normals after the points
 * where both are morphed. it then restores the model's own points and normals.
 * a null model, or one under NJD_EVAL_HIDE, is left alone */
static void draw_cubic_shape(NJS_OBJECT *obj)
{
    NJS_MODEL *model = obj->model;
    NJS_POINT3 *points;
    NJS_POINT3 *normals;
    Sint32 count;
    Sint32 found;
    Float point_t;
    Float normal_t;
    NJS_POINT3 *point_four[4];
    NJS_POINT3 *normal_four[4];

    if (model && !(obj->evalflags & NJD_EVAL_HIDE)) {
        found = 0;
        points = model->points;
        normals = model->normals;
        count = model->nbPoint;
        switch (_nj_mot_shape_data_cnt_) {
        case SHAPE_POINTS:
            get_cubic_points(&found, &point_t, point_four);
            break;
        case SHAPE_NORMALS:
            get_cubic_normals(&found, &normal_t, normal_four);
            break;
        case SHAPE_BOTH:
            get_cubic_points(&found, &point_t, point_four);
            ++_nj_shape_data_info_.factor;
            get_cubic_normals(&found, &normal_t, normal_four);
            break;
        }
        switch (found) {
        case SHAPE_POINTS:
            cubic_morph_points(model, count, point_t, point_four);
            break;
        case SHAPE_NORMALS:
            cubic_morph_normals(model, count, normal_t, normal_four);
            break;
        case SHAPE_BOTH:
            cubic_morph_points(model, count, point_t, point_four);
            cubic_morph_normals_after_points(model, count, normal_t,
                                             normal_four);
            break;
        }
        _nj_draw_model_sub_(model);
        model->points = points;
        model->normals = normals;
    }
}

/* get_cubic_points for a linear shape motion: it fills pair and *t as
 * sample_shape_linear does */
static void get_linear_points(Sint32 *found, Float *t, NJS_POINT3 **pair)
{
    Uint32 index;
    Uint32 factor = _nj_shape_data_info_.factor;
    NJS_MKEY_P *keys = _nj_shape_data_info_.p[factor];
    /* @hack redundant: register on count, as in get_cubic_points; without
     * it, 11 of 39 words differ */
    register Uint32 count;

    if (keys) {
        count = _nj_shape_data_info_.nb[factor];
        find_shape_motion_key(keys, count, &index);
        *t = sample_shape_linear(keys, index, count, pair);
        *found += SHAPE_POINTS;
    }
}

/* get_linear_points for normals, which adds SHAPE_NORMALS to *found */
static void get_linear_normals(Sint32 *found, Float *t, NJS_POINT3 **pair)
{
    Uint32 index;
    Uint32 factor = _nj_shape_data_info_.factor;
    NJS_MKEY_P *keys = _nj_shape_data_info_.p[factor];
    /* @hack redundant: register on count, as in get_cubic_points; without
     * it, 11 of 39 words differ */
    register Uint32 count;

    if (keys) {
        count = _nj_shape_data_info_.nb[factor];
        find_shape_motion_key(keys, count, &index);
        *t = sample_shape_linear(keys, index, count, pair);
        *found += SHAPE_NORMALS;
    }
}
#else
/* the shape steps. each blends the keys of the entry a shape node step took
 * last into _nj_shape_buf_. it points the points or normals of object's model
 * at the blends while _nj_draw_model_sub_ draws the model. then it points
 * them back at the model's own. where object's model is null, or object is
 * under NJD_EVAL_HIDE, the step does nothing.
 *
 * where both factors have keys, the normals' blends lie nbPoint points past
 * the points'. a factor without keys leaves the model's own points or
 * normals */
static void spline_shape(NJS_OBJECT *object)
{
    NJS_POINT3 *points;
    NJS_VECTOR *normals;
    Sint32 nbpoint;
    Uint32 found;
    Float point_t;
    Float normal_t;
    void *point_keys[4];
    void *normal_keys[4];
    NJS_MKEY_P *keys;
    Uint32 nb;
    Uint32 frame;
    Uint32 lower;
    Uint32 upper;
    Uint32 middle;
    Float *buf;
    /* @hack redundant: point_buf, a copy of buf, where buf would do */
    /* @hack type: point_buf, normal_buf and the keys' vertices as floats,
     * three to a vertex, where NJS_POINT3 and NJS_VECTOR pointers indexed by
     * vertex would do */
    Float *point_buf;
    Float *normal_buf;
    Float *p0;
    Float *p1;
    Float *p2;
    Float *p3;
    Float *n0;
    Float *n1;
    Float *n2;
    Float *n3;
    Sint32 i;

    found = 0;
    if (object->model && !(object->evalflags & NJD_EVAL_HIDE)) {
        points = object->model->points;
        normals = object->model->normals;
        nbpoint = object->model->nbPoint;
        switch (_nj_mot_shape_data_cnt_) {
        case SHAPE_POINTS:
            keys = _nj_shape_data_info_.p[_nj_shape_data_info_.factor];
            if (keys) {
                nb = _nj_shape_data_info_.nb[_nj_shape_data_info_.factor];
                lower = 0;
                upper = nb;
                frame = (Uint32)_nj_shape_data_info_.frame;
                while (upper - lower > 1) {
                    middle = (lower + upper) >> 1;
                    if (frame >= keys[middle].keyframe) {
                        lower = middle;
                    } else {
                        upper = middle;
                    }
                }
                point_t = spline_key_data(keys, lower, nb, point_keys);
                found += SHAPE_POINTS;
            }
            break;
        case SHAPE_NORMALS:
            keys = _nj_shape_data_info_.p[_nj_shape_data_info_.factor];
            if (keys) {
                nb = _nj_shape_data_info_.nb[_nj_shape_data_info_.factor];
                lower = 0;
                upper = nb;
                frame = (Uint32)_nj_shape_data_info_.frame;
                while (upper - lower > 1) {
                    middle = (lower + upper) >> 1;
                    if (frame >= keys[middle].keyframe) {
                        lower = middle;
                    } else {
                        upper = middle;
                    }
                }
                normal_t = spline_key_data(keys, lower, nb, normal_keys);
                found += SHAPE_NORMALS;
            }
            break;
        case SHAPE_POINTS + SHAPE_NORMALS:
            keys = _nj_shape_data_info_.p[_nj_shape_data_info_.factor];
            if (keys) {
                nb = _nj_shape_data_info_.nb[_nj_shape_data_info_.factor];
                lower = 0;
                upper = nb;
                frame = (Uint32)_nj_shape_data_info_.frame;
                while (upper - lower > 1) {
                    middle = (lower + upper) >> 1;
                    if (frame >= keys[middle].keyframe) {
                        lower = middle;
                    } else {
                        upper = middle;
                    }
                }
                point_t = spline_key_data(keys, lower, nb, point_keys);
                found += SHAPE_POINTS;
            }
            _nj_shape_data_info_.factor++;
            keys = _nj_shape_data_info_.p[_nj_shape_data_info_.factor];
            if (keys) {
                nb = _nj_shape_data_info_.nb[_nj_shape_data_info_.factor];
                lower = 0;
                upper = nb;
                frame = (Uint32)_nj_shape_data_info_.frame;
                while (upper - lower > 1) {
                    middle = (lower + upper) >> 1;
                    if (frame >= keys[middle].keyframe) {
                        lower = middle;
                    } else {
                        upper = middle;
                    }
                }
                normal_t = spline_key_data(keys, lower, nb, normal_keys);
                found += SHAPE_NORMALS;
            }
            break;
        }
        buf = _nj_shape_buf_;
        switch (found) {
        case SHAPE_POINTS:
            point_buf = buf;
            p0 = point_keys[0];
            p1 = point_keys[1];
            p2 = point_keys[2];
            p3 = point_keys[3];
            for (i = 0; i < nbpoint; i++) {
                spline_point((NJS_POINT3 *)&p0[i * SHAPE_VECTOR],
                             (NJS_POINT3 *)&p1[i * SHAPE_VECTOR],
                             (NJS_POINT3 *)&p2[i * SHAPE_VECTOR],
                             (NJS_POINT3 *)&p3[i * SHAPE_VECTOR], point_t,
                             (NJS_POINT3 *)&point_buf[i * SHAPE_VECTOR]);
            }
            object->model->points = (NJS_POINT3 *)point_buf;
            break;
        case SHAPE_NORMALS:
            normal_buf = buf;
            n0 = normal_keys[0];
            n1 = normal_keys[1];
            n2 = normal_keys[2];
            n3 = normal_keys[3];
            for (i = 0; i < nbpoint; i++) {
                spline_normal((NJS_VECTOR *)&n0[i * SHAPE_VECTOR],
                              (NJS_VECTOR *)&n1[i * SHAPE_VECTOR],
                              (NJS_VECTOR *)&n2[i * SHAPE_VECTOR],
                              (NJS_VECTOR *)&n3[i * SHAPE_VECTOR], normal_t,
                              &normal_buf[i * SHAPE_VECTOR]);
            }
            object->model->normals = (NJS_VECTOR *)normal_buf;
            break;
        case SHAPE_POINTS + SHAPE_NORMALS:
            point_buf = buf;
            normal_buf = &buf[nbpoint * SHAPE_VECTOR];
            p0 = point_keys[0];
            p1 = point_keys[1];
            p2 = point_keys[2];
            p3 = point_keys[3];
            n0 = normal_keys[0];
            n1 = normal_keys[1];
            n2 = normal_keys[2];
            n3 = normal_keys[3];
            for (i = 0; i < nbpoint; i++) {
                spline_point((NJS_POINT3 *)&p0[i * SHAPE_VECTOR],
                             (NJS_POINT3 *)&p1[i * SHAPE_VECTOR],
                             (NJS_POINT3 *)&p2[i * SHAPE_VECTOR],
                             (NJS_POINT3 *)&p3[i * SHAPE_VECTOR], point_t,
                             (NJS_POINT3 *)&point_buf[i * SHAPE_VECTOR]);
                spline_normal((NJS_VECTOR *)&n0[i * SHAPE_VECTOR],
                              (NJS_VECTOR *)&n1[i * SHAPE_VECTOR],
                              (NJS_VECTOR *)&n2[i * SHAPE_VECTOR],
                              (NJS_VECTOR *)&n3[i * SHAPE_VECTOR], normal_t,
                              &normal_buf[i * SHAPE_VECTOR]);
            }
            object->model->points = (NJS_POINT3 *)point_buf;
            object->model->normals = (NJS_VECTOR *)normal_buf;
            break;
        }
        _nj_draw_model_sub_(object->model);
        object->model->points = points;
        object->model->normals = normals;
    }
}
#endif

#if REGION <= REGION_JAPAN
/* set the first count points of _nj_shape_buf_ by linear_point, each from the
 * same point of pair[0] and pair[1] at t, and set model->points to them. count
 * must be at least 1 */
static void linear_morph_points(NJS_MODEL *model, Sint32 count, Float t,
                                NJS_POINT3 **pair)
{
    NJS_POINT3 *out = (NJS_POINT3 *)_nj_shape_buf_;
    NJS_POINT3 *buffer = out;
    NJS_POINT3 *a = pair[0];
    NJS_POINT3 *b = pair[1];
    Sint32 left = count;

    do {
        linear_point(&a->x, &b->x, &out->x, t);
        a++;
        b++;
        out++;
    } while (--left != 0);
    model->points = buffer;
}

/* linear_morph_points for normals, each set by linear_normal, with
 * model->normals set to them */
static void linear_morph_normals(NJS_MODEL *model, Sint32 count, Float t,
                                 NJS_POINT3 **pair)
{
    NJS_POINT3 *out = (NJS_POINT3 *)_nj_shape_buf_;
    NJS_POINT3 *buffer = out;
    NJS_POINT3 *a = pair[0];
    NJS_POINT3 *b = pair[1];
    Sint32 left = count;

    do {
        linear_normal(&a->x, &b->x, &out->x, t);
        a++;
        b++;
        out++;
    } while (--left != 0);
    model->normals = buffer;
}

/* linear_morph_normals, but into the count points of _nj_shape_buf_ that
 * follow those linear_morph_points sets */
static void linear_morph_normals_after_points(NJS_MODEL *model, Sint32 count,
                                              Float t, NJS_POINT3 **pair)
{
    /* @hack spelling: the float index walks the buffer's NJS_POINT3 members to
     * the normals after count points, which loads the buffer pointer into R0
     * (MOV.L
     * @R2,R0 at 0x8c6568e6); as (NJS_POINT3 *)_nj_shape_buf_ + count, 3 of 40
     * words differ */
    NJS_POINT3 *out = (NJS_POINT3 *)&_nj_shape_buf_[count * 3];
    NJS_POINT3 *buffer = out;
    NJS_POINT3 *a = pair[0];
    NJS_POINT3 *b = pair[1];
    Sint32 left = count;

    do {
        linear_normal(&a->x, &b->x, &out->x, t);
        a++;
        b++;
        out++;
    } while (--left != 0);
    model->normals = buffer;
}

/* the linear shape step: draw_cubic_shape, but blending each point and normal
 * linearly from the key's to the next key's */
static void draw_linear_shape(NJS_OBJECT *obj)
{
    NJS_MODEL *model = obj->model;
    NJS_POINT3 *points;
    NJS_POINT3 *normals;
    Sint32 count;
    Sint32 found;
    Float point_t;
    Float normal_t;
    NJS_POINT3 *point_pair[2];
    NJS_POINT3 *normal_pair[2];

    if (model && !(obj->evalflags & NJD_EVAL_HIDE)) {
        found = 0;
        points = model->points;
        normals = model->normals;
        count = model->nbPoint;
        switch (_nj_mot_shape_data_cnt_) {
        case SHAPE_POINTS:
            get_linear_points(&found, &point_t, point_pair);
            break;
        case SHAPE_NORMALS:
            get_linear_normals(&found, &normal_t, normal_pair);
            break;
        case SHAPE_BOTH:
            get_linear_points(&found, &point_t, point_pair);
            ++_nj_shape_data_info_.factor;
            get_linear_normals(&found, &normal_t, normal_pair);
            break;
        }
        switch (found) {
        case SHAPE_POINTS:
            linear_morph_points(model, count, point_t, point_pair);
            break;
        case SHAPE_NORMALS:
            linear_morph_normals(model, count, normal_t, normal_pair);
            break;
        case SHAPE_BOTH:
            linear_morph_points(model, count, point_t, point_pair);
            linear_morph_normals_after_points(model, count, normal_t,
                                              normal_pair);
            break;
        }
        _nj_draw_model_sub_(model);
        model->points = points;
        model->normals = normals;
    }
}
#else
static void linear_shape(NJS_OBJECT *object)
{
    NJS_POINT3 *points;
    NJS_VECTOR *normals;
    Sint32 nbpoint;
    Uint32 found;
    Float point_t;
    Float normal_t;
    void *point_keys[2];
    void *normal_keys[2];
    NJS_MKEY_P *keys;
    Uint32 nb;
    Uint32 frame;
    Uint32 lower;
    Uint32 upper;
    Uint32 middle;
    Float *buf;
    /* @hack type: normal_buf and the keys' vertices as floats, three to a
     * vertex, where NJS_POINT3 and NJS_VECTOR pointers indexed by vertex
     * would do */
    Float *normal_buf;
    Float *p0;
    Float *p1;
    Float *n0;
    Float *n1;
    Sint32 i;

    found = 0;
    if (object->model && !(object->evalflags & NJD_EVAL_HIDE)) {
        points = object->model->points;
        normals = object->model->normals;
        nbpoint = object->model->nbPoint;
        switch (_nj_mot_shape_data_cnt_) {
        case SHAPE_POINTS:
            keys = _nj_shape_data_info_.p[_nj_shape_data_info_.factor];
            if (keys) {
                nb = _nj_shape_data_info_.nb[_nj_shape_data_info_.factor];
                lower = 0;
                upper = nb;
                frame = (Uint32)_nj_shape_data_info_.frame;
                while (upper - lower > 1) {
                    middle = (lower + upper) >> 1;
                    if (frame >= keys[middle].keyframe) {
                        lower = middle;
                    } else {
                        upper = middle;
                    }
                }
                point_t = linear_key_data(keys, lower, nb, point_keys);
                found += SHAPE_POINTS;
            }
            break;
        case SHAPE_NORMALS:
            keys = _nj_shape_data_info_.p[_nj_shape_data_info_.factor];
            if (keys) {
                nb = _nj_shape_data_info_.nb[_nj_shape_data_info_.factor];
                lower = 0;
                upper = nb;
                frame = (Uint32)_nj_shape_data_info_.frame;
                while (upper - lower > 1) {
                    middle = (lower + upper) >> 1;
                    if (frame >= keys[middle].keyframe) {
                        lower = middle;
                    } else {
                        upper = middle;
                    }
                }
                normal_t = linear_key_data(keys, lower, nb, normal_keys);
                found += SHAPE_NORMALS;
            }
            break;
        case SHAPE_POINTS + SHAPE_NORMALS:
            keys = _nj_shape_data_info_.p[_nj_shape_data_info_.factor];
            if (keys) {
                nb = _nj_shape_data_info_.nb[_nj_shape_data_info_.factor];
                lower = 0;
                upper = nb;
                frame = (Uint32)_nj_shape_data_info_.frame;
                while (upper - lower > 1) {
                    middle = (lower + upper) >> 1;
                    if (frame >= keys[middle].keyframe) {
                        lower = middle;
                    } else {
                        upper = middle;
                    }
                }
                point_t = linear_key_data(keys, lower, nb, point_keys);
                found += SHAPE_POINTS;
            }
            _nj_shape_data_info_.factor++;
            keys = _nj_shape_data_info_.p[_nj_shape_data_info_.factor];
            if (keys) {
                nb = _nj_shape_data_info_.nb[_nj_shape_data_info_.factor];
                lower = 0;
                upper = nb;
                frame = (Uint32)_nj_shape_data_info_.frame;
                while (upper - lower > 1) {
                    middle = (lower + upper) >> 1;
                    if (frame >= keys[middle].keyframe) {
                        lower = middle;
                    } else {
                        upper = middle;
                    }
                }
                normal_t = linear_key_data(keys, lower, nb, normal_keys);
                found += SHAPE_NORMALS;
            }
            break;
        }
        buf = _nj_shape_buf_;
        switch (found) {
        case SHAPE_POINTS:
            p0 = point_keys[0];
            p1 = point_keys[1];
            for (i = 0; i < nbpoint; i++) {
                blend_point((NJS_POINT3 *)&p0[i * SHAPE_VECTOR],
                            (NJS_POINT3 *)&p1[i * SHAPE_VECTOR],
                            (NJS_POINT3 *)&buf[i * SHAPE_VECTOR], point_t);
            }
            object->model->points = (NJS_POINT3 *)buf;
            break;
        case SHAPE_NORMALS:
            normal_buf = buf;
            n0 = normal_keys[0];
            n1 = normal_keys[1];
            for (i = 0; i < nbpoint; i++) {
                blend_normal((NJS_VECTOR *)&n0[i * SHAPE_VECTOR],
                             (NJS_VECTOR *)&n1[i * SHAPE_VECTOR],
                             &normal_buf[i * SHAPE_VECTOR], normal_t);
            }
            object->model->normals = (NJS_VECTOR *)normal_buf;
            break;
        case SHAPE_POINTS + SHAPE_NORMALS:
            normal_buf = &buf[nbpoint * SHAPE_VECTOR];
            p0 = point_keys[0];
            p1 = point_keys[1];
            n0 = normal_keys[0];
            n1 = normal_keys[1];
            for (i = 0; i < nbpoint; i++) {
                blend_point((NJS_POINT3 *)&p0[i * SHAPE_VECTOR],
                            (NJS_POINT3 *)&p1[i * SHAPE_VECTOR],
                            (NJS_POINT3 *)&buf[i * SHAPE_VECTOR], point_t);
                blend_normal((NJS_VECTOR *)&n0[i * SHAPE_VECTOR],
                             (NJS_VECTOR *)&n1[i * SHAPE_VECTOR],
                             &normal_buf[i * SHAPE_VECTOR], normal_t);
            }
            object->model->points = (NJS_POINT3 *)buf;
            object->model->normals = (NJS_VECTOR *)normal_buf;
            break;
        }
        _nj_draw_model_sub_(object->model);
        object->model->points = points;
        object->model->normals = normals;
    }
}
#endif

#if REGION <= REGION_JAPAN
void njMotionObjTranslate(NJS_OBJECT *obj)
{
    Float *pos = obj->pos;
    Float x = *pos++;
    Float y = *pos++;
    Float z = *pos;

    njTranslate(_nj_motion_data_info_.m, x, y, z);
}
#else
void njMotionObjTranslate(NJS_OBJECT *object)
{
    njTranslate(_nj_motion_data_info_.m, object->pos[0], object->pos[1],
                object->pos[2]);
}
#endif

#if REGION <= REGION_JAPAN
void njMotionObjRotateXYZ(NJS_OBJECT *obj)
{
    Angle *ang = obj->ang;
    Angle x = ang[0];
    Angle y = ang[1];
    Angle z = ang[2];

    njRotateXYZ(_nj_motion_data_info_.m, x, y, z);
}
#else
void njMotionObjRotateXYZ(NJS_OBJECT *object)
{
    njRotateXYZ(_nj_motion_data_info_.m, object->ang[0], object->ang[1],
                object->ang[2]);
}
#endif

#if REGION <= REGION_JAPAN
void njMotionObjRotateZXY(NJS_OBJECT *obj)
{
    Angle *ang = obj->ang;
    Angle x = ang[0];
    Angle y = ang[1];
    Angle z = ang[2];

    njRotateZXY(_nj_motion_data_info_.m, x, y, z);
}
#else
void njMotionObjRotateZXY(NJS_OBJECT *object)
{
    njRotateZXY(_nj_motion_data_info_.m, object->ang[0], object->ang[1],
                object->ang[2]);
}
#endif

#if REGION <= REGION_JAPAN
void njMotionObjScale(NJS_OBJECT *obj)
{
    Float *scl = obj->scl;
    Float x = *scl++;
    Float y = *scl++;
    Float z = *scl;

    njScale(_nj_motion_data_info_.m, x, y, z);
}
#else
void njMotionObjScale(NJS_OBJECT *object)
{
    njScale(_nj_motion_data_info_.m, object->scl[0], object->scl[1],
            object->scl[2]);
}
#endif

#if REGION <= REGION_JAPAN
/* motion_node_step_0 to motion_node_step_4, the node steps, by the motion's
 * factor count. each runs the position, angle and scale steps on the node.
 * with a count above 0, a step first points the motion at the node's record,
 * an NJS_MDATA1 to NJS_MDATA4 by the count, from its first factor, and after
 * the three steps moves the motion's mdata to the next node's record */
static void motion_node_step_0(NJS_OBJECT *obj)
{
    _nj_motion_translate_(obj);
    _nj_motion_rotate_(obj);
    _nj_motion_scale_(obj);
}
#else
/* the node steps, as njCnkMotSrc's njCnkMotionData0 to njCnkMotionData4 are.
 * motion_data0 takes no entry. each other step takes the entry at
 * _nj_motion_data_info_.mdata, of as many factors as its number */
static void motion_data0(NJS_OBJECT *object)
{
    _nj_motion_translate_(object);
    _nj_motion_rotate_(object);
    _nj_motion_scale_(object);
}
#endif

#if REGION <= REGION_JAPAN
static void motion_node_step_1(NJS_OBJECT *obj)
{
    NJS_MDATA1 *record = _nj_motion_data_info_.mdata;

    _nj_motion_data_info_.p = record->p;
    _nj_motion_data_info_.nb = record->nb;
    _nj_motion_data_info_.factor = 0;
    _nj_motion_translate_(obj);
    _nj_motion_rotate_(obj);
    _nj_motion_scale_(obj);
    _nj_motion_data_info_.mdata = record + 1;
}
#else
static void motion_data1(NJS_OBJECT *object)
{
    NJS_MDATA1 *entry = _nj_motion_data_info_.mdata;

    _nj_motion_data_info_.p = entry->p;
    _nj_motion_data_info_.nb = entry->nb;
    _nj_motion_data_info_.factor = 0;
    _nj_motion_translate_(object);
    _nj_motion_rotate_(object);
    _nj_motion_scale_(object);
    /* @hack spelling: entry stepped on, then stored, where a store of
     * entry + 1 would do */
    entry++;
    _nj_motion_data_info_.mdata = entry;
}
#endif

#if REGION <= REGION_JAPAN
static void motion_node_step_2(NJS_OBJECT *obj)
{
    NJS_MDATA2 *record = _nj_motion_data_info_.mdata;

    _nj_motion_data_info_.p = record->p;
    _nj_motion_data_info_.nb = record->nb;
    _nj_motion_data_info_.factor = 0;
    _nj_motion_translate_(obj);
    _nj_motion_rotate_(obj);
    _nj_motion_scale_(obj);
    _nj_motion_data_info_.mdata = record + 1;
}
#else
static void motion_data2(NJS_OBJECT *object)
{
    NJS_MDATA2 *entry = _nj_motion_data_info_.mdata;

    _nj_motion_data_info_.p = entry->p;
    _nj_motion_data_info_.nb = entry->nb;
    _nj_motion_data_info_.factor = 0;
    _nj_motion_translate_(object);
    _nj_motion_rotate_(object);
    _nj_motion_scale_(object);
    /* @hack spelling: entry stepped on, then stored, where a store of
     * entry + 1 would do */
    entry++;
    _nj_motion_data_info_.mdata = entry;
}
#endif

#if REGION <= REGION_JAPAN
static void motion_node_step_3(NJS_OBJECT *obj)
{
    NJS_MDATA3 *record = _nj_motion_data_info_.mdata;

    _nj_motion_data_info_.p = record->p;
    _nj_motion_data_info_.nb = record->nb;
    _nj_motion_data_info_.factor = 0;
    _nj_motion_translate_(obj);
    _nj_motion_rotate_(obj);
    _nj_motion_scale_(obj);
    _nj_motion_data_info_.mdata = record + 1;
}
#else
static void motion_data3(NJS_OBJECT *object)
{
    NJS_MDATA3 *entry = _nj_motion_data_info_.mdata;

    _nj_motion_data_info_.p = entry->p;
    _nj_motion_data_info_.nb = entry->nb;
    _nj_motion_data_info_.factor = 0;
    _nj_motion_translate_(object);
    _nj_motion_rotate_(object);
    _nj_motion_scale_(object);
    /* @hack spelling: entry stepped on, then stored, where a store of
     * entry + 1 would do */
    entry++;
    _nj_motion_data_info_.mdata = entry;
}
#endif

#if REGION <= REGION_JAPAN
static void motion_node_step_4(NJS_OBJECT *obj)
{
    NJS_MDATA4 *record = _nj_motion_data_info_.mdata;

    _nj_motion_data_info_.p = record->p;
    _nj_motion_data_info_.nb = record->nb;
    _nj_motion_data_info_.factor = 0;
    _nj_motion_translate_(obj);
    _nj_motion_rotate_(obj);
    _nj_motion_scale_(obj);
    _nj_motion_data_info_.mdata = record + 1;
}
#else
static void motion_data4(NJS_OBJECT *object)
{
    NJS_MDATA4 *entry = _nj_motion_data_info_.mdata;

    _nj_motion_data_info_.p = entry->p;
    _nj_motion_data_info_.nb = entry->nb;
    _nj_motion_data_info_.factor = 0;
    _nj_motion_translate_(object);
    _nj_motion_rotate_(object);
    _nj_motion_scale_(object);
    /* @hack spelling: entry stepped on, then stored, where a store of
     * entry + 1 would do */
    entry++;
    _nj_motion_data_info_.mdata = entry;
}
#endif

#if REGION <= REGION_JAPAN
/* shape_node_step_0 to shape_node_step_2, the shape node steps, by what the
 * shape motion moves. with neither points nor normals, the step draws the
 * node's model as it is, with _nj_draw_model_sub_, unless the model is null or
 * under NJD_EVAL_HIDE. otherwise a step points the shape motion at the node's
 * record, an NJS_MDATA1 for one part or an NJS_MDATA2 for both, from its first
 * factor. it runs the shape step, then moves the shape motion's mdata to the
 * next node's record */
static void shape_node_step_0(NJS_OBJECT *obj)
{
    if (obj->model && !(obj->evalflags & NJD_EVAL_HIDE)) {
        _nj_draw_model_sub_(obj->model);
    }
}
#else
/* the shape node steps, as the chunk ones do. shape_data1
 * takes an entry of one factor, and shape_data2 an entry of two */
static void shape_data0(NJS_OBJECT *object)
{
    if (object->model && !(object->evalflags & NJD_EVAL_HIDE)) {
        _nj_draw_model_sub_(object->model);
    }
}
#endif

#if REGION <= REGION_JAPAN
static void shape_node_step_1(NJS_OBJECT *obj)
{
    NJS_MDATA1 *record = _nj_shape_data_info_.mdata;

    _nj_shape_data_info_.p = record->p;
    _nj_shape_data_info_.nb = record->nb;
    _nj_shape_data_info_.factor = 0;
    _nj_motion_shape_(obj);
    _nj_shape_data_info_.mdata = record + 1;
}
#else
static void shape_data1(NJS_OBJECT *object)
{
    NJS_MDATA1 *entry = _nj_shape_data_info_.mdata;

    _nj_shape_data_info_.p = entry->p;
    _nj_shape_data_info_.nb = entry->nb;
    _nj_shape_data_info_.factor = 0;
    _nj_motion_shape_(object);
    /* @hack spelling: entry stepped on, then stored, where a store of
     * entry + 1 would do */
    entry++;
    _nj_shape_data_info_.mdata = entry;
}
#endif

#if REGION <= REGION_JAPAN
static void shape_node_step_2(NJS_OBJECT *obj)
{
    NJS_MDATA2 *record = _nj_shape_data_info_.mdata;

    _nj_shape_data_info_.p = record->p;
    _nj_shape_data_info_.nb = record->nb;
    _nj_shape_data_info_.factor = 0;
    _nj_motion_shape_(obj);
    _nj_shape_data_info_.mdata = record + 1;
}
#else
static void shape_data2(NJS_OBJECT *object)
{
    NJS_MDATA2 *entry = _nj_shape_data_info_.mdata;

    _nj_shape_data_info_.p = entry->p;
    _nj_shape_data_info_.nb = entry->nb;
    _nj_shape_data_info_.factor = 0;
    _nj_motion_shape_(object);
    /* @hack spelling: entry stepped on, then stored, where a store of
     * entry + 1 would do */
    entry++;
    _nj_shape_data_info_.mdata = entry;
}
#endif

void njInitShape(Float *buf)
{
    _nj_shape_buf_ = buf;
}

#if REGION <= REGION_JAPAN
void njSetMotionCallback(void (*func)(NJS_OBJECT *obj))
{
    _nj_motion_callback_ = func;
}
#else
void njSetMotionCallback(void (*func)(NJS_OBJECT *object))
{
    _nj_motion_callback_ = func;
}
#endif

#if REGION <= REGION_JAPAN
/* linear_angles, but each angle of the next key is first moved a turn toward
 * key index's where the two are more than half a turn apart, so the blend takes
 * the short way round */
static void linear_angles_short(NJS_MKEY_A *keys, Uint32 index, Uint32 count,
                                Angle *out)
{
    NJS_MKEY_A *key = &keys[index];
    NJS_MKEY_A *next = keys;
    Float t;
    Float rest;
    Float inverse;
    Sint32 span;
    Sint32 x;
    Sint32 y;
    Sint32 z;

    if (index + 1 < count) {
        next = key + 1;
    }
    t = _nj_motion_data_info_.frame - (Float)(Sint32)key->keyframe;
    span = (Sint32)next->keyframe - (Sint32)key->keyframe;
    if (span > 0) {
        inverse = (Float)span;
        inverse = _builtin_fsrra(inverse);
        inverse *= inverse;
        t *= inverse;
    }
    rest = 1.0F - t;
    x = next->key[0] - key->key[0];
    if (x > HALF_TURN) {
        x -= TURN;
    } else if (x < -HALF_TURN) {
        x += TURN;
    }
    x += key->key[0];
    y = next->key[1] - key->key[1];
    if (y > HALF_TURN) {
        y -= TURN;
    } else if (y < -HALF_TURN) {
        y += TURN;
    }
    y += key->key[1];
    z = next->key[2] - key->key[2];
    if (z > HALF_TURN) {
        z -= TURN;
    } else if (z < -HALF_TURN) {
        z += TURN;
    }
    z += key->key[2];
    out[0] = (Angle)(((Float)key->key[0] * rest) + ((Float)x * t));
    out[1] = (Angle)(((Float)key->key[1] * rest) + ((Float)y * t));
    out[2] = (Angle)(((Float)key->key[2] * rest) + ((Float)z * t));
}
#else
static void linear_angles_short(NJS_MKEY_A *keys, Uint32 index, Uint32 nb,
                                Angle *out)
{
#ifdef DREAMCAST
#ifdef NONMATCHING
    /* faster: branch wrap avoids __udivsi3 modulo and shz_divf_fsrra replaces
     * FDIV; span > 0 guarantees a positive denominator */
    {
        NJS_MKEY_A *key = &keys[index];
        NJS_MKEY_A *next = &keys[index + 1 < nb ? index + 1 : 0];
        Sint32 span = (Sint32)(next->keyframe - key->keyframe);
        Float t = _nj_motion_data_info_.frame - (Float)key->keyframe;
        Float s;
        Angle x;
        Angle y;
        Angle z;

        if (span > 0) {
            t = shz_divf_fsrra(t, (Float)span);
        }
        s = 1.0F - t;
        x = next->key[0] - key->key[0];
        if (x > HALF_TURN) {
            x -= TURN;
        } else if (x < -HALF_TURN) {
            x += TURN;
        }
        x += key->key[0];
        y = next->key[1] - key->key[1];
        if (y > HALF_TURN) {
            y -= TURN;
        } else if (y < -HALF_TURN) {
            y += TURN;
        }
        y += key->key[1];
        z = next->key[2] - key->key[2];
        if (z > HALF_TURN) {
            z -= TURN;
        } else if (z < -HALF_TURN) {
            z += TURN;
        }
        z += key->key[2];
        out[0] = (Angle)(((Float)key->key[0] * s) + ((Float)x * t));
        out[1] = (Angle)(((Float)key->key[1] * s) + ((Float)y * t));
        out[2] = (Angle)(((Float)key->key[2] * s) + ((Float)z * t));
        return;
    }
#endif
#endif
    /* @hack spelling: the divisor picked from an array of 1 and the span,
     * where a conditional would do */
    Float divisor[2] = {1.0F, 1.0F};
    NJS_MKEY_A *key = &keys[index];
    NJS_MKEY_A *next = &keys[(index + 1) % nb];
    Float t;
    Float s;
    /* the next key's angles. each is moved a turn toward key's where the two
     * lie over half a turn apart. so keys less than a turn and a half apart
     * blend the shorter way */
    Angle x;
    Angle y;
    Angle z;

    divisor[1] = (Float)(next->keyframe - key->keyframe);
    t = (_nj_motion_data_info_.frame - (Float)key->keyframe) /
        divisor[(Sint32)(next->keyframe - key->keyframe) > 0];
    s = 1.0F - t;
    x = next->key[0] - key->key[0];
    if (x > HALF_TURN) {
        x -= TURN;
    } else if (x < -HALF_TURN) {
        x += TURN;
    }
    x += key->key[0];
    y = next->key[1] - key->key[1];
    if (y > HALF_TURN) {
        y -= TURN;
    } else if (y < -HALF_TURN) {
        y += TURN;
    }
    y += key->key[1];
    z = next->key[2] - key->key[2];
    if (z > HALF_TURN) {
        z -= TURN;
    } else if (z < -HALF_TURN) {
        z += TURN;
    }
    z += key->key[2];
    out[0] = (Angle)(((Float)key->key[0] * s) + ((Float)x * t));
    out[1] = (Angle)(((Float)key->key[1] * s) + ((Float)y * t));
    out[2] = (Angle)(((Float)key->key[2] * s) + ((Float)z * t));
}
#endif

#if REGION <= REGION_JAPAN
void (*_nj_motion_data_func_table_[5])(NJS_OBJECT *obj) = {
    motion_node_step_0, motion_node_step_1, motion_node_step_2,
    motion_node_step_3, motion_node_step_4};
void (*_nj_shape_data_func_table_[4])(NJS_OBJECT *obj) = {
    shape_node_step_0, shape_node_step_1, shape_node_step_1, shape_node_step_2};
void (*_nj_motion_int_f_func_table_[2])(NJS_MKEY_F *keys, Uint32 index,
                                        Uint32 nb, Float *out) = {linear_vector,
                                                                  cubic_vector};
void (*_nj_motion_int_a_func_table_[2])(NJS_MKEY_A *keys, Uint32 index,
                                        Uint32 nb, Angle *out) = {linear_angles,
                                                                  cubic_angles};
void (*_nj_shape_int_func_table_[2])(NJS_OBJECT *obj) = {draw_linear_shape,
                                                         draw_cubic_shape};
void (*_nj_motion_int_a_func_table_old_[2])(NJS_MKEY_A *keys, Uint32 index,
                                            Uint32 nb, Angle *out) = {
    linear_angles_short, cubic_angles};

#endif