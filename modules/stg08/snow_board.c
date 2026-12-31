/* O SnowBoard, the stand player 0 takes the snowboard from. a player's touch
 * takes the board, and the stand's pieces then spin, sink and shrink away */
#include <ninja.h>
#include <sg_xpt.h>

#include "collision/collision.h"
#include "debug/editor.h"
#include "draw/model.h"
#include "object/common.h"
#include "object/placement.h"
#include "player/player.h"
#if REGION > REGION_JAPAN
#include "player/sonic.h"
#endif
#include "sound/sound.h"
#include "stage/stage.h"
#include "stg08/icecap.h"
#include "stg08/snow_board.h"
#include "system/pad.h"
#include "system/task.h"
#include "system/texture.h"
#include "system/util.h"

extern NJS_MODEL snow_board_post_model;
extern NJS_MODEL snow_board_plank_model;
extern NJS_MODEL snow_board_sign_top_1_model;
extern NJS_MODEL snow_board_sign_top_2_model;
extern NJS_MODEL snow_board_sign_top_3_model;
extern NJS_MODEL snow_board_sign_top_4_model;
extern NJS_MODEL snow_board_sign_top_5_model;
extern NJS_MODEL snow_board_sign_bottom_1_model;
extern NJS_MODEL snow_board_sign_bottom_2_model;
extern NJS_MODEL snow_board_sign_bottom_3_model;

/* in work->flags: the board has been taken */
#define BOARD_TAKEN 0x100

#define SE_BOARD_TAKEN 222

/* the pieces stand PIECES_START above the task until the board is taken.
 * they then fall, gaining PIECES_ACCEL of downward speed each step. the task
 * ends once their rise is below PIECES_GONE. their scale is 1 plus
 * PIECE_SHRINK times the rise, so they shrink to nothing as it nears
 * PIECES_GONE */
#define PIECES_START 3.0F
#define PIECES_ACCEL 0.2F
#define PIECES_GONE (-10.0F)
#define PIECE_SHRINK 0.1F
/* the turn the pieces gain each step once the board is taken. each piece
 * turns about z by its own multiple of it, -5 to 5. it turns half that about
 * x */
#define PIECES_TURN 0x200

/* the heights of the stand's three rows of pieces, from the pieces' height */
#define ROW_TOP 0.0F
#define ROW_MIDDLE (-6.0F)
#define ROW_BOTTOM (-13.0F)

struct snow_board_vars {
    Uint8 unk_00[4];
    Angle turn; /* the turn the pieces have gained */
};

#define VARS(work) ((struct snow_board_vars *)&(work)->vars)
/* the pieces' height above the task, and how far they rise a step: below 0
 * as they fall */
#define PIECES_HEIGHT(work) ((work)->scl.x)
#define PIECES_RISE(work) ((work)->scl.y)

#if REGION <= REGION_JAPAN
/* a box around the stand: 20 units along its own x, 90 tall and 160 along
 * its z. its three-quarter turn about y lays the 160 along the stand's x */
static struct collision_shape snow_board_shape = {
    SHAPE_RECTANGLE,
    0,
    PUSH_FIRM(PUSH_ALL) | PUSH_ALL,
    {9.0F, 20.0F, 0.0F},
    10.0F,
    45.0F,
    80.0F,
    {0, 0xc000, 0},
    0,
    NULL,
};
#else
#include "stg08/snow_board/values.inc"

/* a box around the stand. US 1.005 gives it another place, size and turn
 * than Japan's (a box 20 along its own x, 90 tall and 160 along its z,
 * turned three quarters about y): its kind, push, centre, sizes and angles
 * come from the disc, through values.inc */
/* clang-format off */
static struct collision_shape snow_board_shape = {
    VALUE_1, 0, VALUE_2, {VALUE_3, VALUE_4, VALUE_5}, VALUE_6, VALUE_7,
    VALUE_8, {VALUE_9, VALUE_10, VALUE_11}, 0, NULL};
