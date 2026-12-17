#include <assert.h>
#include <math.h>
#include "system/task.h"
#include "player/player.h"
#include "collision/collision.h"
#include "player/cone.h"

#define SCROLLS 2
#define SCROLL(work) TASK_TIMER(work)
enum { SCROLL_INIT, SCROLL_RUN };
static struct uv_scroll {
    NJS_MODEL *model;
    int count;
    Bool backward;
} uv_scrolls[SCROLLS];
int frame_split = 1, frame_step = 1, captures;
#define present_found_uv(mesh, count) captures++
#define present_untimed(value) ((void)0)
struct near_task near_rings[NEAR_RINGS + 1], near_rings_player1[NEAR_RINGS + 1];
#include "steps.inc"

void player_turn_to_world(struct task_work *w, NJS_VECTOR *v)
{
}
void player_turn_back(struct task_work *w, NJS_VECTOR *v)
{
}
void player_accel_roll(struct task_work *w, struct task_motion *m,
                       struct player *p)
{
}
void player_apply_accel(struct task_work *w, struct task_motion *m,
                        struct player *p)
{
}
void njAddVector(NJS_VECTOR *v, NJS_VECTOR *other)
{
    v->x += other->x;
}
void njSubVector(NJS_VECTOR *v, NJS_VECTOR *other)
{
    v->x -= other->x;
}
Float njScalor2(NJS_VECTOR *v)
{
    return v->x * v->x;
}
Float njUnitVector(NJS_VECTOR *v)
{
    assert(v->x > 0);
    v->x = 1;
    return 1;
}
Float njSqrt(Float n)
{
    return sqrtf(n);
}
Angle angle_approach(Angle a, Angle b, Angle step)
{
    return b;
}
int vector_angle(NJS_VECTOR *a, NJS_VECTOR *b, NJS_VECTOR *normal)
{
    return 0;
}

int main(void)
{
    NJS_COLOR uv[2] = {0};
    NJS_MESHSET mesh[2] = {{.vertuv = uv}, {.vertuv = uv + 1}};
    NJS_MODEL model[2] = {{.meshsets = mesh}, {.meshsets = mesh + 1}};
    struct task_work work = {0}, ring = {0};
    struct task task = {.work = &work};
    struct task_motion motion = {0};
    struct player player = {0};
    struct collision_shape shape = {0};
    struct collision_work collision = {.shapes = &shape};
    int lengths[] = {0, 1, 255, 256, 257, 512};
    for (int i = 0; i < 2; i++) {
        uv_scrolls[i] = (struct uv_scroll){&model[i], 1, i};
        uv[i].tex.v = 42;
    }
    for (int i = 0; i < 6; i++) {
        captures = 0;
        work.timer = 0;
        for (int j = 0; j < lengths[i]; j++) {
            scroll_step(&task);
        }
        assert(captures == 2 * lengths[i]);
        assert(uv[0].tex.v == 42 + lengths[i] % 256);
        assert(uv[1].tex.v == 42 - lengths[i] % 256);
        scroll_destroy(&task);
        assert(uv[0].tex.v == 42 && uv[1].tex.v == 42);
    }
    ring.collision = &collision;
    near_rings[0].work = &ring;
    sonic_light_dash(&work, &motion, &player);
    assert(motion.speed.x == 0);
    struct task_work second = ring;
    second.pos.x = 0.5F;
    near_rings[1].work = &second;
    near_rings[1].distance = 0.25F;
    sonic_light_dash(&work, &motion, &player);
    assert(motion.speed.x == DASH_STEP_LEAST && motion.aim.y == 0);
}
