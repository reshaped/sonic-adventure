/* Run an equipment change through gameplay and an event in both orders.
 * The translation of each posed matrix is its node's number. */
#include <assert.h>
#include <stdlib.h>
#include <string.h>
#include "draw/pose.h"
#include "player/player.h"
#include "player/weld.h"
#include "system/task.h"
#include "system/util.h"

NJS_MATRIX _unit_matrix_;
static int walks, pushes, depth, poses;
static Uint32 available = 4;
static Uint32 node;
static Float current_tx;
static struct player player;
static struct task_work work;
static NJS_OBJECT root, foot, shoe, toe, light, tip, mouth;
static NJS_OBJECT *expected_root = &root;
static Uint32 expected_limit = 3;
static struct weld rows[35];
static NJS_MOTION motion;
static NJS_ACTION action;
static struct player_action actions[1];

static int find_node(NJS_OBJECT *base, NJS_OBJECT *object, int *next)
{
    for (; base != NULL; base = base->sibling) {
        int found;
        if (base == object) {
            return *next;
        }
        (*next)++;
        found = find_node(base->child, object, next);
        if (found >= 0) {
            return found;
        }
    }
    return -1;
}

int tree_node_index(NJS_OBJECT *base, NJS_OBJECT *object)
{
    int next = 0;
    walks++;
    return find_node(base, object, &next);
}

#ifndef REAL_POSE
Bool pose_action(NJS_MATRIX *base, NJS_ACTION *a, Float frame, Uint32 count,
                 NJS_MATRIX *out)
{
    assert(a->object == expected_root && count == expected_limit);
    poses++;
    return TRUE;
}

Bool pose_get_matrix(Uint32 index, NJS_MATRIX *out)
{
    assert(index <= expected_limit);
    if (index >= available) {
        return FALSE;
    }
    node = index;
    (*out)[3] = (Float)index;
    return TRUE;
}

#else
static int tracks;
void njTranslateV(NJS_MATRIX *m, NJS_VECTOR *v) { tracks++; }
void njTranslate(NJS_MATRIX *m, Float x, Float y, Float z) {}
void njRotateXYZ(NJS_MATRIX *m, Angle x, Angle y, Angle z) {}
void njScaleV(NJS_MATRIX *m, NJS_VECTOR *v) {}
void njScale(NJS_MATRIX *m, Float x, Float y, Float z) {}
void njGetMatrix(NJS_MATRIX *m) {}
Angle angle_difference(Angle a, Angle b) { return b - a; }
#endif

Bool njPushMatrix(NJS_MATRIX *m)
{
    if (m != NULL) {
        current_tx = (*m)[3];
    }
    depth++;
    pushes++;
    return TRUE;
}
Bool njPopMatrix(Uint32 n)
{
    assert(n == 1 && depth > 0);
    depth--;
    return TRUE;
}
void njCalcPoint(NJS_MATRIX *m, NJS_POINT3 *p, NJS_POINT3 *out)
{
    assert(m != NULL || depth == 1);
    *out = *p;
    out->x += m != NULL ? (*m)[3] : current_tx;
}
void njCalcVector(NJS_MATRIX *m, NJS_VECTOR *v, NJS_VECTOR *out)
{
    *out = *v;
}

#ifdef REAL_TASKS
void present_forget(struct task *task) {}
void present_run(struct task *task, void (*step)(struct task *)) { abort(); }
void collision_free(struct task_work *work) { abort(); }
void event_free(struct task_work *work) { abort(); }
Angle angle_difference(Angle from, Angle to) { abort(); }
Angle angle_unwrap(Angle from, Angle to) { abort(); }
int tree_list_nodes(NJS_OBJECT *base, NJS_OBJECT **nodes) { abort(); }

