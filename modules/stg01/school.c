/* O SAKANA8K: a school of fish that swim about a tank and flee player 0 */
#include <mathf.h>
#include <ninja.h>
#include <sg_xpt.h>
#include <stdlib.h>

#include "camera/camera.h"
#include "collision/collision.h"
#include "debug/editor.h"
#include "draw/draw.h"
#include "draw/model.h"
#include "draw/tree.h"
#ifdef NONMATCHING
#include "hud/hud.h"
#endif
#include "object/placement.h"
#include "player/player.h"
#include "stg01/school.h"
#include "system/cache.h"
#include "system/frame.h"
#include "system/task.h"
#include "system/texture.h"
#include "system/util.h"

/* the models of fish of kinds 1, 2 and 3 */
extern NJS_OBJECT beach_school_fish_1_object;
extern NJS_OBJECT beach_school_fish_2_object;
extern NJS_OBJECT beach_school_fish_3_object;

/* a fish's flags. FISH_KIND masks its kind, 1 to 3. run sets FISH_FAR when
 * a moving fish decides its course outside CAMERA_NEAR of the camera. run
 * clears it once the fish is inside */
#define FISH_KIND 3
#define FISH_FAR 4

/* a fish. pos is its offset from the tank's center. pos and speed are in
 * the tank's axes, which ang.y turns */
struct school_fish {
    NJS_POINT3 pos;
    NJS_VECTOR speed;
    /* the yaw, in the tank's axes, that faces the fish toward the camera.
     * run eases it HEADING_SHARE of the way toward the yaw that
     * beach_school_heading returns */
    Angle heading;
    Sint16 yaw;
    Sint16 target_yaw;
    Sint16 pitch;
    Sint16 target_pitch;
    Sint16 flags;
    Sint16 timer; /* the steps it moves before it can decide its course */
};

struct school_vars {
    Uint16 count;
    Uint16 active; /* how many, from the first, move and draw */
    Float extent; /* the largest of scl.x, scl.y and scl.z */
    struct school_fish *fish;
};

#define VARS(work) ((struct school_vars *)&(work)->vars)
#ifdef NONMATCHING

/* the found store, the port's own: each fish's place and angles as a
 * school's run found them on a frame's first step, ahead of its move. that
 * frame's first picture drew the fish so, and the second picture's pass
 * draws each one halfway between them and where the frame left it. the
 * store lies outside the fish's records, which the heap holds as shipped,
 * and in the overlay's last data, which its file holds as zeros, so it
 * moves none of the overlay's other data. FOUND_FISH holds every fish
 * Big's act places, 450 in 15 schools, and FOUND_SCHOOLS a slot for each
 * school. a school that finds no room draws as the frame left it */
#define FOUND_FISH 450
#define FOUND_SCHOOLS 15
struct found_fish {
    NJS_POINT3 pos;
    Sint16 heading; /* heading's low 16 bits, all the draw reads of it */
    Sint16 yaw;
    Sint16 pitch;
};
/* a school's slot: its fish, from first, in the order run moves them */
struct found_school {
    const struct task *task;
    Uint16 first;
    Uint16 count;
};
static struct found_fish
    found_fish[FOUND_FISH] LINKED_LAST_DATA(beach_school_found_fish);
static struct found_school
    found_schools[FOUND_SCHOOLS] LINKED_LAST_DATA(beach_school_found_schools);
/* the frame the store holds, as play_time_get gave it, and the fish and
 * slots it holds */
static struct {
    int frame;
    Uint16 fish;
    Uint16 schools;
} found_held LINKED_LAST_DATA(beach_school_found_held);
#endif

/* every fish is active while the camera is within extent + ALL_WITHIN of
 * the tank's center. farther off, the share active falls linearly, to none
 * at extent + NONE_FROM */
#define ALL_WITHIN 105.0F
#define NONE_FROM 400.0F

/* the task destroys itself once the camera and player 0 both lie beyond about
 * extent + 400. the range is squared, as placement_try_leave_by takes it */
#define LEAVE_RANGE_SQUARED(work) (SQUARE(VARS(work)->extent + 400.0F) + 10.0F)

/* squared distances. a fish flees player 0 within FLEE_RANGE of him, and is
 * far only outside CAMERA_NEAR of the camera */
#define FLEE_RANGE (30.0F * 30.0F)
#define CAMERA_NEAR (100.0F * 100.0F)

/* a fish is still at STILL_SPEED a step or slower */
#define STILL_SPEED 0.01F

/* the share of the way to its target pitch and yaw a fish turns in a step */
#define TURN_SHARE 0.12F
/* a fish's heading turns this share of the way to the yaw that
 * beach_school_heading returns. it turns when the fish's schedule is a
 * multiple of 4 */
#define HEADING_SHARE 0.8F

/* each step, a fish's speed keeps DRAG of itself. its y speed first gains
 * LIFT, and then keeps only DRAG_Y */
#define DRAG 0.98F
#define LIFT 0.00001F
#define DRAG_Y 0.85F

/* a fish's timer starts below DECIDE_WAIT. a fish that flees player 0 moves
 * off at FLEE_SPEED, its timer set below FLEE_WAIT. a still fish's speed gains
 * up to PUSH / 2 either way on each axis. its timer is then set below
 * DECIDE_WAIT */
#define DECIDE_WAIT 200.0F
#define FLEE_SPEED 0.7F
#define FLEE_WAIT 100.0F
#define PUSH 1.4F

static void beach_school_destroy(struct task *task);
static void beach_school_run(struct task *task);
static void beach_school_draw(struct task *task);
#ifdef NONMATCHING

/* room in the found store for count fish of task's, which run calls on a
 * frame's first step ahead of its move, at either rate. the store starts
 * over at a frame's first call. where no room is left it returns NULL, and
 * voids any slot task holds still, so that the pass draws task's fish as
 * the frame left them */