/* clang-format on */
#endif

static void snow_board_destroy(struct task *task)
{
}

/* draw a piece's model at x and y from the stand. it turns ang about z and
 * half that about x, and shrinks as rise falls below 0 */
static void snow_board_piece(Float rise, Angle ang, Float x, Float y,
                             NJS_MODEL *model)
{
    Float size = 1.0F + (rise * PIECE_SHRINK);

    njPushMatrix(NULL);
    njTranslate(NULL, x, y, 0.0F);
    TURN(njRotateZ, ang);
    TURN(njRotateX, ang / 2);
    njScale(NULL, size, size, size);
    draw_model(model);
    njPopMatrix(1);
}

#if REGION <= REGION_JAPAN
#ifdef NONMATCHING
/* Sonic's walking mode and uncurling action in sonic.c, which US 1.005's
 * sonic_uncurl sets so touching the stand while curled or charging a spin
 * dash cannot launch player 0 off the cliff before ICECAP_BOARD_WALK */
#define SONIC_WALK 2
#define ACTION_UNCURL 29

static void sonic_uncurl(struct task_work *work, struct player *record)
{
    if (work->flags & PLAYER_BALL) {
        work->mode = SONIC_WALK;
        record->anim.action = ACTION_UNCURL;
        work->flags &= ~PLAYER_ATTACKING;
    }
}
#endif

/* the stand's step and its draw. the pieces move in the draw too, so they
 * fall on while the game is paused. a player's touch takes the board. the
 * run then stops player 0 and takes away its pad. it also stores
 * ICECAP_BOARD_TAKEN in the stage task's work->flags */
static void snow_board_run(struct task *task)
{
    struct task_work *work = task->work;
    Float height = PIECES_HEIGHT(work);

    if (placement_try_leave(task)) {
        return;
    }
    texture_set_stage();
    njPushMatrix(NULL);
    njTranslateV(NULL, &work->pos);
    TURN(njRotateY, work->ang.y);
    snow_board_piece(PIECES_RISE(work), VARS(work)->turn * 4, -20.0F,
                     height + ROW_TOP, &snow_board_post_model);
    snow_board_piece(PIECES_RISE(work), -VARS(work)->turn * 4, 20.0F,
                     height + ROW_TOP, &snow_board_post_model);
    snow_board_piece(PIECES_RISE(work), VARS(work)->turn * 3, -15.0F,
                     height + ROW_MIDDLE, &snow_board_plank_model);
    snow_board_piece(PIECES_RISE(work), -VARS(work)->turn * 3, 15.0F,
                     height + ROW_MIDDLE, &snow_board_plank_model);
    snow_board_piece(PIECES_RISE(work), VARS(work)->turn * 5, -25.0F,
                     height + ROW_MIDDLE, &snow_board_plank_model);
    snow_board_piece(PIECES_RISE(work), -VARS(work)->turn * 5, 25.0F,
                     height + ROW_MIDDLE, &snow_board_plank_model);
    snow_board_piece(PIECES_RISE(work), VARS(work)->turn * 2, -10.0F,
                     height + ROW_TOP, &snow_board_sign_top_1_model);
    snow_board_piece(PIECES_RISE(work), VARS(work)->turn, -5.0F,
                     height + ROW_TOP, &snow_board_sign_top_2_model);
    snow_board_piece(PIECES_RISE(work), VARS(work)->turn, -5.0F,
                     height + ROW_BOTTOM, &snow_board_sign_bottom_1_model);
    /* the top row's middle piece shows only until the board is taken */
    if (!(work->flags & BOARD_TAKEN)) {
        snow_board_piece(PIECES_RISE(work), 0, 0.0F, height + ROW_TOP,
                         &snow_board_sign_top_3_model);
    }
    snow_board_piece(PIECES_RISE(work), 0, 0.0F, height + ROW_BOTTOM,
                     &snow_board_sign_bottom_2_model);
    snow_board_piece(PIECES_RISE(work), -VARS(work)->turn, 5.0F,
                     height + ROW_TOP, &snow_board_sign_top_4_model);
    snow_board_piece(PIECES_RISE(work), -VARS(work)->turn, 5.0F,
                     height + ROW_BOTTOM, &snow_board_sign_bottom_3_model);
    snow_board_piece(PIECES_RISE(work), -VARS(work)->turn * 2, 10.0F,
                     height + ROW_TOP, &snow_board_sign_top_5_model);
    njPopMatrix(1);
    if (work->flags & BOARD_TAKEN) {
        if (PIECES_RISE(work) < PIECES_GONE) {
            placement_kill(task);
        } else {
            VARS(work)->turn += PIECES_TURN;
            PIECES_RISE(work) -= PIECES_ACCEL;
            height += PIECES_RISE(work);
            PIECES_HEIGHT(work) = height;
        }
    } else if ((work->collision->flags & COLLISION_HIT) &&
               work->collision->hit->kind == COLLISION_PLAYER) {
        /* BOARD_TAKEN is clear here, so the add sets it */
        work->flags += BOARD_TAKEN;
        pad_disable_player(0);
        player_clear_speed(player_motion[0], player_get(0));
#ifdef NONMATCHING
        sonic_uncurl(player_work[0], player_get(0));
#endif
        player_work[0]->flags &= ~SONIC_CHARGED;
        stage_task->work->flags = ICECAP_BOARD_TAKEN;
        sound_play(SE_BOARD_TAKEN, 0, 0, 0);
    } else if (!placement_editing(task)) {
        collision_register(work);
        object_clear_touch(work, NULL);
    }
}
#else
/* the stand's step and its draw. the pieces move in the draw too, so they
 * fall on while the game is paused. until the board is taken, Sonic is kept
 * within 30 units of the stand's middle and in front of it once he comes
 * near. a player's touch takes the board. the run then stops player 0,
 * uncurls it and takes away its pad. it also stores ICECAP_BOARD_TAKEN in
 * the stage task's work->flags */
