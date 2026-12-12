/* Run an equipment change through gameplay and an event in both orders.
 * The translation of each posed matrix is its node's number. */
#include <assert.h>
#include <stdlib.h>
#include "draw/pose.h"
#include "player/player.h"
#include "player/weld.h"
#include "system/task.h"
#include "system/util.h"

NJS_MATRIX _unit_matrix_;
static int walks, pushes, depth, poses;
static Uint32 available = 4;
static Uint32 node;
static struct player player;
static struct task_work work;
static NJS_OBJECT root, foot, shoe, toe, light, tip, mouth;
static struct weld rows[35];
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

Bool pose_action(NJS_MATRIX *base, NJS_ACTION *a, Float frame, Uint32 count,
                 NJS_MATRIX *out)
{
    assert(a->object == &root && count == 4);
    poses++;
    return TRUE;
}

Bool pose_get_matrix(Uint32 index, NJS_MATRIX *out)
{
    assert(index < 4);
    if (index >= available) {
        return FALSE;
    }
    node = index;
    return TRUE;
}

Bool njPushMatrix(NJS_MATRIX *m)
{
    assert(!depth);
    depth++;
    pushes++;
    return TRUE;
}
Bool njPopMatrix(Uint32 n)
{
    assert(n == 1 && depth == 1);
    depth--;
    return TRUE;
}
void njCalcPoint(NJS_MATRIX *m, NJS_POINT3 *p, NJS_POINT3 *out)
{
    assert(depth == 1);
    *out = *p;
    out->x += node;
}
void njCalcVector(NJS_MATRIX *m, NJS_VECTOR *v, NJS_VECTOR *out)
{
    *out = *v;
}

/* No marker needs a seam's vertices or an inverse. */
void *heap_alloc(int size)
{
    abort();
}
void heap_free(void *mem)
{
    abort();
}
void njSetMatrix(NJS_MATRIX *a, NJS_MATRIX *b)
{
    abort();
}
void njMultiMatrix(NJS_MATRIX *a, NJS_MATRIX *b)
{
    abort();
}
Bool njInvertMatrix(NJS_MATRIX *m)
{
    abort();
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
    player_weld(0, &root, NULL, 0);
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
    assert(walks == 0 && !poses);
    step();
    assert(player.weld_point3.x == 3 && pushes == 1);
    player_rig_set_link(&foot.sibling, &light);
    event();
    assert(rows[29].node_a == 3 && rows[32].node_a == 0xff);
    assert(walks == 0 && pushes == 2);
    for (i = 0; i < 120; i++) {
        player_rig_set_link(&foot.sibling, &light);
        step();
        event();
    }
    assert(walks == 0 && pushes == 242);
    player_rig_set_link(&foot.sibling, &toe);
    step();
    assert(rows[29].node_a == 0xff && rows[32].node_a == 2);
    assert(player.weld_point3.x == 2 && walks == 0);
    available = 2;
    event();
    step();
    assert(pushes == 243);
    player.anim.weld_mode = PLAYER_WELD_FREE;
    event();
    assert(poses == 245);

    /* A shared child has the index of its first visit. Returning to
     * a sibling after walking that child still counts both visits. */
    root.child = &toe;
    rows[32].kind = WELD_TO_A;
    rows[32].object_b = &foot;
    player_bind_welds(1, rows);
    assert(rows[32].node_a == 1 && rows[32].node_b == 2);
    assert(walks == 0);
}

static void full_tree(void)
{
    static NJS_OBJECT nodes[128];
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
    assert(walks == 0);

    /* With no empty slot, resolve both ends by the general walk.
     * Remember the miss even on that path. */
    player_rig_set_link(&nodes[126].sibling, &nodes[127]);
    player_bind_welds(1, table);
    assert(table->node_a == 126 && table->node_b == 0xff);
    assert(walks == 2);
    player_bind_welds(1, table);
    assert(walks == 2);
    player_rig_set_link(&nodes[127].sibling, &mouth);
    player_bind_welds(1, table);
    assert(table->node_b == 128 && walks == 4);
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

int main(void)
{
    equipment();
    full_tree();
    pending_siblings();
    return 0;
}