static struct found_fish *beach_school_claim(const struct task *task, int count)
{
    struct found_school *school;
    int frame = play_time_get();
    int i;

    if (found_held.frame != frame) {
        found_held.frame = frame;
        found_held.fish = 0;
        found_held.schools = 0;
    }
    if (found_held.schools < FOUND_SCHOOLS &&
        count <= FOUND_FISH - found_held.fish) {
        school = &found_schools[found_held.schools++];
        school->task = task;
        school->first = found_held.fish;
        school->count = count;
        found_held.fish += count;
        return &found_fish[school->first];
    }
    for (i = 0; i < found_held.schools; i++) {
        if (found_schools[i].task == task) {
            found_schools[i].task = NULL;
        }
    }
    return NULL;
}

/* task's slot in the found store this frame, or NULL. the pass calls
 * task's draw only where its run drew on the frame's first step, and that
 * run claimed the slot, so a slot found is the frame's own */
static const struct found_school *beach_school_found(const struct task *task)
{
    int i;

    if (found_held.frame != play_time_get()) {
        return NULL;
    }
    for (i = found_held.schools; i-- > 0;) {
        if (found_schools[i].task == task) {
            return &found_schools[i];
        }
    }
    return NULL;
}
#endif

/* draw the tank for the set editor: the marker cube, tinted green and
 * scaled to the tank. half is the tank's half-size along each axis */
static void beach_school_draw_tank(NJS_POINT3 *half)
{
    Float x = half->x * 0.1F;
    Float y = half->y * 0.1F;
    Float z = half->z * 0.1F;

    njPushMatrix(NULL);
    njScale(NULL, x * 2.0F, y * 2.0F, z * 2.0F);
    draw_set_material(0.03F, 0.0F, 1.0F, 0.0F);
    draw_tree(marker_cube_object);
    njPopMatrix(1);
    draw_set_material(0.0F, 0.0F, 0.0F, 0.0F);
}

/* the yaw, in the tank's axes, that faces a fish at point toward the
 * camera. point is in the tank's axes too */
static int beach_school_heading(NJS_POINT3 *point, struct task_work *work)
{
    NJS_POINT3 world;

#ifdef NONMATCHING
    zam_vec3_place_y(&work->pos, work->ang.y, point, &world);
#else
    njPushMatrix(&_unit_matrix_);
    njTranslateV(NULL, &work->pos);
    TURN(njRotateY, work->ang.y);
    njCalcPoint(NULL, point, &world);
    njPopMatrix(1);
#endif
    return (int)(atan2f(camera_work->pos.x - world.x,
                        camera_work->pos.z - world.z) *
                 ANGLE_PER_RADIAN) -
           work->ang.y;
}

/* place each fish at random in the tank, still and unturned. each takes a
 * random kind and timer */
static void beach_school_scatter(struct task *task)
{
    struct task_work *work = task->work;
    int count = VARS(work)->count;
    struct school_fish *fish = VARS(work)->fish;
    Float x = work->scl.x;
    Float y = work->scl.y;
    Float z = work->scl.z;
    int i;
    int kind;

    for (i = 0; i < count; i++, fish++) {
        /* @hack spelling: the position stored a Float at a time through a
         * cursor, as the image steps its stores (0x0c9077f2 to 0x0c907826);
         * through the members, 135 of 142 words differ */
        Float *at = VECTOR_FLOATS(&fish->pos);
        Float *speed;

        *at++ = x * ((rand() * RAND_SCALE) - 0.5F) * 2.0F;
        *at++ = y * ((rand() * RAND_SCALE) - 0.5F) * 2.0F;
        *at = z * ((rand() * RAND_SCALE) - 0.5F) * 2.0F;
        /* @hack spelling: the speed stored through a cursor too (0x0c907828 to
         * 0x0c907832); through the members, 70 of 142 words differ */
        /* @hack spelling: the speed's cursor set after the position's stores,
         * which builds it in R4 (0x0c907814, 0x0c907818); set at its
         * declaration, 124 of 142 words differ and the functions after it
         * move */
        speed = VECTOR_FLOATS(&fish->speed);
        *speed++ = 0.0F;
        *speed++ = 0.0F;
        *speed = 0.0F;
        /* a roll of kind 3 is rolled again. so a fish is kind 3 about one time
         * in nine. kinds 1 and 2 come about four times in nine each */
        kind = (rand() % 3) + 1;
        if (kind == 3) {
            kind = (rand() % 3) + 1;
        }
        fish->flags = kind;
        fish->timer = (int)(rand() * (DECIDE_WAIT * RAND_SCALE));
        fish->pitch = 0;
        fish->target_pitch = 0;
        fish->yaw = 0;
        fish->target_yaw = 0;
#ifdef NONMATCHING
        /* repairs the unset heading the tag in beach_school_draw names: each
         * fish starts unturned, its heading 0 */
        fish->heading = 0;
#endif
    }
}

void beach_school_step(struct task *task)
{
    struct task_work *work = task->work;
    int count = (Uint8)work->ang.z;
    Float *size;
    Float extent;

    if (placement_editing(task)) {
        count = 1;
    }
    /* @hack spelling: scl read through a cursor, for the image's post-increment
     * loads (0x0c907920, 0x0c907922); through the members, 50 of 74 words
     * differ and the functions after it move */
    size = VECTOR_FLOATS(&work->scl);
    extent = *size++;
    if (*size++ > extent) {
        extent = size[-1];
    }
    if (*size > extent) {
        extent = *size;
    }
    VARS(work)->extent = extent;
    if (placement_try_leave_by(task, LEAVE_RANGE_SQUARED(work))) {
        return;
    }
    task->draw = beach_school_draw;
    task->step = beach_school_run;
    task->destructor = beach_school_destroy;
    VARS(work)->count = count;
    VARS(work)->active = 0;
    VARS(work)->fish = heap_alloc(count * sizeof(struct school_fish));
    beach_school_scatter(task);
    TASK_TIMER(work) = 0;
}

