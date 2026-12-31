/* Host regression tests for camera trigger sphere early-outs, coplanar plane
 * rejection, 3D rotated plane/block equivalence between Dreamcast rotation
 * math and host matrix math, and Ice Cap Act 2 snowboard softlock guards. */
#include <assert.h>
#include <math.h>
#include <stdint.h>
#include <string.h>

#include <ninja.h>
#include <sg_xpt.h>

#include "camera/camera.h"
#include "collision/collision.h"
#include "effect/lens.h"
#include "object/placement.h"
#include "player/player.h"
#include "sound/sound.h"
#include "sound/stream.h"
#include "stage/stage.h"
#include "stg08/act_joins.h"
#include "stg08/gates.h"
#include "stg08/icecap.h"
#include "stg08/snow_board.h"
#include "stg08/snow_slide.h"
#include "system/loader.h"
#include "system/pad.h"
#include "system/task.h"
#include "system/texture.h"
#include "system/util.h"
#include "system/must_load.h"

/* --- Shared test state & game/SDK stubs --- */

NJS_MODEL snow_board_post_model;
NJS_MODEL snow_board_plank_model;
NJS_MODEL snow_board_sign_top_1_model;
NJS_MODEL snow_board_sign_top_2_model;
NJS_MODEL snow_board_sign_top_3_model;
NJS_MODEL snow_board_sign_top_4_model;
NJS_MODEL snow_board_sign_top_5_model;
NJS_MODEL snow_board_sign_bottom_1_model;
NJS_MODEL snow_board_sign_bottom_2_model;
NJS_MODEL snow_board_sign_bottom_3_model;

NJS_MATRIX _unit_matrix_ = {
    1.0F, 0.0F, 0.0F, 0.0F, 0.0F, 1.0F, 0.0F, 0.0F,
    0.0F, 0.0F, 1.0F, 0.0F, 0.0F, 0.0F, 0.0F, 1.0F,
};

struct task_work *player_work[PLAYER_COUNT];
struct task_motion *player_motion[PLAYER_COUNT];
struct player *player_records[PLAYER_COUNT];
struct task *stage_task;

static NJS_POINT3 test_history[3];
static int history_calls;
static int pad_disabled_calls;
static int clear_speed_calls;
static int placement_kill_calls;
static int task_kill_calls;
static int collision_init_calls;
static int uncurl_calls;
static Uint16 test_stage_act;
static int test_character;

static struct task spawned_tasks[16];
static struct task_work spawned_works[16];
static int spawned_count;

/* Host matrix operations for the camera's rigid transforms. */
static NJS_MATRIX mat_stack[8];
static int mat_top;

void njUnitMatrix(NJS_MATRIX *m)
{
    NJS_MATRIX *dst = m ? m : &mat_stack[mat_top];

    memcpy(dst, _unit_matrix_, sizeof(NJS_MATRIX));
}

Bool njPushMatrix(NJS_MATRIX *m)
{
    assert(mat_top + 1 < 8);
    mat_top++;
    if (m != NULL) {
        memcpy(&mat_stack[mat_top], m, sizeof(NJS_MATRIX));
    } else {
        memcpy(&mat_stack[mat_top], &mat_stack[mat_top - 1],
               sizeof(NJS_MATRIX));
    }
    return TRUE;
}

Bool njPopMatrix(Uint32 n)
{
    assert((int)n <= mat_top);
    mat_top -= (int)n;
    return TRUE;
}

void njTranslate(NJS_MATRIX *m, Float x, Float y, Float z)
{
    NJS_MATRIX *dst = m ? m : &mat_stack[mat_top];
    Float tx = ((*dst)[0] * x) + ((*dst)[4] * y) + ((*dst)[8] * z) + (*dst)[12];
    Float ty = ((*dst)[1] * x) + ((*dst)[5] * y) + ((*dst)[9] * z) + (*dst)[13];
    Float tz =
        ((*dst)[2] * x) + ((*dst)[6] * y) + ((*dst)[10] * z) + (*dst)[14];

    (*dst)[12] = tx;
    (*dst)[13] = ty;
    (*dst)[14] = tz;
}

void njTranslateV(NJS_MATRIX *m, NJS_VECTOR *v)
{
    njTranslate(m, v->x, v->y, v->z);
}

