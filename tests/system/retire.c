/* tasks left in a module that another overwrites, src/system/task.c */
#include <stdio.h>

#include "collision/collision.h"
#include "event/event.h"
#include "system/task.h"

static int overwritten;
static int made;
static int destroyed;
static int stale;
static int replayed;
static int kept;

void present_run(struct task *task, void (*step)(struct task *task))
{
    step(task);
}
void present_draw(struct task *task, void (*draw)(struct task *task))
{
    if (draw != NULL) {
        draw(task);
    }
}
/* a null destructor leaves the task's draws to replay */
void present_forget(struct task *task)
{
    replayed += task->destructor == NULL;
}

void collision_free(struct task_work *work)
{
    (void)work;
}
void event_free(struct task_work *work)
{
    (void)work;
}

/* a leftover's step, draw and destructor */
static void module_code(struct task *task)
{
    stale += overwritten;
    destroyed += task->step == task_destroy;
}

static struct task *leftover(int level)
{
    struct task *task = task_create(TASK_WORK, level, module_code);

    task->draw = module_code;
    task->destructor = module_code;
    made++;
    return task;
}

/* a destructor that makes another leftover, on a level already searched */
static void spawn(struct task *task)
{
    (void)task;
    leftover(0);
}

static void resident_step(struct task *task)
{
    kept += overwritten;
    task_step_children(task);
}

static void load_step(struct task *task)
{
    const Uint8 *start = (const Uint8 *)module_code;

    (void)task;
    if (!overwritten) {
        task_retire_range(start, start + 1);
        overwritten = 1;
    }
}

int main(void)
{
    struct task *resident;
    int i;

    heap_init();
    task_init();
    /* a level steps its newest first: a leftover, the load, a leftover, then
     * the resident */
    resident = task_create(TASK_WORK, 5, resident_step);
    leftover(5);
    task_create(TASK_WORK, 5, load_step);
    leftover(5);
    leftover(2);
    task_kill(leftover(6));
    /* the module holds one callback of each of these */
    task_create(TASK_WORK, 6, module_code)->destructor = spawn;
    task_create(TASK_WORK, 6, task_idle)->destructor = module_code;
    made++;
    task_create_child(TASK_WORK, task_idle, resident)->draw = module_code;
    for (i = 0; i < 4; i++) {
        task_step_all();
        task_draw_all();
    }
    if (stale != 0 || replayed != 0 || destroyed != made || kept != 4) {
        printf("%d stale calls, %d replayed, %d of %d destroyed, "
               "%d of the resident's 4 steps\n",
               stale, replayed, destroyed, made, kept);
        return 1;
    }
    return 0;
}
