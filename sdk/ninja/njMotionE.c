#if REGION <= REGION_JAPAN
/* the easy motion draws, which draw each model with njEasyDrawModel. their
 * steps are this file's own. they interpolate the motion and the shape motion
 * linearly, whatever interpolation each names, and blend each angle straight,
 * not the short way round */
#include <ninja.h>
#include <sg_xpt.h>
#ifdef DREAMCAST
#ifdef NONMATCHING
#include "ninja/njmotion_zam.h"
#endif
#endif
#else
/* the easy motion draws, which draw each model with njEasyDrawModel. their
 * steps are this file's own. they interpolate the motion and the shape motion
 * linearly, whatever interpolation each names, and blend each angle straight,
 * not the short way round. the March 1999 Ninja's: each interpolation divides
 * by the span between its keys, and the steps find their key inline */
#include <ninja.h>
#include <sg_xpt.h>

/* the squared length a blended normal must pass to be scaled to length 1 */
#define MIN_LENGTH2 0.00001F
#endif

static void translate_keys(NJS_OBJECT *object);
static void scale_keys(NJS_OBJECT *object);
static void rotate_keys_xyz(NJS_OBJECT *object);
static void rotate_keys_zxy(NJS_OBJECT *object);
static void translate_object(NJS_OBJECT *object);
static void rotate_object_xyz(NJS_OBJECT *object);
static void rotate_object_zxy(NJS_OBJECT *object);
static void scale_object(NJS_OBJECT *object);
static void motion_node_0(NJS_OBJECT *object);
static void motion_node_1(NJS_OBJECT *object);
static void motion_node_2(NJS_OBJECT *object);
static void motion_node_3(NJS_OBJECT *object);
static void motion_node_4(NJS_OBJECT *object);
static void shape_node_0(NJS_OBJECT *object);
static void shape_node_1(NJS_OBJECT *object);
static void shape_node_2(NJS_OBJECT *object);

/* the node steps, by the motion's factor count, and the shape node steps, by
 * what the shape motion moves */
static void (*motion_steps[])(NJS_OBJECT *obj) = {
    motion_node_0, motion_node_1, motion_node_2, motion_node_3, motion_node_4};
static void (*shape_steps[])(NJS_OBJECT *obj) = {shape_node_0, shape_node_1,
                                                 shape_node_1, shape_node_2};
/* the motion's factor count */
static Uint16 motion_count;
/* the motion's type, whose NJD_MTYPE_ bits say which factors it has */
static Uint16 motion_type;
/* what the shape motion moves: SHAPE_POINTS, SHAPE_NORMALS or SHAPE_BOTH */
static Uint16 shape_parts;
#if REGION <= REGION_JAPAN
/* the shape motion's type, which this file stores and never reads */
#else
/* the shape motion's type */
#endif
static Uint16 shape_type;

#if REGION <= REGION_JAPAN
/* set up the shape motion at frame, and choose its shape node step by what it
 * moves. with a null shape motion, each node's model is drawn as it is.
 * returns 1, with nothing set up, when frame is not below the shape motion's
 * nbFrame, else 0 */
static int start_easy_shape(NJS_MOTION *shape, Float frame)
{
    struct nj_motion_info *info = &_nj_shape_data_info_;
    Uint16 parts = 0;
    Uint16 type = 0;

    if (shape) {
        if (!(frame < (Float)(Sint32)shape->nbFrame)) {
            return 1;
        }
        info->mdata = shape->mdata;
        info->nbFrame = shape->nbFrame;
        type = shape->type;
    }
    info->frame = frame;
    info->factor = 0;
    info->m = NULL;
    if (type & NJD_MTYPE_VERT_4) {
        parts = SHAPE_POINTS;
    }
    if (type & NJD_MTYPE_NORM_5) {
        parts += SHAPE_NORMALS;
    }
    _nj_shape_data_func_ = shape_steps[parts];
    shape_type = type;
    shape_parts = parts;
    return 0;
}

/* set up the motion at frame, with its factor count and type. a null motion
 * has no factors and no type, so each node is posed by its own pos, ang and
 * scl. returns 1, with nothing set up, when frame is not below the motion's
 * nbFrame, else 0 */
static int start_easy_motion(NJS_MOTION *motion, Float frame)
{
    Uint16 type = 0;
    Uint16 count = 0;

    if (motion) {
        if (!(frame < (Float)(Sint32)motion->nbFrame)) {
            return 1;
        }
        _nj_motion_data_info_.mdata = motion->mdata;
        _nj_motion_data_info_.nbFrame = motion->nbFrame;
        count = motion->inp_fn & ~NJD_MTYPE_MASK;
        type = motion->type;
    }
    _nj_motion_data_info_.frame = frame;
    _nj_motion_data_info_.factor = 0;
    _nj_motion_data_info_.m = NULL;
    motion_count = count;
    motion_type = type;
    return 0;
}

/* choose the node step by the motion's factor count. each of the position,
 * angle and scale steps reads keys where the motion's type has that factor,
 * and the node's own pos, ang or scl otherwise. the angle step turns every
 * node in the order object's NJD_EVAL_ZXY_ANG gives */
static void select_easy_steps(NJS_OBJECT *object)
{
    Uint16 type = motion_type;
    Uint32 zxy;
    void (*step)(NJS_OBJECT *obj);

    _nj_motion_data_func_ = motion_steps[motion_count];
    step = translate_object;
    if (type & NJD_MTYPE_POS_0) {
        step = translate_keys;
    }
    _nj_motion_translate_ = step;
    zxy = object->evalflags & NJD_EVAL_ZXY_ANG;
    if (type & NJD_MTYPE_ANG_1) {
        step = rotate_keys_xyz;
        if (zxy) {
            step = rotate_keys_zxy;
        }
    } else {
        step = rotate_object_xyz;
        if (zxy) {
            step = rotate_object_zxy;
        }
    }
    _nj_motion_rotate_ = step;
    step = scale_object;
    if (type & NJD_MTYPE_SCL_2) {
        step = scale_keys;
    }
    _nj_motion_scale_ = step;
}

