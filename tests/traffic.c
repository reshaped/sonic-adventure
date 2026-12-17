#include <assert.h>
#include "group.c"

NJS_OBJECT traffic_car_object, police_car_object, taxi_object,
    parked_car_object;
NJS_MODEL traffic_car_solid_model, police_car_solid_model, taxi_solid_model,
    parked_car_solid_model;
NJS_ACTION traffic_car_action, police_car_action, taxi_action,
    parked_car_action;
Uint8 event_flags[FLAG_COUNT];
static struct task cars[6];
static struct task_work works[6], camera;
static NJS_OBJECT objects[6];
static int mask, requested, missing, held, live, killed;
struct task_work *camera_work = &camera;

static void car_init(struct task *task)
{
    assert(0);
}
Bool placement_editing(struct task *task)
{
    return FALSE;
}
Uint16 stage_get_stage_act(void)
{
    return 0;
}
void task_step_children(struct task *task)
{
}
void task_kill(struct task *task)
{
    killed++;
}
int sound_play_held(int se, int id, int priority, int volume)
{
    return ++held;
}
int sound_play_for(int se, int id, int priority, int volume, int updates)
{
    return 0;
}
void sound_stop(int se)
{
    held--;
}
NJS_OBJECT *world_object_alloc(void)
{
    if (missing == requested) {
        return NULL;
    }
    live++;
    return &objects[requested - 1];
}
void world_object_free(NJS_OBJECT *object)
{
    live--;
}

struct task *task_create_child(Uint16 flags, void (*step)(struct task *),
                               struct task *parent)
{
    int i = requested++;
    if (mask & (1 << i)) {
        return NULL;
    }
    cars[i] = (struct task){.work = &works[i], .next = parent->child};
    return parent->child = &cars[i];
}

void task_destroy_children(struct task *task)
{
    while (task->child) {
        struct task *child = task->child;
        if (child->destructor) {
            child->destructor(child);
        }
        task->child = child->next;
    }
}

int main(void)
{
    for (int road = 0; road < 2; road++) {
        int n = traffic_groups[road].count;
        for (int fault = (1 << n) + n - 1; fault >= 0; fault--) {
            struct task_work work = {.mode = road};
            struct task group = {.work = &work};
            mask = fault < (1 << n) ? fault : 0;
            missing = mask || !fault ? 0 : fault - (1 << n) + 1;
            requested = killed = 0;
            traffic_init(&group);
            if (fault) {
                assert(killed && !group.child && !TRAFFIC(&work)->car);
            } else {
                assert(!killed && held == 1 && live == n &&
                       event_flags[FLAG_TRAFFIC]);
                for (int i = 0; i < 2 * n; i++) {
                    traffic_step(&group);
                }
                assert(TRAFFIC(&work)->car == group.child);
                group.destructor(&group);
            }
            assert(!live && !held && !event_flags[FLAG_TRAFFIC]);
        }
    }
    return 0;
}
