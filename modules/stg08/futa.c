/* O FUTAL, O FUTAM and O FUTAM2: ice lids (futa) that break when struck */
#include <ninja.h>
#include <sg_xpt.h>
#include <stdlib.h>

#include "collision/collision.h"
#include "collision/world.h"
#include "debug/editor.h"
#include "draw/model.h"
#include "effect/splash.h"
#include "object/common.h"
#include "object/placement.h"
#include "player/player.h"
#include "sound/sound.h"
#include "stg08/futa.h"
#ifdef NONMATCHING
/* FRAME_DRAWS() reads frame_step from system/frame.h */
#include "system/frame.h"
#endif
#include "system/task.h"
#include "system/texture.h"
#include "system/util.h"

/* the lids' models, whole and broken. O FUTAM and O FUTAM2 share
 * futa_m_object. a broken lid's children are its pieces */
extern NJS_OBJECT futa_l_object;
extern NJS_OBJECT futa_m_object;
extern NJS_OBJECT futa_l_broken_object;
extern NJS_OBJECT futa_m_broken_object;
extern NJS_OBJECT futa_m2_broken_object;

/* the range placement_try_leave_by ends a lid beyond, squared: about 1000
 * units */
#define FUTA_RANGE 1000100.0F

/* the collision world tests a lid only while a player is near it. near
 * means within its model's radius plus PLAYER_NEAR of the model's center,
 * turned and moved with the lid */
#define PLAYER_NEAR 16.0F
/* how far past the whole lid model's radius draw_in_view looks for a lid */
#define VIEW_MARGIN 16.0F

#define SE_FUTA_BREAK 224

enum futa_mode { FUTA_WHOLE, FUTA_BREAKING, FUTA_BROKEN };

/* a piece of a broken lid. pos, speed and ang are in the lid's frame */
struct futa_piece {
    NJS_POINT3 pos;
    NJS_VECTOR speed;
    struct angles ang;
    struct angles spin; /* added to ang each step */
};

/* a lid's record, from the heap */
struct futa {
    /* from the heap, from the lid's break until every piece has fallen, and
     * null before and after */
    struct futa_piece *pieces;
    int count; /* of pieces */
    NJS_OBJECT *whole;
    NJS_OBJECT *broken;
};

struct futa_vars {
    NJS_OBJECT *object; /* the lid's object in the world */
    Uint8 unk_04[4];
    struct futa *futa;
};

#define FUTA(work) ((struct futa_vars *)&(work)->vars)

/* a lid's cylinder. futa_init sets its radius to 0.6 times the whole lid
 * model's */
/* clang-format off */
static struct collision_shape futa_shape = {
    SHAPE_CYLINDER | SHAPE_NO_PUSH, 0, PUSH_FIRM(PUSH_ALL),
    {0.0F, 0.0F, 0.0F}, 15.0F, 8.0F, 0.0F, {0}, 0, NULL};
/* clang-format on */

static void futa_destroy(struct task *task);
static void futa_run(struct task *task);
static void futa_draw(struct task *task);
static void futa_init(struct task *task, NJS_OBJECT *whole, NJS_OBJECT *broken,
                      int count);

/* put model in the collision world as the lid's object, where the lid is.
 * the object's size is the smallest that takes the model's reach. the reach
 * is its center's distance from its origin, plus its radius, plus
 * PLAYER_NEAR */
static void futa_world_add(struct task *task, NJS_MODEL *model)
{
    struct task_work *work = task->work;
    NJS_OBJECT *object;
    Sint32 flags;
    Float reach;

    FUTA(work)->object = object = world_object_alloc();
    object->evalflags = 0;
    object->scl[0] = 1.0F;
    object->scl[1] = 1.0F;
    object->scl[2] = 1.0F;
    object->ang[0] = 0;
    object->ang[1] = work->ang.y;
    object->ang[2] = 0;
    object->pos[0] = work->pos.x;
    object->pos[1] = work->pos.y;
    object->pos[2] = work->pos.z;
    object->model = model;
    object->child = NULL;
    object->sibling = NULL;
    work->flags &= ~WORLD_TESTED;
    flags = WORLD_HUGE | WORLD_MOVES | WORLD_GRIP_LEAST | WORLD_SOLID;
    reach = njScalor(&model->center);
    reach += model->r;
    reach += PLAYER_NEAR;
    if (reach <= WORLD_SMALL_REACH) {
        flags = WORLD_SMALL | WORLD_MOVES | WORLD_GRIP_LEAST | WORLD_SOLID;
    } else if (reach <= WORLD_MEDIUM_REACH) {
        flags = WORLD_MEDIUM | WORLD_MOVES | WORLD_GRIP_LEAST | WORLD_SOLID;
    } else if (reach <= WORLD_LARGE_REACH) {
        flags = WORLD_LARGE | WORLD_MOVES | WORLD_GRIP_LEAST | WORLD_SOLID;
    }
    world_add(flags, task, object);
}

