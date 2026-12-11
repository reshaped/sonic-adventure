#if REGION <= REGION_JAPAN
/* an event's moves: the calls that make a mover and its move. mover.c
 * holds the mover's step */
#else
/* an event's moves: the calls that make a mover and its move, and the
 * mover, the task that carries out a move. once its steps run out, it frees
 * its slot and kills itself. US 1.005 builds them as one object: its code
 * after event_mover_init's pool starts on 32, past SHC's 00 09 padding,
 * where two objects would leave the tail unwritten */
#endif
#include <mathf.h>
#include <ninja.h>
#include <sg_xpt.h>

#if REGION > REGION_JAPAN
#include "player/player.h"
#endif
#include "shared/move.h"
#include "shared/mover.h"
#include "system/task.h"
#include "system/util.h"

/* d degrees in angle units, plus a half and truncated toward 0 */
#define DEGREES_TO_ANGLE(d) ((Angle)(((d) * ANGLE_PER_DEGREE) + 0.5F))

static void event_mover_init(struct task *task);

/* the initializer puts the slots in data, where the image has them. without
 * one, SHC puts them in bss, which follows the module's file: in 21 of the 81
 * events that link move.c, EV00F7 among them, past 0x0cbc8000, where
 * event_load's zeroing ends */
struct task *event_movers[EVENT_MOVERS] = {NULL};

/* the first free slot, or -1 */
static int find_slot(void)
{
    int i;

    for (i = 0; i < EVENT_MOVERS; i++) {
        if (event_movers[i] == NULL) {
            return i;
        }
    }
    return -1;
}

void event_move(struct task *target, Float from_x, Float from_y, Float from_z,
                Float to_x, Float to_y, Float to_z, int steps)
{
    int slot = find_slot();
    struct event_move *move;
    struct task_work *work;

    if (slot < 0) {
        return;
    }
    event_movers[slot] = task_create(TASK_WORK, 5, event_mover_init);
    move = heap_alloc(sizeof(*move));
    work = event_movers[slot]->work;
    MOVER(work)->move = move;
    work->pos.x = from_x;
    work->pos.y = from_y;
    work->pos.z = from_z;
    move->target = target;
    move->from.x = from_x;
    move->from.y = from_y;
    move->from.z = from_z;
    move->to.x = to_x;
    move->to.y = to_y;
    move->to.z = to_z;
    move->ang.x = target->work->ang.x;
    move->ang.y = target->work->ang.y;
    move->ang.z = target->work->ang.z;
    move->steps = steps;
    move->step = 0;
    move->slot = slot;
    move->speed.x = (to_x - from_x) / steps;
    move->speed.y = (to_y - from_y) / steps;
    move->speed.z = (to_z - from_z) / steps;
    if (event_movers[slot] != NULL) {
        work = event_movers[slot]->work;
        work->mode = MOVER_LINE_START;
    }
}