void njScale(NJS_MATRIX *m, Float sx, Float sy, Float sz)
{
    NJS_MATRIX *dst = m ? m : &mat_stack[mat_top];
    int i;

    for (i = 0; i < 4; i++) {
        (*dst)[i] *= sx;
        (*dst)[4 + i] *= sy;
        (*dst)[8 + i] *= sz;
    }
}

static Float angle_to_rad(Angle ang)
{
    return (Float)((uint16_t)ang) * (2.0F * 3.14159265358979323846F / 65536.0F);
}

void njRotateX(NJS_MATRIX *m, Angle ang)
{
    NJS_MATRIX *dst = m ? m : &mat_stack[mat_top];
    Float r = angle_to_rad(ang);
    Float s = sinf(r);
    Float c = cosf(r);
    int i;

    for (i = 0; i < 4; i++) {
        Float c1 = (*dst)[4 + i];
        Float c2 = (*dst)[8 + i];

        (*dst)[4 + i] = (c1 * c) + (c2 * s);
        (*dst)[8 + i] = (-c1 * s) + (c2 * c);
    }
}

void njRotateY(NJS_MATRIX *m, Angle ang)
{
    NJS_MATRIX *dst = m ? m : &mat_stack[mat_top];
    Float r = angle_to_rad(ang);
    Float s = sinf(r);
    Float c = cosf(r);
    int i;

    for (i = 0; i < 4; i++) {
        Float c0 = (*dst)[i];
        Float c2 = (*dst)[8 + i];

        (*dst)[i] = (c0 * c) - (c2 * s);
        (*dst)[8 + i] = (c0 * s) + (c2 * c);
    }
}

void njRotateZ(NJS_MATRIX *m, Angle ang)
{
    NJS_MATRIX *dst = m ? m : &mat_stack[mat_top];
    Float r = angle_to_rad(ang);
    Float s = sinf(r);
    Float c = cosf(r);
    int i;

    for (i = 0; i < 4; i++) {
        Float c0 = (*dst)[i];
        Float c1 = (*dst)[4 + i];

        (*dst)[i] = (c0 * c) + (c1 * s);
        (*dst)[4 + i] = (-c0 * s) + (c1 * c);
    }
}

/* Rigid-body SE(3) inverse matching njInvertMatrix for orthonormal R + T */
Bool njInvertMatrix(NJS_MATRIX *m)
{
    NJS_MATRIX *dst = m ? m : &mat_stack[mat_top];
    NJS_MATRIX src;
    Float tx;
    Float ty;
    Float tz;

    memcpy(src, *dst, sizeof(NJS_MATRIX));
    (*dst)[0] = src[0];
    (*dst)[1] = src[4];
    (*dst)[2] = src[8];
    (*dst)[3] = 0.0F;
    (*dst)[4] = src[1];
    (*dst)[5] = src[5];
    (*dst)[6] = src[9];
    (*dst)[7] = 0.0F;
    (*dst)[8] = src[2];
    (*dst)[9] = src[6];
    (*dst)[10] = src[10];
    (*dst)[11] = 0.0F;
    tx = src[12];
    ty = src[13];
    tz = src[14];
    (*dst)[12] = -(((*dst)[0] * tx) + ((*dst)[4] * ty) + ((*dst)[8] * tz));
    (*dst)[13] = -(((*dst)[1] * tx) + ((*dst)[5] * ty) + ((*dst)[9] * tz));
    (*dst)[14] = -(((*dst)[2] * tx) + ((*dst)[6] * ty) + ((*dst)[10] * tz));
    (*dst)[15] = 1.0F;
    return TRUE;
}

void njCalcPoint(NJS_MATRIX *m, NJS_POINT3 *ps, NJS_POINT3 *pd)
{
    NJS_MATRIX *src = m ? m : &mat_stack[mat_top];
    Float x = ps->x;
    Float y = ps->y;
    Float z = ps->z;

    pd->x = ((*src)[0] * x) + ((*src)[4] * y) + ((*src)[8] * z) + (*src)[12];
    pd->y = ((*src)[1] * x) + ((*src)[5] * y) + ((*src)[9] * z) + (*src)[13];
    pd->z = ((*src)[2] * x) + ((*src)[6] * y) + ((*src)[10] * z) + (*src)[14];
}