static void beach_school_destroy(struct task *task)
{
    struct task_work *work = task->work;

    heap_free(VARS(work)->fish);
}

/* run moves the fish on every step the tank is in view, after it calls the
 * draw. TASK_TIMER(work) counts those steps. a fish's schedule is that count
 * plus the number of active fish after it. a fish whose schedule is a
 * multiple of 4 turns its heading. it also aims its target pitch and yaw
 * along its speed. one whose speed along z is 0 keeps its old targets. a fish
 * whose schedule is a multiple of 8 decides its course once its timer has
 * run out */
#if REGION <= REGION_JAPAN
static void beach_school_run(struct task *task)
{
    struct task_work *work = task->work;
    /* @hack redundant: 12 bytes of frame at sp+68 that no instruction reads or
     * writes, of a type unknown, declared as a Uint8[12]. they fill out the
     * frame's 128 bytes, with 48 of saved registers (0x0c9079a4 to 0x0c9079ba)
     * and 68 of the values the code keeps at sp+0 to sp+67; without them, 3 of
     * 664 words differ */
    Uint8 unused[12];
    Float distance;
    Float density;
    Float extent;
    int count;
    struct school_fish *fish;
    Float player_x;
    Float player_y;
    Float player_z;
    Float camera_x;
    Float camera_y;
    Float camera_z;
    Float limit_x;
    Float limit_y;
    Float limit_z;
    Float x;
    Float y;
    Float z;
    Float vx;
    Float vy;
    Float vz;
    Float squared;
    Float factor;
    Float abs_z;
    Float delta_x;
    Float delta_y;
    Float delta_z;
    int schedule;
    Sint16 timer;
    Sint16 pitch_delta;
    Sint16 yaw_delta;
    Sint16 heading_delta;
    struct school_vars *vars;
    int pitch_step;
    int yaw_step;
    Float origin_x;
    Float origin_y;
#ifdef NONMATCHING
    struct found_fish *found;
#endif

    if (placement_try_leave_by(task, LEAVE_RANGE_SQUARED(work))) {
        return;
    }
    if (placement_editing(task)) {
        njPrintC(EDITOR_LABEL_RIGHT(EDITOR_ROW_ANG_Z), "cnt:");
        njPrintD(NJM_LOCATION(24, EDITOR_ROW_ANG_Z), (Uint8)work->ang.z, 4);
        njPrintC(EDITOR_LABEL_RIGHT(EDITOR_ROW_SCL_X), "Suisou Scale.x");
        njPrintC(EDITOR_LABEL_RIGHT(EDITOR_ROW_SCL_Y), "Suisou Scale.y");
        njPrintC(EDITOR_LABEL_RIGHT(EDITOR_ROW_SCL_Z), "Suisou Scale.z");
        njPushMatrix(NULL);
        njTranslateV(NULL, &work->pos);
        TURN(njRotateY, work->ang.y);
        beach_school_draw_tank(&work->scl);
        njPopMatrix(1);
        return;
    }
    if (!draw_in_view(work->pos.x, work->pos.y, work->pos.z,
                      njScalor(&work->scl) + 16.0F)) {
        return;
    }
    distance = njDistanceP2P(&camera_work->pos, &work->pos);
    if (distance > VARS(work)->extent + ALL_WITHIN) {
        extent = VARS(work)->extent;
        density =
            (extent - distance + NONE_FROM) * (1.0F / (NONE_FROM - ALL_WITHIN));
        if (density < 0.0F) {
            density = 0.0F;
        }
        vars = VARS(work);
        /* @hack redundant: a never-run test of vars, which gives
         * work->pos.x FR5 and pos.y FR4 (0x0c907b82, 0x0c907b90) and puts
         * camera_x at sp+24, camera_y at sp+20 and camera_z at sp+32
         * (0x0c907bae to 0x0c907bc8); without it, 17 of 664 words
         * differ */
        if (0) {
            if (vars) {
            }
        }
        /* @hack spelling: the product held in distance, which gives it
         * distance's FR4 and moves density to FR2 (0x0c907b48 to
         * 0x0c907b54); as (int)(vars->count * density), 250 of 664 words
         * differ */
        distance = vars->count * density;
        vars->active = (int)distance;
    } else {
        vars = VARS(work);
        vars->active = vars->count;
    }
    beach_school_draw(task);
    if (VARS(work)->active > 0) {
        count = VARS(work)->active;
        /* @bug logic: player 0's and the camera's offsets from the
         * tank's center are in the world's axes (0x0c907b88 to 0x0c907bc6).
         * the tests below compare them with a fish's pos, in the tank's axes,
         * unturned. the two agree only while ang.y is 0 */
        /* @hack spelling: pos.x and pos.y through locals, which gives pos.x,
         * pos.y and pos.z FR5, FR4 and FR6 (0x0c907b82, 0x0c907b90,
         * 0x0c907b9c); read in place, 9 of 664 words differ */
        origin_x = work->pos.x;
        player_x = player_work[0]->pos.x - origin_x;
        origin_y = work->pos.y;
        player_y = player_work[0]->pos.y - origin_y;
        player_z = player_work[0]->pos.z - work->pos.z;
        camera_x = camera_work->pos.x - origin_x;
        camera_y = camera_work->pos.y - origin_y;
        camera_z = camera_work->pos.z - work->pos.z;
        limit_x = work->scl.x;
        limit_y = work->scl.y;
        limit_z = work->scl.z;
        fish = VARS(work)->fish;
#ifdef NONMATCHING
        found = beach_school_claim(task, count);
#endif
        while (count--) {
            Float *position;
            Float *velocity;

#ifdef NONMATCHING
            if (found != NULL) {
                found->pos = fish->pos;
                found->heading = fish->heading;
                found->yaw = fish->yaw;
                found->pitch = fish->pitch;
                found++;
            }
#endif
            schedule = count + TASK_TIMER(work);
            /* @hack spelling: the timer loaded, then decremented, which keeps
             * pos.x in FR5 and the position cursor in R4 (0x0c907b82,
             * 0x0c907c02); in one statement, 96 of 664 words differ */
            timer = fish->timer;
            timer = timer - 1;
            if (timer <= 0) {
                timer = 0;
            }
            /* @hack spelling: the position and the speed read and written
             * through cursors, here and below, as the image walks the floats
             * (0x0c907c0a to 0x0c907c6c, 0x0c907c7c, 0x0c907d3c,
             * 0x0c907f14); through the members, 47 to 151 of 664 words
             * differ at each */
            position = VECTOR_FLOATS(&fish->pos);
            velocity = VECTOR_FLOATS(&fish->speed);
            x = *position++;
            vx = *velocity++;
            x += vx;
            y = *position++;
            vy = *velocity++;
            y += vy;
            vz = *velocity;
            z = *position;
            z += vz;
            /* @hack redundant: never-run stores of 0.9F, a constant this
             * code never loads, which keep player_y at sp+48, limit_x at
             * sp+44 and limit_z at sp+40 (0x0c907b96, 0x0c907bd0,
             * 0x0c907be0); with 0.5F, 1.0F or 2.0F, 17 of 664 words
             * differ, and without them, 6 */
            if (0) {
                x = 0.9F;
                y = 0.9F;
            }
            /* at a wall of the tank, a fish steps back and reverses along
             * that axis */
            if (_builtin_fabsf(x) >= limit_x) {
                x -= vx;
                vx = -vx;
            }
            if (_builtin_fabsf(y) >= limit_y) {
                y -= vy;
                vy = -vy;
            }
            /* @hack spelling: z = z - vz beside x -= vx and y -= vy, which
             * keeps x, y and z in FR9, FR8 and FR7 (0x0c907c0e to
             * 0x0c907c18); as z -= vz, 20 of 664 words differ */
            if (_builtin_fabsf(z) >= limit_z) {
                z = z - vz;
                vz = -vz;
            }
            vy = (vy + LIFT) * DRAG_Y;
            vz *= DRAG;
            vx *= DRAG;
            *velocity = vz;
            *--velocity = vy;
            *--velocity = vx;
            *position = z;
            *--position = y;
            *--position = x;
            /* a far fish stops being far once it is inside CAMERA_NEAR of
             * the camera. until then, it skips the rest of its step when its
             * schedule is a multiple of 8. on its other steps, the tests
             * below read its schedule shifted right by 3 */
            if (fish->flags & FISH_FAR) {
                Float dx;
                Float dy;
                Float dz;

                position = VECTOR_FLOATS(&fish->pos);
                dx = camera_x - *position++;
                dy = camera_y - *position++;
                dz = camera_z - *position;
                if ((dx * dx) + (dy * dy) + (dz * dz) < CAMERA_NEAR) {
                    fish->flags &= ~FISH_FAR;
                } else {
                    if (!(schedule & 7)) {
                        fish->timer = timer;
                        fish++;
                        continue;
                    }
                    schedule >>= 3;
                }
            }
            if (!(schedule & 7)) {
                position = VECTOR_FLOATS(&fish->pos);
                x = *position++;
                y = *position++;
                z = *position;
                velocity = VECTOR_FLOATS(&fish->speed);
                vx = *velocity++;
                vy = *velocity++;
                vz = *velocity;
                if (!timer) {
                    delta_x = x - player_x;
                    delta_y = y - player_y;
                    delta_z = z - player_z;
                    squared = (delta_x * delta_x) + (delta_y * delta_y) +
                              (delta_z * delta_z);
                    if (squared < FLEE_RANGE) {
                        timer = (int)(rand() * (FLEE_WAIT * RAND_SCALE));
                        factor = FLEE_SPEED / njSqrt(squared);
                        delta_x *= factor;
                        delta_y *= factor;
                        delta_z *= factor;
                        vx = delta_x;
                        vy = delta_y;
                        vz = delta_z;
                    } else {
                        Float norm = (vx * vx) + (vy * vy) + (vz * vz);

                        /* a still fish pushes off in a random direction. a
                         * moving one keeps its course, and becomes far
                         * outside CAMERA_NEAR of the camera */
                        if (norm <= STILL_SPEED * STILL_SPEED) {
                            timer = (int)(rand() * (DECIDE_WAIT * RAND_SCALE));
                            vx += ((rand() * RAND_SCALE) - 0.5F) * PUSH;
                            vy += ((rand() * RAND_SCALE) - 0.5F) * PUSH;
                            vz += ((rand() * RAND_SCALE) - 0.5F) * PUSH;
                        } else {
                            /* @hack spelling: x = x - camera_x beside
                             * y -= camera_y, which keeps the position cursor
                             * in R4 and the speed cursor in R5 (0x0c907c02,
                             * 0x0c907c06); as x -= camera_x, 93 of 664 words
                             * differ */
                            x = x - camera_x;
                            y -= camera_y;
                            z -= camera_z;
                            norm = (x * x) + (y * y) + (z * z);
                            if (norm > CAMERA_NEAR) {
                                fish->flags |= FISH_FAR;
                            }
                            /* @hack redundant: a never-run test of vx,
                             * which keeps the reloaded vx in FR13 and vz
                             * in FR12 (0x0c907d4a, 0x0c907d52), and
                             * delta_x at sp+8 and delta_y at sp+4
                             * (0x0c907d64, 0x0c907d70); without it, 87 of
                             * 664 words differ */
                            if (0) {
                                if (vx) {
                                }
                            }
                        }
                    }
                    /* one decision in fifteen also nudges its speed */
                    if (rand() * RAND_SCALE < 1.0F / 15.0F) {
                        vx += ((rand() * RAND_SCALE) - 0.5F) * 0.04F;
                        vy += ((rand() * RAND_SCALE) - 0.5F) * 0.02F;
                        vz += ((rand() * RAND_SCALE) - 0.5F) * 0.04F;
                    }
                }
                /* @hack spelling: each store, then the cursor's step, which
                 * keeps x, y and z in FR9, FR8 and FR7 (0x0c907c0e to
                 * 0x0c907c18); as *velocity++ stores, 59 of 664 words
                 * differ */
                velocity = VECTOR_FLOATS(&fish->speed);
                *velocity = vx;
                velocity++;
                *velocity = vy;
                velocity++;
                *velocity = vz;
            }
            velocity = VECTOR_FLOATS(&fish->speed);
            vx = *velocity++;
            vy = *velocity++;
            vz = *velocity;
            abs_z = _builtin_fabsf(vz);
            if (abs_z > 0.0F && !(schedule & 3)) {
                fish->target_pitch =
                    -(int)(atan2f(vy, abs_z) * ANGLE_PER_RADIAN);
                fish->target_yaw = (int)(atan2f(vx, vz) * ANGLE_PER_RADIAN);
            }
            /* @hack spelling: each turn's step worked out in factor, a
             * statement at a time, both differences first (0x0c907f5c,
             * 0x0c907f64); as one expression each, 22 of 664 words differ, and
             * for the heading, 6 */
            pitch_delta = fish->target_pitch - fish->pitch;
            yaw_delta = fish->target_yaw - fish->yaw;
            factor = pitch_delta;
            factor *= TURN_SHARE;
            pitch_step = (int)factor;
            factor = yaw_delta;
            factor *= TURN_SHARE;
            yaw_step = (int)factor;
            fish->pitch += pitch_step;
            fish->yaw += yaw_step;
            if (!(schedule & 3)) {
                heading_delta =
                    beach_school_heading(&fish->pos, work) - fish->heading;
                factor = heading_delta;
                factor *= HEADING_SHARE;
                fish->heading += (int)factor;
            }
            fish->timer = timer;
            fish++;
        }
        /* @hack redundant: a never-run test of limit_y, which keeps it at
         * sp+36 and limit_z at sp+40 (0x0c907bd8, 0x0c907be0), and the
         * position cursor in R4 and the speed cursor in R5 (0x0c907c02,
         * 0x0c907c06); without it, 82 of 664 words differ */
        if (0) {
            if (limit_y) {
            }
        }
    }
    /* @hack redundant: a never-run read of extent, which keeps its store
     * at sp+60 (0x0c907b2c), a slot nothing loads; without it, 213 of 664
     * words differ */
    if (0) {
        njPrintD(0, (int)extent, 0);
    }
    TASK_TIMER(work)++;
}
#else
static void beach_school_run(struct task *task)
{
    struct task_work *work = task->work;
    /* @hack redundant: 12 bytes of frame at sp+68 that no instruction reads or
     * writes, of a type unknown, declared as a Uint8[12]. they fill out the
     * frame's 128 bytes, with 48 of saved registers (0x0c9079a4 to 0x0c9079ba)
     * and 68 of the values the code keeps at sp+0 to sp+67; without them, 3 of
     * 664 words differ */
    Uint8 unused[12];
    Float distance;
    Float density;
    int count;
    struct school_fish *fish;
    Float player_x;
    Float player_y;
    Float player_z;
    Float camera_x;
    Float camera_y;
    Float camera_z;
    Float limit_x;
    Float limit_y;
    Float limit_z;
    Float x;
    Float y;
    Float z;
    Float vx;
    Float vy;
    Float vz;
    Float squared;
    Float factor;
    Float abs_z;
    Float delta_x;
    Float delta_y;
    Float delta_z;
    int schedule;
    Sint16 timer;
    Sint16 pitch_delta;
    Sint16 yaw_delta;
    Sint16 heading_delta;
    struct school_vars *vars;
    int pitch_step;
    int yaw_step;
    Float origin_z;
#ifdef NONMATCHING
    struct found_fish *found;
#endif

    if (placement_try_leave_by(task, LEAVE_RANGE_SQUARED(work))) {
        return;
    }
    if (placement_editing(task)) {
        njPrintC(EDITOR_LABEL_RIGHT(EDITOR_ROW_ANG_Z), "cnt:");
        njPrintD(NJM_LOCATION(24, EDITOR_ROW_ANG_Z), (Uint8)work->ang.z, 4);
        njPrintC(EDITOR_LABEL_RIGHT(EDITOR_ROW_SCL_X), "Suisou Scale.x");
        njPrintC(EDITOR_LABEL_RIGHT(EDITOR_ROW_SCL_Y), "Suisou Scale.y");
        njPrintC(EDITOR_LABEL_RIGHT(EDITOR_ROW_SCL_Z), "Suisou Scale.z");
        njPushMatrix(NULL);
        njTranslateV(NULL, &work->pos);
        TURN(njRotateY, work->ang.y);
        beach_school_draw_tank(&work->scl);
        njPopMatrix(1);
        return;
    }
    if (!draw_in_view(work->pos.x, work->pos.y, work->pos.z,
                      njScalor(&work->scl) + 16.0F)) {
        return;
    }
    distance = njDistanceP2P(&camera_work->pos, &work->pos);
    if (distance > VARS(work)->extent + ALL_WITHIN) {
        density = (VARS(work)->extent - distance + NONE_FROM) /
                  ((VARS(work)->extent + NONE_FROM) -
                   (VARS(work)->extent + ALL_WITHIN));
        if (density < 0.0F) {
            density = 0.0F;
        }
        vars = VARS(work);
        /* @hack spelling: the product held in distance, which gives it
         * distance's FR4 and moves density to FR2 (0x0c907b48 to
         * 0x0c907b54); as (int)(vars->count * density), 250 of 664 words
         * differ */
        /* @hack redundant: active read and dropped, a use the allocator counts,
         * which gives two of the camera and limit frame slots US's offsets
         * (0x0c9077e6 to 0x0c9077f4); without it, 81 of 790 words differ */
        (void)vars->active;
        distance = vars->count * density;
        vars->active = (int)distance;
    } else {
        vars = VARS(work);
        vars->active = vars->count;
    }
    beach_school_draw(task);
    if (VARS(work)->active > 0) {
        count = VARS(work)->active;
        /* @bug logic: player 0's and the camera's offsets from the
         * tank's center are in the world's axes (0x0c907b88 to 0x0c907bc6).
         * the tests below compare them with a fish's pos, in the tank's axes,
         * unturned. the two agree only while ang.y is 0 */
        /* @hack spelling: pos.z through a local and pos.x and pos.y read in
         * place, which gives pos.x, pos.y and pos.z FR6, FR5 and FR4
         * (0x0c9077e6, 0x0c9077f2, 0x0c9077fe); with pos.x and pos.y through
         * locals as well, 30 of 790 words differ */
        player_x = player_work[0]->pos.x - work->pos.x;
        player_y = player_work[0]->pos.y - work->pos.y;
        origin_z = work->pos.z;
        player_z = player_work[0]->pos.z - origin_z;
        camera_x = camera_work->pos.x - work->pos.x;
        camera_y = camera_work->pos.y - work->pos.y;
        camera_z = camera_work->pos.z - origin_z;
        limit_x = work->scl.x;
        limit_y = work->scl.y;
        limit_z = work->scl.z;
        fish = VARS(work)->fish;
#ifdef NONMATCHING
        found = beach_school_claim(task, count);
#endif
        /* @hack redundant: a store never run, a use the allocator counts, which
         * keeps the loop 1580 bytes long as US's; without it, 431 of 790 words
         * differ */
        if (0) {
            VARS(work)->active = count;
        }
        /* @hack redundant: self-assignments, reads the allocator counts,
         * which create the six records of these values here, in this order,
         * and give each a frame frequency of 3: player_z, player_y,
         * player_x, limit_x, limit_z and limit_y then take sp+52 down to
         * sp+32 as US's (0x0c9077e8 to 0x0c90783e); without them, 8 of 790
         * words differ */
        /* NOLINTBEGIN(clang-diagnostic-self-assign) */
        player_z = player_z;
        player_y = player_y;
        limit_y = limit_y;
        limit_z = limit_z;
        limit_x = limit_x;
        player_x = player_x;
        /* NOLINTEND(clang-diagnostic-self-assign) */
        while (count--) {
            Float *position;
            Float *velocity;

#ifdef NONMATCHING
            if (found != NULL) {
                found->pos = fish->pos;
                found->heading = fish->heading;
                found->yaw = fish->yaw;
                found->pitch = fish->pitch;
                found++;
            }
#endif
            /* @hack spelling: the timer before the count; as count +
             * TASK_TIMER(work), 241 of 790 words differ */
            schedule = TASK_TIMER(work) + count;
            /* @hack spelling: the timer loaded, then decremented, which keeps
             * pos.x in FR5 and the position cursor in R4 (0x0c907b82,
             * 0x0c907c02); in one statement, 96 of 664 words differ */
            timer = fish->timer;
            timer = timer - 1;
            if (timer <= 0) {
                timer = 0;
            }
            /* @hack spelling: the position and the speed read and written
             * through cursors, here and below, as the image walks the floats
             * (0x0c907c0a to 0x0c907c6c, 0x0c907c7c, 0x0c907d3c,
             * 0x0c907f14); through the members, 47 to 151 of 664 words
             * differ at each */
            position = VECTOR_FLOATS(&fish->pos);
            velocity = VECTOR_FLOATS(&fish->speed);
            x = *position++;
            vx = *velocity++;
            x += vx;
            y = *position++;
            vy = *velocity++;
            y += vy;
            vz = *velocity;
            z = *position;
            z += vz;
            /* at a wall of the tank, a fish steps back and reverses along
             * that axis */
            /* @hack spelling: x = x - vx beside y -= vy, and below y =
             * y - camera_y beside z -= camera_z, which give y FR5 and z FR6
             * where a fish decides its course (0x0c90792c, 0x0c907a94 to
             * 0x0c907aa4); as x -= vx, 24 of 790 words differ, and as y -=
             * camera_y, 36 */
            if (_builtin_fabsf(x) >= limit_x) {
                x = x - vx;
                vx = -vx;
            }
            if (_builtin_fabsf(y) >= limit_y) {
                y -= vy;
                vy = -vy;
            }
            /* @hack spelling: z = z - vz beside y -= vy, which keeps x, y
             * and z in FR8, FR9 and FR7 (0x0c907870 to 0x0c907898); as z -=
             * vz, 34 of 790 words differ */
            if (_builtin_fabsf(z) >= limit_z) {
                z = z - vz;
                vz = -vz;
            }
            vy = (vy + LIFT) * DRAG_Y;
            vz *= DRAG;
            vx *= DRAG;
            *velocity = vz;
            *--velocity = vy;
            *--velocity = vx;
            *position = z;
            *--position = y;
            *--position = x;
            /* a far fish stops being far once it is inside CAMERA_NEAR of
             * the camera. until then, it skips the rest of its step when its
             * schedule is a multiple of 8. on its other steps, the tests
             * below read its schedule shifted right by 3 */
            if (fish->flags & FISH_FAR) {
                Float dx;
                Float dy;
                Float dz;

                position = VECTOR_FLOATS(&fish->pos);
                dx = camera_x - *position++;
                dy = camera_y - *position++;
                dz = camera_z - *position;
                if ((dx * dx) + (dy * dy) + (dz * dz) < CAMERA_NEAR) {
                    fish->flags &= ~FISH_FAR;
                } else if (!(schedule & 7)) {
                    fish->timer = timer;
                    fish++;
                    continue;
                } else {
                    schedule >>= 3;
                }
            }
            if (!(schedule & 7)) {
                position = VECTOR_FLOATS(&fish->pos);
                x = *position++;
                y = *position++;
                z = *position;
                velocity = VECTOR_FLOATS(&fish->speed);
                vx = *velocity++;
                vy = *velocity++;
                vz = *velocity;
                if (!timer) {
                    delta_x = x - player_x;
                    delta_y = y - player_y;
                    delta_z = z - player_z;
                    squared = (delta_x * delta_x) + (delta_y * delta_y) +
                              (delta_z * delta_z);
                    /* @hack redundant: a test never run, a read of
                     * squared the allocator counts twice in the loop,
                     * which puts squared at sp+16 below camera_y as US's
                     * (0x0c907974); without it, 5 of 790 words differ */
                    if (0U) {
                        if (squared) {
                        }
                    }
                    if (squared < FLEE_RANGE) {
                        timer = (int)(rand() * (FLEE_WAIT * RAND_SCALE));
                        /* @hack spelling: factor assigned inside delta_x's
                         * product, which keeps delta_x at sp+12 and delta_z
                         * at sp+8 (0x0c90794a to 0x0c9079ca); set in its own
                         * statement, they trade slots and 12 of 790 words
                         * differ */
                        delta_x =
                            delta_x * (factor = FLEE_SPEED / njSqrt(squared));
                        delta_y *= factor;
                        delta_z *= factor;
                        vx = delta_x;
                        vy = delta_y;
                        vz = delta_z;
                    } else {
                        Float norm = (vx * vx) + (vy * vy) + (vz * vz);

                        /* a still fish pushes off in a random direction. a
                         * moving one keeps its course, and becomes far
                         * outside CAMERA_NEAR of the camera */
                        if (norm <= STILL_SPEED * STILL_SPEED) {
                            timer = (int)(rand() * (DECIDE_WAIT * RAND_SCALE));
                            vx += ((rand() * RAND_SCALE) - 0.5F) * PUSH;
                            vy += ((rand() * RAND_SCALE) - 0.5F) * PUSH;
                            vz += ((rand() * RAND_SCALE) - 0.5F) * PUSH;
                        } else {
                            /* @hack spelling: x = x - camera_x beside
                             * z -= camera_z (see the wall tests above); as
                             * x -= camera_x, 24 of 790 words differ */
                            x = x - camera_x;
                            y = y - camera_y;
                            z -= camera_z;
                            norm = (x * x) + (y * y) + (z * z);
                            if (norm > CAMERA_NEAR) {
                                fish->flags |= FISH_FAR;
                            }
                        }
                    }
                    /* one decision in fifteen also nudges its speed */
                    if (rand() * RAND_SCALE < 1.0F / 15.0F) {
                        vx += ((rand() * RAND_SCALE) - 0.5F) * 0.04F;
                        vy += ((rand() * RAND_SCALE) - 0.5F) * 0.02F;
                        vz += ((rand() * RAND_SCALE) - 0.5F) * 0.04F;
                    }
                }
                /* @hack spelling: each store, then the cursor's step, which
                 * keeps x, y and z in FR9, FR8 and FR7 (0x0c907c0e to
                 * 0x0c907c18); as *velocity++ stores, 59 of 664 words
                 * differ */
                /* @hack redundant: stores never run, two uses each of vx and
                 * vy the allocator counts, which deal vy FR13 and spill vz
                 * (0x0c9079c4, 0x0c907a6e, 0x0c907b0e); without them, 77 of
                 * 790 words differ */
                if (0U) {
                    fish->speed.x = vx;
                    fish->speed.y = vy;
                }
                velocity = VECTOR_FLOATS(&fish->speed);
                *velocity = vx;
                velocity++;
                *velocity = vy;
                velocity++;
                *velocity = vz;
            }
            velocity = VECTOR_FLOATS(&fish->speed);
            vx = *velocity++;
            vy = *velocity++;
            vz = *velocity;
            abs_z = _builtin_fabsf(vz);
            if (abs_z > 0.0F && !(schedule & 3)) {
                fish->target_pitch =
                    -(int)(atan2f(vy, abs_z) * ANGLE_PER_RADIAN);
                fish->target_yaw = (int)(atan2f(vx, vz) * ANGLE_PER_RADIAN);
            }
            /* @hack spelling: each turn's step worked out in factor, a
             * statement at a time, both differences first (0x0c907f5c,
             * 0x0c907f64); as one expression each, 22 of 664 words differ, and
             * for the heading, 6 */
            pitch_delta = fish->target_pitch - fish->pitch;
            yaw_delta = fish->target_yaw - fish->yaw;
            factor = pitch_delta;
            factor *= TURN_SHARE;
            pitch_step = (int)factor;
            factor = yaw_delta;
            factor *= TURN_SHARE;
            yaw_step = (int)factor;
            fish->pitch += pitch_step;
            fish->yaw += yaw_step;
            if (!(schedule & 3)) {
                heading_delta =
                    beach_school_heading(&fish->pos, work) - fish->heading;
                factor = heading_delta;
                factor *= HEADING_SHARE;
                fish->heading += (int)factor;
            }
            fish->timer = timer;
            fish++;
        }
        /* @hack redundant: a test never run, a read of camera_y the
         * allocator counts, which gives camera_y sp+20 and camera_x sp+24 as
         * US's (0x0c907818, 0x0c90780c); without it, 7 of 790 words
         * differ */
        if (0U) {
            if (camera_y) {
            }
        }
    }
    TASK_TIMER(work)++;
}
#endif

