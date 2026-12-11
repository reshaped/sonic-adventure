/* the props the object list names: each one's shapes and UV tables, and its
 * step, which starts it with one of helpers.h's starts */
#include <ninja.h>

#include "collision/collision.h"
#include "sound/sound.h"
#include "stg09/casino.h"
#include "stg09/helpers.h"
#include "stg09/props.h"
#include "system/task.h"

extern NJS_OBJECT light_a_object;
extern NJS_OBJECT light_b_object;
extern NJS_OBJECT fk_a_object;
extern NJS_OBJECT fk_b_object;
extern NJS_OBJECT slotisu_object;
extern NJS_OBJECT dento_object;
extern NJS_OBJECT flower_a_object;
extern NJS_OBJECT flower_b_object;
extern NJS_OBJECT saku_object;
extern NJS_OBJECT taru_object;
extern NJS_OBJECT hako_object;
extern NJS_OBJECT gbox_object;
extern NJS_OBJECT gomi_b_object;
extern NJS_ACTION gomi_b_action;
extern NJS_OBJECT gomi_r_object;
extern NJS_ACTION gomi_r_action;
extern NJS_OBJECT rlt_object;
extern NJS_OBJECT yukh_object;
extern NJS_MESHSET yukh_meshsets[];
extern NJS_OBJECT rlti_object;
extern NJS_MESHSET rlti_meshsets[3];
extern NJS_OBJECT kb_b_object;
extern NJS_MESHSET kb_b_meshsets[3];
extern NJS_OBJECT kb_r_object;
extern NJS_MESHSET kb_r_meshsets[3];
extern NJS_OBJECT kb_1_object;
extern NJS_MESHSET kb_1_meshsets[];
extern NJS_OBJECT kb_2_object;
extern NJS_MESHSET kb_2_meshsets[];
extern NJS_OBJECT kb_3_object;
extern NJS_MESHSET kb_3_meshsets[];
extern NJS_OBJECT kb_4_object;
extern NJS_MESHSET kb_4_meshsets[];
extern NJS_OBJECT tdenki_object;
extern NJS_MESHSET tdenki_meshsets[];
extern NJS_OBJECT sdfuti_r_object;
extern NJS_MESHSET sdfuti_r_meshsets[2];
extern NJS_OBJECT sdfuti_b_object;
extern NJS_MESHSET sdfuti_b_meshsets[2];
extern NJS_OBJECT map2f_object;
extern NJS_OBJECT cfo_object;
extern NJS_MATERIAL cfo_materials[5];
extern NJS_OBJECT mizu_a_object;
extern NJS_MESHSET mizu_a_meshsets[2];
extern NJS_OBJECT mizu_b_object;
extern NJS_MESHSET mizu_b_meshsets[];
extern NJS_OBJECT sy_a_object;
extern NJS_OBJECT sy_b_object;
extern NJS_OBJECT shwrl_object;
extern NJS_OBJECT shwhd_object;
extern NJS_OBJECT neokab_object;
extern NJS_MESHSET neokab_meshsets[2];