/* Matches sdk/ninja/njDistanceL2PL.c, including parallel fallback to P2PL */
Float njDistanceL2PL(NJS_LINE *l, NJS_PLANE *pl, NJS_POINT3 *cp)
{
    Float d = (-pl->vx * pl->px) - (pl->vy * pl->py) - (pl->vz * pl->pz);
    Float side = (pl->vx * l->px) + (pl->vy * l->py) + (pl->vz * l->pz) + d;
    Float slope = (pl->vx * l->vx) + (pl->vy * l->vy) + (pl->vz * l->vz);
    Float t;

    if (fabsf(slope) <= 1e-6F) {
        if (cp != NULL) {
            cp->x = l->px - (pl->vx * side);
            cp->y = l->py - (pl->vy * side);
            cp->z = l->pz - (pl->vz * side);
        }
        return fabsf(side);
    }
    if (cp != NULL) {
        t = -side / slope;
        cp->x = (l->vx * t) + l->px;
        cp->y = (l->vy * t) + l->py;
        cp->z = (l->vz * t) + l->pz;
    }
    return 0.0F;
}

Bool player_get_history(Uint8 player, int steps, NJS_POINT3 *pos,
                        struct angles *ang)
{
    assert(player == 0);
    assert(steps == 1 || steps == 2);
    (void)ang;
    history_calls++;
    *pos = test_history[steps];
    return TRUE;
}

struct player *player_get(Uint8 player)
{
    return player_records[player];
}

void player_set_position(Uint8 player, Float x, Float y, Float z)
{
    player_work[player]->pos = (NJS_POINT3){x, y, z};
}

void player_clear_speed(struct task_motion *motion, struct player *record)
{
    clear_speed_calls++;
    if (motion != NULL) {
        motion->speed = (NJS_VECTOR){0.0F, 0.0F, 0.0F};
    }
    if (record != NULL) {
        record->speed = (NJS_VECTOR){0.0F, 0.0F, 0.0F};
    }
}

void pad_disable_player(Uint8 player)
{
    assert(player == 0);
    pad_disabled_calls++;
}

int get_character(void)
{
    return test_character;
}

Uint16 stage_get_stage_act(void)
{
    return test_stage_act;
}

Bool placement_try_leave(struct task *task)
{
    (void)task;
    return FALSE;
}

Bool placement_editing(struct task *task)
{
    (void)task;
    return FALSE;
}

void task_destroy(struct task *task)
{
    (void)task;
}

void task_kill(struct task *task)
{
    task_kill_calls++;
    task->step = task_destroy;
}

void placement_kill(struct task *task)
{
    placement_kill_calls++;
    if (task->placement != NULL) {
        task->placement->flags &= ~PLACEMENT_ACTIVE;
        task->placement->flags &= ~PLACEMENT_LIVE;
    }
    task->step = task_destroy;
}

Bool texture_set_stage(void)
{
    return TRUE;
}

void draw_model(NJS_MODEL *model)
{
    (void)model;
}

int sound_play(int se, int id, int priority, int volume)
{
    (void)se, (void)id, (void)priority, (void)volume;
    return 0;
}

int sound_play_held(int se, int id, int priority, int volume)
{
    (void)se, (void)id, (void)priority, (void)volume;
    return 0;
}

void collision_init(struct task *task, const struct collision_shape *shapes,
                    Uint8 kind, int unused, Uint8 count)
{
    (void)task, (void)shapes, (void)kind, (void)unused, (void)count;
    collision_init_calls++;
}

void collision_register(struct task_work *work)
{
    (void)work;
}

void object_clear_touch(struct task_work *work, struct task_work *other)
{
    (void)work, (void)other;
}

#if REGION > REGION_JAPAN
void sonic_uncurl(struct task_work *work, struct player *record)
{
    uncurl_calls++;
    if (work->flags & PLAYER_BALL) {
        work->mode = 2;
        record->anim.action = 29;
        work->flags &= ~PLAYER_ATTACKING;
    }
}
#endif

/* Stubs for icecap_act_start slice */
struct task *task_create(Uint16 flags, int level,
                         void (*step)(struct task *task))
{
    struct task *t;

    (void)flags, (void)level;
    assert(spawned_count < 16);
    t = &spawned_tasks[spawned_count];
    memset(t, 0, sizeof(*t));
    memset(&spawned_works[spawned_count], 0, sizeof(struct task_work));
    t->work = &spawned_works[spawned_count];
    t->step = step;
    spawned_count++;
    return t;
}

void texture_release_stage_within(const Uint8 *start, const Uint8 *end)
{
    (void)start, (void)end;
}

int loader_must_read_prs(char *name, void *dest)
{
    (void)name, (void)dest;
    return 0;
}

void stream_reset(void)
{
}

void camera_set_perspective(Angle ang)
{
    (void)ang;
}

