/* poses: a model tree at one frame of a motion, and the matrix of each node */
#include <ninja.h>
#include <sg_xpt.h>

#include "collision/collision.h"
#include "draw/pose.h"
#include "player/player.h"
#include "system/task.h"
#include "system/util.h"

#define POSE_NODES 128

/* the factors of a node's motion data, in order, and the most it can have,
 * as in NJS_MDATA5 */
#define FACTOR_POS 0
#define FACTOR_ANG 1
#define FACTOR_SCL 2
#define FACTORS_MAX 5

/* a walk of a model tree through a motion */
struct pose_walk {
    void *mdata; /* the next node's motion data */
    NJS_MATRIX *matrix; /* where the next node's matrix goes */
    Uint32 type;
    Uint32 frames; /* the motion's nbFrame */
    Float frame;
#ifdef NONMATCHING
    /* faster: hoist the factor count out of pose_node so it is computed once
     * per walk instead of once per bone */
    int factors;
#endif
};

/* a node's three axes, a line each: x in red, y in green and z in blue */
static NJS_POINT3 axis_points[6] = {
#include "draw/pose/axis_points.inc"
};
#ifdef NONMATCHING
/* axes points its col here, and a line's draw reads each color as one
 * longword, which faults on an address off 4. GCC aligns this array only to
 * its bytes */
static NJS_BGRA axis_colors[6] __attribute__((aligned(4))) = {
#include "draw/pose/axis_colors.inc"
};
#else
static NJS_BGRA axis_colors[6] = {
#include "draw/pose/axis_colors.inc"
};
#endif
/* @hack type: axes, an array of one, whose address pose_draw_player's loop
 * keeps in R9 (MOV.L at 0x8c05b1f8, MOV R9,R4 at 0x8c05b214); as a struct
 * passed as &axes, the loop keeps njDrawLine3D in R9 instead and 29 of 143
 * words differ */
static NJS_POINT3COL axes[1] = {
#include "draw/pose/axes.inc"
};

/* the last pose: each node's matrix, in the order the walk met them. each
 * pose replaces it, pose_action's or pose_draw_player's, whatever task calls
 * it. so a task can rely on its own pose here only until another task poses */
#ifdef NONMATCHING
/* faster: align pose_matrices to 32 bytes so pose_node can store XMTRX with
 * shz_xmtrx_store_aligned32_4x4 (MOVCA.L) without cache-line read fills */
static NJS_MATRIX pose_matrices[POSE_NODES] __attribute__((aligned(32)));
#else
static NJS_MATRIX pose_matrices[POSE_NODES];
#endif
static Uint32 pose_count; /* the nodes it kept */
static Uint32 pose_limit; /* the most nodes it may keep */

#ifdef NONMATCHING
/* faster: count the motion's factors once per walk, and binary-search each
 * track's sorted keyframes in O(log N) instead of scanning linearly */
static inline int pose_type_factors(Uint32 type)
{
    int factors = 0;
    Uint32 bit = 1;

    while (factors < FACTORS_MAX && type != 0) {
        factors++;
        type &= ~bit;
        bit <<= 1;
    }
    return factors;
}

static inline Float pose_find_pair(NJS_MKEY_F *keys, Uint32 count,
                                   Float exact_frame, Uint32 frame,
                                   Uint32 frames, NJS_MKEY_F **key_out,
                                   NJS_MKEY_F **next_out)
{
    Uint32 lo = 0;
    Uint32 hi = count > 1 ? count - 1 : 0;
    NJS_MKEY_F *key;
    NJS_MKEY_F *next;
    Uint32 span;

    while (lo < hi) {
        Uint32 mid = lo + ((hi - lo + 1) >> 1);

        if (keys[mid].keyframe <= frame) {
            lo = mid;
        } else {
            hi = mid - 1;
        }
    }
    key = keys + lo;
    *key_out = key;
    if (count <= 1) {
        *next_out = key;
        return 0.0F;
    }
    if (lo + 1 >= count) {
        *next_out = keys;
        if (key->keyframe == frames - 1) {
            return exact_frame - (Float)key->keyframe;
        }
        span = (frames - key->keyframe) + keys[0].keyframe;
    } else {
        next = key + 1;
        *next_out = next;
        if (key->keyframe == frames - 1) {
            *next_out = keys;
            return exact_frame - (Float)key->keyframe;
        }
        span = next->keyframe - key->keyframe;
    }
    if (span == 0) {
        return 0.0F;
    }
#ifdef DREAMCAST
    /* a key's frame is a Uint32, so the span between two keys is a positive
     * whole number. SH4ZAM's shz_divf_fsrra divides by FSRRA of the span's
     * square, within 2^-20 of the quotient */
    return shz_divf_fsrra(exact_frame - (Float)key->keyframe, (Float)span);
#else
    return (exact_frame - (Float)key->keyframe) / (Float)span;
#endif
}
#endif