static void futa_world_remove(struct task *task)
{
    struct task_work *work = task->work;

    if (FUTA(work)->object != NULL) {
        world_remove(task, FUTA(work)->object);
        world_object_free(FUTA(work)->object);
    }
}

/* move the lid's world object to the lid, with model. the collision world
 * tests it only while a player is near its model's center. a null model
 * leaves it untested */
static void futa_world_move(struct task *task, NJS_MODEL *model)
{
    struct task_work *work = task->work;
    NJS_OBJECT *object = FUTA(work)->object;
    NJS_POINT3 center;
    Angle ang;

    if (model != NULL && object != NULL) {
        object->model = model;
        center = object->model->center;
        ang = work->ang.y;
#ifdef NONMATCHING
        zam_vec3_place_y(&work->pos, ang, &center, &center);
#else
        njPushMatrix(&_unit_matrix_);
        njTranslateV(NULL, &work->pos);
        TURN(njRotateY, ang);
        njCalcPoint(NULL, &center, &center);
        njPopMatrix(1);
#endif
        /* @hack type: object->pos, a Float[3], stored in place as an
         * NJS_POINT3; without it, as three element stores, 22 of 83 words
         * differ */
        *(NJS_POINT3 *)object->pos = work->pos;
        object->ang[1] = ang;
        if (player_in_range(&center, object->model->r + PLAYER_NEAR)) {
            work->flags |= WORLD_TESTED;
        } else {
            work->flags &= ~WORLD_TESTED;
        }
    } else {
        if (object != NULL) {
            object->model = model;
        }
        work->flags &= ~WORLD_TESTED;
    }
}

/* spin's low 16 bits, as a signed angle, times scale */
static Angle futa_spin_scale(Angle spin, Float scale)
{
    /* @hack type: the low half read through a union with the word, as the
     * image stores R4 to the frame and loads the half back with MOV.W
     * (0x0c90c106, 0x0c90c10a); as (Sint16)spin, the function runs 8 bytes
     * short and 12 of 12 words differ */
    union {
        Angle word;
        Sint16 low;
    } value, *view;

    value.word = spin;
    /* @hack spelling: the half read through a pointer to the union, which keeps
     * its address in a register; as value.low, 3 of 12 words differ */
    view = &value;
    return (Angle)view->low * scale;
}

/* 1 for pos within height of center along y and within radius across x and
 * z, else 0 */
static int futa_in_cylinder(NJS_POINT3 *pos, NJS_POINT3 *center, Float radius,
                            Float height)
{
    Float x = pos->x - center->x;
    Float y = pos->y - center->y;
    Float z = pos->z - center->z;
    Float across;

    if (_builtin_fabsf(y) > height) {
        return 0;
    }
    across = njSqrt((x * x) + (z * z));
    if (across <= radius) {
        return 1;
    }
    return 0;
}

/* whether the lid was struck hard enough to break, 1 or 0. a large carried
 * thing strikes it when the thing's second shape touches the lid. the thing
 * must move faster than 0.1 a step. Big, as player 0, strikes it from
 * within the lid's cylinder. he strikes it falling faster than 1.5 while
 * above the lid's height less 3. he strikes it rising faster than 1.5 while
 * at or below that height. a lid the set editor holds is never struck */
static int futa_struck(struct task *task)
{
    struct task_work *work = task->work;

    /* @bug memory: a lid the set editor held as it started has no
     * collision record, and once the editor lets it go, this reads the
     * record's hit shape through null, at 0x0c90c1a0 */
    if (!placement_editing(task) && work->collision->hit_shape == 1 &&
        (work->collision->flags & COLLISION_HIT) &&
        work->collision->hit->owner->work->id == CARRY_KIND_LARGE &&
        work->collision->hit->owner->motion != NULL &&
        njScalor(&work->collision->hit->owner->motion->speed) > 0.1F) {
        /* @hack spelling: the carried thing's success shares the rising
         * player's return, which keeps placement_editing's and
         * player_get_character's addresses in R2 (0x0c90c1e2, 0x0c90c1ec); as
         * return 1, R3 takes them and 4 of 101 words differ */
        goto struck;
    } else if (!placement_editing(task) &&
               /* @hack spelling: a select in place of &&, which loads the
                * record and its shapes through R3 and R2 for the cylinder's
                * arguments (0x0c90c1f6, 0x0c90c1fe); as &&, the two trade and
                * 9 of 101 words differ */
               (player_get_character(0) != CHARACTER_BIG
                    ? 0
                    : futa_in_cylinder(&work->pos, &player_work[0]->pos,
                                       work->collision->shapes->radius,
                                       work->collision->shapes->size_y))) {
        /* @hack redundant: a jump to the next line, which loads player_work's
         * address and player 0's work through R3 and R2 (0x0c90c212,
         * 0x0c90c21a); without it, the two trade and 5 of 101 words differ */
        goto crossing;
    crossing:
        if (player_work[0]->pos.y + 3.0F > work->pos.y) {
            if (player_motion[0]->speed.y < -1.5F) {
                return 1;
            }
        } else if (player_motion[0]->speed.y > 1.5F) {
        struck:
            return 1;
        }
    }
    return 0;
}