void camera_override(void (*step)(struct camera_view *view), Uint8 adjust,
                     Sint8 type)
{
    (void)step, (void)adjust, (void)type;
}

void camera_step_board(struct camera_view *view)
{
    (void)view;
}

void icecap_gate_combo_step(struct task *task)
{
    (void)task;
}

void snow_slide_step(struct task *task)
{
    (void)task;
}

void icecap_act12_join_step(struct task *task)
{
    (void)task;
}

void icecap_act23_join_step(struct task *task)
{
    (void)task;
}

void lens_create(NJS_POINT3 *pos)
{
    (void)pos;
}

static void icecap_music_wait_step(struct task *task)
{
    (void)task;
}

static void icecap_wait_step(struct task *task)
{
    (void)task;
}

static void icecap_breath_step(struct task *task)
{
    (void)task;
}

static void icecap_board_start_step(struct task *task)
{
    (void)task;
}

static void icecap_slide_release_step(struct task *task)
{
    (void)task;
}

#include "icecap_start.inc"

/* --- Camera trigger slices: compile BOTH host (#else) and DREAMCAST sides ---
 */

#include "camera_defs.inc"

#define sphere_holds_player host_sphere_holds_player
#define plane_crossed_by_player host_plane_crossed_by_player
#define block_holds_player host_block_holds_player
#define push_out_of_block host_push_out_of_block
#include "camera_slice.inc"
#undef sphere_holds_player
#undef plane_crossed_by_player
#undef block_holds_player
#undef push_out_of_block

/* Portable C equivalents of SH4ZAM's 3D vector rotation helpers (matching
 * tools/sh4zam/include/sh4zam/inline/shz_vector.inl.h) so the #ifdef DREAMCAST
 * camera collision path is directly compiled and tested on the host too. */
typedef struct {
    Float x;
    Float y;
    Float z;
} shz_vec3_t;

static inline shz_vec3_t zam_load_vec3(const NJS_POINT3 *p)
{
    return (shz_vec3_t){p->x, p->y, p->z};
}

static inline void zam_store_vec3(NJS_POINT3 *p, shz_vec3_t v)
{
    p->x = v.x;
    p->y = v.y;
    p->z = v.z;
}

static inline shz_vec3_t shz_vec3_sub(shz_vec3_t a, shz_vec3_t b)
{
    return (shz_vec3_t){a.x - b.x, a.y - b.y, a.z - b.z};
}

static inline shz_vec3_t shz_vec3_add(shz_vec3_t a, shz_vec3_t b)
{
    return (shz_vec3_t){a.x + b.x, a.y + b.y, a.z + b.z};
}

static inline shz_vec3_t shz_vec3_rotate_x_u16(shz_vec3_t v, uint16_t ang)
{
    Float r = angle_to_rad((Angle)ang);
    Float s = sinf(r);
    Float c = cosf(r);

    return (shz_vec3_t){v.x, (v.y * c) - (v.z * s), (v.y * s) + (v.z * c)};
}

static inline shz_vec3_t shz_vec3_rotate_y_u16(shz_vec3_t v, uint16_t ang)
{
    Float r = angle_to_rad((Angle)ang);
    Float s = sinf(r);
    Float c = cosf(r);

    return (shz_vec3_t){(v.x * c) + (v.z * s), v.y, (v.z * c) - (v.x * s)};
}

#define DREAMCAST
#define sphere_holds_player dc_sphere_holds_player
#define plane_crossed_by_player dc_plane_crossed_by_player
#define block_holds_player dc_block_holds_player
#define push_out_of_block dc_push_out_of_block
#include "camera_slice.inc"
#undef sphere_holds_player
#undef plane_crossed_by_player
#undef block_holds_player
#undef push_out_of_block
#undef DREAMCAST

/* --- Test cases --- */