/* pose object at the walk's frame, keep its matrix, and pose the nodes
 * under it, then return its sibling. when the walk has kept pose_limit
 * nodes already, it poses nothing and returns null. a node's motion data
 * holds a factor for each bit of the type up to its highest. a factor
 * without keys takes the node's own value */
static NJS_OBJECT *pose_node(NJS_OBJECT *object, struct pose_walk *walk)
{
#ifdef NONMATCHING
    /* faster: type/bit are hoisted out of pose_node; vector lerp locals are
     * scoped to the fallback branches below */
#else
    Uint32 type;
    Uint32 bit;
#endif
    int factors;
    Uint32 frame;
    Float rate;
    NJS_MKEY_F *key;
    NJS_MKEY_F *next;
#ifdef NONMATCHING
    /* faster: Dreamcast uses shz_vec3_lerp; keep scratch locals out of scope */
#else
    Float *kpos;
    Float *npos;
#endif
    Angle *kang;
    Angle *nang;
#ifdef NONMATCHING
    /* faster: Dreamcast uses shz_vec3_lerp; keep scratch locals out of scope */
#else
    Float px;
    Float py;
    Float pz;
#endif
    Angle x;
    Angle y;
    Angle z;
    Angle dx;
    Angle dy;
    Angle dz;
    Angle ax;
    Angle ay;
    Angle az;
    NJS_OBJECT *child;

    if (++pose_count > pose_limit) {
        pose_count = pose_limit;
        return NULL;
    }
#ifdef NONMATCHING
    /* faster: walk->factors is precomputed once per walk, and leaf bones skip
     * pushing and popping the matrix stack */
    factors = walk->factors;
    if (object->child != NULL) {
        njPushMatrix(NULL);
    }
#else
    type = walk->type;
    factors = 0;
    bit = 1;
    while (factors < FACTORS_MAX && type != 0) {
        factors++;
        type &= ~bit;
        bit <<= 1;
    }
    njPushMatrix(NULL);
#endif
    /* @hack spelling: a counter declared in each case, which SHC keeps in R9
     * with njRotateXYZ in R11 (MOV #0,R9 at 0x8c05ac54, MOV.L at 0x8c05ac3c);
     * declared once for the function, 389 of 582 words differ */
    switch (factors) {
    case 2: {
        NJS_MDATA2 *mdata;
        int i;

        mdata = walk->mdata;
        for (i = 0; i < 2; i++) {
            if (mdata->p[i] == NULL) {
                switch (i) {
                case FACTOR_POS:
                    njTranslateV(NULL, (NJS_VECTOR *)object->pos);
                    break;
                case FACTOR_ANG:
                    if (!(object->evalflags & NJD_EVAL_UNIT_ANG)) {
                        njRotateXYZ(NULL, object->ang[0], object->ang[1],
                                    object->ang[2]);
                    }
                    break;
                }
                continue;
            }
            /* find the keys either side of the frame. a key on the motion's
             * last frame, nbFrame - 1, runs on to its first key over one
             * frame */
#ifdef NONMATCHING
            /* faster: binary search the sorted keyframes in O(log N) and
             * return a bounded pair */
            frame = walk->frame;
            rate = pose_find_pair(mdata->p[i], mdata->nb[i], walk->frame, frame,
                                  walk->frames, &key, &next);
#else
            frame = walk->frame;
            key = mdata->p[i];
            next = key + 1;
            while (frame > key->keyframe && frame >= next->keyframe) {
                key++;
                next++;
            }
            if (key->keyframe == walk->frames - 1) {
                next = mdata->p[i];
                rate = walk->frame - key->keyframe;
            } else {
                rate = (walk->frame - key->keyframe) /
                       (Float)(next->keyframe - key->keyframe);
            }
#endif
            switch (i) {
            case FACTOR_POS:
#ifdef NONMATCHING
#ifdef DREAMCAST
                /* faster: interpolate the translation with shz_vec3_lerp */
                {
                    shz_vec3_t pos = shz_vec3_lerp(
                        zam_load_vec3((const NJS_POINT3 *)key->key),
                        zam_load_vec3((const NJS_POINT3 *)next->key), rate);

                    njTranslate(NULL, pos.x, pos.y, pos.z);
                }
#else
                /* faster: block-scoped fallback matching the Dreamcast lerp */
                {
                    Float *kpos = key->key;
                    Float *npos = next->key;
                    Float px = kpos[0] + ((npos[0] - kpos[0]) * rate);
                    Float py = kpos[1] + ((npos[1] - kpos[1]) * rate);
                    Float pz = kpos[2] + ((npos[2] - kpos[2]) * rate);

                    njTranslate(NULL, px, py, pz);
                }
#endif
#else
                kpos = key->key;
                npos = next->key;
                px = *kpos + ((*npos - *kpos) * rate);
                kpos++;
                npos++;
                py = *kpos + ((*npos - *kpos) * rate);
                kpos++;
                npos++;
                pz = *kpos + ((*npos - *kpos) * rate);
                njTranslate(NULL, px, py, pz);
#endif
                break;
            case FACTOR_ANG:
                kang = ((NJS_MKEY_A *)key)->key;
                nang = ((NJS_MKEY_A *)next)->key;
                x = *kang++;
                y = *kang++;
                z = *kang;
                dx = angle_difference(x, *nang++);
                dy = angle_difference(y, *nang++);
                dz = angle_difference(z, *nang);
                /* @hack redundant: a read through y as a pointer, which SHC
                 * drops, but which keeps x, y and z at sp+8, sp+4 and sp+12
                 * (0x8c05adb6 to 0x8c05adbe); without it, 6 of 582 words
                 * differ */
                (void)((NJS_MKEY_A *)y)->keyframe;
                ax = x + (Angle)(dx * rate);
                ay = y + (Angle)(dy * rate);
                az = z + (Angle)(dz * rate);
                njRotateXYZ(NULL, ax, ay, az);
                break;
            }
        }
        if (!(object->evalflags & NJD_EVAL_UNIT_SCL)) {
            njScaleV(NULL, (NJS_VECTOR *)object->scl);
        }
        walk->mdata = mdata + 1;
        break;
    }
    case 3: {
        NJS_MDATA3 *mdata;
        int i;

        mdata = walk->mdata;
        for (i = 0; i < 3; i++) {
            if (mdata->p[i] == NULL) {
                switch (i) {
                case FACTOR_POS:
                    if (!(object->evalflags & NJD_EVAL_UNIT_POS)) {
                        njTranslateV(NULL, (NJS_VECTOR *)object->pos);
                    }
                    break;
                case FACTOR_ANG:
                    if (!(object->evalflags & NJD_EVAL_UNIT_ANG)) {
                        njRotateXYZ(NULL, object->ang[0], object->ang[1],
                                    object->ang[2]);
                    }
                    break;
                case FACTOR_SCL:
                    if (!(object->evalflags & NJD_EVAL_UNIT_SCL)) {
                        njScaleV(NULL, (NJS_VECTOR *)object->scl);
                    }
                    break;
                }
                continue;
            }
#ifdef NONMATCHING
            /* faster: binary search the sorted keyframes in O(log N) and
             * return a bounded pair */
            frame = walk->frame;
            rate = pose_find_pair(mdata->p[i], mdata->nb[i], walk->frame, frame,
                                  walk->frames, &key, &next);
#else
            frame = walk->frame;
            key = mdata->p[i];
            next = key + 1;
            while (frame > key->keyframe && frame >= next->keyframe) {
                key++;
                next++;
            }
            if (key->keyframe == walk->frames - 1) {
                next = mdata->p[i];
                rate = walk->frame - key->keyframe;
            } else {
                rate = (walk->frame - key->keyframe) /
                       (Float)(next->keyframe - key->keyframe);
            }
#endif
            switch (i) {
            case FACTOR_POS:
#ifdef NONMATCHING
#ifdef DREAMCAST
                /* faster: interpolate the translation with shz_vec3_lerp */
                {
                    shz_vec3_t pos = shz_vec3_lerp(
                        zam_load_vec3((const NJS_POINT3 *)key->key),
                        zam_load_vec3((const NJS_POINT3 *)next->key), rate);

                    njTranslate(NULL, pos.x, pos.y, pos.z);
                }
#else
                /* faster: block-scoped fallback matching the Dreamcast lerp */
                {
                    Float *kpos = key->key;
                    Float *npos = next->key;
                    Float px = kpos[0] + ((npos[0] - kpos[0]) * rate);
                    Float py = kpos[1] + ((npos[1] - kpos[1]) * rate);
                    Float pz = kpos[2] + ((npos[2] - kpos[2]) * rate);

                    njTranslate(NULL, px, py, pz);
                }
#endif
#else
                kpos = key->key;
                npos = next->key;
                px = *kpos + ((*npos - *kpos) * rate);
                kpos++;
                npos++;
                py = *kpos + ((*npos - *kpos) * rate);
                kpos++;
                npos++;
                pz = *kpos + ((*npos - *kpos) * rate);
                njTranslate(NULL, px, py, pz);
#endif
                break;
            case FACTOR_ANG:
                kang = ((NJS_MKEY_A *)key)->key;
                nang = ((NJS_MKEY_A *)next)->key;
                x = *kang++;
                y = *kang++;
                z = *kang;
                dx = angle_difference(x, *nang++);
                dy = angle_difference(y, *nang++);
                dz = angle_difference(z, *nang);
                /* @hack redundant: the same read, which keeps x, y and z at
                 * sp+8, sp+4 and sp+12 in this case too (0x8c05b00a to
                 * 0x8c05b012); without it, 15 of 582 words differ */
                (void)((NJS_MKEY_A *)y)->keyframe;
                ax = x + (Angle)(dx * rate);
                ay = y + (Angle)(dy * rate);
                az = z + (Angle)(dz * rate);
                njRotateXYZ(NULL, ax, ay, az);
                break;
            case FACTOR_SCL:
#ifdef NONMATCHING
#ifdef DREAMCAST
                /* faster: interpolate the scale with shz_vec3_lerp */
                {
                    shz_vec3_t scl = shz_vec3_lerp(
                        zam_load_vec3((const NJS_POINT3 *)key->key),
                        zam_load_vec3((const NJS_POINT3 *)next->key), rate);

                    njScale(NULL, scl.x, scl.y, scl.z);
                }
#else
                /* faster: block-scoped fallback matching the Dreamcast lerp */
                {
                    Float *kpos = key->key;
                    Float *npos = next->key;
                    Float px = kpos[0] + ((npos[0] - kpos[0]) * rate);
                    Float py = kpos[1] + ((npos[1] - kpos[1]) * rate);
                    Float pz = kpos[2] + ((npos[2] - kpos[2]) * rate);

                    njScale(NULL, px, py, pz);
                }
#endif
#else
                kpos = key->key;
                npos = next->key;
                px = *kpos + ((*npos - *kpos) * rate);
                kpos++;
                npos++;
                py = *kpos + ((*npos - *kpos) * rate);
                kpos++;
                npos++;
                pz = *kpos + ((*npos - *kpos) * rate);
                njScale(NULL, px, py, pz);
#endif
                break;
            }
        }
        mdata++;
        walk->mdata = mdata;
        break;
    }
    default:
        /* a motion with other than two or three factors hangs the game */
        for (;;) {
        }
    }
#ifdef NONMATCHING
    /* faster: store XMTRX with MOVCA.L into 32-byte aligned pose_matrices, and
     * skip push/pop on leaf bones (reloading the parent matrix only when a
     * leaf child is followed by another sibling) */
    {
        NJS_MATRIX *self_matrix = walk->matrix;

#ifdef DREAMCAST
        shz_xmtrx_store_aligned32_4x4((shz_mat4x4_t *)self_matrix);
#else
        njGetMatrix(self_matrix);
#endif
        walk->matrix++;
        child = object->child;
        if (child != NULL) {
            while (child != NULL) {
                Bool leaf = (child->child == NULL);

                child = pose_node(child, walk);
                if (child != NULL && leaf) {
#ifdef DREAMCAST
                    shz_xmtrx_load_4x4((const shz_mat4x4_t *)self_matrix);
#else
                    njSetMatrix(NULL, self_matrix);
#endif
                }
            }
            njPopMatrix(1);
        }
    }
#else
    njGetMatrix(walk->matrix);
    walk->matrix++;
    child = object->child;
    while (child != NULL) {
        child = pose_node(child, walk);
    }
    njPopMatrix(1);
#endif
    return object->sibling;
}