void futa_m_step(struct task *task)
{
    futa_init(task, &futa_m_object, &futa_m_broken_object, 13);
}

void futa_m2_step(struct task *task)
{
    futa_init(task, &futa_m_object, &futa_m2_broken_object, 13);
}

void futa_l_step(struct task *task)
{
    futa_init(task, &futa_l_object, &futa_l_broken_object, 17);
}

static void futa_init(struct task *task, NJS_OBJECT *whole, NJS_OBJECT *broken,
                      int count)
{
    struct task_work *work = task->work;

    if (!placement_try_leave_by(task, FUTA_RANGE)) {
        /* heap_calloc takes the count first, so the two are swapped. it
         * rounds the size of 1 up to a word. it gives sizeof(struct futa)
         * cleared words: 64 bytes, four times the record */
        FUTA(work)->futa = heap_calloc(sizeof(struct futa), 1);
        FUTA(work)->futa->count = count;
        FUTA(work)->futa->whole = whole;
        FUTA(work)->futa->broken = broken;
        if (!placement_editing(task)) {
            futa_world_add(task, whole->model);
            collision_init(task, &futa_shape, COLLISION_OBJECT_MUTUAL, 1, 1);
            work->collision->shapes->radius = whole->model->r * 0.6F;
            collision_set_radius(work->collision);
        }
        task->draw = futa_draw;
        task->step = futa_run;
        task->destructor = futa_destroy;
        work->mode = FUTA_WHOLE;
        work->timer = 0;
    }
}

static void futa_destroy(struct task *task)
{
    struct task_work *work = task->work;

    if (FUTA(work)->futa != NULL) {
        heap_free(FUTA(work)->futa->pieces);
    }
    heap_free(FUTA(work)->futa);
    futa_world_remove(task);
}