static struct collision_shape flower_a_shape = {
    SHAPE_RECTANGLE,
    0,
    PUSH_ALL | PUSH_FIRM(PUSH_ALL),
    {0.0F, 3.0F, 0.0F},
    5.0F,
    3.0F,
    11.0F,
    {0},
    0,
    NULL,
};
static struct collision_shape flower_b_shape = {
    SHAPE_RECTANGLE,
    0,
    PUSH_ALL | PUSH_FIRM(PUSH_ALL),
    {0.0F, -0.5F, 0.0F},
    5.0F,
    3.25F,
    16.0F,
    {0},
    0,
    NULL,
};
static struct collision_shape saku_shapes[2] = {
    {
        SHAPE_CYLINDER2,
        0,
        PUSH_ALL | PUSH_FIRM(PUSH_ALL),
        {0.0F, 6.1F, 0.0F},
        1.5F,
        23.0F,
        0.0F,
        {0, 0, NJM_DEG_ANG(90)},
        0,
        NULL,
    },
    {
        SHAPE_RECTANGLE,
        0,
        PUSH_ALL | PUSH_FIRM(PUSH_ALL),
        {0.0F, 2.3F, 0.0F},
        22.5F,
        2.3F,
        0.1F,
        {0},
        0,
        NULL,
    },
};
static struct collision_shape taru_shape = {
    SHAPE_CYLINDER,
    0,
    PUSH_ALL | PUSH_FIRM(PUSH_ALL),
    {0.0F, 6.6F, 0.0F},
    5.4F,
    6.6F,
    0.0F,
    {0},
    0,
    NULL,
};
static struct collision_shape dat_0cb142bc = {
    SHAPE_CYLINDER,
    0,
    PUSH_ALL | PUSH_FIRM(PUSH_ALL),
    {0.0F, -1.5F, 0.0F},
    2.0F,
    3.5F,
    0.0F,
    {0},
    0,
    NULL,
};
static struct collision_shape hako_shape = {
    SHAPE_RECTANGLE,
    0,
    PUSH_ALL | PUSH_FIRM(PUSH_ALL),
    {0.0F, 7.5F, 0.0F},
    7.0F,
    7.5F,
    10.0F,
    {0},
    0,
    NULL,
};
static struct collision_shape gbox_shape = {
    SHAPE_RECTANGLE,
    0,
    PUSH_ALL | PUSH_FIRM(PUSH_ALL),
    {0.0F, 7.5F, 0.0F},
    7.0F,
    7.5F,
    10.0F,
    {0},
    0,
    NULL,
};
static struct collision_shape gomi_b_shape = {
    SHAPE_RECTANGLE,
    0,
    PUSH_ALL | PUSH_FIRM(PUSH_ALL),
    {0.0F, 5.0F, 0.0F},
    3.0F,
    5.0F,
    2.0F,
    {0},
    0,
    NULL,
};
static struct collision_shape gomi_r_shape = {
    SHAPE_RECTANGLE,
    0,
    PUSH_ALL | PUSH_FIRM(PUSH_ALL),
    {0.0F, 5.0F, 0.0F},
    3.0F,
    5.0F,
    2.0F,
    {0},
    0,
    NULL,
};
static struct collision_shape kb_shape = {
    SHAPE_RECTANGLE,
    0,
    PUSH_ALL | PUSH_FIRM(PUSH_ALL),
    {0.0F, 0.0F, 0.6814999F},
    27.0F,
    19.0F,
    0.80849994F,
    {0},
    0,
    NULL,
};
static struct collision_shape sy_shapes[2] = {
    {
        SHAPE_RECTANGLE,
        0,
        PUSH_ALL | PUSH_FIRM(PUSH_ALL),
        {0.0F, 7.0F, 1.5F},
        20.0F,
        7.0F,
        1.5F,
        {0},
        0,
        NULL,
    },
    {
        SHAPE_RECTANGLE2,
        0,
        PUSH_ALL | PUSH_FIRM(PUSH_ALL),
        {0.0F, 3.43F, 4.45F},
        20.0F,
        3.43F,
        4.45F,
        {NJM_DEG_ANG(20), 0, 0},
        0,
        NULL,
    },
};
static struct collision_shape shwrl_shape = {
    SHAPE_CAPSULE,
    0,
    PUSH_ALL | PUSH_FIRM(PUSH_ALL),
    {0.0F, 0.1F, 1.5F},
    1.8F,
    0.0F,
    0.0F,
    {0},
    0,
    NULL,
};
static struct collision_shape shwhd_shape = {
    SHAPE_CAPSULE,
    0,
    PUSH_ALL | PUSH_FIRM(PUSH_ALL),
    {0.0F, 0.0F, 2.35F},
    1.5F,
    1.15F,
    0.0F,
    {NJM_DEG_ANG(90), 0, 0},
    0,
    NULL,
};
static struct collision_shape slotisu_shape = {
    SHAPE_CAPSULE,
    0,
    PUSH_ALL | PUSH_FIRM(PUSH_ALL),
    {0.19999981F, 4.5F, 0.405F},
    4.5F,
    12.499999F,
    2.495F,
    {0, 0, NJM_DEG_ANG(90)},
    0,
    NULL,
};
static struct collision_shape dento_shape = {
    SHAPE_CAPSULE,
    0,
    PUSH_ALL | PUSH_FIRM(PUSH_ALL),
    {1.6999999F, 35.0F, 0.0F},
    10.0F,
    25.0F,
    0.0F,
    {0},
    0,
    NULL,
};
static struct collision_shape sdfuti_shape = {
    SHAPE_RECTANGLE,
    0,
    PUSH_ALL | PUSH_FIRM(PUSH_ALL),
    {0.0F, 28.0F, 0.0F},
    5.0F,
    28.0F,
    5.0F,
    {0},
    0,
    NULL,
};
static struct collision_shape map2f_shape = {
    SHAPE_RECTANGLE,
    0,
    PUSH_ALL | PUSH_FIRM(PUSH_ALL),
    {0.0F, 0.0F, 1.0F},
    23.0F,
    26.0F,
    1.0F,
    {0},
    0,
    NULL,
};
static struct texture_swap cfo_swaps[8] = {
#include "stg09/prop_steps/cfo_swaps.inc"
};
static struct uv_shift yukh_shifts[3] = {
#include "stg09/prop_steps/yukh_shifts.inc"
};
static struct uv_shift rlti_shifts[9] = {
#include "stg09/prop_steps/rlti_shifts.inc"
};
static struct uv_shift kb_b_shifts[6] = {
#include "stg09/prop_steps/kb_b_shifts.inc"
};
static struct uv_shift kb_r_shifts[6] = {
#include "stg09/prop_steps/kb_r_shifts.inc"
};
static struct uv_shift kb_1_shifts[1] = {
#include "stg09/prop_steps/kb_1_shifts.inc"
};
static struct uv_shift kb_2_shifts[1] = {
#include "stg09/prop_steps/kb_2_shifts.inc"
};
static struct uv_shift kb_3_shifts[1] = {
#include "stg09/prop_steps/kb_3_shifts.inc"
};
static struct uv_shift kb_4_shifts[1] = {
#include "stg09/prop_steps/kb_4_shifts.inc"
};
static struct uv_shift tdenki_shifts[1] = {
#include "stg09/prop_steps/tdenki_shifts.inc"
};
static struct uv_shift sdfuti_r_shifts[3] = {
#include "stg09/prop_steps/sdfuti_r_shifts.inc"
};
static struct uv_shift sdfuti_b_shifts[3] = {
#include "stg09/prop_steps/sdfuti_b_shifts.inc"
};
static struct uv_scroll mizu_a_scrolls[2] = {
#include "stg09/prop_steps/mizu_a_scrolls.inc"
};
static struct uv_scroll mizu_b_scrolls[1] = {
#include "stg09/prop_steps/mizu_b_scrolls.inc"
};
static struct uv_shift neokab_shifts[6] = {
#include "stg09/prop_steps/neokab_shifts.inc"
};