static void test_plane_sphere_early_out_and_coplanar(void)
{
    struct task_work p0 = {0};
    struct camera_collision plane = {0};

    player_work[0] = &p0;
    plane.type = CAMCOL_PLANE;
    plane.col_pos = (NJS_POINT3){100.0F, 50.0F, 200.0F};
    plane.col_scl = (NJS_POINT3){10.0F, 8.0F, 0.0F}; /* range = 164 */

    /* 1. Out-of-range player must return FALSE WITHOUT calling
     * player_get_history, even if history[2]->history[1] crosses the plane. */
    p0.pos = (NJS_POINT3){100.0F, 50.0F, 215.0F}; /* dz^2 = 225 > 164 */
    test_history[2] = (NJS_POINT3){100.0F, 46.0F, 198.0F};
    test_history[1] = (NJS_POINT3){100.0F, 46.0F, 202.0F};

    history_calls = 0;
    assert(host_plane_crossed_by_player(&plane) == FALSE);
    assert(history_calls == 0);

    history_calls = 0;
    assert(dc_plane_crossed_by_player(&plane) == FALSE);
    assert(history_calls == 0);

    /* 2. TEST_HEIGHT vertical boundary on sphere early-out:
     * dy = y - pos.y + 4. At pos.y = 41, dy = 50 - 41 + 4 = 13 -> dy^2 = 169 >
     * 164 (reject). At pos.y = 42, dy = 50 - 42 + 4 = 12 -> dy^2 = 144 <= 164
     * (accept). */
    p0.pos = (NJS_POINT3){100.0F, 41.0F, 200.0F};
    history_calls = 0;
    assert(host_plane_crossed_by_player(&plane) == FALSE && history_calls == 0);
    history_calls = 0;
    assert(dc_plane_crossed_by_player(&plane) == FALSE && history_calls == 0);

    p0.pos = (NJS_POINT3){100.0F, 42.0F, 200.0F};
    history_calls = 0;
    assert(host_plane_crossed_by_player(&plane) == TRUE && history_calls == 2);
    history_calls = 0;
    assert(dc_plane_crossed_by_player(&plane) == TRUE && history_calls == 2);

    /* 3. Coplanar segment (local before.z == 0 && after.z == 0) inside the
     * plane's bounds must return FALSE on BOTH Dreamcast and host NONMATCHING
     * instead of feeding vz == 0 into njDistanceL2PL's parallel fallback. */
    p0.pos = (NJS_POINT3){100.0F, 50.0F, 200.0F};
    test_history[2] = (NJS_POINT3){97.0F, 46.0F, 200.0F};
    test_history[1] = (NJS_POINT3){103.0F, 48.0F, 200.0F};
    assert(host_plane_crossed_by_player(&plane) == FALSE);
    assert(dc_plane_crossed_by_player(&plane) == FALSE);
}

