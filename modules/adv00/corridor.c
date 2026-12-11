/* O ROUKA, and the lights on the way to Twinkle Park */
#include <ninja.h>
#include <sg_xpt.h>

#include "adv00/elevators.h"
#include "adv00/station_square.h"
#include "adv00/texlists.h"
#include "debug/editor.h"
#include "draw/tree.h"
#include "object/placement.h"
#include "stage/stage.h"
#include "system/task.h"
#include "system/util.h"

extern NJS_OBJECT twinkle_light_object;
extern NJS_OBJECT twinkle_light_lit_object;

/* the first LIGHTS_ALONG_X lights stand in a row along x, and the rest, turned
 * a quarter turn, in a row along z */
#define LIGHTS 29
#define LIGHTS_ALONG_X 18
/* the unlit model shows while twinkle_lights_vars.steps runs from 1 to
 * LIGHT_STEPS - 1. the lit one shows from LIGHT_STEPS to 2 * LIGHT_STEPS,
 * where the count starts over */
#define LIGHT_STEPS 70
#define LIGHT_Y 50.01F /* every light's height */
#define LIGHT_SIDE 6.0F /* each light's offset to one side of its place */
#define LIT_TEXTURE 12 /* the lit model's texture */

struct twinkle_lights_vars {
    Uint8 unk_00[4];
    int steps; /* steps into the two models' cycle */
};

#define LIGHTS_VARS(work) ((struct twinkle_lights_vars *)&(work)->vars)
#define LIT(work) ((work)->submode) /* 1 while the lit model shows */
/* the stage and act the lights started in, as stage_get_stage_act gives
 * them */
#define LIGHTS_STAGE_ACT(work) TASK_TIMER(work)

static void twinkle_lights_init(struct task *task);
static void twinkle_lights_step(struct task *task);
static void twinkle_lights_draw(struct task *task);
static void twinkle_lights_destroy(struct task *task);

/* the unlit model's textures, of which only the first is used */
static Uint32 twinkle_light_textures[] = {10, 11, 14};
/* each light's x and z */
static Float twinkle_light_places[LIGHTS][2] = {
#include "adv00/corridor/twinkle_light_places.inc"
};

void corridor_step(struct task *task)
{
    if (!placement_editing(task)) {
        placement_kill(task);
    }
}

void twinkle_lights_start(void)
{
    if ((Uint8)stage_get_stage_act() == STATION_SQUARE_TWINKLE) {
        task_create(TASK_WORK, 3, twinkle_lights_init);
    }
}

static void twinkle_lights_init(struct task *task)
{
    struct task_work *work = task->work;

    LIGHTS_STAGE_ACT(work) = stage_get_stage_act();
    if ((Uint8)LIGHTS_STAGE_ACT(work) != STATION_SQUARE_TWINKLE) {
        task_kill(task);
        return;
    }
    work->ang.x = 0;
    work->ang.z = 0;
    LIT(work) = 0;
    LIGHTS_VARS(work)->steps = 0;
    task->step = twinkle_lights_step;
    task->draw = twinkle_lights_draw;
    task->destructor = twinkle_lights_destroy;
}

/* switch the lights between their two models as LIGHT_STEPS says, and end the
 * task once the stage or act changes */
static void twinkle_lights_step(struct task *task)
{
    struct task_work *work = task->work;

    if (LIGHTS_STAGE_ACT(work) != stage_get_stage_act()) {
        task_kill(task);
        return;
    }
    if (++LIGHTS_VARS(work)->steps < LIGHT_STEPS) {
        LIT(work) = 0;
    } else if (LIGHTS_VARS(work)->steps < 2 * LIGHT_STEPS) {
        LIT(work) = 1;
    } else {
        LIGHTS_VARS(work)->steps = 0;
    }
    twinkle_lights_draw(task);
}

/* draw each light LIGHT_SIDE to one side of its place, the side alternating
 * from light to light. the lit model starts on the other side from the unlit
 * one */
static void twinkle_lights_draw(struct task *task)
{
    struct task_work *work = task->work;
    NJS_OBJECT *object;
    Float side;
    int i;

    njSetTexture(&ss_twins_texlist);
    if (LIT(work) == 0) {
        twinkle_light_object.model->mats[0].attr_texId =
            twinkle_light_textures[0];
        object = &twinkle_light_object;
        side = LIGHT_SIDE;
    } else {
        twinkle_light_lit_object.model->mats[0].attr_texId = LIT_TEXTURE;
        object = &twinkle_light_lit_object;
        side = -LIGHT_SIDE;
    }
    for (i = 0; i < LIGHTS; i++) {
        njPushMatrix(NULL);
        njTranslate(NULL, twinkle_light_places[i][0], LIGHT_Y,
                    twinkle_light_places[i][1]);
        if (i >= LIGHTS_ALONG_X) {
            njRotateY(NULL, 0x4000);
        }
        njTranslate(NULL, 0.0F, 0.0F, side);
        draw_tree(object);
        njPopMatrix(1);
        if (side == LIGHT_SIDE) {
            side = -LIGHT_SIDE;
        } else {
            side = LIGHT_SIDE;
        }
    }
}

static void twinkle_lights_destroy(struct task *task)
{
}