static void destroy_player(struct task *task)
{
    player_free(PLAYER_VARS(task->work)->player);
}
#else
static int allocated, limit;
void *heap_alloc(int size)
{
    if (allocated == limit) {
        return NULL;
    }
    allocated++;
    return malloc(size);
}
void heap_free(void *mem)
{
    allocated--;
    free(mem);
}
#endif
void njSetMatrix(NJS_MATRIX *a, NJS_MATRIX *b)
{
    if (a != NULL && b != NULL) {
        memcpy(a, b, sizeof(NJS_MATRIX));
    }
}
void njMultiMatrix(NJS_MATRIX *a, NJS_MATRIX *b)
{
    if (a != NULL) {
        (*a)[3] += (*b)[3];
    } else {
        assert(depth == 1);
        current_tx += (*b)[3];
    }
}
Bool njInvertMatrix(NJS_MATRIX *m)
{
    (*m)[3] = -(*m)[3];
    return TRUE;
}
Float njUnitVector(NJS_VECTOR *v)
{
    abort();
}

static void step(void)
{
    player_update_welds(&work, NULL, &player);
    assert(depth == 0);
}

static void event(void)
{
    player_weld(0, &root, &motion, 0);
    assert(depth == 0);
}

static void equipment(void)
{
    int i;

    root.sibling = &foot;
    foot.sibling = &shoe;
    shoe.sibling = &toe;
    light.sibling = &tip;
    action.object = &root;
    actions->action = &action;
    actions->nodes = 4;
    player_records[0] = &player;
    player.anim.actions = actions;
    player.anim.welds = rows;
    player.anim.weld_mode = PLAYER_WELD_MAKE;
    for (i = 0; i < 34; i++) {
        rows[i].base = &root;
    }
    rows[29].kind = rows[32].kind = WELD_MARK + 3;
    rows[29].object_a = &tip;
    rows[32].object_a = &toe;
    rows[33].kind = WELD_MARK + 4;
    rows[33].object_a = &mouth;
    event();
    assert(!poses);
    step();
    assert(!poses);
    step();
    assert(player.weld_point3.x == 3 && pushes == 1);
    player_rig_set_link(&foot.sibling, &light);
    event();
    assert(rows[29].node_a == 3 && rows[32].node_a == 0xff);
    assert(pushes == 2);
    int bound = walks;
    for (i = 0; i < 120; i++) {
        player_rig_set_link(&foot.sibling, &light);
        step();
        event();
    }
    assert(walks == bound && pushes == 242);
    player_rig_set_link(&foot.sibling, &toe);
    step();
    assert(rows[29].node_a == 0xff && rows[32].node_a == 2);
    assert(player.weld_point3.x == 2);
    available = 2;
    event();
    step();
    assert(pushes == 243);
    player.anim.weld_mode = PLAYER_WELD_FREE;
    event();
    assert(poses == 245);
    step();

    /* A shared child has the index of its first visit. Returning to
     * a sibling after walking that child still counts both visits. */
    root.child = &toe;
    rows[32].kind = WELD_TO_A;
    rows[32].object_b = &foot;
    player_bind_welds(1, rows);
    assert(rows[32].node_a == 1 && rows[32].node_b == 2);
}

static void full_tree(void)
{
    static NJS_OBJECT nodes[257];
    struct weld table[2] = {0};
    int i;

    for (i = 0; i < 126; i++) {
        nodes[i].sibling = &nodes[i + 1];
    }
    table->base = nodes;
    table->object_a = &nodes[126];
    table->object_b = &mouth;
    table->kind = WELD_BOTH;
    player_bind_welds(1, table);
    assert(table->node_a == 126 && table->node_b == 0xff);

    /* Keep a miss until the rig changes. */
    int bound = walks;
    player_bind_welds(1, table);
    assert(walks == bound);
    player_rig_set_link(&nodes[126].sibling, &mouth);
    player_bind_welds(1, table);
    assert(table->node_b == 127);
    for (i = 126; i < 256; i++) {
        nodes[i].sibling = &nodes[i + 1];
    }
    for (i = 0; i <= 256; i++) {
        player_rig_set_link(&table->object_a, &nodes[i]);
        player_bind_welds(1, table);
        assert(table->node_a == (i >= 255 ? 255 : i));
    }
}

