/* Run the Emerald Coast draw callbacks against draw_model. Keep the last
 * transform at submission so the test can also inspect the next pose. */
#include "sa_pc.h"
#include "stg01/bridge.c"
#include "stg01/pier.c"

int frame_step, frame_later_draws;
Bool event_skipping;
NJS_OBJECT beach_bridge_end_0_object, beach_bridge_end_1_object;
NJS_OBJECT beach_bridge_plank_object, beach_bridge_joint_object;

struct calls {
    int binds, pushes, pops, translations, rotations, trees, models, records;
    NJS_VECTOR drawn;
    Angle x, y;
    NJS_VECTOR next;
    int untimed;
} calls;

Bool texture_set_stage(void)
{
    calls.binds++;
    return TRUE;
}

Bool njPushMatrix(NJS_MATRIX *m)
{
    calls.pushes++;
    return TRUE;
}

Bool njPopMatrix(Uint32 n)
{
    calls.pops += n;
    return TRUE;
}

void njTranslateV(NJS_MATRIX *m, NJS_VECTOR *v)
{
    calls.translations++;
    calls.drawn = *v;
}

void njTranslate(NJS_MATRIX *m, Float x, Float y, Float z)
{
    calls.translations++;
}

void njRotateX(NJS_MATRIX *m, Angle angle)
{
    calls.rotations++;
    calls.x = angle;
}

void njRotateY(NJS_MATRIX *m, Angle angle)
{
    calls.rotations++;
    calls.y = angle;
}

void njRotateZ(NJS_MATRIX *m, Angle angle)
{
    calls.rotations++;
}

void draw_tree(NJS_OBJECT *object)
{
    calls.trees++;
}

void present_untimed(int begin)
{
    calls.untimed += begin ? 1 : -1;
}

Int present_record(enum present_kind kind, const void *what, Int count, Int a,
                   Float pri, Uint32 attr)
{
    calls.records++;
    return TRUE;
}

sa_result sa_present_live(sa_engine *engine, const sa_draw_live *draw)
{
    calls.models++;
    return SA_OK;
}

void coast(int step, int later, int skip, int part)
{
    static struct task task;
    static struct task_work work;
    static struct piece_motion motion;
    static NJS_OBJECT piece;

    frame_step = step;
    frame_later_draws = later;
    event_skipping = skip;
    task.work = &work;
    work.pos.x = 10;
    work.pos.y = 20;
    work.pos.z = 30;
    work.ang.x = 100;
    work.ang.y = 200;
    work.ang.z = 300;
    work.submode = PIECE_SHOWN;
    switch (part) {
    case 0:
        task.motion = (struct task_motion *)&motion;
        PIECE(&work)->part = &piece;
        work.mode = PIECE_FLY;
        motion.speed.x = 3;
        motion.speed.y = 4;
        motion.speed.z = 5;
        motion.spin_x = 11;
        motion.spin_y = 17;
        beach_pier_piece_step(&task);
        calls.next = work.pos;
        break;
    case 1:
        beach_pier_draw(&task);
        break;
    case 2:
        beach_bridge_draw(&task);
        break;
    case 3:
    case 4:
        work.submode = part == 3 ? PIECE_SHOWN : PIECE_HIDDEN;
        END_VARS(&work)->object = &piece;
        beach_bridge_end_draw(&task);
        break;
    case 5:
    case 6:
        work.submode = part == 5 ? PIECE_SHOWN : PIECE_HIDDEN;
        beach_bridge_plank_draw(&task);
        break;
    }
}