void pose_draw_player(struct task_work *work, struct player *player,
                      struct player_action *actions)
{
    struct pose_walk walk;
    Uint32 i;
    NJS_MATRIX *matrix;

    pose_count = 0;
    pose_limit = POSE_NODES;
    njPushMatrix(NULL);
    njTranslateV(NULL, &work->collision->shapes->center);
    TURN(njRotateZ, work->ang.z);
    TURN(njRotateX, work->ang.x);
    TURN(njRotateY, NJM_DEG_ANG(180) - work->ang.y);
    walk.mdata = actions[player->anim.action].action->motion->mdata;
    walk.matrix = pose_matrices;
    walk.type = actions[player->anim.action].action->motion->type;
    walk.frames = actions[player->anim.action].action->motion->nbFrame;
    walk.frame = player->anim.frame;
#ifdef NONMATCHING
    /* faster: precompute the motion's factor count once per walk */
    walk.factors = pose_type_factors(walk.type);
#endif
    pose_node(actions[player->anim.action].action->object, &walk);
    njPopMatrix(1);
    for (i = 0, matrix = pose_matrices; i < pose_count && i < POSE_NODES;
         i++, matrix++) {
        njPushMatrix(NULL);
        njSetMatrix(NULL, matrix);
        njDrawLine3D(axes, 3, NJD_DRAW_NORMAL);
        njPopMatrix(1);
    }
}