/* Fill both ends of the scratch with a chain of children whose
 * siblings have to wait. Cross the limit with siblings still pending. */
static void pending_siblings(void)
{
    static NJS_OBJECT branch[80], leaf[80];
    static struct weld seams[81];
    int n;
    int i;

    for (n = 1; n <= 80; n++) {
        branch[n - 1].sibling = &leaf[n - 1];
        if (n > 1) {
            player_rig_set_link(&branch[n - 2].child, &branch[n - 1]);
        }
        seams[n - 1].kind = WELD_TO_A;
        seams[n - 1].base = branch;
        seams[n - 1].object_a = &branch[n - 1];
        seams[n - 1].object_b = &leaf[n - 1];
        player_bind_welds(2, seams);
        for (i = 0; i < n; i++) {
            assert(seams[i].node_a == i);
            assert(seams[i].node_b == 2 * n - i - 1);
        }
    }
}

#ifdef REAL_TASKS
static void suspend_player(int slot, int level, struct weld *table)
{
    struct task *task = task_create(TASK_WORK | TASK_MOTION, level, task_idle);
    struct player *record = heap_calloc(1, sizeof(*record));

    assert(task && record);
    player_tasks[slot] = task;
    player_work[slot] = task->work;
    player_motion[slot] = task->motion;
    player_records[slot] = record;
    PLAYER_VARS(task->work)->player = slot;
    task->motion->record = record;
    task->destructor = destroy_player;
    task->draw = task_idle;
    record->anim.welds = table;
    player_update_welds(task->work, task->motion, record);
    player_suspend(slot);
    assert(!task->step && !task->draw);
}

/* The train suspends the player before the field unloads. Only the last
 * owner restores the model, even when an act stop leaves level 7 alive. */
static void change_field(void)
{
    NJS_POINT3 points[2] = {{1}, {2}}, normals[2] = {{3}, {4}};
    NJS_MODEL models[2] = {{.points = points, .normals = normals},
                           {.points = points + 1, .normals = normals + 1}};
    NJS_OBJECT objects[2] = {{.model = models}, {.model = models + 1}};
    Uint16 indices[2] = {0};
    struct weld table[2] = {{objects, objects, objects + 1, 1, WELD_TO_A,
                             0, 0, NULL, indices}};
    NJS_POINT3 *saved;

    heap_init();
    task_init();
    suspend_player(0, 1, table);
    assert(table[0].vertices && table[0].vertices[2].x == 2);
    points[1].x = 9;
    task_destroy_all();
    assert(!player_tasks[0] && !table[0].vertices && points[1].x == 2);

    heap_init();
    task_init();
    suspend_player(0, 1, table);
    saved = table[0].vertices;
    assert(saved && saved[2].x == 2);
    points[1].x = 9;
    suspend_player(1, TASK_LEVEL_FIRST, table);
    task_destroy_levels_0_to_6();
    assert(!player_tasks[0] && player_tasks[1] && !player_tasks[1]->step);
    assert(table[0].vertices == saved && points[1].x == 9);
    player_resume(1);
    assert(player_tasks[1]->step == task_idle &&
           player_tasks[1]->draw == task_idle);
    task_destroy_all();
    assert(!player_tasks[1] && !table[0].vertices && points[1].x == 2);
}

static int tail_freed, replacement_freed;

static void free_tail(struct task *task) { tail_freed++; }
static void free_replacement(struct task *task) { replacement_freed++; }

static void replace_next(struct task *task)
{
    struct task *next = task->next;
    struct task *replacement;

    task_destroy(next);
    replacement = task_create(0, TASK_LEVEL_FIRST, task_idle);
    assert(replacement == next);
    replacement->destructor = free_replacement;
}

/* Reusing the next slot must neither skip the tail nor destroy the
 * replacement on a level that survives the act stop. */