/* set *index to the last of count keys whose keyframe is at most the motion's
 * frame. the frame is truncated and compared unsigned. *index is 0 where no
 * keyframe after the first is at most the frame. the keys must be in frame
 * order, and count at least 1. keys holds NJS_MKEY_F or NJS_MKEY_A, both 16
 * bytes with the keyframe first */
static void find_vector_key(void *keys, Uint32 count, Uint32 *index)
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

/* find_vector_key for shape keys, at the shape motion's frame */
static void find_shape_key(NJS_MKEY_P *keys, Uint32 count, Uint32 *index)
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
/* set lower to the index of the last key at keys whose keyframe is at most
 * frame. lower must start at 0, and upper at the count of keys, which must lie
 * in keyframe order */
#define FIND_KEY(keys, frame, lower, upper, middle)                            \
    while ((upper) - (lower) > 1) {                                            \
        (middle) = ((lower) + (upper)) >> 1;                                   \
        if ((frame) >= (keys)[middle].keyframe) {                              \
            (lower) = (middle);                                                \
        } else {                                                               \
            (upper) = (middle);                                                \
        }                                                                      \
    }
#endif

#if REGION <= REGION_JAPAN
/* interpolate key index's three values linearly toward the next key's, into
 * out. the key after the last is the first. the weight t is the motion's frame
 * less the key's keyframe. where span, the next keyframe less the key's, is
 * above 0, t is then multiplied by an approximate 1 / span: FSRRA's
 * 1 / sqrt(span), squared */