void light_a_step(struct task *task)
{
    scaled_zxy_prop_start(task, &light_a_object);
}

void light_b_step(struct task *task)
{
    scaled_zxy_prop_start(task, &light_b_object);
}

void fk_a_step(struct task *task)
{
    world_prop_start(task, &fk_a_object);
}

void fk_b_step(struct task *task)
{
    world_prop_start(task, &fk_b_object);
}

void slotisu_step(struct task *task)
{
    ranged_prop_start(250.0F * 250.0F, task, &slotisu_object, &slotisu_shape,
                      1);
}

void dento_step(struct task *task)
{
    ranged_scaled_solid_prop_start(task, 400.0F * 400.0F, &dento_object,
                                   &dento_shape, 1);
}

void flower_a_step(struct task *task)
{
    ranged_prop_start(400.0F * 400.0F, task, &flower_a_object, &flower_a_shape,
                      1);
}

void flower_b_step(struct task *task)
{
    ranged_prop_start(400.0F * 400.0F, task, &flower_b_object, &flower_b_shape,
                      1);
}

void flower_al_step(struct task *task)
{
    unlit_prop_start(task, 400.0F * 400.0F, &flower_a_object, &flower_a_shape,
                     1);
}

void flower_bl_step(struct task *task)
{
    unlit_prop_start(task, 400.0F * 400.0F, &flower_b_object, &flower_b_shape,
                     1);
}