static void futa_run(struct task *task)
{
    struct task_work *work = task->work;
    struct futa_piece *piece;
    NJS_OBJECT *object;
    NJS_VECTOR velocity;
    NJS_POINT3 pos;
    NJS_VECTOR normal;
    Float spread;
    Float push;
    Float strength;
    Float radius;
    int count;
    int fallen;
    int i;
    Angle ang;

    if (placement_try_leave_by(task, FUTA_RANGE)) {
        return;
    }
    futa_draw(task);
    switch (work->mode) {
    /* @hack spelling: FUTA_BREAKING's case ahead of FUTA_WHOLE's, which writes
     * its body first (0x0c90c3d6, then 0x0c90c560); in order, 526 of 556
     * words differ */
    case FUTA_BREAKING:
        piece = FUTA(work)->futa->pieces;
        if (piece != NULL) {
            fallen = 0;
            count = FUTA(work)->futa->count;
            while (count--) {
                /* a piece spreads only as it sinks below the lid, fully from
                 * 20 below */
                if (piece->pos.y < -20.0F) {
                    spread = 1.0F;
                } else if (piece->pos.y > 0.0F) {
                    spread = 0.0F;
                } else {
                    spread = -(piece->pos.y * 0.05F);
                }
                /* @hack redundant: never-run stores of 0, which give the 0 to
                 * FR15 (0x0c90c410) and leave -20 to a load for each piece
                 * (0x0c90c3f6); without them, 60 of 556 words differ */
                if (0) {
                    piece->pos.x = 0.0F;
                    piece->pos.y = 0.0F;
                    piece->pos.z = 0.0F;
                    piece->speed.y = 0.0F;
                }
                piece->pos.x += spread * piece->speed.x;
                piece->pos.y += piece->speed.y;
                piece->pos.z += spread * piece->speed.z;
                piece->speed.y -= 0.08F;
                piece->speed.x *= 0.91F;
                piece->speed.y *= 0.91F;
                piece->speed.z *= 0.91F;
                piece->ang.x += piece->spin.x;
                piece->ang.y += piece->spin.y;
                piece->ang.z += piece->spin.z;
                piece->spin.x = futa_spin_scale(piece->spin.x, 0.91F);
                piece->spin.y = futa_spin_scale(piece->spin.y, 0.91F);
                piece->spin.z = futa_spin_scale(piece->spin.z, 0.91F);
                if (piece->pos.y < -200.0F) {
                    ++fallen;
                }
                ++piece;
            }
            if (fallen >= FUTA(work)->futa->count) {
                heap_free(FUTA(work)->futa->pieces);
                FUTA(work)->futa->pieces = NULL;
                work->mode = FUTA_BROKEN;
            }
        }
        break;
    case FUTA_WHOLE:
        if (futa_struck(task)) {
            object = FUTA(work)->futa->broken;
            if (collision_get_hit_normal(work, &normal)) {
                if (FUTA(work)->futa->pieces == NULL) {
                    /* heap_calloc takes the count first, so the two are
                     * swapped. it gives sizeof(struct futa_piece) records of
                     * count bytes, each rounded up to a word. they hold
                     * count pieces and more */
                    FUTA(work)->futa->pieces = heap_calloc(
                        sizeof(struct futa_piece), FUTA(work)->futa->count);
                }
                piece = FUTA(work)->futa->pieces;
                work->mode = FUTA_BREAKING;
                strength = 0.3F;
                radius = object->model->r;
                object = object->child;
                njPushMatrix(&_unit_matrix_);
                njTranslateV(NULL, &work->pos);
                TURN_VIA(njRotateY, work->ang.y, ang);
                for (i = 0; i < FUTA(work)->futa->count && object != NULL;
                     ++i, object = object->sibling, ++piece) {
                    velocity.x =
                        -normal.x + object->model->center.x + object->pos[0];
                    velocity.y = 0.0F;
                    velocity.z =
                        -normal.z + object->model->center.z + object->pos[2];
                    spread = njScalor(&velocity) / radius;
                    push = spread * 0.1F;
                    /* @hack redundant: a never-run test of push, which with the
                     * one below keeps push in FR12 (0x0c90c64a) and the frame
                     * at 48 bytes (0x0c90c39e); without it, push goes to the
                     * frame and 262 of 556 words differ */
                    if (0) {
                        if (push) {
                        }
                    }
                    piece->speed.x = velocity.x * push;
                    piece->speed.y =
                        strength * (-0.1F + (rand() * (4.0F * RAND_SCALE)));
                    piece->speed.z = velocity.z * push;
                    piece->spin.x = RANDOM(-1.0F, 1.0F) * ANGLE_PER_DEGREE;
                    piece->spin.y = RANDOM(-1.0F, 1.0F) * ANGLE_PER_DEGREE;
                    piece->spin.z = RANDOM(-1.0F, 1.0F) * ANGLE_PER_DEGREE;
                    piece->pos.x = 0.0F;
                    piece->pos.y = 0.0F;
                    piece->pos.z = 0.0F;
                    piece->ang.x = 0;
                    piece->ang.y = 0;
                    piece->ang.z = 0;
                    pos.x = object->model->center.x + object->pos[0];
                    pos.y = object->model->center.y + object->pos[1];
                    pos.z = object->model->center.z + object->pos[2];
                    velocity.x *=
                        push * (0.9F + (rand() * (0.2F * RAND_SCALE)));
                    velocity.y = (0.9F + (rand() * (0.2F * RAND_SCALE))) * 0.1F;
                    velocity.z *=
                        push * (0.9F + (rand() * (0.2F * RAND_SCALE)));
                    /* @hack redundant: a never-run test of push, which keeps it
                     * in FR12 through the last product (0x0c90c750); without
                     * it, push goes to the frame and 262 of 556 words differ */
                    if (1) {
                    } else if (push) {
                    } else {
                    }
                    njCalcVector(NULL, &velocity, &velocity);
                    njCalcPoint(NULL, &pos, &pos);
                    splash_create(&pos, &velocity, 1.0F);
                }
                /* @hack redundant: never-run stores of the noise's and the
                 * spins' scales, which keep 2 / 32768 in FR13 and 0.2 / 32768
                 * in FR14 (0x0c90c5e6, 0x0c90c5ee); without them, 15 of 556
                 * words differ */
                if (0) {
                    velocity.x = 0.2F * RAND_SCALE;
                    velocity.y = 0.2F * RAND_SCALE;
                    velocity.x = 2.0F * RAND_SCALE;
                    velocity.y = 2.0F * RAND_SCALE;
                }
                njPopMatrix(1);
                pos.x = work->pos.x;
                pos.y = work->pos.y;
                pos.z = work->pos.z;
                velocity.x = 0.0F;
                velocity.y = (0.6F + (rand() * (0.2F * RAND_SCALE))) * 0.1F;
                velocity.z = 0.0F;
                sound_play(SE_FUTA_BREAK, 0, 0, 0);
                splash_create(&pos, &velocity, 1.2F);
            }
        }
        break;
    case FUTA_BROKEN:
        break;
    /* @hack redundant: a default that only leaves, which puts
     * placement_editing's address in R3 (0x0c90c858); without it, R2 takes it
     * and 4 of 556 words differ */
    default:
        break;
    }
    if (!placement_editing(task)) {
        if (work->mode != FUTA_WHOLE && !futa_struck(task)) {
            ++work->timer;
        }
        /* @bug memory: a lid the set editor held as it started has no
         * collision record, and once the editor lets it go, this reads the
         * record's shapes through null, at 0x0c90c87a, and writes through
         * what it finds there, at 0x0c90c880 */
        work->collision->shapes->flags &= ~SHAPE_OFF;
        if (work->mode == FUTA_WHOLE) {
            futa_world_move(task, FUTA(work)->futa->whole->model);
        } else {
            futa_world_move(task, FUTA(work)->futa->broken->model);
            /* timer stays 0 while the lid is whole. on the step the lid
             * breaks, timer is still below 10, so the shape stays on. from
             * the next step, timer is 10 or more, and the shape is off */
            if (TASK_TIMER(work) >= 10) {
                work->collision->shapes->flags |= SHAPE_OFF;
            }
            work->timer = 10;
        }
        collision_register(work);
    }
}