static void sample_vector(NJS_MKEY_F *keys, Uint32 index, Uint32 count,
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
    /* @hack type: the keyframe read as a Sint32, not converted to one, so the
     * span subtracts straight into R5, SUB R3,R5 at 0x8c61593c; converted, as
     * (Float)(Sint32)key->keyframe, it subtracts into R2 and copies it to R5,
     * the function is 2 bytes longer, and 34 of 49 words differ */
    t = _nj_motion_data_info_.frame - (Float)(*(const Sint32 *)&key->keyframe);
    span = next->keyframe - key->keyframe;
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
    out = out + 3;
    x = *a++;
    term = *b++;
    x *= rest;
    term *= t;
    x += term;
    y = *a++;
    term = *b++;
    y *= rest;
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
/* interpolate key index's three values linearly toward the next key's, into
 * out. the key after the last is the first. the weight t is the motion's frame
 * less the key's keyframe, over the span to the next keyframe where that span
 * is above 0 */
static void sample_vector(NJS_MKEY_F *keys, Uint32 index, Uint32 nb, Float *out)
{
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
/* sample_vector for angles, each blended as a Float and truncated */
static void sample_angles(NJS_MKEY_A *keys, Uint32 index, Uint32 count,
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
    /* @hack type: the keyframe read as a Sint32, not converted to one, so the
     * span subtracts straight into R5, SUB R3,R5 at 0x8c61599e; converted, as
     * (Float)(Sint32)key->keyframe, it subtracts into R2 and copies it to R5,
     * the code fills the pad before the pool, and 49 of 65 words differ */
    t = _nj_motion_data_info_.frame - (Float)(*(const Sint32 *)&key->keyframe);
    span = next->keyframe - key->keyframe;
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
#else
/* sample_vector for angles, each blended straight as a Float and truncated */
static void sample_angles(NJS_MKEY_A *keys, Uint32 index, Uint32 nb, Angle *out)
{
    /* @hack spelling: as in sample_vector */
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
/* translate_keys, scale_keys, rotate_keys_xyz and rotate_keys_zxy, the keyed
 * steps. each reads the motion's next factor for the node: it moves the
 * current matrix by the factor's keys at the motion's frame, or by the node's
 * own pos, ang or scl where the factor has no keys. it then moves
 * _nj_motion_data_info_.factor past the factor */
static void translate_keys(NJS_OBJECT *object)
{
    struct nj_motion_info *info = &_nj_motion_data_info_;
    Uint32 factor = info->factor;
    NJS_MKEY_F *keys = info->p[factor];
    Float *pos = object->pos;
    Uint32 index;
    Float value[3];
    Float x;
    Float y;
    Float z;

    if (keys) {
        Uint32 count = info->nb[factor];
        find_vector_key(keys, count, &index);
        sample_vector(keys, index, count, value);
        pos = value;
    }
    x = *pos++;
    y = *pos++;
    z = *pos;
    njTranslate(NULL, x, y, z);
    info->factor = factor + 1;
}
#else
/* the factor steps. where the motion's current factor has keys, each
 * interpolates them at the frame, wrapped to the motion's length, and moves
 * the matrix by the result. else it moves the matrix by the node's own values.
 * then it moves on to the next factor */
#define KEY_STEP(KEY, sample, call, own)                                       \
    KEY *keys;                                                                 \
    Uint32 nb;                                                                 \
    Uint32 frame;                                                              \
    Uint32 lower;                                                              \
    Uint32 upper;                                                              \
    Uint32 middle;                                                             \
                                                                               \
    keys = _nj_motion_data_info_.p[_nj_motion_data_info_.factor];              \
    if (keys) {                                                                \
        nb = _nj_motion_data_info_.nb[_nj_motion_data_info_.factor];           \
        lower = 0;                                                             \
        upper = nb;                                                            \
        frame = (Uint32)_nj_motion_data_info_.frame;                           \
        frame %= _nj_motion_data_info_.nbFrame;                                \
        FIND_KEY(keys, frame, lower, upper, middle);                           \
        sample(keys, lower, nb, value);                                        \
        call(NULL, value[0], value[1], value[2]);                              \
    } else {                                                                   \
        call(NULL, (own)[0], (own)[1], (own)[2]);                              \
    }                                                                          \
    _nj_motion_data_info_.factor++;

static void translate_keys(NJS_OBJECT *object)
{
    Float value[3];
    KEY_STEP(NJS_MKEY_F, sample_vector, njTranslate, object->pos)
}
#endif

#if REGION <= REGION_JAPAN
static void scale_keys(NJS_OBJECT *object)
{
    struct nj_motion_info *info = &_nj_motion_data_info_;
    Uint32 factor = info->factor;
    NJS_MKEY_F *keys = info->p[factor];
    Float *scl = object->scl;
    Uint32 index;
    Float value[3];
    Float x;
    Float y;
    Float z;

    if (keys) {
        Uint32 count = info->nb[factor];
        find_vector_key(keys, count, &index);
        sample_vector(keys, index, count, value);
        scl = value;
    }
    x = *scl++;
    y = *scl++;
    z = *scl;
    njScale(NULL, x, y, z);
    info->factor = factor + 1;
}
#else
static void scale_keys(NJS_OBJECT *object)
{
    Float value[3];
    KEY_STEP(NJS_MKEY_F, sample_vector, njScale, object->scl)
}
#endif

#if REGION <= REGION_JAPAN
static void rotate_keys_xyz(NJS_OBJECT *object)
{
    struct nj_motion_info *info = &_nj_motion_data_info_;
    Uint32 factor = info->factor;
    NJS_MKEY_A *keys = info->p[factor];
    Angle *ang = object->ang;
    Uint32 index;
    Angle value[3];
    Angle x;
    Angle y;
    Angle z;

    if (keys) {
        Uint32 count = info->nb[factor];
        find_vector_key(keys, count, &index);
        sample_angles(keys, index, count, value);
        ang = value;
    }
    x = ang[0];
    y = ang[1];
    z = ang[2];
    njRotateXYZ(NULL, x, y, z);
    info->factor = factor + 1;
}
#else
static void rotate_keys_xyz(NJS_OBJECT *object)
{
    Angle value[3];
    KEY_STEP(NJS_MKEY_A, sample_angles, njRotateXYZ, object->ang)
}
#endif

#if REGION <= REGION_JAPAN
static void rotate_keys_zxy(NJS_OBJECT *object)
{
    struct nj_motion_info *info = &_nj_motion_data_info_;
    Uint32 factor = info->factor;
    NJS_MKEY_A *keys = info->p[factor];
    Angle *ang = object->ang;
    Uint32 index;
    Angle value[3];
    Angle x;
    Angle y;
    Angle z;

    if (keys) {
        Uint32 count = info->nb[factor];
        find_vector_key(keys, count, &index);
        sample_angles(keys, index, count, value);
        ang = value;
    }
    x = ang[0];
    y = ang[1];
    z = ang[2];
    njRotateZXY(NULL, x, y, z);
    info->factor = factor + 1;
}
#else
static void rotate_keys_zxy(NJS_OBJECT *object)
{
    Angle value[3];
    KEY_STEP(NJS_MKEY_A, sample_angles, njRotateZXY, object->ang)
}
#endif

#if REGION <= REGION_JAPAN
/* set pair[0] and pair[1] to the points or normals of key index and the next
 * key. the key after the last is the first. returns t, the weight of the next
 * key, as sample_vector forms it at the shape motion's frame */
static Float sample_shape(NJS_MKEY_P *keys, Uint32 index, Uint32 count,
                          NJS_POINT3 **pair)
{
    NJS_MKEY_P *key = &keys[index];
    NJS_MKEY_P *next = keys;
    Float t;
    Float inverse;
    Sint32 span;

    if (index + 1 < count) {
        next = key + 1;
    }
    /* @hack type: the keyframe read as a Sint32, not converted to one, so the
     * span subtracts straight into R5, SUB R3,R5 at 0x8c615be2; converted, as
     * (Float)(Sint32)key->keyframe, it subtracts into R2 and copies it to R5,
     * the function is 2 bytes longer, and 20 of 31 words differ */
    t = _nj_shape_data_info_.frame - (Float)(*(const Sint32 *)&key->keyframe);
    span = next->keyframe - key->keyframe;
    if (span > 0) {
        inverse = (Float)span;
        inverse = _builtin_fsrra(inverse);
        inverse *= inverse;
        t *= inverse;
    }
    pair += 2;
    *--pair = next->key;
    *--pair = key->key;
    return t;
}
#else
/* set out[0] and out[1] to the points or normals of key index and the next
 * key. the key after the last is the first. returns t, the weight of the next
 * key, as sample_vector forms it at the shape motion's frame */
static Float sample_shape(NJS_MKEY_P *keys, Uint32 index, Uint32 nb, void **out)
{
    /* @hack spelling: as in sample_vector */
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
 * each call. size=4 is its length in bytes. without it, SHC can write a
 * literal pool ahead of the expansion, behind a BRA that skips the pool, and
 * the use-assembler-pools patch refuses a pool so guarded */
/* @asm operand: fipr-registers, FIPR FV4,FV4 at 0x8c615c36 squares the blended
 * normal in the registers it is in */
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
static void blend_normal(Float *a, Float *b, Float *out, Float t)
{
    Float rest;
    Float x;
    Float y;
    Float z;
    Float term;
    Float length;

    rest = 1.0F - t;
    /* @hack spelling: Float pointers walk the a, b and out points' x, y and z,
     * which gives the FMOV.S @R4+ and @R5+ loads (0x8c615c12 to 0x8c615c2a) and
     * the FMOV.S @-R14 stores (0x8c615c56 to 0x8c615c5a); with NJS_POINT3
     * parameters read and stored by member, 42 of 50 words differ and the
     * section is 4 bytes longer */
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
/* blend v1 and v2, rate of the way to v2, into out. out is scaled to unit
 * length by FSRRA's approximate 1 / sqrt. a blend whose squared length is not
 * above MIN_LENGTH2 becomes (0, 0, 1) */
/* @hack type: out a Float *, where an NJS_VECTOR * would do */
static void blend_normal(NJS_VECTOR *v1, NJS_VECTOR *v2, Float *out, Float rate)
{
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
static void blend_point(Float *a, Float *b, Float *out, Float t)
{
    Float rest;
    Float x;
    Float y;
    Float z;
    Float term;

    /* @hack spelling: Float pointers walk the a, b and out points' x, y and z,
     * which gives the FMOV.S @R4+ and @R5+ loads (0x8c615c66 to 0x8c615c84) and
     * the FMOV.S @-R6 stores (0x8c615c8a to 0x8c615c90); with NJS_POINT3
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

/* where the shape motion's current factor has keys, fill pair and *t as
 * sample_shape does, and add SHAPE_POINTS to *found */
static void get_shape_points(Sint32 *found, Float *t, NJS_POINT3 **pair)
{
    struct nj_motion_info *info = &_nj_shape_data_info_;
    Uint32 factor = info->factor;
    NJS_MKEY_P *keys = info->p[factor];
    Uint32 index;

    if (keys) {
        Uint32 count = info->nb[factor];
        find_shape_key(keys, count, &index);
        *t = sample_shape(keys, index, count, pair);
        *found += SHAPE_POINTS;
    }
}
#else
/* blend p1 and p2, rate of the way to p2, into out */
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
/* get_shape_points for normals, which adds SHAPE_NORMALS to *found */
static void get_shape_normals(Sint32 *found, Float *t, NJS_POINT3 **pair)
{
    struct nj_motion_info *info = &_nj_shape_data_info_;
    Uint32 factor = info->factor;
    NJS_MKEY_P *keys = info->p[factor];
    Uint32 index;

    if (keys) {
        Uint32 count = info->nb[factor];
        find_shape_key(keys, count, &index);
        *t = sample_shape(keys, index, count, pair);
        *found += SHAPE_NORMALS;
    }
}
#else
/* where the shape motion's current factor has keys, set keys_out and t as
 * sample_shape does, and add part to found */
#define SAMPLE_SHAPE(keys_out, t, part)                                        \
    keys = _nj_shape_data_info_.p[_nj_shape_data_info_.factor];                \
    if (keys) {                                                                \
        nb = _nj_shape_data_info_.nb[_nj_shape_data_info_.factor];             \
        lower = 0;                                                             \
        upper = nb;                                                            \
        frame = (Uint32)_nj_shape_data_info_.frame;                            \
        FIND_KEY(keys, frame, lower, upper, middle);                           \
        (t) = sample_shape(keys, lower, nb, (keys_out));                       \
        found += (part);                                                       \
    }
#endif

#if REGION <= REGION_JAPAN
/* set the first count points of _nj_shape_buf_ by blend_point, each from the
 * same point of pair[0] and pair[1] at t, and set model->points to them. count
 * must be at least 1 */
static void morph_points(NJS_MODEL *model, Sint32 count, NJS_POINT3 **pair,
                         Float t)
{
    NJS_POINT3 *out = (NJS_POINT3 *)_nj_shape_buf_;
    NJS_POINT3 *buffer = out;
    NJS_POINT3 *a = pair[0];
    NJS_POINT3 *b = pair[1];
    Sint32 left = count;

    do {
        blend_point(&a->x, &b->x, &out->x, t);
        a++;
        b++;
        out++;
    } while (--left != 0);
    model->points = buffer;
}

/* morph_points for normals, each set by blend_normal, with model->normals set
 * to them */
static void morph_normals(NJS_MODEL *model, Sint32 count, NJS_POINT3 **pair,
                          Float t)
{
    NJS_POINT3 *out = (NJS_POINT3 *)_nj_shape_buf_;
    NJS_POINT3 *buffer = out;
    NJS_POINT3 *a = pair[0];
    NJS_POINT3 *b = pair[1];
    Sint32 left = count;

    do {
        blend_normal(&a->x, &b->x, &out->x, t);
        a++;
        b++;
        out++;
    } while (--left != 0);
    model->normals = buffer;
}

/* morph_normals, but into the count points of _nj_shape_buf_ that follow those
 * morph_points sets */
static void morph_normals_after_points(NJS_MODEL *model, Sint32 count,
                                       NJS_POINT3 **pair, Float t)
{
    /* @hack spelling: the float index walks the buffer's NJS_POINT3 members to
     * the normals after count points, which loads the buffer pointer into R0
     * (MOV.L
     * @R2,R0 at 0x8c615dfa); as (NJS_POINT3 *)_nj_shape_buf_ + count, 3 of 40
     * words differ */
    NJS_POINT3 *out = (NJS_POINT3 *)&_nj_shape_buf_[count * 3];
    NJS_POINT3 *buffer = out;
    NJS_POINT3 *a = pair[0];
    NJS_POINT3 *b = pair[1];
    Sint32 left = count;

    do {
        blend_normal(&a->x, &b->x, &out->x, t);
        a++;
        b++;
        out++;
    } while (--left != 0);
    model->normals = buffer;
}

/* the shape step, which draws the node's model with njEasyDrawModel. where the
 * shape motion has keys for the model's points, normals or both, it morphs them
 * into _nj_shape_buf_ for the draw, the normals after the points where both
 * are morphed. it then restores the model's own points and normals. a null
 * model, or one under NJD_EVAL_HIDE, is left alone */
static void draw_morphed_model(NJS_OBJECT *object)
{
    NJS_MODEL *model = object->model;
    NJS_POINT3 *point_pair[2];
    NJS_POINT3 *normal_pair[2];
    NJS_POINT3 *points;
    NJS_POINT3 *normals;
    Float point_t;
    Float normal_t;
    Sint32 found;
    Sint32 count;

    if (!model || (object->evalflags & NJD_EVAL_HIDE)) {
        return;
    }
    points = model->points;
    normals = model->normals;
    count = model->nbPoint;
    found = 0;
    switch (shape_parts) {
    case SHAPE_POINTS:
        get_shape_points(&found, &point_t, point_pair);
        break;
    case SHAPE_NORMALS:
        get_shape_normals(&found, &normal_t, normal_pair);
        break;
    case SHAPE_BOTH:
        get_shape_points(&found, &point_t, point_pair);
        _nj_shape_data_info_.factor++;
        get_shape_normals(&found, &normal_t, normal_pair);
        break;
    }
    switch (found) {
    case SHAPE_POINTS:
        morph_points(model, count, point_pair, point_t);
        break;
    case SHAPE_NORMALS:
        morph_normals(model, count, normal_pair, normal_t);
        break;
    case SHAPE_BOTH:
        morph_points(model, count, point_pair, point_t);
        morph_normals_after_points(model, count, normal_pair, normal_t);
        break;
    }
    njEasyDrawModel(model);
    model->points = points;
    model->normals = normals;
}
#else
/* draw object's model, its points and normals blended from the shape
 * motion's keys into _nj_shape_buf_ where it has them, then restore them */
static void draw_morphed_model(NJS_OBJECT *object)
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
    /* @hack type: the buffer and the keys' vertices as floats, three to a
     * vertex, where NJS_POINT3 and NJS_VECTOR pointers would do */
    Float *buf;
    Float *normal_buf;
    Float *p1;
    Float *p2;
    Float *n1;
    Float *n2;
    Sint32 i;

    found = 0;
    if (object->model && !(object->evalflags & NJD_EVAL_HIDE)) {
        points = object->model->points;
        normals = object->model->normals;
        nbpoint = object->model->nbPoint;
        switch (shape_parts) {
        case SHAPE_POINTS:
            SAMPLE_SHAPE(point_keys, point_t, SHAPE_POINTS)
            break;
        case SHAPE_NORMALS:
            SAMPLE_SHAPE(normal_keys, normal_t, SHAPE_NORMALS)
            break;
        case SHAPE_BOTH:
            SAMPLE_SHAPE(point_keys, point_t, SHAPE_POINTS)
            _nj_shape_data_info_.factor++;
            SAMPLE_SHAPE(normal_keys, normal_t, SHAPE_NORMALS)
            break;
        }
        buf = _nj_shape_buf_;
        switch (found) {
        case SHAPE_POINTS:
            p1 = point_keys[0];
            p2 = point_keys[1];
            for (i = 0; i < nbpoint; i++) {
                blend_point((NJS_POINT3 *)&p1[i * 3], (NJS_POINT3 *)&p2[i * 3],
                            (NJS_POINT3 *)&buf[i * 3], point_t);
            }
            object->model->points = (NJS_POINT3 *)buf;
            break;
        case SHAPE_NORMALS:
            normal_buf = buf;
            n1 = normal_keys[0];
            n2 = normal_keys[1];
            for (i = 0; i < nbpoint; i++) {
                blend_normal((NJS_VECTOR *)&n1[i * 3], (NJS_VECTOR *)&n2[i * 3],
                             &normal_buf[i * 3], normal_t);
            }
            object->model->normals = (NJS_VECTOR *)normal_buf;
            break;
        case SHAPE_BOTH:
            normal_buf = &buf[nbpoint * 3];
            p1 = point_keys[0];
            p2 = point_keys[1];
            n1 = normal_keys[0];
            n2 = normal_keys[1];
            for (i = 0; i < nbpoint; i++) {
                blend_point((NJS_POINT3 *)&p1[i * 3], (NJS_POINT3 *)&p2[i * 3],
                            (NJS_POINT3 *)&buf[i * 3], point_t);
                blend_normal((NJS_VECTOR *)&n1[i * 3], (NJS_VECTOR *)&n2[i * 3],
                             &normal_buf[i * 3], normal_t);
            }
            object->model->points = (NJS_POINT3 *)buf;
            object->model->normals = (NJS_VECTOR *)normal_buf;
            break;
        }
        njEasyDrawModel(object->model);
        object->model->points = points;
        object->model->normals = normals;
    }
}
#endif

#if REGION <= REGION_JAPAN
/* translate_object, rotate_object_xyz, rotate_object_zxy and scale_object,
 * the steps that move the current matrix by the node's own pos, ang or scl,
 * for a factor the motion's type lacks */
static void translate_object(NJS_OBJECT *object)
{
    Float *pos = object->pos;
    Float x;
    Float y;
    Float z;

    x = *pos++;
    y = *pos++;
    z = *pos;
    njTranslate(NULL, x, y, z);
}
#else
static void translate_object(NJS_OBJECT *object)
{
    njTranslate(NULL, object->pos[0], object->pos[1], object->pos[2]);
}
#endif

#if REGION <= REGION_JAPAN
static void rotate_object_xyz(NJS_OBJECT *object)
{
    Angle *ang = object->ang;
    Angle x;
    Angle y;
    Angle z;

    x = ang[0];
    y = ang[1];
    z = ang[2];
    njRotateXYZ(NULL, x, y, z);
}
#else
static void rotate_object_xyz(NJS_OBJECT *object)
{
    njRotateXYZ(NULL, object->ang[0], object->ang[1], object->ang[2]);
}
#endif

#if REGION <= REGION_JAPAN
static void rotate_object_zxy(NJS_OBJECT *object)
{
    Angle *ang = object->ang;
    Angle x;
    Angle y;
    Angle z;

    x = ang[0];
    y = ang[1];
    z = ang[2];
    njRotateZXY(NULL, x, y, z);
}
#else
static void rotate_object_zxy(NJS_OBJECT *object)
{
    njRotateZXY(NULL, object->ang[0], object->ang[1], object->ang[2]);
}
#endif

#if REGION <= REGION_JAPAN
static void scale_object(NJS_OBJECT *object)
{
    Float *scl = object->scl;
    Float x;
    Float y;
    Float z;

    x = *scl++;
    y = *scl++;
    z = *scl;
    njScale(NULL, x, y, z);
}
#else
static void scale_object(NJS_OBJECT *object)
{
    njScale(NULL, object->scl[0], object->scl[1], object->scl[2]);
}
#endif

#if REGION <= REGION_JAPAN
/* motion_node_0 to motion_node_4, the node steps, by the motion's factor
 * count. each runs the position, angle and scale steps on the node. with a
 * count above 0, a step first points the motion at the node's record, an
 * NJS_MDATA1 to NJS_MDATA4 by the count, from its first factor, and after the
 * three steps moves the motion's mdata to the next node's record */
#endif
static void motion_node_0(NJS_OBJECT *object)
{
    _nj_motion_translate_(object);
    _nj_motion_rotate_(object);
    _nj_motion_scale_(object);
}

#if REGION <= REGION_JAPAN
static void motion_node_1(NJS_OBJECT *object)
{
    struct nj_motion_info *info = &_nj_motion_data_info_;
    NJS_MDATA1 *record = info->mdata;

    info->p = record->p;
    info->nb = record->nb;
    info->factor = 0;
    _nj_motion_translate_(object);
    _nj_motion_rotate_(object);
    _nj_motion_scale_(object);
    info->mdata = record + 1;
}
#else
/* take the node's entry from the motion, run the steps on the node, and move
 * on to the next node's entry */
#define MOTION_NODE(object, ENTRY)                                             \
    ENTRY *entry = _nj_motion_data_info_.mdata;                                \
                                                                               \
    _nj_motion_data_info_.p = entry->p;                                        \
    _nj_motion_data_info_.nb = entry->nb;                                      \
    _nj_motion_data_info_.factor = 0;                                          \
    _nj_motion_translate_(object);                                             \
    _nj_motion_rotate_(object);                                                \
    _nj_motion_scale_(object);                                                 \
    /* @hack spelling: entry stepped on, then stored, where a store of         \
     * entry + 1 would do */                                                   \
    entry++;                                                                   \
    _nj_motion_data_info_.mdata = entry;

static void motion_node_1(NJS_OBJECT *object)
{
    MOTION_NODE(object, NJS_MDATA1)
}
#endif

#if REGION <= REGION_JAPAN
static void motion_node_2(NJS_OBJECT *object)
{
    struct nj_motion_info *info = &_nj_motion_data_info_;
    NJS_MDATA2 *record = info->mdata;

    info->p = record->p;
    info->nb = record->nb;
    info->factor = 0;
    _nj_motion_translate_(object);
    _nj_motion_rotate_(object);
    _nj_motion_scale_(object);
    info->mdata = record + 1;
}
#else
static void motion_node_2(NJS_OBJECT *object)
{
    MOTION_NODE(object, NJS_MDATA2)
}
#endif

#if REGION <= REGION_JAPAN
static void motion_node_3(NJS_OBJECT *object)
{
    struct nj_motion_info *info = &_nj_motion_data_info_;
    NJS_MDATA3 *record = info->mdata;

    info->p = record->p;
    info->nb = record->nb;
    info->factor = 0;
    _nj_motion_translate_(object);
    _nj_motion_rotate_(object);
    _nj_motion_scale_(object);
    info->mdata = record + 1;
}
#else
static void motion_node_3(NJS_OBJECT *object)
{
    MOTION_NODE(object, NJS_MDATA3)
}
#endif

#if REGION <= REGION_JAPAN
static void motion_node_4(NJS_OBJECT *object)
{
    struct nj_motion_info *info = &_nj_motion_data_info_;
    NJS_MDATA4 *record = info->mdata;

    info->p = record->p;
    info->nb = record->nb;
    info->factor = 0;
    _nj_motion_translate_(object);
    _nj_motion_rotate_(object);
    _nj_motion_scale_(object);
    info->mdata = record + 1;
}
#else
static void motion_node_4(NJS_OBJECT *object)
{
    MOTION_NODE(object, NJS_MDATA4)
}
#endif

#if REGION <= REGION_JAPAN
/* shape_node_0 to shape_node_2, the shape node steps, by what the shape
 * motion moves. with neither points nor normals, the step draws the node's
 * model as it is, with njEasyDrawModel, unless the model is null or under
 * NJD_EVAL_HIDE. otherwise a step points the shape motion at the node's
 * record, an NJS_MDATA1 for one part or an NJS_MDATA2 for both, from its first
 * factor. it runs draw_morphed_model, then moves the shape motion's mdata to
 * the next node's record */
#endif
static void shape_node_0(NJS_OBJECT *object)
{
    if (object->model && !(object->evalflags & NJD_EVAL_HIDE)) {
        njEasyDrawModel(object->model);
    }
}

#if REGION <= REGION_JAPAN
static void shape_node_1(NJS_OBJECT *object)
{
    struct nj_motion_info *info = &_nj_shape_data_info_;
    NJS_MDATA1 *record = info->mdata;

    info->p = record->p;
    info->nb = record->nb;
    info->factor = 0;
    draw_morphed_model(object);
    info->mdata = record + 1;
}
#else
/* MOTION_NODE for the shape motion, whose step draws the node's model */
#define SHAPE_NODE(object, ENTRY)                                              \
    ENTRY *entry = _nj_shape_data_info_.mdata;                                 \
                                                                               \
    _nj_shape_data_info_.p = entry->p;                                         \
    _nj_shape_data_info_.nb = entry->nb;                                       \
    _nj_shape_data_info_.factor = 0;                                           \
    draw_morphed_model(object);                                                \
    /* @hack spelling: as in MOTION_NODE */                                    \
    entry++;                                                                   \
    _nj_shape_data_info_.mdata = entry;

static void shape_node_1(NJS_OBJECT *object)
{
    SHAPE_NODE(object, NJS_MDATA1)
}
#endif

#if REGION <= REGION_JAPAN
static void shape_node_2(NJS_OBJECT *object)
{
    struct nj_motion_info *info = &_nj_shape_data_info_;
    NJS_MDATA2 *record = info->mdata;

    info->p = record->p;
    info->nb = record->nb;
    info->factor = 0;
    draw_morphed_model(object);
    info->mdata = record + 1;
}
#else
static void shape_node_2(NJS_OBJECT *object)
{
    SHAPE_NODE(object, NJS_MDATA2)
}
#endif

#if REGION <= REGION_JAPAN
static void draw_easy_motion_tree(NJS_OBJECT *object)
{
    do {
        Uint32 flags = object->evalflags;

        njPushMatrix(NULL);
        if (!(flags & NJD_EVAL_SKIP)) {
            _nj_motion_data_func_(object);
        } else {
            void (*rotate)(NJS_MATRIX *m, Angle angx, Angle angy, Angle angz);
            Float *pos = object->pos;
            Float *scl;
            Angle *angles;
            Float x;
            Float y;
            Float z;
            Angle angx;
            Angle angy;
            Angle angz;

            x = *pos++;
            y = *pos++;
            z = *pos;
            njTranslate(NULL, x, y, z);
            rotate = njRotateXYZ;
            if (flags & NJD_EVAL_ZXY_ANG) {
                rotate = njRotateZXY;
            }
            /* @bug memory: nothing sets angles, so a node under
             * NJD_EVAL_SKIP turns by the three words at the stack pointer, read
             * at 0x8c61614c, 0x8c61614e and 0x8c616150: angx, angy and angz
             * take the PR, R8 and R9 the function saved on entry */
#ifdef NONMATCHING
            /* repairs the unset angles the tag above names: here, the
             * node turns by object->ang, as in draw_easy_shape_tree */
            angles = object->ang;
#endif
            /* NOLINTBEGIN(clang-diagnostic-uninitialized) */
            angx = angles[0];
            angy = angles[1];
            angz = angles[2];
            /* NOLINTEND(clang-diagnostic-uninitialized) */
            rotate(NULL, angx, angy, angz);
            scl = object->scl;
            x = *scl++;
            y = *scl++;
            z = *scl;
            njScale(NULL, x, y, z);
        }
        if (_nj_motion_callback_) {
            _nj_motion_callback_(object);
        }
        if (object->model && !(flags & NJD_EVAL_HIDE)) {
            njEasyDrawModel(object->model);
        }
        if (object->child) {
            draw_easy_motion_tree(object->child);
        }
        njPopMatrix(1);
        object = object->sibling;
    } while (object);
}
#else
/* pose a node with NJD_EVAL_SKIP by its own pos, ang and scl */
#define POSE_OWN(object)                                                       \
    njTranslate(NULL, (object)->pos[0], (object)->pos[1], (object)->pos[2]);   \
    if ((object)->evalflags & NJD_EVAL_ZXY_ANG) {                              \
        njRotateZXY(NULL, (object)->ang[0], (object)->ang[1],                  \
                    (object)->ang[2]);                                         \
    } else {                                                                   \
        njRotateXYZ(NULL, (object)->ang[0], (object)->ang[1],                  \
                    (object)->ang[2]);                                         \
    }                                                                          \
    njScale(NULL, (object)->scl[0], (object)->scl[1], (object)->scl[2]);

static void draw_easy_motion_tree(NJS_OBJECT *object)
{
    njPushMatrix(NULL);
    if (!(object->evalflags & NJD_EVAL_SKIP)) {
        _nj_motion_data_func_(object);
    } else {
        POSE_OWN(object)
    }
    if (_nj_motion_callback_) {
        _nj_motion_callback_(object);
    }
    if (object->model && !(object->evalflags & NJD_EVAL_HIDE)) {
        njEasyDrawModel(object->model);
    }
    if (object->child) {
        draw_easy_motion_tree(object->child);
    }
    njPopMatrix(1);
    if (object->sibling) {
        draw_easy_motion_tree(object->sibling);
    }
}
#endif

#if REGION <= REGION_JAPAN
static void draw_easy_shape_tree(NJS_OBJECT *object)
{
    do {
        Uint32 flags = object->evalflags;

        njPushMatrix(NULL);
        if (!(flags & NJD_EVAL_SKIP)) {
            _nj_motion_data_func_(object);
        } else {
            void (*rotate)(NJS_MATRIX *m, Angle angx, Angle angy, Angle angz);
            Float *pos = object->pos;
            Float *scl;
            Angle *angles;
            Float x;
            Float y;
            Float z;
            Angle angx;
            Angle angy;
            Angle angz;

            x = *pos++;
            y = *pos++;
            z = *pos;
            njTranslate(NULL, x, y, z);
            rotate = njRotateXYZ;
            if (flags & NJD_EVAL_ZXY_ANG) {
                rotate = njRotateZXY;
            }
            angles = object->ang;
            angx = angles[0];
            angy = angles[1];
            angz = angles[2];
            rotate(NULL, angx, angy, angz);
            scl = object->scl;
            x = *scl++;
            y = *scl++;
            z = *scl;
            njScale(NULL, x, y, z);
        }
        if (_nj_motion_callback_) {
            _nj_motion_callback_(object);
        }
        if (!(flags & NJD_EVAL_SHAPE_SKIP)) {
            _nj_shape_data_func_(object);
        } else if (object->model && !(flags & NJD_EVAL_HIDE)) {
            njEasyDrawModel(object->model);
        }
        if (object->child) {
            draw_easy_shape_tree(object->child);
        }
        njPopMatrix(1);
        object = object->sibling;
    } while (object);
}
#else
static void draw_easy_shape_tree(NJS_OBJECT *object)
{
    njPushMatrix(NULL);
    if (!(object->evalflags & NJD_EVAL_SKIP)) {
        _nj_motion_data_func_(object);
    } else {
        POSE_OWN(object)
    }
    if (_nj_motion_callback_) {
        _nj_motion_callback_(object);
    }
    if (!(object->evalflags & NJD_EVAL_SHAPE_SKIP)) {
        _nj_shape_data_func_(object);
    } else if (object->model && !(object->evalflags & NJD_EVAL_HIDE)) {
        njEasyDrawModel(object->model);
    }
    if (object->child) {
        draw_easy_shape_tree(object->child);
    }
    njPopMatrix(1);
    if (object->sibling) {
        draw_easy_shape_tree(object->sibling);
    }
}

/* start the motion at frame: set _nj_motion_data_info_, the factor count and
 * the type. a null motion has no factors and no type. the draw returns, with
 * nothing set up, when frame is not below the motion's nbFrame */
#define START_EASY_MOTION(motion, frame)                                       \
    if (motion) {                                                              \
        if ((frame) >= (Float)(motion)->nbFrame) {                             \
            return;                                                            \
        }                                                                      \
        motion_count = (motion)->inp_fn & ~NJD_MTYPE_MASK;                     \
        motion_type = (motion)->type;                                          \
        _nj_motion_data_info_.mdata = (motion)->mdata;                         \
        _nj_motion_data_info_.nbFrame = (motion)->nbFrame;                     \
    } else {                                                                   \
        motion_count = 0;                                                      \
        motion_type = 0;                                                       \
    }                                                                          \
    _nj_motion_data_info_.frame = (frame);                                     \
    _nj_motion_data_info_.factor = 0;                                          \
    _nj_motion_data_info_.m = 0;

/* start the shape motion at frame, and choose its shape node step by what it
 * moves */
#define START_EASY_SHAPE(shape, frame)                                         \
    if (shape) {                                                               \
        if ((frame) >= (Float)(shape)->nbFrame) {                              \
            return;                                                            \
        }                                                                      \
        shape_type = (shape)->type;                                            \
        _nj_shape_data_info_.mdata = (shape)->mdata;                           \
        _nj_shape_data_info_.nbFrame = (shape)->nbFrame;                       \
    } else {                                                                   \
        shape_type = 0;                                                        \
    }                                                                          \
    _nj_shape_data_info_.frame = (frame);                                      \
    _nj_shape_data_info_.factor = 0;                                           \
    _nj_shape_data_info_.m = 0;                                                \
    shape_parts = 0;                                                           \
    if (shape_type & NJD_MTYPE_VERT_4) {                                       \
        shape_parts += SHAPE_POINTS;                                           \
    }                                                                          \
    if (shape_type & NJD_MTYPE_NORM_5) {                                       \
        shape_parts += SHAPE_NORMALS;                                          \
    }                                                                          \
    _nj_shape_data_func_ = shape_steps[shape_parts];

/* choose the node step by the motion's factor count, and the position, angle
 * and scale steps by its type. the angle step turns every node in the order
 * object's NJD_EVAL_ZXY_ANG gives */
#define SELECT_EASY_STEPS(object)                                              \
    _nj_motion_data_func_ = motion_steps[motion_count];                        \
    if (motion_type & NJD_MTYPE_POS_0) {                                       \
        _nj_motion_translate_ = translate_keys;                                \
    } else {                                                                   \
        _nj_motion_translate_ = translate_object;                              \
    }                                                                          \
    if (motion_type & NJD_MTYPE_ANG_1) {                                       \
        if ((object)->evalflags & NJD_EVAL_ZXY_ANG) {                          \
            _nj_motion_rotate_ = rotate_keys_zxy;                              \
        } else {                                                               \
            _nj_motion_rotate_ = rotate_keys_xyz;                              \
        }                                                                      \
    } else if ((object)->evalflags & NJD_EVAL_ZXY_ANG) {                       \
        _nj_motion_rotate_ = rotate_object_zxy;                                \
    } else {                                                                   \
        _nj_motion_rotate_ = rotate_object_xyz;                                \
    }                                                                          \
    if (motion_type & NJD_MTYPE_SCL_2) {                                       \
        _nj_motion_scale_ = scale_keys;                                        \
    } else {                                                                   \
        _nj_motion_scale_ = scale_object;                                      \
    }
#endif

void njEasyAction(NJS_ACTION *action, Float frame)
{
    NJS_MOTION *motion = action->motion;
    NJS_OBJECT *object = action->object;

#if REGION <= REGION_JAPAN
    if (start_easy_motion(motion, frame) == 0) {
        select_easy_steps(object);
        njGetkmPointer();
        draw_easy_motion_tree(object);
        njSetkmPointer();
    }
#else
    START_EASY_MOTION(motion, frame)
    SELECT_EASY_STEPS(object)
    njGetkmPointer();
    draw_easy_motion_tree(object);
    njSetkmPointer();
#endif
}

#if REGION <= REGION_JAPAN
void njEasyDrawMotion(NJS_OBJECT *object, NJS_MOTION *motion, Float frame)
{
    if (start_easy_motion(motion, frame) == 0) {
        select_easy_steps(object);
        njGetkmPointer();
        draw_easy_motion_tree(object);
        njSetkmPointer();
    }
}
#else
void njEasyDrawMotion(NJS_OBJECT *object, NJS_MOTION *motion, Float frame)
{
    START_EASY_MOTION(motion, frame)
    SELECT_EASY_STEPS(object)
    njGetkmPointer();
    draw_easy_motion_tree(object);
    njSetkmPointer();
}
#endif

#if REGION <= REGION_JAPAN
void njEasyDrawShapeMotion(NJS_OBJECT *object, NJS_MOTION *motion,
                           NJS_MOTION *shape, Float frame)
{
    if (start_easy_motion(motion, frame) == 0 &&
        start_easy_shape(shape, frame) == 0) {
        select_easy_steps(object);
        njGetkmPointer();
        draw_easy_shape_tree(object);
        njSetkmPointer();
    }
}
#else
void njEasyDrawShapeMotion(NJS_OBJECT *object, NJS_MOTION *motion,
                           NJS_MOTION *shape, Float frame)
{
    START_EASY_MOTION(motion, frame)
    START_EASY_SHAPE(shape, frame)
    SELECT_EASY_STEPS(object)
    njGetkmPointer();
    draw_easy_shape_tree(object);
    njSetkmPointer();
}
#endif