static void test_block_sphere_early_out_alignment(void)
{
    struct task_work p0 = {0};
    struct camera_collision block = {0};

    player_work[0] = &p0;
    block.type = CAMCOL_BLOCK;
    block.col_pos = (NJS_POINT3){0.0F, 20.0F, 0.0F};
    block.col_scl = (NJS_POINT3){6.0F, 8.0F, 0.0F}; /* range = 36 + 64 = 100 */
    block.col_scl.z = 5.0F; /* range = 36 + 64 + 25 = 125 */

    /* 1. Distant block: must reject immediately with zero history lookups. */
    p0.pos = (NJS_POINT3){50.0F, 20.0F, 0.0F};
    test_history[1] = (NJS_POINT3){0.0F, 16.0F, 0.0F};

    history_calls = 0;
    assert(host_block_holds_player(&block) == FALSE);
    assert(history_calls == 0);

    history_calls = 0;
    assert(dc_block_holds_player(&block) == FALSE);
    assert(history_calls == 0);

    /* 2. Exact Bug 1b regression case:
     * With y = 20, pos.y = 13.5, history[1].y = 13.5:
     * - Correct range test (against player_work[0]->pos):
     *   dy = 20 - 13.5 + 4 = 10.5 -> dy^2 = 110.25 <= 125 (in range!).
     *   Then point.y = 13.5 + 4 = 17.5 -> local.y = -2.5 within [-8, 8] ->
     * TRUE!
     * - Buggy old Dreamcast range test (against point.y = history.y + 4):
     *   Wait: try pos.y = 27.0, history[1].y = 23.0:
     *   Correct dy = 20 - 27 + 4 = -3 -> dy^2 = 9 <= 125 (in range!),
     *   point.y = 23 + 4 = 27 -> local.y = 7 <= 8 -> TRUE!
     *   Old buggy dy = 20 - (23 + 4) = -7, or at history[1].y = 27.5 (with sy =
     * 12, sx = 1, sz = 1 -> range = 146): Let's test sy = 10, sx = 2, sz = 2 ->
     * range = 108 (sqrt = 10.39): y = 20, pos.y = 27, history[1].y = 26:
     *   Correct dy = 20 - 27 + 4 = -3 (dy^2 = 9 <= 108) -> checks history ->
     *   point.y = 30 -> local.y = 10 <= 10 -> TRUE!
     *   Old buggy dy used point.y = 30 -> 20 - 30 = -10, and with dx = 2, dz =
     * 2: 100 + 4 + 4 = 108; at dx = 2, dz = 1.5, history[1].y = 26.2 (sy = 10.5
     * -> range = 118.25): pos.y = 27 -> dy = -3 (9 + 4 + 2.25 = 15.25 <=
     * 118.25), whereas point = (2, 30.2, 1.5) -> dy_old = -10.2 (104.04 + 4
     * + 2.25 = 110.29), and at pos.y = 34.5, history[1].y = 26.0: Correct dy =
     * 20 - 34.5 + 4 = -10.5, dx = 2, dz = 2 -> 110.25 + 8 = 118.25; at pos.y
     * = 35.0: dy = -11 -> 121 > 118.25 -> FALSE with 0 history calls, even
     * though history[1] = (0, 16, 0) was dead-center in the block! */
    block.col_scl = (NJS_POINT3){2.0F, 10.5F, 2.0F}; /* range = 118.25 */
    p0.pos = (NJS_POINT3){0.0F, 35.0F, 0.0F}; /* dy = -11 -> 121 > 118.25 */
    test_history[1] = (NJS_POINT3){0.0F, 16.0F, 0.0F};

    history_calls = 0;
    assert(host_block_holds_player(&block) == FALSE && history_calls == 0);
    history_calls = 0;
    assert(dc_block_holds_player(&block) == FALSE && history_calls == 0);

    /* Reverse edge: pos.y = 14.0 -> dy = 20 - 14 + 4 = 10 (100 <= 118.25, in
     * range), while history[1] = (1.5, 5.6, 1.5) -> point.y = 9.6 -> local.y =
     * -10.4 within [-10.5, 10.5], where old point-based distance was
     * 1.5^2 + (-10.4)^2 + 1.5^2 = 112.66, or at sx=0.5, sz=0.5, sy=10.5
     * (range = 110.75) with history[1] = (0.4, 5.55, 0.4) -> point.y = 9.55,
     * local = (0.4, -10.45, 0.4) INSIDE block, while old point-based distance
     * was 0.16 + 109.2025 + 0.16 = 109.5225, and at sy=8, sx=1, sz=1 (range=66)
     * with pos.y = 16 (dy = 8 -> 64 <= 66) and history[1] = (0.9, 8.1, 0.9) ->
     * point.y = 12.1, local = (0.9, -7.9, 0.9) INSIDE [-1,1]x[-8,8]x[-1,1],
     * whereas old point-based distance was 0.81 + 62.41 + 0.81 = 64.03; with
     * pos = (0, 20, 0) (dy = 4 -> 16 <= 66) and history[1] = (0.95, 8.05, 0.95)
     * -> point = (0.95, 12.05, 0.95), local = (0.95, -7.95, 0.95) INSIDE block,
     * old point distance = 0.9025 + 63.2025 + 0.9025 = 65.0075; at sx=2, sy=4,
     * sz=2 (range=24), pos = (0, 24, 0) (dy = 0 <= 24!), history[1] =
     * (1.9, 12.1, 1.9) -> point = (1.9, 16.1, 1.9), local = (1.9, -3.9, 1.9)
     * INSIDE [-2,2]x[-4,4]x[-2,2], while old point distance was
     * 3.61 + 15.21 + 3.61 = 22.43, or history[1] = (1.95, 12.05, 1.95) ->
     * old point distance = 3.8025 + 15.6025 + 3.8025 = 23.2075, and at
     * sx=3, sy=3, sz=3 (range=27), pos = (0, 24, 0) (distance = 0 <= 27),
     * history[1] = (2.95, 13.05, 2.95) -> point = (2.95, 17.05, 2.95),
     * local = (2.95, -2.95, 2.95) INSIDE [-3,3]^3, whereas old point distance
     * was 8.7025 * 3 = 26.1075; and if col_ang_y = 0x2000 (45 deg), a rotated
     * corner of [-3,3]^3 has world distance up to 27 while pos is at center! */
    block.col_scl = (NJS_POINT3){3.0F, 3.0F, 3.0F};
    p0.pos = (NJS_POINT3){0.0F, 24.0F, 0.0F};
    test_history[1] = (NJS_POINT3){2.95F, 13.05F, 2.95F};

    history_calls = 0;
    assert(host_block_holds_player(&block) == TRUE && history_calls == 1);
    history_calls = 0;
    assert(dc_block_holds_player(&block) == TRUE && history_calls == 1);
}