void event_move_turn_degrees(struct task *target, Float from_x, Float from_y,
                             Float from_z, Float to_x, Float to_y, Float to_z,
                             Float ang_x, Float ang_y, Float ang_z,
                             Float to_ang_x, Float to_ang_y, Float to_ang_z,
                             int steps)
{
    int slot = find_slot();
    struct event_move *move;
    struct task_work *work;

    if (slot < 0) {
        return;
    }
    event_movers[slot] = task_create(TASK_WORK, 5, event_mover_init);
    move = heap_alloc(sizeof(*move));
    work = event_movers[slot]->work;
    MOVER(work)->move = move;
    work->pos.x = from_x;
    work->pos.y = from_y;
    work->pos.z = from_z;
    work->ang.x = DEGREES_TO_ANGLE(ang_x);
    work->ang.y = DEGREES_TO_ANGLE(ang_y);
    work->ang.z = DEGREES_TO_ANGLE(ang_z);
    move->target = target;
    move->from.x = from_x;
    move->from.y = from_y;
    move->from.z = from_z;
    move->to.x = to_x;
    move->to.y = to_y;
    move->to.z = to_z;
    move->ang.x = DEGREES_TO_ANGLE(ang_x);
    move->ang.y = DEGREES_TO_ANGLE(ang_y);
    move->ang.z = DEGREES_TO_ANGLE(ang_z);
    move->ang_to.x = DEGREES_TO_ANGLE(to_ang_x);
    move->ang_to.y = DEGREES_TO_ANGLE(to_ang_y);
    move->ang_to.z = DEGREES_TO_ANGLE(to_ang_z);
    move->steps = steps;
    move->step = 0;
    move->slot = slot;
    move->speed.x = (to_x - from_x) / steps;
    move->speed.y = (to_y - from_y) / steps;
    move->speed.z = (to_z - from_z) / steps;
    move->turn.x = DEGREES_TO_ANGLE((to_ang_x - ang_x) / steps);
    move->turn.y = DEGREES_TO_ANGLE((to_ang_y - ang_y) / steps);
    move->turn.z = DEGREES_TO_ANGLE((to_ang_z - ang_z) / steps);
    if (event_movers[slot] != NULL) {
        work = event_movers[slot]->work;
        work->mode = MOVER_TURN_START;
    }
}

void event_move_turn(struct task *target, Float from_x, Float from_y,
                     Float from_z, Float to_x, Float to_y, Float to_z,
                     Angle ang_x, Angle ang_y, Angle ang_z, Angle to_ang_x,
                     Angle to_ang_y, Angle to_ang_z, int steps)
{
    int slot = find_slot();
    struct event_move *move;
    struct task_work *work;

    if (slot < 0) {
        return;
    }
    event_movers[slot] = task_create(TASK_WORK, 5, event_mover_init);
    move = heap_alloc(sizeof(*move));
    work = event_movers[slot]->work;
    MOVER(work)->move = move;
    work->pos.x = from_x;
    work->pos.y = from_y;
    work->pos.z = from_z;
    work->ang.x = ang_x;
    work->ang.y = ang_y;
    work->ang.z = ang_z;
    move->target = target;
    move->from.x = from_x;
    move->from.y = from_y;
    move->from.z = from_z;
    move->to.x = to_x;
    move->to.y = to_y;
    move->to.z = to_z;
    move->ang.x = ang_x;
    move->ang.y = ang_y;
    move->ang.z = ang_z;
    move->ang_to.x = to_ang_x;
    move->ang_to.y = to_ang_y;
    move->ang_to.z = to_ang_z;
    move->steps = steps;
    move->step = 0;
    move->slot = slot;
    move->speed.x = (to_x - from_x) / steps;
    move->speed.y = (to_y - from_y) / steps;
    move->speed.z = (to_z - from_z) / steps;
    move->turn.x = (Float)(to_ang_x - ang_x) / steps;
    move->turn.y = (Float)(to_ang_y - ang_y) / steps;
    move->turn.z = (Float)(to_ang_z - ang_z) / steps;
    if (event_movers[slot] != NULL) {
        work = event_movers[slot]->work;
        work->mode = MOVER_TURN_START;
    }
}

void event_follow(struct task *target, Float x, Float y, Float z, int steps,
                  struct task *base)
{
    int slot = find_slot();
    struct event_move *move;
    struct task_work *work;

    if (slot < 0) {
        return;
    }
    event_movers[slot] = task_create(TASK_WORK, 5, event_mover_init);
    move = heap_alloc(sizeof(*move));
    work = event_movers[slot]->work;
    MOVER(work)->move = move;
    work->pos.x = target->work->pos.x;
    work->pos.y = target->work->pos.y;
    work->pos.z = target->work->pos.z;
    move->ang.x = target->work->ang.x;
    move->ang.y = target->work->ang.y;
    move->ang.z = target->work->ang.z;
    move->target = target;
    move->base = base;
    move->offset.x = x;
    move->offset.y = y;
    move->offset.z = z;
    move->steps = steps;
    move->step = 0;
    move->slot = slot;
    if (event_movers[slot] != NULL) {
        work = event_movers[slot]->work;
        work->mode = MOVER_FOLLOW_START;
    }
}