void saku_step(struct task *task)
{
    ranged_prop_start(400.0F * 400.0F, task, &saku_object, saku_shapes, 2);
}

void taru_step(struct task *task)
{
    ranged_prop_start(400.0F * 400.0F, task, &taru_object, &taru_shape, 1);
}

void hako_step(struct task *task)
{
    ranged_prop_start(400.0F * 400.0F, task, &hako_object, &hako_shape, 1);
}

void gbox_step(struct task *task)
{
    ranged_prop_start(400.0F * 400.0F, task, &gbox_object, &gbox_shape, 1);
}

void gomi_b_step(struct task *task)
{
    pushed_prop_start(task, &gomi_b_object, &gomi_b_shape, &gomi_b_action);
}

void gomi_r_step(struct task *task)
{
    pushed_prop_start(task, &gomi_r_object, &gomi_r_shape, &gomi_r_action);
}

void rlt_step(struct task *task)
{
    spin_prop_start(task, &rlt_object, 364);
}

void yukh_step(struct task *task)
{
    shift_prop_start(task, &yukh_object, yukh_shifts, 1, 3);
}

void rlti_step(struct task *task)
{
    shift_prop_start(task, &rlti_object, rlti_shifts, 3, 3);
}

void kb_b_step(struct task *task)
{
    shift_world_prop_start(task, &kb_b_object, kb_b_shifts, 2, 3);
}

void kb_r_step(struct task *task)
{
    shift_world_prop_start(task, &kb_r_object, kb_r_shifts, 2, 3);
}

void kb_1_step(struct task *task)
{
    shift_solid_prop_start(task, &kb_1_object, &kb_shape, 1, kb_1_shifts, 1, 1);
}

void kb_2_step(struct task *task)
{
    shift_solid_prop_start(task, &kb_2_object, &kb_shape, 1, kb_2_shifts, 1, 1);
}

void kb_3_step(struct task *task)
{
    shift_solid_prop_start(task, &kb_3_object, &kb_shape, 1, kb_3_shifts, 1, 1);
}

void kb_4_step(struct task *task)
{
    shift_solid_prop_start(task, &kb_4_object, &kb_shape, 1, kb_4_shifts, 1, 1);
}

void tdenki_step(struct task *task)
{
    shift_prop_start(task, &tdenki_object, tdenki_shifts, 1, 1);
}

void sdfuti_r_step(struct task *task)
{
    shift_solid_prop_start(task, &sdfuti_r_object, &sdfuti_shape, 1,
                           sdfuti_r_shifts, 1, 3);
}

void sdfuti_b_step(struct task *task)
{
    shift_solid_prop_start(task, &sdfuti_b_object, &sdfuti_shape, 1,
                           sdfuti_b_shifts, 1, 3);
}

void map2f_step(struct task *task)
{
    ranged_scaled_solid_prop_start(task, 600.0F * 600.0F, &map2f_object,
                                   &map2f_shape, 1);
}

void cfo_step(struct task *task)
{
    swap_turn_prop_start(task, &cfo_object, cfo_swaps, 8, 1);
}

void mizu_a_step(struct task *task)
{
    scroll_sound_prop_start(task, &mizu_a_object, mizu_a_scrolls, 2, SE_SHOWER);
}

void mizu_b_step(struct task *task)
{
    scroll_sound_prop_start(task, &mizu_b_object, mizu_b_scrolls, 1, SE_SHOWER);
}

void sy_a_step(struct task *task)
{
    ranged_prop_start(400.0F * 400.0F, task, &sy_a_object, sy_shapes, 2);
}

void sy_b_step(struct task *task)
{
    ranged_prop_start(400.0F * 400.0F, task, &sy_b_object, sy_shapes, 2);
}

void shwrl_step(struct task *task)
{
    ranged_prop_start(250.0F * 250.0F, task, &shwrl_object, &shwrl_shape, 1);
}

void shwhd_step(struct task *task)
{
    ranged_prop_start(250.0F * 250.0F, task, &shwhd_object, &shwhd_shape, 1);
}

void neokab_step(struct task *task)
{
    shift_prop_start(task, &neokab_object, neokab_shifts, 2, 3);
}