static void reuse_during_stop(void)
{
    struct task *head, *middle, *tail;

    heap_init();
    task_init();
    tail = task_create(0, 1, task_idle);
    middle = task_create(0, 1, task_idle);
    head = task_create(0, 1, task_idle);
    assert(head && middle && tail);
    tail->destructor = free_tail;
    head->step = NULL;
    head->destructor = replace_next;
    task_destroy_levels_0_to_6();
    assert(tail_freed == 1 && replacement_freed == 0);
    task_destroy_all();
    assert(tail_freed == 1 && replacement_freed == 1);
}
#else
static void sharing(int first)
{
    NJS_POINT3 points[2] = {{1}, {2}}, normals[2] = {{3}, {4}};
    NJS_MODEL models[2] = {{.points = points, .normals = normals},
                           {.points = points + 1, .normals = normals + 1}};
    NJS_OBJECT objects[2] = {{.model = models}, {.model = models + 1}};
    Uint16 indices[2] = {0};
    struct weld table[3] = {{objects, objects, objects + 1, 1, WELD_TO_A,
                             0, 0, NULL, indices}};
    struct task_work slots[2] = {0};
    struct player records[2] = {0};
    int i;

    table[1] = table[0];
    limit = 1;
    records[0].anim.welds = table;
    player_update_welds(slots, NULL, records);
    assert(!allocated && !table[0].vertices &&
           records[0].anim.weld_mode != PLAYER_WELDING);
    limit = 2;
    for (i = 0; i < 2; i++) {
        PLAYER_VARS(&slots[i])->player = i;
        records[i].anim.welds = table;
        records[i].anim.weld_mode = PLAYER_WELD_MAKE;
        player_update_welds(&slots[i], NULL, &records[i]);
        assert(allocated == 2 && records[i].anim.weld_mode == PLAYER_WELDING);
        points[1].x = normals[0].x = 9;
    }
    for (i = 0; i < 2; i++) {
        int slot = i ^ first;
        records[slot].anim.weld_mode = PLAYER_WELD_FREE;
        player_update_welds(&slots[slot], NULL, &records[slot]);
        if (!i) {
            assert(allocated == 2 && table[0].vertices && points[1].x == 9);
        }
    }
    assert(!allocated && points[1].x == 2 && normals[0].x == 3);
}

/* Reproduce EV0026's cutscene finger swap + mouth stop while Sonic's normal
 * fingers are detached, then verify both SET_SONIC_FINGERS (rig link helper)
 * and event_reset_player (PLAYER_MODE_RESET defense-in-depth) rebind the
 * WELD_TO_A seam and WELD_MARK marker on the very next pose. */