void event_follow_turn(struct task *target, Float x, Float y, Float z,
                       Angle ang_x, Angle ang_y, Angle ang_z, int steps,
                       struct task *base)
{
    int slot = find_slot();
    struct event_move *move;
    struct task_work *work;

    if (slot < 0) {
        return;
    }
    event_movers[slot] = task_create(TASK_WORK, 5, event_mover_init);
    move = heap_alloc(sizeof(*move));
    work = event_movers[slot]->work;
    MOVER(work)->move = move;
    work->pos.x = target->work->pos.x;
    work->pos.y = target->work->pos.y;
    work->pos.z = target->work->pos.z;
    work->ang.x = target->work->ang.x;
    work->ang.y = target->work->ang.y;
    work->ang.z = target->work->ang.z;
    move->target = target;
    move->base = base;
    move->offset.x = x;
    move->offset.y = y;
    move->offset.z = z;
    move->turn.x = (Float)(ang_x - target->work->ang.x) / steps;
    move->turn.y = (Float)(ang_y - target->work->ang.y) / steps;
    move->turn.z = (Float)(ang_z - target->work->ang.z) / steps;
    move->steps = steps;
    move->step = 0;
    move->slot = slot;
    if (event_movers[slot] != NULL) {
        work = event_movers[slot]->work;
        work->mode = MOVER_FOLLOW_TURN_START;
    }
}

void event_follow_angles(struct task *target, Float x, Float y, Float z,
                         Angle ang_x, Angle ang_y, Angle ang_z, int steps,
                         struct task *base)
{
    int slot = find_slot();
    struct event_move *move;
    struct task_work *work;

    if (slot < 0) {
        return;
    }
    event_movers[slot] = task_create(TASK_WORK, 5, event_mover_init);
    move = heap_alloc(sizeof(*move));
    work = event_movers[slot]->work;
    MOVER(work)->move = move;
    work->pos.x = target->work->pos.x;
    work->pos.y = target->work->pos.y;
    work->pos.z = target->work->pos.z;
    work->ang.x = target->work->ang.x;
    work->ang.y = target->work->ang.y;
    work->ang.z = target->work->ang.z;
    move->target = target;
    move->base = base;
    move->offset.x = x;
    move->offset.y = y;
    move->offset.z = z;
    move->turn.x = ang_x;
    move->turn.y = ang_y;
    move->turn.z = ang_z;
    move->steps = steps;
    move->step = 0;
    move->slot = slot;
    if (event_movers[slot] != NULL) {
        work = event_movers[slot]->work;
        work->mode = MOVER_FOLLOW_ANGLES_START;
    }
}

void event_follow_facing(struct task *target, Float x, Float y, Float z,
                         int steps, struct task *base)
{
    int slot = find_slot();
    struct event_move *move;
    struct task_work *work;

    if (slot < 0) {
        return;
    }
    event_movers[slot] = task_create(TASK_WORK, 5, event_mover_init);
    move = heap_alloc(sizeof(*move));
    work = event_movers[slot]->work;
    MOVER(work)->move = move;
    work->pos.x = target->work->pos.x;
    work->pos.y = target->work->pos.y;
    work->pos.z = target->work->pos.z;
    work->ang.x = target->work->ang.x;
    work->ang.y = target->work->ang.y;
    work->ang.z = target->work->ang.z;
    move->target = target;
    move->base = base;
    move->offset.x = x;
    move->offset.y = y;
    move->offset.z = z;
    MOVER(work)->distance = njSqrt((x * x) + (y * y) + (z * z));
    move->turn.x =
        (Angle)(atan2f(y, z) * ANGLE_PER_RADIAN) - move->base->work->ang.x;
    move->turn.y =
        (Angle)(atan2f(z, x) * ANGLE_PER_RADIAN) - move->base->work->ang.y;
    move->turn.z =
        (Angle)(atan2f(y, x) * ANGLE_PER_RADIAN) - move->base->work->ang.z;
    move->steps = steps;
    move->step = 0;
    move->slot = slot;
    if (event_movers[slot] != NULL) {
        work = event_movers[slot]->work;
        work->mode = MOVER_FOLLOW_ANGLES_START;
    }
}

