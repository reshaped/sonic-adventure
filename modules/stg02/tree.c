/* O TREEM: a tree that plays its action over and over */
#include <ninja.h>
#include <sg_xpt.h>

#include "debug/editor.h"
#include "draw/draw.h"
#ifdef NONMATCHING
#include "draw/model.h"
#endif
#include "object/placement.h"
#include "stg02/tree.h"
#ifdef NONMATCHING
#include "system/frame.h"
#include "system/port.h"
#endif
#include "system/task.h"
#include "system/texture.h"
#include "system/util.h"

extern NJS_ACTION windy_tree_action;

/* in TREE_STOP and TREE_END each step does nothing, and no step here sets
 * either */
enum tree_mode { TREE_START, TREE_RUN, TREE_STOP, TREE_END };

struct tree_vars {
    /* the motion's frame. windy_tree_draw sets it back to 0 at the motion's
     * end */
    Float frame;
};

#define VARS(work) ((struct tree_vars *)&(work)->vars)

static void windy_tree_draw(struct task *task);
static void windy_tree_destroy(struct task *task);

#ifdef NONMATCHING
/* a stage's .bss is not in its file, and nothing clears it when the stage
 * loads. so the reach starts in .data, below zero until the first test
 * works it out */
static Float tree_reach = -1.0F;

/* faster: whether a picture takes the step's draws and the tree lies in
 * view. its action only turns the nodes, which draw_reach holds. the quarter
 * more is margin */
static Bool tree_seen(struct task_work *work)
{
    if (!FRAME_DRAWS()) {
        return FALSE;
    }
    if (tree_reach < 0.0F) {
        tree_reach = draw_reach(windy_tree_action.object) * 1.25F + 4.0F;
    }
    return draw_in_view_any_step(work->pos.x, work->pos.y, work->pos.z,
                                 tree_reach);
}
#endif

void windy_tree_step(struct task *task)
{
    struct task_work *work = task->work;

    if (!placement_try_leave(task)) {
        switch (work->mode) {
        case TREE_START:
            task->destructor = windy_tree_destroy;
            task->draw = windy_tree_draw;
            work->mode = TREE_RUN;
            break;
        case TREE_RUN:
            if (!placement_editing(task)) {
                VARS(work)->frame += work->scl.x;
            }
            if (placement_editing(task)) {
                njPrintC(EDITOR_LABEL(EDITOR_ROW_SCL_X), "<- MOTION_SPEED");
            }
#ifdef NONMATCHING
            /* a tree out of view still wraps its frame, as its draw would */
            if (tree_seen(work)) {
                windy_tree_draw(task);
            } else if (VARS(work)->frame >= windy_tree_action.motion->nbFrame) {
                VARS(work)->frame = 0.0F;
            }
#else
            windy_tree_draw(task);
#endif
            break;
        case TREE_STOP:
        case TREE_END:
            break;
        }
    }
}

static void windy_tree_draw(struct task *task)
{
    struct task_work *work = task->work;
    NJS_ACTION *action = &windy_tree_action;
    Angle ang;

    if (VARS(work)->frame >= action->motion->nbFrame) {
        VARS(work)->frame = 0.0F;
    }
    texture_set_stage();
    njPushMatrix(NULL);
    njTranslate(NULL, work->pos.x, work->pos.y, work->pos.z);
    TURN_VIA(njRotateZ, work->ang.z, ang);
    TURN_VIA(njRotateX, work->ang.x, ang);
    TURN_VIA(njRotateY, work->ang.y, ang);
    draw_action(action, VARS(work)->frame);
    njPopMatrix(1);
}

static void windy_tree_destroy(struct task *task)
{
}