static void cutscene_finger_swap(void)
{
    NJS_POINT3 hand_pt = {10.0F, 2.0F, -1.0F};
    NJS_VECTOR hand_nrm = {0.0F, 1.0F, 0.0F};
    NJS_POINT3 finger_pt = {99.0F, 99.0F, 99.0F};
    NJS_VECTOR finger_nrm = {1.0F, 0.0F, 0.0F};
    NJS_POINT3 ring_pt = {5.0F, 5.0F, 5.0F};
    NJS_VECTOR ring_nrm = {0.0F, 0.0F, 1.0F};
    NJS_MODEL hand_model = {.points = &hand_pt, .normals = &hand_nrm};
    NJS_MODEL finger_model = {.points = &finger_pt, .normals = &finger_nrm};
    NJS_MODEL ring_model = {.points = &ring_pt, .normals = &ring_nrm};
    NJS_OBJECT sonic_root = {0}, hand = {.model = &hand_model};
    NJS_OBJECT mount = {0}, fingers = {.model = &finger_model};
    NJS_OBJECT event_fingers = {0}, face = {0};
    NJS_OBJECT sonic_mouth = {0}, mouth_blend = {0};
    NJS_OBJECT unequipped_ring = {.model = &ring_model};
    Uint16 pair_indices[2] = {0, 0};
    struct weld table[5] = {
        {&sonic_root, &hand, &fingers, 1, WELD_TO_A, 0, 0, NULL, pair_indices},
        {&sonic_root, &fingers, NULL, 2, WELD_MARK, 0, 0, NULL, NULL},
        {&sonic_root, &sonic_mouth, NULL, 0, WELD_MARK + 4, 0, 0, NULL, NULL},
        {&sonic_root, &hand, &unequipped_ring, 1, WELD_TO_A, 0, 0, NULL,
         pair_indices},
        {NULL},
    };
    NJS_ACTION sonic_act = {&sonic_root, &motion};
    struct player_action sonic_actions[1] = {{&sonic_act, 6, 0, 0, 0, 0}};
    struct task_work slot_work = {0};
    struct player rec = {0};
    int bound;

    /* sonic_root(0) -> hand(1) [-> mount(2) -> fingers(3)]
     *               -> face(4) -> sonic_mouth(5) */
    sonic_root.child = &hand;
    hand.child = &mount;
    mount.sibling = &fingers;
    hand.sibling = &face;
    face.sibling = &sonic_mouth;

    expected_root = &sonic_root;
    expected_limit = 5;
    available = 6;
    limit = 4;
    PLAYER_VARS(&slot_work)->player = 0;
    player_work[0] = &slot_work;
    player_records[0] = &rec;
    rec.anim.actions = sonic_actions;
    rec.anim.welds = table;
    rec.anim.weld_mode = PLAYER_WELD_MAKE;

    /* Initial gameplay setup and first pose. */
    player_update_welds(&slot_work, NULL, &rec);
    assert(rec.anim.weld_mode == PLAYER_WELDING);
    assert(table[0].node_a == 1 && table[0].node_b == 3);
    assert(table[1].node_a == 3 && table[2].node_a == 5);
    assert(table[3].node_a == 1 && table[3].node_b == 0xff);
    player_update_welds(&slot_work, NULL, &rec);
    assert(finger_pt.x == 8.0F && finger_pt.y == 2.0F && finger_pt.z == -1.0F);
    assert(finger_nrm.x == 0.0F && finger_nrm.y == 1.0F &&
           finger_nrm.z == 0.0F);
    assert(rec.weld_point0.x == 3.0F);
    assert(rec.weld_axis0.x == 0.0F && rec.weld_axis0.y == 0.0F &&
           rec.weld_axis0.z == 1.0F);

    /* EV0026: Sonic talks (mouth_blend), then event_talk_stop restores
     * sonic_mouth via player_rig_set_link while SET_SONIC_FINGERS swaps in
     * event_fingers. */
    player_rig_set_link(&face.sibling, &mouth_blend);
    player_weld(0, &sonic_root, &motion, 0);
    assert(table[2].node_a == 0xff);

    player_rig_set_link(&face.sibling, &sonic_mouth);
    player_rig_set_link(&mount.sibling, &event_fingers);
    finger_pt = (NJS_POINT3){55.0F, 55.0F, 55.0F};
    finger_nrm = (NJS_VECTOR){-1.0F, 0.0F, 0.0F};
    rec.weld_point0 = (NJS_POINT3){-7.0F, -7.0F, -7.0F};
    rec.weld_axis0 = (NJS_VECTOR){-7.0F, -7.0F, -7.0F};

    /* Posing while detached safely skips 0xff finger rows without crashing. */
    player_weld(0, &sonic_root, &motion, 0);
    assert(table[0].node_a == 1 && table[0].node_b == 0xff);
    assert(table[1].node_a == 0xff && table[2].node_a == 5);
    assert(finger_pt.x == 55.0F && finger_nrm.x == -1.0F);
    assert(rec.weld_point0.x == -7.0F && rec.weld_axis0.z == -7.0F);

    /* Layer 1: restoring fingers via SET_SONIC_FINGERS (player_rig_set_link)
     * rebinds both WELD_TO_A and WELD_MARK on the very next player_weld. */
    player_rig_set_link(&mount.sibling, &fingers);
    player_weld(0, &sonic_root, &motion, 0);
    assert(table[0].node_a == 1 && table[0].node_b == 3);
    assert(table[1].node_a == 3);
    assert(finger_pt.x == 8.0F && finger_pt.y == 2.0F && finger_pt.z == -1.0F);
    assert(finger_nrm.x == 0.0F && finger_nrm.y == 1.0F &&
           finger_nrm.z == 0.0F);
    assert(rec.weld_point0.x == 3.0F && rec.weld_axis0.z == 1.0F);

    /* Layer 2 (defense-in-depth): even if a raw rig mutation bypassed
     * player_rig_set_link and cached 0xff on a mouth transition, resetting
     * the player at EVENT_END (PLAYER_MODE_RESET) forces fresh bindings. */
    mount.sibling = &event_fingers;
    player_rig_set_link(&face.sibling, &mouth_blend);
    player_weld(0, &sonic_root, &motion, 0);
    assert(table[0].node_b == 0xff && table[1].node_a == 0xff);

    finger_pt = (NJS_POINT3){77.0F, 77.0F, 77.0F};
    finger_nrm = (NJS_VECTOR){-1.0F, 0.0F, 0.0F};
    rec.weld_point0 = (NJS_POINT3){-9.0F, -9.0F, -9.0F};
    rec.weld_axis0 = (NJS_VECTOR){-9.0F, -9.0F, -9.0F};
    mount.sibling = &fingers;
    player_set_mode(0, PLAYER_MODE_RESET);
    player_weld(0, &sonic_root, &motion, 0);
    assert(table[0].node_a == 1 && table[0].node_b == 3);
    assert(table[1].node_a == 3);
    assert(finger_pt.x == 8.0F && finger_nrm.y == 1.0F);
    assert(rec.weld_point0.x == 3.0F && rec.weld_axis0.z == 1.0F);

    /* Normal gameplay keeps the unequipped 0xff row cached with zero walks. */
    bound = walks;
    player_update_welds(&slot_work, NULL, &rec);
    player_weld(0, &sonic_root, &motion, 0);
    assert(walks == bound && table[3].node_b == 0xff);

    rec.anim.weld_mode = PLAYER_WELD_FREE;
    player_update_welds(&slot_work, NULL, &rec);
    assert(!allocated && finger_pt.x == 99.0F && hand_pt.x == 10.0F);
}
#endif