void event_follow_weld0(struct task *target, int player, Float x, Float y,
                        Float z, int steps)
{
    int slot = find_slot();
    struct event_move *move;
    struct task_work *work;

    if (slot < 0) {
        return;
    }
    event_movers[slot] = task_create(TASK_WORK, 5, event_mover_init);
    move = heap_alloc(sizeof(*move));
    work = event_movers[slot]->work;
    MOVER(work)->move = move;
    work->pos.x = target->work->pos.x;
    work->pos.y = target->work->pos.y;
    work->pos.z = target->work->pos.z;
    move->target = target;
    move->player = player;
    move->offset.x = x;
    move->offset.y = y;
    move->offset.z = z;
    move->steps = steps;
    move->step = 0;
    move->slot = slot;
    if (event_movers[slot] != NULL) {
        work = event_movers[slot]->work;
        work->mode = MOVER_WELD0_START;
    }
}

void event_follow_weld1(struct task *target, int player, Float x, Float y,
                        Float z, int steps)
{
    int slot = find_slot();
    struct event_move *move;
    struct task_work *work;

    if (slot < 0) {
        return;
    }
    event_movers[slot] = task_create(TASK_WORK, 5, event_mover_init);
    move = heap_alloc(sizeof(*move));
    work = event_movers[slot]->work;
    MOVER(work)->move = move;
    work->pos.x = target->work->pos.x;
    work->pos.y = target->work->pos.y;
    work->pos.z = target->work->pos.z;
    move->target = target;
    move->player = player;
    move->offset.x = x;
    move->offset.y = y;
    move->offset.z = z;
    move->steps = steps;
    move->step = 0;
    move->slot = slot;
    if (event_movers[slot] != NULL) {
        work = event_movers[slot]->work;
        work->mode = MOVER_WELD1_START;
    }
}

void event_move_stop(struct task *target)
{
    struct event_move *move;
    int i;

    for (i = 0; i < EVENT_MOVERS; i++) {
        if (event_movers[i] != NULL) {
            move = MOVER(event_movers[i]->work)->move;
            if (move->target == target) {
                task_destroy(event_movers[i]);
                event_movers[i] = NULL;
            }
        }
    }
}

void event_move_stop_all(void)
{
    int i;

    for (i = 0; i < EVENT_MOVERS; i++) {
        if (event_movers[i] != NULL) {
            /* @hack redundant: a read of the move that nothing uses, which
             * loads it in task_destroy's delay slot (MOV.L @R2,R2 at 0x0cb8496a
             * in EV0007); without it, 80 of 94 words differ and the function
             * ends 40 bytes short */
            (void)MOVER(event_movers[i]->work)->move;
            task_destroy(event_movers[i]);
            event_movers[i] = NULL;
        }
    }
}

#ifdef NONMATCHING
/* run up to skip_owed passes, the steps the mover owes for a skip's collapsed
 * wait. the passes stop at MOVER_IDLE or an _END mode, the modes that are
 * multiples of 3. an idle pass does nothing. an _END pass kills the mover, so
 * the mover's own step runs it */
static void event_mover_pay(struct task *task)
{
    int i;

    for (i = skip_owed; i > 0 && task->work->mode % 3 != 0; i--) {
        event_mover_step(task);
    }
}

/* a mover's step while a skip runs: the passes owed, then its own */
static void event_mover_skip_step(struct task *task)
{
    event_mover_pay(task);
    event_mover_step(task);
}
#endif

static void event_mover_init(struct task *task)
{
#ifdef NONMATCHING
    /* a mover pays from its first step, so one made under a skip pays the
     * wait after it at once */
    event_mover_pay(task);
    task->step = event_mover_skip_step;
#else
    task->step = event_mover_step;
#endif
    task->draw = event_mover_draw;
    task->destructor = event_mover_destroy;
}