/* draw the active fish on a frame's first step, while the tank is in view.
 * each fish turns from its yaw a fifth of the way toward showing the camera
 * its side. it then turns by its pitch */
static void beach_school_draw(struct task *task)
{
    struct task_work *work;
    int count;
    struct school_fish *fish;
    Angle turn;
    Sint16 delta;
    Sint16 *difference;
    Float blend;
#ifdef NONMATCHING
    const struct found_school *school;
    const struct found_fish *found = NULL;
    int halfway = 0;
#endif

    /* @hack spelling: work set inside the test with a comma, which keeps task
     * at sp+0 for the call (0x0c90803c, 0x0c908058); set before the if, 90
     * of 174 words differ */
    if (placement_try_leave_by(
            task, (work = task->work, LEAVE_RANGE_SQUARED(work)))) {
        return;
    }
    if (frame_step > 0) {
        return;
    }
    if (!draw_in_view(work->pos.x, work->pos.y, work->pos.z,
                      njScalor(&work->scl) + 20.0F)) {
        return;
    }
    texture_set_stage();
    count = VARS(work)->active;
    njPushMatrix(NULL);
    /* @hack redundant: never-run calls, which keep njTranslateV's address in
     * R11, the kind mask in R10 and the turn in R9 (0x0c9080a8, 0x0c9080d2,
     * 0x0c908158); without them, 12 of 174 words differ */
    if (0) {
        njTranslateV(NULL, &work->pos);
        njTranslateV(NULL, &work->scl);
        njPopMatrix(count);
    }
    njTranslateV(NULL, &work->pos);
    TURN(njRotateY, work->ang.y);
    fish = VARS(work)->fish;
#ifdef NONMATCHING
    /* run moves and turns the active fish after its call of this, on a
     * frame's first step alone. so in the second picture's pass the fish
     * stand as the frame left them, where the next first picture draws them
     * too. the pass draws each fish the found store holds halfway between
     * where run found it and where the frame left it, an angle by half its
     * 16-bit change, and puts the fish back after its draw */
    if (frame_redrawing && (school = beach_school_found(task)) != NULL) {
        found = &found_fish[school->first];
        halfway = school->count;
    }
#endif
    njPushMatrix(NULL);
    while (count--) {
#ifdef NONMATCHING
        NJS_POINT3 left;
        Angle left_heading;
        Sint16 left_yaw;
        Sint16 left_pitch;
        int moved = halfway-- > 0;

        if (moved) {
            left = fish->pos;
            left_heading = fish->heading;
            left_yaw = fish->yaw;
            left_pitch = fish->pitch;
            fish->pos.x = (found->pos.x + left.x) * 0.5F;
            fish->pos.y = (found->pos.y + left.y) * 0.5F;
            fish->pos.z = (found->pos.z + left.z) * 0.5F;
            fish->heading = found->heading +
                            (Sint16)((Sint16)left_heading - found->heading) / 2;
            fish->yaw = found->yaw + (Sint16)(left_yaw - found->yaw) / 2;
            fish->pitch =
                found->pitch + (Sint16)(left_pitch - found->pitch) / 2;
            found++;
        }
#endif
        /* @bug uninitialized: a fish's first draw turns it by a heading the
         * heap left (MOV.L @(24,R14),R2 at 0x0c9080d8), and run eases it on
         * from there (0x0c907f9c). the scatter stores every field but heading
         * (0x0c9077f2 to 0x0c90787e) */
        /* @hack spelling: the difference reached through its address, which
         * stores it as a halfword at sp+4 and loads it back for each use
         * (0x0c9080de to 0x0c908146); as a plain Sint16, 90 of 174 words and
         * 4 pool words differ */
        *(difference = &delta) = fish->heading - fish->yaw;
        if (*difference > 0) {
            *difference -= NJM_DEG_ANG(90);
        } else {
            *difference += NJM_DEG_ANG(90);
        }
        blend = *difference;
        blend *= 0.2F;
        njTranslateV(NULL, &fish->pos);
        TURN_VIA(njRotateY, (int)blend + fish->yaw, turn);
        TURN_VIA(njRotateX, fish->pitch, turn);
        switch (fish->flags & FISH_KIND) {
        case 1:
            draw_model(beach_school_fish_1_object.model);
            break;
        case 2:
            draw_model(beach_school_fish_2_object.model);
            break;
        case 3:
            draw_model(beach_school_fish_3_object.model);
            break;
        /* @hack redundant: a default that only breaks, which puts
         * matrix_load_parent's address in R3 (0x0c9081a2); without it, 2 of
         * 174 words differ */
        default:
            break;
        }
        matrix_load_parent();
#ifdef NONMATCHING
        if (moved) {
            fish->pos = left;
            fish->heading = left_heading;
            fish->yaw = left_yaw;
            fish->pitch = left_pitch;
        }
#endif
        fish++;
    }
    /* @hack redundant: never-run prints, which keep the count in R8 and the
     * kind mask in R10 (0x0c9080a0, 0x0c9080d2); without them, 11 of 174
     * words differ */
    if (0) {
        njPrintD(0, fish->flags & FISH_KIND, 0);
        njPrintD(0, turn, 0);
        njPrintD(1, fish->flags & FISH_KIND, 0);
    }
    /* @hack redundant: a jump to the next line, which puts njPopMatrix's
     * address in R2 (0x0c9081b0); without it, 2 of 174 words differ */
    goto pop;
pop:
    njPopMatrix(2);
}
