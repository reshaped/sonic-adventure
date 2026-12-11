/* the positions, angles and scales a motion gives each node of a tree, written
 * out rather than drawn */
#include <ninja.h>
#include <sg_xpt.h>

#if REGION <= REGION_JAPAN
/* set up the motion at frame, with its factor count, interpolation and type.
 * a null motion has no factors and no type, so each node gives its own pos,
 * ang and scl. returns 1, with nothing set up, when frame is not below the
 * motion's nbFrame, else 0 */
static int start_motion_data(NJS_MOTION *motion, Float frame)
{
    struct nj_motion_info *info = &_nj_motion_data_info_;
    Uint16 type = 0;
    Uint16 spline = 0;
    Uint16 count = 0;

    if (motion) {
        if (!(frame < (Float)(Sint32)motion->nbFrame)) {
            return 1;
        }
        info->mdata = motion->mdata;
        info->nbFrame = motion->nbFrame;
        count = motion->inp_fn & ~NJD_MTYPE_MASK;
        spline = (motion->inp_fn & NJD_MTYPE_MASK) > 0;
        type = motion->type;
    }
    info->frame = frame;
    info->factor = 0;
    /* @hack type: m set to a plain 0, not to NULL, whose cast to void * gives
     * the zero locals other registers and masks inp_fn with AND #192,R0 in
     * place of the MOV.W of NJD_MTYPE_MASK at 0x8c6163bc; with NULL, the object
     * is 8 bytes shorter and 27 of 42 words differ */
    info->m = 0;
    _nj_mot_data_cnt_ = count;
    _nj_mot_spline_cnt_ = spline;
    _nj_mot_data_type_ = type;
    return 0;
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

/* start reading motion at frame: set _nj_motion_data_info_ and the factor
 * count, interpolation and type. a null motion has no factors and no type, so
 * each node gives its own pos, ang and scl. the caller returns, with nothing
 * set up, when frame is not below the motion's nbFrame */
#define START_MOTION_DATA(motion, frame)                                       \
    if (motion) {                                                              \
        if ((frame) >= (Float)(motion)->nbFrame) {                             \
            return;                                                            \
        }                                                                      \
        _nj_mot_data_cnt_ = (motion)->inp_fn & ~NJD_MTYPE_MASK;                \
        _nj_mot_spline_cnt_ = ((motion)->inp_fn & NJD_MTYPE_MASK) > 0;         \
        _nj_mot_data_type_ = (motion)->type;                                   \
        _nj_motion_data_info_.mdata = (motion)->mdata;                         \
        _nj_motion_data_info_.nbFrame = (motion)->nbFrame;                     \
    } else {                                                                   \
        _nj_mot_data_cnt_ = 0;                                                 \
        _nj_mot_spline_cnt_ = 0;                                               \
        _nj_mot_data_type_ = 0;                                                \
    }                                                                          \
    _nj_motion_data_info_.frame = (frame);                                     \
    _nj_motion_data_info_.factor = 0;                                          \
    _nj_motion_data_info_.m = 0;
#endif

/* choose the node step by the motion's factor count. each of the position,
 * angle and scale steps reads keys where the motion's type has that factor,
 * and the node's own pos, ang or scl otherwise. the interpolations follow
 * _nj_mot_spline_cnt_ */
#if REGION <= REGION_JAPAN
static void select_data_steps(void)
{
    Uint32 type = _nj_mot_data_type_;
    void (*step)(NJS_OBJECT *obj);

    _nj_motion_data_func_ = _nj_motion_data_func_table_[_nj_mot_data_cnt_];
    step = njGetMotionObjTranslate;
    if (type & NJD_MTYPE_POS_0) {
        step = njGetMotionIntTranslate;
    }
    _nj_motion_translate_ = step;
    step = njGetMotionObjRotate;
    if (type & NJD_MTYPE_ANG_1) {
        step = njGetMotionIntRotate;
    }
    _nj_motion_rotate_ = step;
    step = njGetMotionObjScale;
    if (type & NJD_MTYPE_SCL_2) {
        step = njGetMotionIntScale;
    }
    _nj_motion_scale_ = step;
    _nj_motion_int_f_func_ = _nj_motion_int_f_func_table_[_nj_mot_spline_cnt_];
    _nj_motion_int_a_func_ = _nj_motion_int_a_func_table_[_nj_mot_spline_cnt_];
}

/* set *index to the last of keys[0..end) whose keyframe is at most the
 * motion's frame, truncated and compared unsigned, or to 0 when none is. end
 * must be at least 1, and the keys in keyframe order. keys holds NJS_MKEY_F or
 * NJS_MKEY_A, both 16 bytes with the keyframe first */
static void find_key(void *keys, Uint32 end, Uint32 *index)
{
    Uint32 begin = 0;
    Uint32 middle;
    Uint32 key;
    Uint32 frame = (Sint32)_nj_motion_data_info_.frame;

    while (end - begin - 1 > 0) {
        middle = (begin + end) >> 1;
        key = ((const NJS_MKEY_F *)keys)[middle].keyframe;
        if (frame >= key) {
            begin = middle;
        } else {
            end = middle;
        }
    }
    *index = begin;
}
#else
#define SELECT_DATA_STEPS()                                                    \
    _nj_motion_data_func_ = _nj_motion_data_func_table_[_nj_mot_data_cnt_];    \
    if (_nj_mot_data_type_ & NJD_MTYPE_POS_0) {                                \
        _nj_motion_translate_ = njGetMotionIntTranslate;                       \
    } else {                                                                   \
        _nj_motion_translate_ = njGetMotionObjTranslate;                       \
    }                                                                          \
    if (_nj_mot_data_type_ & NJD_MTYPE_ANG_1) {                                \
        _nj_motion_rotate_ = njGetMotionIntRotate;                             \
    } else {                                                                   \
        _nj_motion_rotate_ = njGetMotionObjRotate;                             \
    }                                                                          \
    if (_nj_mot_data_type_ & NJD_MTYPE_SCL_2) {                                \
        _nj_motion_scale_ = njGetMotionIntScale;                               \
    } else {                                                                   \
        _nj_motion_scale_ = njGetMotionObjScale;                               \
    }                                                                          \
    _nj_motion_int_f_func_ =                                                   \
        _nj_motion_int_f_func_table_[_nj_mot_spline_cnt_];                     \
    _nj_motion_int_a_func_ = _nj_motion_int_a_func_table_[_nj_mot_spline_cnt_];

/* a factor step: where the motion's current factor has keys, interpolate them
 * at the frame, wrapped to the motion's length, into buf. else copy the node's
 * own three values. buf moves past the three either way */
#define INT_STEP(object, field, buf, func, KEY)                                \
    {                                                                          \
        /* KEY is a type, which parentheses can't enclose */                   \
        /* NOLINTNEXTLINE(bugprone-macro-parentheses) */                       \
        KEY *keys = _nj_motion_data_info_.p[_nj_motion_data_info_.factor];     \
        Uint32 nb;                                                             \
        Uint32 frame;                                                          \
        Uint32 lower;                                                          \
        Uint32 upper;                                                          \
        Uint32 middle;                                                         \
                                                                               \
        if (keys) {                                                            \
            nb = _nj_motion_data_info_.nb[_nj_motion_data_info_.factor];       \
            lower = 0;                                                         \
            upper = nb;                                                        \
            frame = (Uint32)_nj_motion_data_info_.frame;                       \
            frame %= _nj_motion_data_info_.nbFrame;                            \
            FIND_KEY(keys, frame, lower, upper, middle);                       \
            (func)(keys, lower, nb, buf);                                      \
            (buf) += 3;                                                        \
        } else {                                                               \
            *(buf)++ = (object)->field[0];                                     \
            *(buf)++ = (object)->field[1];                                     \
            *(buf)++ = (object)->field[2];                                     \
        }                                                                      \
        _nj_motion_data_info_.factor++;                                        \
    }
#endif

#if REGION <= REGION_JAPAN
void njGetMotionIntTranslate(NJS_OBJECT *object)
{
    struct nj_motion_info *info = &_nj_motion_data_info_;
    void *keys;
    Uint32 count;
    Uint32 index;
    Uint32 factor;

    factor = info->factor;
    keys = info->p[factor];
    if (keys) {
        count = info->nb[factor];
        find_key(keys, count, &index);
        _nj_motion_int_f_func_(keys, index, count, _nj_mot_pos_buf_ptr_);
    } else {
        Float *source = object->pos;
        Float x = *source++;
        Float y = *source++;
        Float z = *source;
        Float *destination = _nj_mot_pos_buf_ptr_ + 3;

        *--destination = z;
        *--destination = y;
        *--destination = x;
    }
    _nj_mot_pos_buf_ptr_ += 3;
    info->factor = factor + 1;
}
#else
void njGetMotionIntTranslate(NJS_OBJECT *object)
{
    INT_STEP(object, pos, _nj_mot_pos_buf_ptr_, _nj_motion_int_f_func_,
             NJS_MKEY_F)
}
#endif

#if REGION <= REGION_JAPAN
void njGetMotionIntScale(NJS_OBJECT *object)
{
    struct nj_motion_info *info = &_nj_motion_data_info_;
    void *keys;
    Uint32 count;
    Uint32 index;
    Uint32 factor;

    factor = info->factor;
    keys = info->p[factor];
    if (keys) {
        count = info->nb[factor];
        find_key(keys, count, &index);
        _nj_motion_int_f_func_(keys, index, count, _nj_mot_scl_buf_ptr_);
    } else {
        Float *source = object->scl;
        Float x = *source++;
        Float y = *source++;
        Float z = *source;
        Float *destination = _nj_mot_scl_buf_ptr_ + 3;

        *--destination = z;
        *--destination = y;
        *--destination = x;
    }
    _nj_mot_scl_buf_ptr_ += 3;
    info->factor = factor + 1;
}
#else
void njGetMotionIntScale(NJS_OBJECT *object)
{
    INT_STEP(object, scl, _nj_mot_scl_buf_ptr_, _nj_motion_int_f_func_,
             NJS_MKEY_F)
}
#endif

#if REGION <= REGION_JAPAN
void njGetMotionIntRotate(NJS_OBJECT *object)
{
    struct nj_motion_info *info = &_nj_motion_data_info_;
    void *keys;
    Uint32 count;
    Uint32 index;
    Uint32 factor;

    factor = info->factor;
    keys = info->p[factor];
    if (keys) {
        count = info->nb[factor];
        find_key(keys, count, &index);
        _nj_motion_int_a_func_(keys, index, count, _nj_mot_ang_buf_ptr_);
    } else {
        Angle *source = object->ang;
        Angle x = *source++;
        Angle y = *source++;
        Angle z = *source;
        Angle *destination = _nj_mot_ang_buf_ptr_ + 3;

        *--destination = z;
        *--destination = y;
        *--destination = x;
    }
    _nj_mot_ang_buf_ptr_ += 3;
    info->factor = factor + 1;
}
#else
void njGetMotionIntRotate(NJS_OBJECT *object)
{
    INT_STEP(object, ang, _nj_mot_ang_buf_ptr_, _nj_motion_int_a_func_,
             NJS_MKEY_A)
}
#endif

#if REGION <= REGION_JAPAN
void njGetMotionObjTranslate(NJS_OBJECT *object)
{
    Float *source = object->pos;
    Float x = *source++;
    Float y = *source++;
    Float z = *source;
    Float *destination;

    _nj_mot_pos_buf_ptr_ += 3;
    destination = _nj_mot_pos_buf_ptr_;
    *--destination = z;
    *--destination = y;
    *--destination = x;
}
#else
void njGetMotionObjTranslate(NJS_OBJECT *object)
{
    *_nj_mot_pos_buf_ptr_++ = object->pos[0];
    *_nj_mot_pos_buf_ptr_++ = object->pos[1];
    *_nj_mot_pos_buf_ptr_++ = object->pos[2];
}
#endif

#if REGION <= REGION_JAPAN
void njGetMotionObjRotate(NJS_OBJECT *object)
{
    Angle *source = object->ang;
    Angle x = *source++;
    Angle y = *source++;
    Angle z = *source;
    Angle *destination;

    _nj_mot_ang_buf_ptr_ += 3;
    destination = _nj_mot_ang_buf_ptr_;
    *--destination = z;
    *--destination = y;
    *--destination = x;
}
#else
void njGetMotionObjRotate(NJS_OBJECT *object)
{
    *_nj_mot_ang_buf_ptr_++ = object->ang[0];
    *_nj_mot_ang_buf_ptr_++ = object->ang[1];
    *_nj_mot_ang_buf_ptr_++ = object->ang[2];
}
#endif

#if REGION <= REGION_JAPAN
void njGetMotionObjScale(NJS_OBJECT *object)
{
    Float *source = object->scl;
    Float x = *source++;
    Float y = *source++;
    Float z = *source;
    Float *destination;

    _nj_mot_scl_buf_ptr_ += 3;
    destination = _nj_mot_scl_buf_ptr_;
    *--destination = z;
    *--destination = y;
    *--destination = x;
}
#else
void njGetMotionObjScale(NJS_OBJECT *object)
{
    *_nj_mot_scl_buf_ptr_++ = object->scl[0];
    *_nj_mot_scl_buf_ptr_++ = object->scl[1];
    *_nj_mot_scl_buf_ptr_++ = object->scl[2];
}
#endif

/* write the position, angles and scale of each node from object on, each node
 * before its children and they before its siblings. the node step gives them,
 * or under NJD_EVAL_SKIP the node's own pos, ang and scl */
#if REGION <= REGION_JAPAN
static void gather_motion_data(NJS_OBJECT *object)
{
    do {
        njPushMatrix(NULL);
        if (!(object->evalflags & NJD_EVAL_SKIP)) {
            _nj_motion_data_func_(object);
        } else {
            Float *source = object->pos;
            Float x = *source++;
            Float y = *source++;
            Float z = *source;
            Float *destination;
            Angle *angles;
            Angle angx;
            Angle angy;
            Angle angz;
            Angle *angle_out;

            _nj_mot_pos_buf_ptr_ += 3;
            destination = _nj_mot_pos_buf_ptr_;
            *--destination = z;
            *--destination = y;
            *--destination = x;
            angles = object->ang;
            angx = *angles++;
            angy = *angles++;
            angz = *angles;
            _nj_mot_ang_buf_ptr_ += 3;
            angle_out = _nj_mot_ang_buf_ptr_;
            *--angle_out = angz;
            *--angle_out = angy;
            *--angle_out = angx;
            source = object->scl;
            x = *source++;
            y = *source++;
            z = *source;
            _nj_mot_scl_buf_ptr_ += 3;
            destination = _nj_mot_scl_buf_ptr_;
            *--destination = z;
            *--destination = y;
            *--destination = x;
        }
        if (object->child) {
            gather_motion_data(object->child);
        }
        njPopMatrix(1);
        object = object->sibling;
    } while (object);
}
#else
static void gather_motion_data(NJS_OBJECT *object)
{
    njPushMatrix(NULL);
    if (!(object->evalflags & NJD_EVAL_SKIP)) {
        _nj_motion_data_func_(object);
    } else {
        *_nj_mot_pos_buf_ptr_++ = object->pos[0];
        *_nj_mot_pos_buf_ptr_++ = object->pos[1];
        *_nj_mot_pos_buf_ptr_++ = object->pos[2];
        *_nj_mot_ang_buf_ptr_++ = object->ang[0];
        *_nj_mot_ang_buf_ptr_++ = object->ang[1];
        *_nj_mot_ang_buf_ptr_++ = object->ang[2];
        *_nj_mot_scl_buf_ptr_++ = object->scl[0];
        *_nj_mot_scl_buf_ptr_++ = object->scl[1];
        *_nj_mot_scl_buf_ptr_++ = object->scl[2];
    }
    if (object->child) {
        gather_motion_data(object->child);
    }
    njPopMatrix(1);
    if (object->sibling) {
        gather_motion_data(object->sibling);
    }
}
#endif

void njGetAction(NJS_ACTION *action, NJS_MOTION_DATA *data, Float frame)
{
    NJS_MOTION *motion = action->motion;
    NJS_OBJECT *object = action->object;

    _nj_mot_pos_buf_ptr_ = data->pos;
    _nj_mot_ang_buf_ptr_ = data->ang;
    _nj_mot_scl_buf_ptr_ = data->scl;
#if REGION <= REGION_JAPAN
    if (start_motion_data(motion, frame) == 0) {
        select_data_steps();
        gather_motion_data(object);
    }
#else
    START_MOTION_DATA(motion, frame)
    SELECT_DATA_STEPS()
    gather_motion_data(object);
#endif
}

void njGetDrawMotion(NJS_OBJECT *object, NJS_MOTION *motion,
                     NJS_MOTION_DATA *data, Float frame)
{
    _nj_mot_pos_buf_ptr_ = data->pos;
    _nj_mot_ang_buf_ptr_ = data->ang;
    _nj_mot_scl_buf_ptr_ = data->scl;
#if REGION <= REGION_JAPAN
    if (start_motion_data(motion, frame) == 0) {
        select_data_steps();
        gather_motion_data(object);
    }
#else
    START_MOTION_DATA(motion, frame)
    SELECT_DATA_STEPS()
    gather_motion_data(object);
#endif
}