static void snow_board_run(struct task *task)
{
    struct task_work *work = task->work;
    Float height = PIECES_HEIGHT(work);

    if (placement_try_leave(task)) {
        return;
    }
    texture_set_stage();
    njPushMatrix(NULL);
    njTranslateV(NULL, &work->pos);
    TURN(njRotateY, work->ang.y);
    snow_board_piece(PIECES_RISE(work), VARS(work)->turn * 4, -20.0F,
                     height + ROW_TOP, &snow_board_post_model);
    snow_board_piece(PIECES_RISE(work), -VARS(work)->turn * 4, 20.0F,
                     height + ROW_TOP, &snow_board_post_model);
    snow_board_piece(PIECES_RISE(work), VARS(work)->turn * 3, -15.0F,
                     height + ROW_MIDDLE, &snow_board_plank_model);
    snow_board_piece(PIECES_RISE(work), -VARS(work)->turn * 3, 15.0F,
                     height + ROW_MIDDLE, &snow_board_plank_model);
    snow_board_piece(PIECES_RISE(work), VARS(work)->turn * 5, -25.0F,
                     height + ROW_MIDDLE, &snow_board_plank_model);
    snow_board_piece(PIECES_RISE(work), -VARS(work)->turn * 5, 25.0F,
                     height + ROW_MIDDLE, &snow_board_plank_model);
    snow_board_piece(PIECES_RISE(work), VARS(work)->turn * 2, -10.0F,
                     height + ROW_TOP, &snow_board_sign_top_1_model);
    snow_board_piece(PIECES_RISE(work), VARS(work)->turn, -5.0F,
                     height + ROW_TOP, &snow_board_sign_top_2_model);
    snow_board_piece(PIECES_RISE(work), VARS(work)->turn, -5.0F,
                     height + ROW_BOTTOM, &snow_board_sign_bottom_1_model);
    /* the top row's middle piece shows only until the board is taken */
    if (!(work->flags & BOARD_TAKEN)) {
        snow_board_piece(PIECES_RISE(work), 0, 0.0F, height + ROW_TOP,
                         &snow_board_sign_top_3_model);
    }
    snow_board_piece(PIECES_RISE(work), 0, 0.0F, height + ROW_BOTTOM,
                     &snow_board_sign_bottom_2_model);
    snow_board_piece(PIECES_RISE(work), -VARS(work)->turn, 5.0F,
                     height + ROW_TOP, &snow_board_sign_top_4_model);
    snow_board_piece(PIECES_RISE(work), -VARS(work)->turn, 5.0F,
                     height + ROW_BOTTOM, &snow_board_sign_bottom_3_model);
    snow_board_piece(PIECES_RISE(work), -VARS(work)->turn * 2, 10.0F,
                     height + ROW_TOP, &snow_board_sign_top_5_model);
    njPopMatrix(1);
    if (!(work->flags & BOARD_TAKEN) && get_character() == CHARACTER_SONIC) {
        NJS_POINT3 pos;

        pos = player_work[0]->pos;
        njPushMatrix(&_unit_matrix_);
        njTranslateV(NULL, &work->pos);
        TURN(njRotateY, work->ang.y);
        njInvertMatrix(NULL);
        njCalcPoint(NULL, &pos, &pos);
        if (pos.z < 20.0F) {
            if (pos.x > 30.0F) {
                pos.x = 30.0F;
            }
            if (pos.x < -30.0F) {
                pos.x = -30.0F;
            }
            if (pos.z < 0.5F) {
                pos.z = 0.5F;
            }
        }
        njInvertMatrix(NULL);
        njCalcPoint(NULL, &pos, &pos);
        player_set_position(0, pos.x, pos.y, pos.z);
        njPopMatrix(1);
    }
    if (work->flags & BOARD_TAKEN) {
        if (PIECES_RISE(work) < PIECES_GONE) {
            placement_kill(task);
        } else {
            VARS(work)->turn += PIECES_TURN;
            PIECES_RISE(work) -= PIECES_ACCEL;
            height += PIECES_RISE(work);
            PIECES_HEIGHT(work) = height;
        }
    } else if ((work->collision->flags & COLLISION_HIT) &&
               work->collision->hit->kind == COLLISION_PLAYER) {
        /* BOARD_TAKEN is clear here, so the add sets it */
        work->flags += BOARD_TAKEN;
        pad_disable_player(0);
        player_clear_speed(player_motion[0], player_get(0));
        sonic_uncurl(player_work[0], player_get(0));
        player_work[0]->flags &= ~SONIC_CHARGED;
        stage_task->work->flags = ICECAP_BOARD_TAKEN;
        sound_play(SE_BOARD_TAKEN, 0, 0, 0);
    }
    if (!(work->flags & BOARD_TAKEN) && !placement_editing(task)) {
        collision_register(work);
        object_clear_touch(work, NULL);
    }
}
#endif

void snow_board_step(struct task *task)
{
    struct task_work *work = task->work;

#if REGION <= REGION_JAPAN
#ifdef NONMATCHING
    if (stage_task->work->flags & ICECAP_BOARD_TAKEN) {
        placement_kill(task);
        return;
    }
#endif
#else
    if (stage_task->work->flags & ICECAP_BOARD_TAKEN) {
#ifdef NONMATCHING
        placement_kill(task);
#else
        task_kill(task);
#endif
        return;
    }
#endif
    collision_init(task, &snow_board_shape, COLLISION_OBJECT, 1, 1);
    work->flags &= ~BOARD_TAKEN;
    VARS(work)->turn = 0;
    PIECES_HEIGHT(work) = PIECES_START;
    PIECES_RISE(work) = 0.0F;
    task->step = snow_board_run;
    task->draw = snow_board_run;
    task->destructor = snow_board_destroy;
}
