/* the lens flare: a task that draws a light's flare as the camera sees it */
#include <ninja.h>

#include "effect/flare.h"
#include "effect/lens.h"
#include "system/frame.h"
#include "system/task.h"
#include "system/task_desc.h"

static void flare_init(struct task *task, void *arg);
static void flare_step(struct task *task);

const struct task_desc flare_desc = {0,          TASK_WORK, flare_init,
                                     flare_step, NULL,      NULL};

struct task *flare_create(const NJS_POINT3 *pos)
{
    NJS_POINT3 at;

    at = *pos;
    return task_create_desc(4, &flare_desc, &at);
}

struct task *flare_setup(struct task *task)
{
    return task_apply_desc(task, &flare_desc, NULL);
}

static void flare_init(struct task *task, void *arg)
{
    NJS_POINT3 *pos = arg;

    if (pos != NULL) {
        task->work->pos = *pos;
    }
}

static void flare_step(struct task *task)
{
#ifdef NONMATCHING
    /* the flare has no callback, so the pass of a split frame, a frame of play
     * shown as two pictures, replays step 0's sprites for the second, each
     * where step 0's camera put it on the screen. step 1 draws the flare for
     * that picture where port.h's FRAME_DRAWS says, as its own camera sees the
     * light. its sprites are njDrawSprite2D's, drawn between present_untimed's
     * begin and end, and stand there for step 0's. where FRAME_DRAWS says not,
     * the pass replays step 0's sprites */
    if (FRAME_DRAWS()) {
        present_untimed(TRUE);
        lens_draw(&task->work->pos);
        present_untimed(FALSE);
    }
#else
    if (frame_step == 0) {
        lens_draw(&task->work->pos);
    }
#endif
}