Bool pose_draw_player_node(struct task_work *work, struct player *player,
                           struct player_action *actions, Uint32 node)
{
    struct pose_walk walk;

    pose_count = 0;
    /* @hack spelling: pose_limit assigned in the test, which loads POSE_NODES
     * into R4 and pose_limit's address into R5 (0x8c05b292, 0x8c05b294);
     * assigned first, the two trade and 14 of 134 words differ */
    if ((pose_limit = node + 1) > POSE_NODES) {
        pose_limit = POSE_NODES;
    }
    njPushMatrix(NULL);
    njTranslateV(NULL, &work->collision->shapes->center);
    TURN(njRotateZ, work->ang.z);
    TURN(njRotateX, work->ang.x);
    TURN(njRotateY, NJM_DEG_ANG(180) - work->ang.y);
    walk.mdata = actions[player->anim.action].action->motion->mdata;
    walk.matrix = pose_matrices;
    walk.type = actions[player->anim.action].action->motion->type;
    walk.frames = actions[player->anim.action].action->motion->nbFrame;
    walk.frame = player->anim.frame;
#ifdef NONMATCHING
    /* faster: precompute the motion's factor count once per walk */
    walk.factors = pose_type_factors(walk.type);
#endif
    pose_node(actions[player->anim.action].action->object, &walk);
    njPopMatrix(1);
    njPushMatrix(NULL);
    njSetMatrix(NULL, &pose_matrices[node]);
    njDrawLine3D(axes, 3, NJD_DRAW_NORMAL);
    njPopMatrix(1);
    return TRUE;
}