int main(void)
{
#ifdef REAL_POSE
    NJS_MDATA2 data[4] = {0};
    NJS_MATRIX m;
    root.child = &foot;
    foot.sibling = &shoe;
    shoe.sibling = &toe;
    toe.sibling = &mouth;
    motion = (NJS_MOTION){data, 1, NJD_MTYPE_POS_0 | NJD_MTYPE_ANG_1, 2};
    action = (NJS_ACTION){&root, &motion};
    actions->action = &action;
    actions->nodes = 4;
    player_records[0] = &player;
    player.anim.actions = actions;
    player.anim.blend = &action;
    player.anim.welds = rows;
    rows[0].base = &root;
    rows[0].kind = WELD_MARK;
    rows[0].object_a = &mouth;
    step();
    step();
    assert(tracks == 4 && pose_get_count() == 4);
    player.anim.state = PLAYER_ANIM_BLENDING;
    step();
    assert(tracks == 8 && pose_get_count() == 4);
    event();
    assert(tracks == 12 && pose_get_matrix(3, &m) && !pose_get_matrix(4, &m));
    actions->nodes = 0;
    step();
    event();
    assert(tracks == 12);
#elif defined(REAL_TASKS)
    change_field();
    reuse_during_stop();
#else
    equipment();
    full_tree();
    pending_siblings();
    sharing(0);
    sharing(1);
    cutscene_finger_swap();
#endif
    return 0;
}