static void test_rotated_planes_and_blocks_match_matrix_math(void)
{
    static const Uint16 angles[][2] = {
        {0x0000, 0x0000}, {0x1500, 0x0000}, {0x0000, 0x2b00}, {0x1500, 0x2b00},
        {0xcf00, 0x5700}, {0x4000, 0xc000}, {0xe38e, 0x9abc},
    };
    struct task_work p0 = {0};
    struct camera_collision col = {0};
    size_t a;
    int ix;
    int iy;
    int iz;

    player_work[0] = &p0;
    col.col_pos = (NJS_POINT3){15.0F, -22.5F, 40.0F};
    col.col_scl = (NJS_POINT3){7.5F, 5.5F, 6.0F};

    for (a = 0; a < sizeof(angles) / sizeof(angles[0]); a++) {
        col.col_ang_x = angles[a][0];
        col.col_ang_y = angles[a][1];

        for (ix = -2; ix <= 2; ix++) {
            for (iy = -2; iy <= 2; iy++) {
                for (iz = -2; iz <= 2; iz++) {
                    NJS_POINT3 pos_host;
                    NJS_POINT3 pos_dc;
                    Bool b_host;
                    Bool b_dc;
                    Bool p_host;
                    Bool p_dc;
                    int hc_host;
                    int hc_dc;

                    p0.pos = (NJS_POINT3){
                        col.col_pos.x + ((Float)ix * 4.2F),
                        col.col_pos.y + ((Float)iy * 4.2F) + TEST_HEIGHT,
                        col.col_pos.z + ((Float)iz * 4.2F),
                    };
                    test_history[1] = (NJS_POINT3){
                        p0.pos.x + 0.7F,
                        p0.pos.y - TEST_HEIGHT - 0.5F,
                        p0.pos.z - 1.1F,
                    };
                    test_history[2] = (NJS_POINT3){
                        p0.pos.x - 3.4F,
                        p0.pos.y - TEST_HEIGHT + 1.3F,
                        p0.pos.z + 3.8F,
                    };

                    history_calls = 0;
                    b_host = host_block_holds_player(&col);
                    hc_host = history_calls;
                    history_calls = 0;
                    b_dc = dc_block_holds_player(&col);
                    hc_dc = history_calls;
                    assert(b_host == b_dc);
                    assert(hc_host == hc_dc);

                    history_calls = 0;
                    p_host = host_plane_crossed_by_player(&col);
                    hc_host = history_calls;
                    history_calls = 0;
                    p_dc = dc_plane_crossed_by_player(&col);
                    hc_dc = history_calls;
                    assert(p_host == p_dc);
                    assert(hc_host == hc_dc);

                    /* Offset off the exact local == 0 symmetry planes so FP
                     * tie-breaking at 0 (+/-1e-7 vs 0) does not pick opposite
                     * faces of an equidistant center point. */
                    pos_host = (NJS_POINT3){
                        col.col_pos.x + (((Float)ix + 0.25F) * 2.1F),
                        col.col_pos.y + (((Float)iy - 0.15F) * 1.9F),
                        col.col_pos.z + (((Float)iz + 0.35F) * 2.3F),
                    };
                    pos_dc = pos_host;
                    b_host = host_push_out_of_block(&col, &pos_host);
                    b_dc = dc_push_out_of_block(&col, &pos_dc);
                    assert(b_host == b_dc);
                    assert(fabsf(pos_host.x - pos_dc.x) < 1e-4F);
                    assert(fabsf(pos_host.y - pos_dc.y) < 1e-4F);
                    assert(fabsf(pos_host.z - pos_dc.z) < 1e-4F);
                }
            }
        }
    }
}