static void futa_draw(struct task *task)
{
    struct task_work *work = task->work;
    struct futa_piece *piece;
    NJS_OBJECT *object;
    int i;
    Angle ang;

    if (placement_try_leave_by(task, FUTA_RANGE)) {
        return;
    }
#ifdef NONMATCHING
    /* a broken lid's pieces move after the step draws them, from a record
     * the second picture's pass gives no earlier value of. so step 1 draws
     * the lid for that picture too, where port.h's FRAME_DRAWS says */
    if (!FRAME_DRAWS() ||
        !draw_in_view_any_step(work->pos.x, work->pos.y, work->pos.z,
                               FUTA(work)->futa->whole->model->r +
                                   VIEW_MARGIN)) {
        return;
    }
    present_untimed(TRUE);
#else
    if (!draw_in_view(work->pos.x, work->pos.y, work->pos.z,
                      FUTA(work)->futa->whole->model->r + VIEW_MARGIN)) {
        return;
    }
#endif
    texture_set_stage();
    switch (work->mode) {
    case FUTA_WHOLE:
        njPushMatrix(NULL);
        njTranslateV(NULL, &work->pos);
        TURN_VIA(njRotateY, work->ang.y, ang);
        draw_model(FUTA(work)->futa->whole->model);
        njPopMatrix(1);
        break;
    case FUTA_BREAKING:
        object = FUTA(work)->futa->broken;
        piece = FUTA(work)->futa->pieces;
        njPushMatrix(NULL);
        njTranslateV(NULL, &work->pos);
        TURN_VIA(njRotateY, work->ang.y, ang);
        draw_model(object->model);
        object = object->child;
        for (i = 0; i < FUTA(work)->futa->count && object != NULL;
             ++i, ++piece, object = object->sibling) {
            njPushMatrix(NULL);
            njTranslateV(NULL, &piece->pos);
            TURN_VIA(njRotateZ, piece->ang.z, ang);
            TURN_VIA(njRotateX, piece->ang.x, ang);
            TURN_VIA(njRotateY, piece->ang.y, ang);
            draw_model(object->model);
            njPopMatrix(1);
        }
        njPopMatrix(1);
        break;
    case FUTA_BROKEN:
        object = FUTA(work)->futa->broken;
        njPushMatrix(NULL);
        njTranslateV(NULL, &work->pos);
        TURN_VIA(njRotateY, work->ang.y, ang);
        draw_model(object->model);
        njPopMatrix(1);
        break;
    }
    /* @hack redundant: a never-run pop, which keeps njPushMatrix's address
     * in R9 and draw_model's in R10 (0x0c90c95c, 0x0c90c956); without it, the
     * two trade and 7 of 178 words differ */
    if (0) {
        njPopMatrix(1);
    }
#ifdef NONMATCHING
    present_untimed(FALSE);
#endif
}
