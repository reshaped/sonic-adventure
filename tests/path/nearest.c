/* The path's distance and its travel coordinate are independent results.
 * Feed the latter back through the sampler, including at a repeated point. */
#include <assert.h>
#include <math.h>
#include "path/path.h"
#include "path/steps.h"
#include "player/player.h"
#include "stage/stage.h"
#include "stg06/path.h"
#include "system/task.h"
#include "system/util.h"

Float njSqrt(Float n)
{
    return sqrtf(n);
}

Float njUnitVector(NJS_VECTOR *v)
{
    Float length = njScalor(v);
    assert(length > 0);
    v->x /= length;
    v->y /= length;
    v->z /= length;
    return length;
}

Float njSin(Angle n)
{
    assert(n == 0);
    return 0;
}
Float njCos(Angle n)
{
    assert(n == 0);
    return 1;
}
Angle angle_difference(Angle from, Angle to)
{
    return to - from;
}
Float float_wrap(Float value, Float period)
{
    return period == 0 ? 0 : value - floorf(value / period) * period;
}

static void folded(Float d, Bool first)
{
    struct path_point points[] = {
        {0, 0, 1, {d, d, 1}}, {0, 0, 1, {d, d, 2}}, {0, 0, 0, {0, 0, 1}}};
    struct path path = {PATH_STOP, 3, 2, points, NULL};
    NJS_POINT3 query = {0, 0, 0}, nearest;
    Float along;
    assert(path_find_nearest(&path, &query, &nearest, &along) == 1);
    assert(nearest.x == (first ? d : 0) && nearest.y == nearest.x &&
           nearest.z == 1);
    assert(along == (first ? 0 : 2));
}

Bool matrix_push_unit(void)
{
    return TRUE;
}

void njRotateZ(NJS_MATRIX *m, Angle angle)
{
    assert(angle == 0);
}

void njRotateX(NJS_MATRIX *m, Angle angle)
{
    assert(angle == 0);
}

void njCalcVector(NJS_MATRIX *m, NJS_VECTOR *v, NJS_VECTOR *out)
{
    *out = *v;
}

Bool njPopMatrix(Uint32 count)
{
    return TRUE;
}

Angle angle_distance(Angle from, Angle to)
{
    int d = (Sint16)(to - from);
    return d < 0 ? -d : d;
}

Angle angle_approach(Angle from, Angle to, Angle step)
{
    return to;
}

static void move(int x, int z)
{
    struct path_point points[] = {{0, 0, 10, {0}}, {0, 0, 0, {x, 0, z}}};
    struct path path = {PATH_STOP, 2, 10, points, NULL};
    struct task_work work = {0};
    struct task_motion motion = {0};
    struct player record = {0};

    PLAYER_VARS(&work)->arg.path = &path;
    motion.aim.y = (Angle)(atan2f(z, x) * ANGLE_PER_RADIAN);
    record.path_distance = 9;
    record.speed.x = 1;
    player_move_on_path(&work, &motion, &record);
    assert(record.path_distance == 10 && (work.flags & PLAYER_ON_PATH));
    player_move_on_path(&work, &motion, &record);
    assert(record.path_distance == 11 && !(work.flags & PLAYER_ON_PATH));
    motion.aim.y += 0x8000;
    record.path_distance = 10;
    player_move_on_path(&work, &motion, &record);
    assert(record.path_distance == 9 && (work.flags & PLAYER_ON_PATH));
}

Uint16 stage_get_stage_act(void)
{
    return 0;
}

void task_kill(struct task *task)
{
    assert(0);
}

void njSubVector(NJS_VECTOR *v, NJS_VECTOR *other)
{
    v->x -= other->x;
    v->y -= other->y;
    v->z -= other->z;
}

Float njScalor(NJS_VECTOR *v)
{
    return sqrtf(v->x * v->x + v->y * v->y + v->z * v->z);
}

static void retry(void (*step)(struct task *), struct path *path)
{
    struct task_work trigger = {0};
    struct task task = {.work = &trigger};
    struct task_work *player = player_work[0];
    PATH_VARS(&trigger)->path = path;
    player->flags = 0;
    step(&task);
    player->pos.x = 9.5F;
    step(&task);
    assert(!trigger.tick && !(player->flags & PLAYER_REQUEST));
    player->pos.x = 8.5F;
    step(&task);
    assert(trigger.tick == 1 && (player->flags & PLAYER_REQUEST));
    assert(player_records[0]->path_distance == 9.5F);
}

int main(void)
{
    struct path_point points[] = {
        {0}, {0, 0, 10, {0, 0, 0}}, {0, 0, 0, {10, 0, 0}}};
    struct path path = {PATH_STOP, 3, 11, points, NULL};
    struct path_sample sample = {0};
    NJS_POINT3 query = {3, 0, 0};
    Uint32 index;
    Float along = -1;
    struct task_work work = {0};
    struct player record = {0};
    player_work[0] = &work;
    player_records[0] = &record;

    move(-10, 0);
    move(10, 0);
    move(0, -10);
    move(0, 10);
    move(-6, 8);
    folded(0, TRUE);
    folded(0x1p-12F, TRUE);
    folded(0x1p-11F, FALSE);
    assert(path_find_nearest(&path, &query, NULL, &along) == 0);
    assert(along == 4);
    sample.distance = along;
    assert(path_sample(&path, &sample) && sample.pos.x == 3);
    query.x = 10;
    assert(path_find_nearest(&path, &query, NULL, &along) == 0);
    assert(along == 11);
    sample.distance = along;
    path.length = 10;
    assert(!path_sample(&path, &sample));
    work.pos = query;
    assert(!player_join_path(0, &path));
    assert(!(work.flags & PLAYER_REQUEST));
    retry(path_join_step, &path);
    retry(sky_deck_path_join_step, &path);
    path.length = 11;
    work.pos = query;
    assert(player_join_path(0, &path));
    assert((work.flags & PLAYER_REQUEST) && record.path_distance == 11);
    assert(path_sample(&path, &sample) && sample.pos.x == 10 &&
           sample.ahead.x == 0);
    assert(path_find_segment(&path, 10, &index) && index == 1);
    assert(path_find_segment(&path, 11, &index) && index == 3);
    path.points = &points[1];
    path.count = 2;
    path.length = points[1].length = 10.02F;
    work.pos.x = 9.5F;
    work.flags = 0;
    assert(player_join_path(0, &path));
    assert(work.flags & PLAYER_REQUEST);
    sample.distance = record.path_distance;
    assert(fabsf(sample.distance - 9.519F) < 1e-6F);
    assert(path_sample(&path, &sample) && fabsf(sample.pos.x - 9.5F) < 1e-6F);
    path.ends = PATH_LOOP;
    path.length = 9.0F;
    work.flags = 0;
    assert(!player_join_path(0, &path));
    assert(!(work.flags & PLAYER_REQUEST));
    path.ends = PATH_STOP;
    path.points = &points[2];
    path.count = 1;
    sample.distance = 0;
    assert(path_sample(&path, &sample) && sample.pos.x == 10 &&
           sample.ahead.x == 0);
    path.ends = PATH_LOOP;
    assert(path_sample(&path, &sample) && sample.pos.x == 10 &&
           sample.ahead.x == 0);
    path.count = 0;
    path.points = NULL;
    assert(!path_sample(&path, &sample));
    assert(path_find_segment(&path, 1, &index) && index == 0);
    assert(isinf(path_find_nearest(&path, &query, NULL, &along)) &&
           along == 11);
    return 0;
}
