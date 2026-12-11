/* the bed the object list names O BIG BED, which Big can pick up and carry */
#include <ninja.h>
#include <sg_xpt.h>

#include "adv02/big_bed.h"
#include "collision/collision.h"
#if REGION > REGION_JAPAN
#include "debug/editor.h"
#endif
#include "draw/tree.h"
#include "event/play.h"
#include "object/common.h"
#include "object/placement.h"
#include "system/task.h"
#include "system/texture.h"
#include "system/util.h"

extern NJS_OBJECT big_bed_object;

enum big_bed_mode { BED_INIT, BED_HELD, BED_DOWN };

/* FALSE until a player first lifts the bed, and TRUE from then on */
#define BED_LIFTED(work) ((work)->submode)

#if REGION <= REGION_JAPAN
/* the bed draws RISE_UNLIFTED above its position until a player first lifts
 * it. it draws RISE_HELD above it while a player holds it, and at its
 * position otherwise and while an event has control */
#define RISE_UNLIFTED 10.0F
#define RISE_HELD (-5.0F)

struct big_bed_vars {
    Uint8 unk_00[8];
    Float rise; /* added to pos.y as the bed draws */
};
#else
/* where the bed was placed, kept in the motion record's aim */
#define HOME(motion) ((NJS_POINT3 *)&(motion)->aim)
#endif

#if REGION <= REGION_JAPAN
#define VARS(work) ((struct big_bed_vars *)&(work)->vars)
#else
/* a bed set down no higher than home and within HOME_REACH of it settles
 * at home's height */
#define HOME_REACH 30.0F
#endif

static void big_bed_draw(struct task *task);

#if REGION <= REGION_JAPAN
static struct collision_shape big_bed_shapes[2] = {
    {SHAPE_CYLINDER | SHAPE_HURTABLE | SHAPE_NO_PUSH,
     0,
     PUSH_FIRM(PUSH_ALL),
     {0.0F, 10.0F, 0.0F},
     15.0F,
     10.0F,
     0.0F,
     {0},
     0,
     NULL},
    {SHAPE_CYLINDER,
     0,
     PUSH_ALL | PUSH_FIRM(PUSH_ENEMIES | PUSH_OTHERS),
     {0.0F, 10.0F, 0.0F},
     12.0F,
     5.0F,
     0.0F,
     {0},
     0,
     NULL},
};
#else
#include "adv02/big_bed/values.inc"

/* three shapes in US 1.005: their kinds, pushes, centres, sizes and angles
 * come from the disc, through values.inc */
/* clang-format off */
static struct collision_shape big_bed_shapes[3] = {
    {VALUE_1, 0, VALUE_2, {VALUE_3, VALUE_4, VALUE_5}, VALUE_6, VALUE_7,
     VALUE_8, {VALUE_9, VALUE_10, VALUE_11}, 0, NULL},
    {VALUE_12, 0, VALUE_13, {VALUE_14, VALUE_15, VALUE_16}, VALUE_17, VALUE_18,
     VALUE_19, {VALUE_20, VALUE_21, VALUE_22}, 0, NULL},
    {VALUE_23, 0, VALUE_24, {VALUE_25, VALUE_26, VALUE_27}, VALUE_28, VALUE_29,
     VALUE_30, {VALUE_31, VALUE_32, VALUE_33}, 0, NULL},
};
/* clang-format on */
#endif

#if REGION <= REGION_JAPAN
void big_bed_step(struct task *task)
{
    struct task_work *work = task->work;
    struct task_motion *motion = task->motion;

    if (placement_try_leave(task)) {
        return;
    }
    if (event_in_control()) {
        VARS(work)->rise = 0.0F;
        big_bed_draw(task);
        return;
    }
    switch (work->mode) {
    case BED_INIT:
        BED_LIFTED(work) = FALSE;
        collision_init(task, big_bed_shapes, COLLISION_OBJECT, 1, 2);
        carry_set_kind(work, motion, CARRY_KIND_LARGE);
        task->draw = big_bed_draw;
        work->mode = BED_DOWN;
        break;
    case BED_DOWN:
        carry_step_large(task);
        if (work->flags & CARRY_HELD) {
            BED_LIFTED(work) = TRUE;
            work->mode = BED_HELD;
        } else {
            VARS(work)->rise = !BED_LIFTED(work) ? RISE_UNLIFTED : 0.0F;
        }
        break;
    case BED_HELD:
        carry_step_large(task);
        if (work->flags & CARRY_HELD) {
            VARS(work)->rise = RISE_HELD;
        } else {
            work->mode = BED_DOWN;
        }
        break;
    }
    big_bed_draw(task);
}
#else
void big_bed_step(struct task *task)
{
    struct task_work *work = task->work;
    struct task_motion *motion = task->motion;

    if (placement_try_leave(task)) {
        return;
    }
    if (!event_in_control()) {
        switch (work->mode) {
        case BED_INIT:
            BED_LIFTED(work) = FALSE;
            *HOME(motion) = work->pos;
            collision_init(task, big_bed_shapes, COLLISION_OBJECT, 1, 3);
            carry_set_kind(work, motion, CARRY_KIND_LARGE);
            task->draw = big_bed_draw;
            work->mode = BED_DOWN;
            break;
        case BED_DOWN:
            if (!(work->pos.y > HOME(motion)->y) &&
                njDistanceP2P(HOME(motion), &work->pos) < HOME_REACH) {
                if (!(work->flags & CARRY_HELD) && !placement_editing(task)) {
                    work->pos.x += motion->speed.x + motion->accel.x;
                    work->pos.z += motion->speed.z + motion->accel.z;
                    motion->speed.y = 0.0F;
                    motion->accel.y = 0.0F;
                    work->pos.y = HOME(motion)->y;
                    work->flags |= CARRY_GROUND;
                    collision_register(work);
                } else {
                    work->flags &= ~CARRY_GROUND;
                }
                object_clear_touch(work, motion);
            } else {
                carry_step_large(task);
            }
            if (work->flags & CARRY_HELD) {
                BED_LIFTED(work) = TRUE;
                work->mode = BED_HELD;
                break;
            }
            break;
        case BED_HELD:
            carry_step_large(task);
            if (work->flags & CARRY_HELD) {
                break;
            }
            work->mode = BED_DOWN;
            break;
        }
    }
    big_bed_draw(task);
}
#endif

static void big_bed_draw(struct task *task)
{
    struct task_work *work = task->work;
    Angle ang;

    texture_set_stage();
    njPushMatrix(NULL);
#if REGION <= REGION_JAPAN
    njTranslate(NULL, work->pos.x, work->pos.y + VARS(work)->rise, work->pos.z);
#else
    njTranslateV(NULL, &work->pos);
#endif
    TURN_VIA(njRotateY, work->ang.y, ang);
    draw_tree(&big_bed_object);
    njPopMatrix(1);
}