#if REGION > REGION_JAPAN
/* free the mover's slot, and kill the mover */
/* @hack redundant: the test of task, which a step is never passed null.
 * without it in the eight cases that end a move, the step runs 132 bytes
 * short and 777 of 872 words differ */
#define END_MOVE(task, move)                                                   \
    do {                                                                       \
        if ((task) != NULL) {                                                  \
            event_movers[(move)->slot] = NULL;                                 \
            task_kill(task);                                                   \
        }                                                                      \
    } while (0)

void event_mover_step(struct task *task)
{
    struct task_work *work = task->work;
    struct event_move *move = MOVER(work)->move;
    struct task *player;
    struct player *record;
    Angle ang;
    NJS_VECTOR point;
    NJS_VECTOR moved;
    struct angles turned;

#ifdef NONMATCHING
    /* a skip can kill a move's target or base before its steps run out,
     * leaving that task's work null: EV0008's claw, EV006D's bird. such a
     * move goes to the _END mode its step ends through, which stops
     * event_mover_pay, and the next step ends it. only the follow modes set
     * base */
    if (move != NULL) {
        int end = MOVER_IDLE; /* the stepping mode's _END, or none */
        int follows = FALSE; /* whether the mode reads base */

        switch (work->mode) {
        case MOVER_LINE:
            end = MOVER_LINE_END;
            break;
        case MOVER_TURN:
            end = MOVER_TURN_END;
            break;
        case MOVER_FOLLOW:
            end = MOVER_FOLLOW_END;
            follows = TRUE;
            break;
        case MOVER_FOLLOW_ANGLES:
            end = MOVER_FOLLOW_ANGLES_END;
            follows = TRUE;
            break;
        case MOVER_FOLLOW_TURN:
            end = MOVER_FOLLOW_TURN_END;
            follows = TRUE;
            break;
        case MOVER_FACING:
            /* as MOVER_FACING's step ends it */
            end = MOVER_FOLLOW_TURN_END;
            follows = TRUE;
            break;
        case MOVER_WELD0:
            end = MOVER_WELD0_END;
            break;
        case MOVER_WELD1:
            end = MOVER_WELD1_END;
            break;
        default:
            break;
        }
        if (end != MOVER_IDLE &&
            (move->target->work == NULL ||
             (follows && move->base != NULL && move->base->work == NULL))) {
            work->mode = end;
            return;
        }
    }
#endif
    switch (work->mode) {
    case MOVER_IDLE:
        break;
    case MOVER_LINE_START:
        work->mode = MOVER_LINE;
        break;
    case MOVER_LINE:
        work->pos.x += move->speed.x;
        work->pos.y += move->speed.y;
        work->pos.z += move->speed.z;
        move->target->work->pos.x = work->pos.x;
        move->target->work->pos.y = work->pos.y;
        move->target->work->pos.z = work->pos.z;
        move->target->work->ang.x = move->ang.x;
        move->target->work->ang.y = move->ang.y;
        move->target->work->ang.z = move->ang.z;
        if (++move->step >= move->steps) {
            work->mode = MOVER_LINE_END;
        }
        break;
    case MOVER_LINE_END:
        END_MOVE(task, move);
        break;
    case MOVER_TURN_START:
        work->mode = MOVER_TURN;
        break;
    case MOVER_TURN:
        work->pos.x += move->speed.x;
        work->pos.y += move->speed.y;
        work->pos.z += move->speed.z;
        work->ang.x += move->turn.x;
        work->ang.y += move->turn.y;
        work->ang.z += move->turn.z;
        move->target->work->ang.x = work->ang.x;
        move->target->work->ang.y = work->ang.y;
        move->target->work->ang.z = work->ang.z;
        move->target->work->pos.x = work->pos.x;
        move->target->work->pos.y = work->pos.y;
        move->target->work->pos.z = work->pos.z;
        if (++move->step >= move->steps) {
            work->mode = MOVER_TURN_END;
        }
        break;
    case MOVER_TURN_END:
        END_MOVE(task, move);
        break;
    case MOVER_FOLLOW_START:
        work->mode = MOVER_FOLLOW;
        break;
    case MOVER_FOLLOW:
        work->pos.x = move->base->work->pos.x + move->offset.x;
        work->pos.y = move->base->work->pos.y + move->offset.y;
        work->pos.z = move->base->work->pos.z + move->offset.z;
        move->target->work->pos.x = work->pos.x;
        move->target->work->pos.y = work->pos.y;
        move->target->work->pos.z = work->pos.z;
        move->target->work->ang.x = move->ang.x;
        move->target->work->ang.y = move->ang.y;
        move->target->work->ang.z = move->ang.z;
        if (++move->step >= move->steps) {
            work->mode = MOVER_FOLLOW_END;
        }
        break;
    case MOVER_FOLLOW_END:
        END_MOVE(task, move);
        break;
    /* @hack spelling: MOVER_FOLLOW_ANGLES's cases ahead of MOVER_FOLLOW_TURN's,
     * where the image has their code (MOVER_FOLLOW_ANGLES_START's at
     * 0x0cb84c92 in EV0007), since SHC lays the cases out in the source's
     * order. in enum order, 123 of 872 words differ */
    case MOVER_FOLLOW_ANGLES_START:
        work->mode = MOVER_FOLLOW_ANGLES;
        break;
    case MOVER_FOLLOW_ANGLES:
        work->pos.x = move->base->work->pos.x + move->offset.x;
        work->pos.y = move->base->work->pos.y + move->offset.y;
        work->pos.z = move->base->work->pos.z + move->offset.z;
        work->ang.x = move->base->work->ang.x + move->turn.x;
        work->ang.y = move->base->work->ang.y + move->turn.y;
        work->ang.z = move->base->work->ang.z + move->turn.z;
        move->target->work->pos.x = work->pos.x;
        move->target->work->pos.y = work->pos.y;
        move->target->work->pos.z = work->pos.z;
        move->target->work->ang.x = work->ang.x;
        move->target->work->ang.y = work->ang.y;
        move->target->work->ang.z = work->ang.z;
        if (++move->step >= move->steps) {
            work->mode = MOVER_FOLLOW_ANGLES_END;
        }
        break;
    case MOVER_FOLLOW_ANGLES_END:
        END_MOVE(task, move);
        break;
    case MOVER_FOLLOW_TURN_START:
        work->mode = MOVER_FOLLOW_TURN;
        break;
    case MOVER_FOLLOW_TURN:
        work->pos.x = move->base->work->pos.x + move->offset.x;
        work->pos.y = move->base->work->pos.y + move->offset.y;
        work->pos.z = move->base->work->pos.z + move->offset.z;
        work->ang.x += move->turn.x;
        work->ang.y += move->turn.y;
        work->ang.z += move->turn.z;
        move->target->work->pos.x = work->pos.x;
        move->target->work->pos.y = work->pos.y;
        move->target->work->pos.z = work->pos.z;
        move->target->work->ang.x = work->ang.x;
        move->target->work->ang.y = work->ang.y;
        move->target->work->ang.z = work->ang.z;
        if (++move->step >= move->steps) {
            work->mode = MOVER_FOLLOW_TURN_END;
        }
        break;
    case MOVER_FOLLOW_TURN_END:
        END_MOVE(task, move);
        break;
    case MOVER_FACING_START:
        work->mode = MOVER_FACING;
        break;
    case MOVER_FACING:
        turned.x = move->base->work->ang.x + move->turn.x;
        turned.y = move->base->work->ang.y + move->turn.y;
        turned.z = move->base->work->ang.z + move->turn.z;
        /* @bug uninitialized: njUnitVector reads point, which no path
         * through MOVER_FACING writes first (JSR at 0x0cb84e44 in EV0007).
         * no call starts MOVER_FACING, so the read never runs */
#ifdef NONMATCHING
        /* repairs the unset point the tag names. event_follow_facing
         * measures its turns about y and z from the x axis */
        point.x = 1.0F;
        point.y = 0.0F;
        point.z = 0.0F;
#endif
        njUnitVector(&point);
        njPushMatrix(&_unit_matrix_);
        TURN_VIA(njRotateZ, turned.z, ang);
        TURN_VIA(njRotateX, turned.x, ang);
        TURN_VIA(njRotateY, turned.y, ang);
        njCalcVector(NULL, &point, &moved);
        njPopMatrix(1);
        work->pos.x = moved.x * MOVER(work)->distance;
        work->pos.y = moved.y * MOVER(work)->distance;
        work->pos.z = moved.z * MOVER(work)->distance;
        move->target->work->pos.x = work->pos.x;
        move->target->work->pos.y = work->pos.y;
        move->target->work->pos.z = work->pos.z;
        /* MOVER_FACING ends through MOVER_FOLLOW_TURN_END, whose case does
         * what MOVER_FACING_END's does */
        if (++move->step >= move->steps) {
            work->mode = MOVER_FOLLOW_TURN_END;
        }
        break;
    case MOVER_FACING_END:
        END_MOVE(task, move);
        break;
    case MOVER_WELD0_START:
        work->mode = MOVER_WELD0;
        break;
    case MOVER_WELD0:
        player = player_get_task(move->player);
        record = player_get(move->player);
        point.x = -record->weld_point0.x + move->offset.x;
        point.y = record->weld_point0.y + move->offset.y;
        point.z = record->weld_point0.z + move->offset.z;
        njPushMatrix(&_unit_matrix_);
        TURN(njRotateZ, player->work->ang.z);
        TURN(njRotateX, player->work->ang.x);
        TURN_VIA(njRotateY, 0x8000 - player->work->ang.y, ang);
        njCalcVector(NULL, &point, &moved);
        njPopMatrix(1);
        work->pos.x = moved.x + player->work->pos.x;
        work->pos.y = moved.y + player->work->pos.y + record->consts.center_y;
        work->pos.z = moved.z + player->work->pos.z;
        move->target->work->pos.x = work->pos.x;
        move->target->work->pos.y = work->pos.y;
        move->target->work->pos.z = work->pos.z;
        if (++move->step >= move->steps) {
            work->mode = MOVER_WELD0_END;
        }
        break;
    case MOVER_WELD0_END:
        END_MOVE(task, move);
        break;
    case MOVER_WELD1_START:
        work->mode = MOVER_WELD1;
        break;
    case MOVER_WELD1:
        player = player_get_task(move->player);
        record = player_get(move->player);
        point.x = -record->weld_point1.x + move->offset.x;
        point.y = record->weld_point1.y + move->offset.y;
        point.z = record->weld_point1.z + move->offset.z;
        njPushMatrix(&_unit_matrix_);
        TURN(njRotateZ, player->work->ang.z);
        TURN(njRotateX, player->work->ang.x);
        TURN_VIA(njRotateY, 0x8000 - player->work->ang.y, ang);
        njCalcVector(NULL, &point, &moved);
        njPopMatrix(1);
        work->pos.x = moved.x + player->work->pos.x;
        work->pos.y = moved.y + player->work->pos.y + record->consts.center_y;
        work->pos.z = moved.z + player->work->pos.z;
        move->target->work->pos.x = work->pos.x;
        move->target->work->pos.y = work->pos.y;
        move->target->work->pos.z = work->pos.z;
        if (++move->step >= move->steps) {
            work->mode = MOVER_WELD1_END;
        }
        break;
    case MOVER_WELD1_END:
        END_MOVE(task, move);
        break;
    }
}

void event_mover_draw(struct task *task)
{
}

void event_mover_destroy(struct task *task)
{
    struct task_work *work = task->work;

    if (MOVER(work)->move != NULL) {
        heap_free(MOVER(work)->move);
    }
}

#endif