Bool pose_action(NJS_MATRIX *base, NJS_ACTION *action, Float frame, Uint32 node,
                 NJS_MATRIX *out)
{
    struct pose_walk walk;

    pose_count = 0;
    /* @hack spelling: pose_limit assigned in the test, which loads POSE_NODES
     * into R4 and pose_limit's address into R5 (0x8c05b3f2, 0x8c05b3ee);
     * assigned first, the two trade and 16 of 70 words differ */
    if ((pose_limit = node + 1) > POSE_NODES) {
        pose_limit = POSE_NODES;
    }
    njPushMatrix(NULL);
    if (base != NULL) {
        njSetMatrix(NULL, base);
    }
    walk.mdata = action->motion->mdata;
    walk.matrix = pose_matrices;
    walk.type = action->motion->type;
    walk.frames = action->motion->nbFrame;
    walk.frame = frame;
#ifdef NONMATCHING
    /* faster: precompute the motion's factor count once per walk */
    walk.factors = pose_type_factors(walk.type);
#endif
    pose_node(action->object, &walk);
    if (out != NULL) {
        njSetMatrix(out, &pose_matrices[node]);
    }
    njPopMatrix(1);
    return TRUE;
}

Uint32 pose_get_count(void)
{
    return pose_count;
}

Bool pose_get_matrix(Uint32 node, NJS_MATRIX *out)
{
    if (node >= pose_count) {
        return FALSE;
    }
    njSetMatrix(out, &pose_matrices[node]);
    return TRUE;
}
