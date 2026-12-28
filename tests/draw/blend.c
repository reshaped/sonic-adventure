/* blends out of a scaled motion, src/draw/motion.c */
#include <stdio.h>
#include <stdlib.h>

#include "draw/motion.h"
#include "system/task.h"
#include "system/util.h"

#define FRAME 15.0F

static NJS_OBJECT node;

void *heap_alloc(int size)
{
    return malloc(size);
}
void *heap_calloc(int count, int size)
{
    return calloc(count, size);
}
void heap_free(void *block)
{
    free(block);
}
int tree_list_nodes(NJS_OBJECT *root, NJS_OBJECT **nodes)
{
    nodes[0] = root;
    return 1;
}
Angle angle_difference(Angle from, Angle to)
{
    return (Sint16)(to - from);
}
Angle angle_unwrap(Angle from, Angle to)
{
    (void)from;
    return to;
}

static int blend(NJS_MKEY_F *scales, Uint32 count)
{
    NJS_MKEY_F places[] = {{0, {0}}, {20, {20.0F}}};
    NJS_MKEY_A angles[] = {{0, {0}}, {10, {1000}}, {20, {2000}}};
    NJS_MDATA3 data = {{places, angles, scales}, {2, 3, count}};
    NJS_MOTION keys = {0};
    NJS_ACTION action = {&node, &keys};
    struct motion_entry entries[] = {{&action, 1, MOTION_POSED, 0, 0.25F, 1.0F},
                                     {&action, 1, MOTION_POSED, 0, 0.25F, 1.0F}};
    struct task_work work = {0};
    struct motion *motion = motion_create(&work, sizeof(*motion));
    NJS_MDATA3 *made;
    int good;
    int i;

    keys.mdata = &data;
    keys.nbFrame = 21;
    keys.type = NJD_MTYPE_POS_0 | NJD_MTYPE_ANG_1 | NJD_MTYPE_SCL_2;
    keys.inp_fn = 3;
    motion->actions = entries;
    for (i = 0; i < 8; i++) {
        motion_step(&work, motion);
    }
    motion->frame = FRAME;
    motion->wanted = 1;
    motion_step(&work, motion);
    made = motion->blend->motion->mdata;
    good = ((NJS_MKEY_F *)made->p[0])->key[0] == 15.0F &&
           ((NJS_MKEY_A *)made->p[1])->key[0] == 1500;
    motion->state = MOTION_FREE;
    motion_step(&work, motion);
    heap_free(motion);
    return good;
}

int main(void)
{
    NJS_MKEY_F scale = {0, {1.0F, 1.0F, 1.0F}};

    if (!blend(NULL, 0) || !blend(&scale, 1)) {
        puts("the blend leaves from another frame");
        return 1;
    }
    return 0;
}
