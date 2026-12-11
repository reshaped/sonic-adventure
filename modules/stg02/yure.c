/* O YURE: a model that plays its action over and over */
#include <ninja.h>
#include <sg_xpt.h>

#include "debug/editor.h"
#include "draw/draw.h"
#include "object/placement.h"
#include "stg02/yure.h"
#include "system/task.h"
#include "system/texture.h"
#include "system/util.h"

extern NJS_ACTION windy_yure_action;

/* O YURE's modes. in YURE_STOP and YURE_END its step does nothing, and no step
 * here sets either */
enum yure_mode { YURE_START, YURE_RUN, YURE_STOP, YURE_END };

struct yure_vars {
    Float frame;
};

#define YURE_VARS(work) ((struct yure_vars *)&(work)->vars)

static void windy_yure_draw(struct task *task);
static void windy_yure_destroy(struct task *task);

void windy_yure_step(struct task *task)
{
    struct task_work *work = task->work;

    if (!placement_try_leave(task)) {
        switch (work->mode) {
        case YURE_START:
            task->destructor = windy_yure_destroy;
            task->draw = windy_yure_draw;
            work->mode = YURE_RUN;
            break;
        case YURE_RUN:
            if (!placement_editing(task)) {
                YURE_VARS(work)->frame += work->scl.x;
            }
            if (placement_editing(task)) {
                njPrintC(EDITOR_LABEL(EDITOR_ROW_SCL_X), "<- MOTION_SPEED");
            }
            windy_yure_draw(task);
            break;
        case YURE_STOP:
        case YURE_END:
            break;
        }
    }
}

static void windy_yure_draw(struct task *task)
{
    struct task_work *work = task->work;
    NJS_ACTION *action = &windy_yure_action;
    Angle ang;

    if (YURE_VARS(work)->frame >= action->motion->nbFrame) {
        YURE_VARS(work)->frame = 0.0F;
    }
    texture_set_stage();
    njPushMatrix(NULL);
    njTranslate(NULL, work->pos.x, work->pos.y, work->pos.z);
    TURN_VIA(njRotateZ, work->ang.z, ang);
    TURN_VIA(njRotateX, work->ang.x, ang);
    TURN_VIA(njRotateY, work->ang.y, ang);
    draw_action(action, YURE_VARS(work)->frame);
    njPopMatrix(1);
}

static void windy_yure_destroy(struct task *task)
{
}
