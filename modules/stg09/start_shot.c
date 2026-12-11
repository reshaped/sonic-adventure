/* StartShot, the pinball tables' launcher, which sends player 0 flying down
 * the table at a random speed */
#include <ninja.h>
#include <stdlib.h>

#include "collision/collision.h"
#include "object/common.h"
#include "player/player.h"
#include "sound/sound.h"
#include "stg09/pinball.h"
#include "system/task.h"
#include "system/util.h"
#include "vmu/vibration.h"

#define SE_LAUNCH 248

static struct collision_shape start_shot_shape = {
    SHAPE_RECTANGLE,
    ATTACK(3),
    PUSH_FIRM(PUSH_ALL),
    {0.0F, 0.0F, 0.0F},
    8.0F,
    5.0F,
    5.0F,
    {0},
    0,
    NULL,
};

static void start_shot_destroy(struct task *task)
{
}

static void start_shot_run(struct task *task)
{
    struct task_work *work = task->work;
    NJS_VECTOR speed;
    Angle ang[3];

    if (work->collision->flags & COLLISION_HIT) {
        ang[0] = 0;
        ang[1] = NJM_DEG_ANG(180);
        ang[2] = 0;
        speed.x = work->scl.z + (rand() * work->scl.y * RAND_SCALE);
        speed.y = 0.0F;
        speed.z = 0.0F;
        player_send_flying(0, &speed, ang, 0);
        sound_play(SE_LAUNCH, 0, 0, 0);
        vibration_start(0, 4, 15, 0);
        casino_flags &= ~CASINO_UNK_100;
    }
    collision_register(work);
    object_clear_touch(work, NULL);
}

void start_shot_step(struct task *task)
{
    collision_init(task, &start_shot_shape, COLLISION_OBJECT, 1, 1);
    task->work->tick = 60;
    task->step = start_shot_run;
    task->destructor = start_shot_destroy;
}
