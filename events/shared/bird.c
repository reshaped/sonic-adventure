/* the bird and its family in the events. each is an actor, as
 * event_actor_create makes, whose step welds the points of its wings to its
 * body at the frame of the motion playing before event_actor_step draws it */
#include <ninja.h>
#include <sg_xpt.h>

#include "collision/collision.h"
#include "event/event.h"
#include "shared/bird.h"
#include "system/task.h"
#include "system/util.h"

/* a point of each wing node's model, then the point of the body's that
 * model_weld moves onto it */
static Sint16 event_bird_weld_pairs[4] = {
#include "shared/bird/event_bird_weld_pairs.inc"
};
/* the bird's two wings, then the end of the table */
static struct model_weld event_bird_welds[3] = {
#include "shared/bird/event_bird_welds.inc"
};
/* the family's two birds', whose models share a tree */
static struct model_weld event_family_bird_a_welds[3] = {
#include "shared/bird/event_family_bird_a_welds.inc"
};
static struct model_weld event_family_bird_b_welds[3] = {
#include "shared/bird/event_family_bird_b_welds.inc"
};

/* each bird's collision sphere, an actor's, of radius 0 */
/* clang-format off */
static struct collision_shape event_bird_shape = {
    SHAPE_SPHERE, 0, PUSH_PLAYERS | PUSH_FIRM(PUSH_ALL),
    {0.0F, 0.0F, 0.0F}, 0.0F, 0.0F, 0.0F, {0}, 0, NULL};
/* clang-format on */

static void event_bird_weld_step(struct task *task, struct model_weld *welds)
{
    struct task_work *work = task->work;
    struct event_work *event = work->event;
    struct event_motion *motion;

    /* with no motion queued, motion is unset at the read below, which makes
     * no instruction */
    /* NOLINTNEXTLINE(clang-diagnostic-sometimes-uninitialized) */
    if (event->motions != NULL) {
        motion = event->motions;
        model_weld(motion->action.object, motion->action.motion,
                   event->motion_frame, welds);
    }
    /* @hack redundant: a read of the motion's action that makes no
     * instruction, but keeps motion live to the end, so SHC gives it R14
     * and the event R13 (EV0065 0x0cb836a0); without it, 6 of 28 words
     * differ */
    (void)motion->action.motion;
    event_actor_step(task);
}

static void event_bird_step(struct task *task)
{
    event_bird_weld_step(task, event_bird_welds);
}

static void event_family_bird_a_step(struct task *task)
{
    event_bird_weld_step(task, event_family_bird_a_welds);
}

static void event_family_bird_b_step(struct task *task)
{
    event_bird_weld_step(task, event_family_bird_b_welds);
}

struct task *event_bird_create(void)
{
    struct task *task = task_create(TASK_WORK, 5, event_bird_step);

    event_alloc(task->work);
    collision_init(task, &event_bird_shape, COLLISION_OBJECT, 1, 1);
    return task;
}

struct task *event_family_bird_a_create(void)
{
    struct task *task = task_create(TASK_WORK, 5, event_family_bird_a_step);

    event_alloc(task->work);
    collision_init(task, &event_bird_shape, COLLISION_OBJECT, 1, 1);
    return task;
}

struct task *event_family_bird_b_create(void)
{
    struct task *task = task_create(TASK_WORK, 5, event_family_bird_b_step);

    event_alloc(task->work);
    collision_init(task, &event_bird_shape, COLLISION_OBJECT, 1, 1);
    return task;
}
