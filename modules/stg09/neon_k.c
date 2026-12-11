/* O NEON K: a neon sign whose board's faces change in phases, with a wheel
 * either side of the board that turns about y. US 1.005 places it where
 * Japan's object list had O COWGIRL */
#include <ninja.h>
#include <sg_xpt.h>

#include "collision/collision.h"
#include "debug/editor.h"
#include "draw/model.h"
#include "object/placement.h"
#include "stg09/casino.h"
#include "stg09/helpers.h"
#include "stg09/neon_k.h"
#include "system/task.h"
#include "system/util.h"

/* the sign's base, whose child is the board. the board's sibling is the
 * right wheel, and the right wheel's sibling the left wheel, each placed
 * apart from the board */
extern NJS_OBJECT neon_k_object;
extern NJS_MESHSET neon_k_board_meshsets[11];
extern NJS_MESHSET neon_k_right_meshsets[3];
extern NJS_MESHSET neon_k_left_meshsets[3];

/* the task destroys itself beyond about 800 of the camera and player 0.
 * placement_try_leave_by takes the range squared */
#define RANGE ((800.0F * 800.0F) + 10.0F)
/* it draws only while a sphere of this radius about it is in view */
#define VIEW_RADIUS 280.0F

/* the meshsets whose UVs a phase shifts: one of each wheel's, and the
 * board's */
#define NEON_K_FACES 13
/* the phases after phase 0, which shows the meshsets' own UVs */
#define NEON_K_PHASES 3

/* the left wheel's turn about y as the sign starts */
#define LEFT_START NJM_DEG_ANG(-17.5)

struct neon_k_vars {
    Uint16 right; /* the right wheel's turn about y */
    Uint16 left; /* the left wheel's turn about y */
};

#define VARS(work) ((struct neon_k_vars *)&(work)->vars)
/* the phase showing, 0 to NEON_K_PHASES */
#define PHASE(work) ((work)->submode)

/* the editor's labels for the work's scales */
#define TEXT_1_LENGTH 12
#define TEXT_2_LENGTH 13
#define TEXT_3_LENGTH 11
#include "stg09/neon_k/text.inc"

/* NEON_K_FACES rows for each phase from 1 */
static struct uv_shift neon_k_faces[NEON_K_PHASES * NEON_K_FACES] = {
#include "stg09/neon_k/neon_k_faces.inc"
};
static struct collision_shape neon_k_shapes[3] = {
#include "stg09/neon_k/neon_k_shapes.inc"
};

static void neon_k_destroy(struct task *task);
static void neon_k_draw(struct task *task);
static void neon_k_run(struct task *task);

void neon_k_step(struct task *task)
{
    struct task_work *work = task->work;

    if (!placement_try_leave_by(task, RANGE)) {
        task->draw = neon_k_draw;
        task->step = neon_k_run;
        task->destructor = neon_k_destroy;
        if (!placement_editing(task)) {
            collision_init(task, neon_k_shapes, COLLISION_OBJECT, 1, 3);
        }
        VARS(work)->right = 0;
        VARS(work)->left = LEFT_START;
        work->timer = 0;
        PHASE(work) = 0;
        uv_shift_make(neon_k_faces, NEON_K_PHASES * NEON_K_FACES);
    }
}

static void neon_k_destroy(struct task *task)
{
    uv_shift_free(neon_k_faces, NEON_K_PHASES * NEON_K_FACES);
}

static void neon_k_draw(struct task *task)
{
    struct task_work *work = task->work;
    NJS_OBJECT *object;
    Angle ang;

    if (placement_try_leave_by(task, RANGE)) {
        return;
    }
    if (!draw_in_view(work->pos.x, work->pos.y, work->pos.z, VIEW_RADIUS)) {
        return;
    }
    if (PHASE(work) != 0) {
        uv_shift_use(&neon_k_faces[(PHASE(work) - 1) * NEON_K_FACES],
                     NEON_K_FACES);
    }
    casino_set_texture(CASINO_TEXTURES_ACTS_12);
    njPushMatrix(NULL);
    njTranslateV(NULL, &work->pos);
    TURN_VIA(njRotateY, work->ang.y, ang);
    object = &neon_k_object;
    draw_model(object->model);
    object = object->child;
    draw_model(object->model);
    object = object->sibling;
    njPushMatrix(NULL);
    njTranslateV(NULL, (NJS_VECTOR *)object->pos);
    TURN_VIA(njRotateY, VARS(work)->right, ang);
    draw_model(object->model);
    njPopMatrix(1);
    object = object->sibling;
    njPushMatrix(NULL);
    njTranslateV(NULL, (NJS_VECTOR *)object->pos);
    TURN_VIA(njRotateY, VARS(work)->left, ang);
    draw_model(object->model);
    njPopMatrix(1);
    njPopMatrix(1);
    if (PHASE(work) != 0) {
        uv_shift_restore(neon_k_faces, NEON_K_PHASES * NEON_K_FACES);
    }
}

static void neon_k_run(struct task *task)
{
    struct task_work *work = task->work;

    if (placement_try_leave_by(task, RANGE)) {
        return;
    }
    neon_k_draw(task);
    VARS(work)->left += (Angle)(work->scl.x * ANGLE_PER_DEGREE);
    VARS(work)->right += (Angle)(work->scl.y * ANGLE_PER_DEGREE);
    if (TASK_TIMER(work)++ > (Sint16)work->scl.z) {
        ++PHASE(work);
        if (PHASE(work) > NEON_K_PHASES) {
            PHASE(work) = 0;
        }
        work->timer = 0;
    }
    if (placement_editing(task)) {
        njPrintC(EDITOR_LABEL_RIGHT(EDITOR_ROW_SCL_X), TEXT_1);
        njPrintC(EDITOR_LABEL_RIGHT(EDITOR_ROW_SCL_Y), TEXT_2);
        njPrintC(EDITOR_LABEL_RIGHT(EDITOR_ROW_SCL_Z), TEXT_3);
        return;
    }
    collision_register(work);
}