static void test_snow_board_uncurl_and_respawn_kill(void)
{
    struct task stage = {0};
    struct task_work stage_work = {0};
    struct task board = {0};
    struct task_work board_work = {0};
    struct placement board_placement = {0};
    struct collision_work board_col = {0};
    struct collision_work player_col = {0};
    struct task_work p0_work = {0};
    struct task_motion p0_motion = {0};
    struct player p0_record = {0};

    stage.work = &stage_work;
    stage_task = &stage;
    player_work[0] = &p0_work;
    player_motion[0] = &p0_motion;
    player_records[0] = &p0_record;
    test_character = CHARACTER_SONIC;

    /* 1. Normal Act 1 -> Act 2 entry (ICECAP_BOARD_TAKEN clear): touching
     * snow_board while curled / charging Spin Dash must uncurl Sonic, clear
     * speed & SONIC_CHARGED, disable pad 0, and set ICECAP_BOARD_TAKEN. */
    board.work = &board_work;
    board.placement = &board_placement;
    board_placement.flags = (Sint16)(PLACEMENT_ACTIVE | PLACEMENT_LIVE);
    collision_init_calls = 0;
    placement_kill_calls = 0;
    task_kill_calls = 0;
    snow_board_step(&board);
    assert(collision_init_calls == 1);
    assert(placement_kill_calls == 0 && task_kill_calls == 0);
    assert(board.step != NULL && board.step != task_destroy);

    player_col.kind = COLLISION_PLAYER;
    board_col.flags = COLLISION_HIT;
    board_col.hit = &player_col;
    board_work.collision = &board_col;

    p0_work.mode = 4; /* SONIC_SPIN_CHARGE */
    p0_work.flags = PLAYER_BALL | PLAYER_GUARD | SONIC_CHARGED;
    p0_record.anim.action = 14; /* ACTION_SPIN */
    p0_record.speed = (NJS_VECTOR){5.0F, 0.0F, 0.0F};
    p0_motion.speed = (NJS_VECTOR){5.0F, 0.0F, 0.0F};

    pad_disabled_calls = 0;
    clear_speed_calls = 0;
    uncurl_calls = 0;
    board.step(&board);

    assert(pad_disabled_calls == 1);
    assert(clear_speed_calls == 1);
#if REGION > REGION_JAPAN
    assert(uncurl_calls == 1);
#endif
    assert(p0_work.mode == 2); /* SONIC_WALK */
    assert(p0_record.anim.action == 29); /* ACTION_UNCURL */
    assert((p0_work.flags & PLAYER_ATTACKING) == 0);
    assert((p0_work.flags & SONIC_CHARGED) == 0);
    assert(stage_work.flags == ICECAP_BOARD_TAKEN);

    /* 2. Touching snow_board while NOT curled leaves mode and anim.action
     * intact while still clearing SONIC_CHARGED and setting ICECAP_BOARD_TAKEN.
     */
    memset(&stage_work, 0, sizeof(stage_work));
    memset(&board_work, 0, sizeof(board_work));
    board_work.collision = &board_col;
    snow_board_step(&board);
    p0_work.mode = 1; /* SONIC_STAND */
    p0_work.flags = SONIC_CHARGED;
    p0_record.anim.action = 0; /* ACTION_STAND */
    board.step(&board);
    assert(p0_work.mode == 1);
    assert(p0_record.anim.action == 0);
    assert((p0_work.flags & SONIC_CHARGED) == 0);
    assert(stage_work.flags == ICECAP_BOARD_TAKEN);

    /* 3. Direct Act 2 start / respawn via icecap_act_start must set
     * ICECAP_BOARD_TAKEN on stage_task->work->flags (including on JP
     * NONMATCHING!), and snow_board_step must then placement_kill itself
     * immediately without initializing collision. */
    memset(&stage_work, 0, sizeof(stage_work));
    spawned_count = 0;
    test_stage_act = STAGE_ACT(STAGE_ICECAP, 2);
    icecap_act_start(&stage);
    assert(stage_work.mode == ICECAP_ACT2);
    assert((stage_work.flags & ICECAP_BOARD_TAKEN) != 0);

    memset(&board, 0, sizeof(board));
    memset(&board_work, 0, sizeof(board_work));
    board.work = &board_work;
    board.placement = &board_placement;
    board_placement.flags = (Sint16)(PLACEMENT_ACTIVE | PLACEMENT_LIVE);
    collision_init_calls = 0;
    placement_kill_calls = 0;
    task_kill_calls = 0;
    snow_board_step(&board);

    assert(placement_kill_calls == 1);
    assert(task_kill_calls == 0);
    assert(collision_init_calls == 0);
    assert(board.step == task_destroy);
    assert((board_placement.flags & (PLACEMENT_ACTIVE | PLACEMENT_LIVE)) == 0);
}

int main(void)
{
    test_plane_sphere_early_out_and_coplanar();
    test_block_sphere_early_out_alignment();
    test_rotated_planes_and_blocks_match_matrix_math();
    test_snow_board_uncurl_and_respawn_kill();
    return 0;
}
