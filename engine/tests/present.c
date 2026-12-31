/* the split frame, src/system/present.c, on a host with a game of the test's
 * own, in the style of engine/tests/pace.c. it includes present.c whole, as
 * engine/tests/native_mesh.c includes ../native/mesh.c, so it reads the
 * split's statics too. each case makes its tasks, runs frames until one
 * shows both pictures, and checks what the two pictures of the frames after
 * show of each task: its draws, and the work the last of them found, its
 * pose, the nine words of its ang, pos and scl, and its tick, timer and
 * vars among it. it checks too what that draw read of a record outside the
 * work, which a task names by present_read, and how often each step stops
 * timer 1. engine-test runs this, and tests/test_present.py builds it again
 * for make test. it returns 0, or prints the case and line of the first
 * check that fails and returns 1 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include <kamui.h>
#include <kmistat.h>
#include <ninja.h>
#include <shinobi.h>

#include "system/port.h"

/* Mach-O names a section by a segment and a section, so port.h's two macros,
 * which name ELF sections for tools/ld.py, name none here. port.h's guard
 * keeps its own definitions from coming back */
#undef LINKED_LAST
#define LINKED_LAST(name)
#undef LINKED_LAST_DATA
#define LINKED_LAST_DATA(name)
/* timer 1's start register is a byte of the test's: present.c guards its own
 * definition with #ifndef TSTR, as engine/dc/owner.c guards WORD. each read
 * and write present.c makes of it counts in timer_touches */
static Uint8 timer_register;
static long timer_touches;
static Uint8 *timer_touched(void)
{
    timer_touches++;
    return &timer_register;
}
#define TSTR (*timer_touched())
/* present.c's memcpy is the test's copy_watched, which holds timer 1 stopped
 * across present_found's keep of a block and present_read's. string.h may
 * give memcpy as a macro of its own */
static void *copy_watched(void *to, const void *from, size_t bytes);
#undef memcpy
#define memcpy(to, from, bytes) copy_watched(to, from, bytes)
/* the code present.c takes for 1ST_READ.BIN's, which no module's unload
 * takes: all but unloaded, an emit a case takes for a module's. present.c
 * guards its own definition with #ifndef RESIDENT */
static const void *unloaded;
#define RESIDENT(code) ((const void *)(code) != unloaded)
/* poison every 32-byte line store_take or keep_draw claims with MOVCA.L,
 * matching SH-4 hardware where the line's previous bytes are arbitrary */
#define PRESENT_CLAIM_LINE(addr) __builtin_memset((addr), 0xa5, HELD_LINE)
/* main.h declares the game's main, which returns nothing */
#define main game_main
#include "system/present.c"
#undef main
#undef memcpy
#undef PRESENT_CLAIM_LINE

/* what present.c reads of Ninja, Kamui and the game */
static NJS_MATRIX stack[2];
static NJS_MATRIX current;
NJS_MATRIX *_nj_base_matrix_ptr_ = &stack[0];
NJS_MATRIX *_nj_current_matrix_ptr_ = &stack[0];
Sint32 _stack_size_;
Int _nj_calc_polygon_, _nj_calc_vertex_, _nj_draw_polygon_;
KMVERTEXCONTEXT _nj_context_[NJD_CONTEXT_MAX];
Uint32 _nj_ctx_color_mode_[NJD_CONTEXT_MAX];
struct tagKMVERTEXCONTEXT *_nj_current_ctx_ = &_nj_context_[0];
Uint32 *_nj_color_mode_ = &_nj_ctx_color_mode_[0];
Uint32 _nj_control_3d_flag_, _nj_constant_attr_and_, _nj_constant_attr_or_;
NJS_ARGB _nj_constant_material_;
NJS_TEXLIST *_nj_current_texlist;
Uint32 _nj_current_texture, _nj_current_texture_bank;
NJS_VIEW view;
NJS_VIEW *_nj_view_ = &view;
NJS_MATRIX _nj_view_matrix_;
Uint32 _nj_vsync_count_, _nj_wait_vsync_out_;
unsigned long _rnext;
volatile struct kmi_device_extension kmiDeviceExtension;
struct kmi_interrupt_statistics kmiIntStatisticData;
Sint32 camera_action_state;
struct task_work *camera_work;
Bool draw_off;
volatile int frame_countdown;
int frame_step;
struct task *player_tasks[PLAYER_COUNT];
struct player *player_records[PLAYER_COUNT];
Uint32 port_draws_sent, port_sprites_sent;
Int port_pillarbox, port_wide_cover;
Int port_split_wanted;
Float port_wide_anchor;
int texture_queue_count;

/* the game of the test's own. it has one task more than marks has slots, so
 * that two of them share a bit of candidates */
#define FAKES (MARKS_SLOTS + 1)
/* the most tasks a case makes from fakes' first entry on, which case_full
 * does */
#define FULL_TASKS (REWIND_MOST + 8)
/* the words of a task's block */
#define BLOCK_WORDS 8
/* a task, with its records. other is the task its step writes, kills, runs or
 * remakes. flag, kind and moves are what its step takes it for. record is
 * where its draw reads outside its work, or null: its block, as a rule. bytes
 * is how much of the record its draw names by present_read */
struct fake {
    struct task task;
    struct task_work work;
    struct task_motion motion;
    struct fake *other;
    int flag;
    int kind;
    int moves;
    Uint32 *record;
    Uint32 bytes;
    Uint32 block[BLOCK_WORDS];
};
static struct fake fakes[FAKES];
static int fake_count;
#define FAKE(task) ((struct fake *)(task))
#define ID(fake) ((int)((fake) - fakes))
static struct player player_record;
static NJS_MODEL model;
/* syTmrGetCount's clock, which each step moves on by STEP_COUNTS */
static Uint32 clock_now;
#define STEP_COUNTS 10
/* TSTR as a step finds it: timer 1 runs */
#define TIMER_RUNS (STR1 | 0x01)
/* the line of the first fault a step or a callback found since the case
 * began, or 0. the case's next check returns it */
static int fault;
#define HOLD(test)                                                             \
    do {                                                                       \
        if (!(test) && fault == 0) {                                           \
            fault = __LINE__;                                                  \
        }                                                                      \
    } while (0)
/* what each picture of the frame running showed of each task: the draws it
 * made, and the pose of the last. x and y are its pos.x and pos.y. pose is
 * its ang, pos and scl in the work's order, an angle as a Float. work is the
 * whole work as the last draw the task itself made found it: a replayed draw
 * carries its matrix alone. block is the first two words of the task's
 * record as that draw read them. picture 0 is step 0's. picture 1 is the
 * later steps' and the pass's. a split frame's flip parts the two, and
 * picture_now holds each draw to its side of the flip. a frame that shows
 * one picture makes no flip, and that picture shows both */
struct shown {
    int draws;
    Float x;
    Float y;
    Float pose[POSE_WORDS];
    struct task_work work;
    Uint32 block[2];
};
static struct shown seen[2][FAKES];
/* what each picture showed of each task's njDrawSprite3D sprites, and of its
 * njDrawSprite2D sprites: the draws, the pos.x the last one carried, a
 * replayed one's too, and for the njDrawSprite2D sprites, where the last
 * came in the frame's order of them */
struct sprite_shown {
    int draws;
    Float x;
    int order;
};
static struct sprite_shown sprites_seen[2][FAKES];
static struct sprite_shown flats_seen[2][FAKES];
/* the njDrawSprite2D sprites the frame running has drawn */
static int flats_drawn;
/* each picture's shadows: their count, and the pos.x of the last */
static int shadows_seen[2];
static Float shadow_x[2];
/* each picture's 2D polygons: their count, and the alpha of the last one's
 * first point, as a fade's quad carries its level */
static int quads_seen[2];
static int quad_alpha[2];
/* present.c's flips, and the frame running's. later_drawn is TRUE once the
 * frame running has drawn for picture 1 */
static int flips;
static int frame_flips;
static int later_drawn;
/* the reads and writes of TSTR each root's present_run made on each step of
 * the frame running */
static long touches[3][FAKES];
/* the case's call after each step's present_step, or null */
static void (*probe)(int step);
/* the case's call after each step's tasks, ahead of its present_step, as the
 * stage loops draw outside every task, or null */
static void (*loose)(int step);
/* the case's call between the pass and the frame's end, or null */
static void (*after_pass)(void);

/* the picture a draw made now belongs to. a draw of picture 0 comes ahead of
 * the frame's flip, and kmFlipFrameBuffer finds none of picture 1's ahead of
 * it */
static int picture_now(void)
{
    int later = frame_redrawing || frame_step != 0;

    HOLD(later || frame_flips == 0);
    later_drawn |= later;
    return later;
}

/* count a draw whose matrix is m, as model_draw fills one */
static void note(const Float *m)
{
    struct shown *shown = &seen[picture_now()][(int)m[14]];

    shown->draws++;
    shown->x = m[12];
    shown->y = m[13];
    shown->pose[0] = m[0];
    shown->pose[1] = m[1];
    shown->pose[2] = m[2];
    shown->pose[3] = m[12];
    shown->pose[4] = m[13];
    shown->pose[5] = m[3];
    shown->pose[6] = m[4];
    shown->pose[7] = m[5];
    shown->pose[8] = m[6];
}

/* count an njDrawSprite3D sprite whose matrix is m, as sprite_draw fills
 * one */
static void sprite_note(const Float *m)
{
    struct sprite_shown *shown = &sprites_seen[picture_now()][(int)m[14]];

    shown->draws++;
    shown->x = m[12];
}

/* count an njDrawSprite2D sprite, whose place carries its task and that
 * task's pos.x, as flat_draw fills one */
static void flat_note(const NJS_SPRITE *flat)
{
    struct sprite_shown *shown = &flats_seen[picture_now()][(int)flat->p.x];

    shown->draws++;
    shown->x = flat->p.y;
    shown->order = ++flats_drawn;
}

/* a draw as draw_model makes one: recorded, then sent. the current matrix
 * carries the task and the nine words of its pose, as a model's carries its
 * place, so a replayed draw carries them too. the draw reads the task's
 * record, where it has one */
static void model_draw(struct task *task)
{
    struct shown *shown = &seen[picture_now()][ID(FAKE(task))];

    current[0] = (Float)task->work->ang.x;
    current[1] = (Float)task->work->ang.y;
    current[2] = (Float)task->work->ang.z;
    current[3] = task->work->pos.z;
    current[4] = task->work->scl.x;
    current[5] = task->work->scl.y;
    current[6] = task->work->scl.z;
    current[12] = task->work->pos.x;
    current[13] = task->work->pos.y;
    current[14] = (Float)ID(FAKE(task));
    if (!present_record(PRESENT_MODEL, &model, 0, 0, 0.0F, 0)) {
        return;
    }
    port_draws_sent++;
    note(current);
    shown->work = *task->work;
    if (FAKE(task)->record != NULL) {
        memcpy(shown->block, FAKE(task)->record, sizeof(shown->block));
    }
}

/* a draw gated to step 0 by the game's own test, as gear_1_draw's is */
static void gated_draw(struct task *task)
{
    if (frame_step == 0) {
        model_draw(task);
    }
}

/* a draw with no gate but draw_model's own */
static void ungated_draw(struct task *task)
{
    if (!FRAME_DRAWS()) {
        return;
    }
    present_untimed(TRUE);
    model_draw(task);
    present_untimed(FALSE);
}

/* a callback that writes its work and takes a random number in the pass,
 * which the pass must put back */
static void scribble_draw(struct task *task)
{
    gated_draw(task);
    if (frame_redrawing) {
        task->work->pos.x = 999.0F;
        task->work->scl.z = 999.0F;
        task->work->mode = 99;
        task->work->timer = 99;
        task->work->vars.l[1] = 99;
        _rnext = _rnext * 1103515245 + 12345;
    }
}

/* each step runs with timer 1 running, and moves the clock */
static void stepped(void)
{
    HOLD(timer_register == TIMER_RUNS);
    clock_now += STEP_COUNTS;
}

/* draws, then moves. draw_bump_step's task turns, as the gear does */
static void draw_move_step(struct task *task)
{
    stepped();
    gated_draw(task);
    task->work->pos.x += 1.0F;
}

/* moves, then draws */
static void move_draw_step(struct task *task)
{
    stepped();
    task->work->pos.x += 1.0F;
    gated_draw(task);
}

/* moves x, draws, then moves y: its pose changes on both sides of its draw */
static void mixed_step(struct task *task)
{
    stepped();
    task->work->pos.x += 1.0F;
    gated_draw(task);
    task->work->pos.y += 1.0F;
}

/* counts, draws, then moves: only words outside the pose change before the
 * draw, as the rocket's timer does */
static void count_draw_move_step(struct task *task)
{
    stepped();
    task->work->timer++;
    gated_draw(task);
    task->work->pos.x += 1.0F;
}

/* draws and moves nothing itself: a cube a player holds */
static void draw_step(struct task *task)
{
    stepped();
    gated_draw(task);
    task->work->vars.l[0]++;
}

/* draws, then sinks: the box Big holds */
static void draw_fall_step(struct task *task)
{
    stepped();
    gated_draw(task);
    task->work->pos.y -= 3.0F;
}

/* the holder: it steps ahead of what it holds, and puts it at its hands */
static void hold_step(struct task *task)
{
    stepped();
    task->work->pos.x += 1.0F;
    FAKE(task)->other->work.pos.x = 100.0F + task->work->pos.x;
    FAKE(task)->other->work.pos.y = 50.0F;
}

/* moves another task's y, after that task's step */
static void nudge_step(struct task *task)
{
    stepped();
    FAKE(task)->other->work.pos.y += 10.0F;
}

/* the lift: it draws, runs its child, rises, then puts the child on itself,
 * as the handle lift places its handle */
static void lift_step(struct task *task)
{
    struct task *child;

    stepped();
    gated_draw(task);
    for (child = task->child; child != NULL; child = child->next) {
        present_run(child, child->step);
    }
    task->work->pos.y += 1.0F;
    for (child = task->child; child != NULL; child = child->next) {
        child->work->pos.y = task->work->pos.y + 10.0F;
    }
}

/* the train: it draws nothing and runs its children, which move themselves,
 * as the cargo train's cars do. with flag set it then places each child, as
 * a parent that carries its children does */
static void train_step(struct task *task)
{
    struct task *child;

    stepped();
    task->work->pos.y += 1.0F;
    for (child = task->child; child != NULL; child = child->next) {
        present_run(child, child->step);
        if (FAKE(task)->flag) {
            child->work->pos.y = task->work->pos.y;
        }
    }
}

/* draws, then rises. with flag set it moves player 0 by hand too, as the
 * handle lift's player_set_position and the rocket's grip do */
static void rise_step(struct task *task)
{
    stepped();
    gated_draw(task);
    task->work->pos.y += 1.0F;
    if (FAKE(task)->flag && player_tasks[0] != NULL) {
        player_tasks[0]->work->pos.y += 1.0F;
    }
}

/* a parent that rises and places its child before it runs it, then draws */
static void carry_first_step(struct task *task)
{
    struct task *child;

    stepped();
    task->work->pos.y += 1.0F;
    for (child = task->child; child != NULL; child = child->next) {
        child->work->pos.y = task->work->pos.y + 10.0F;
        present_run(child, child->step);
    }
    gated_draw(task);
}

/* draws by draw_model's gate alone, then moves */
static void ungated_step(struct task *task)
{
    stepped();
    ungated_draw(task);
    task->work->pos.x += 1.0F;
}

/* kills its other on step 1, after that task's step */
static void kill_step(struct task *task)
{
    stepped();
    if (frame_step == 1 && FAKE(task)->flag) {
        FAKE(task)->other->task.step = task_destroy;
        FAKE(task)->flag = FALSE;
    }
}

/* draws and moves. with flag set to a step, it deletes itself on that step,
 * as a step that calls task_destroy on its own task does */
static void delete_step(struct task *task)
{
    stepped();
    gated_draw(task);
    task->work->pos.x += 1.0F;
    if (FAKE(task)->flag == frame_step + 1) {
        task_destroy(task);
    }
}

/* makes a task that moves and then draws in its other's slot, once that is
 * free */
static void remake_step(struct task *task)
{
    struct fake *slot = FAKE(task)->other;

    stepped();
    if (slot->task.step == NULL) {
        memset(&slot->work, 0, sizeof(slot->work));
        slot->work.pos.x = 500.0F;
        slot->task.work = &slot->work;
        slot->task.step = move_draw_step;
        slot->task.draw = gated_draw;
    }
}

/* draws and moves. with flag 1 it changes its mode after step 1's move, and
 * with flag 2 after step 0's */
static void mode_step(struct task *task)
{
    stepped();
    gated_draw(task);
    task->work->pos.x += 1.0F;
    if (FAKE(task)->flag != 0 && FAKE(task)->flag == 2 - frame_step) {
        task->work->mode++;
        FAKE(task)->flag = 0;
    }
}

/* draws and moves. with flag 1 it takes another step for its own after
 * step 0's move, and with flag 2 after step 1's, as a task that changes
 * what it does by its step does */
static void swap_step(struct task *task)
{
    stepped();
    gated_draw(task);
    task->work->pos.x += 1.0F;
    if (FAKE(task)->flag == frame_step + 1) {
        task->step = draw_move_step;
    }
}

/* draws and moves, and turns its mode from 1 to 2 or back on each step, as a
 * task that blinks does */
static void flip_step(struct task *task)
{
    stepped();
    gated_draw(task);
    task->work->pos.x += 1.0F;
    task->work->mode ^= 3;
}

/* draws its other by name, a present_run of a draw, as the snow trail keys
 * a flake's first draw to the flake. with flag set it does so on the later
 * steps alone, where gated_draw draws nothing */
static void other_draw_step(struct task *task)
{
    stepped();
    if (!FAKE(task)->flag || frame_step != 0) {
        present_run(&FAKE(task)->other->task, gated_draw);
    }
}

/* draws, moves, then draws again: its second draw shows the moved pose */
static void draw_move_draw_step(struct task *task)
{
    stepped();
    gated_draw(task);
    task->work->pos.x += 1.0F;
    gated_draw(task);
}

/* draws, places a shadow and moves. with flag set it places the shadow after
 * it moves, where the shadow stands for the moved pose */
static void shadow_step(struct task *task)
{
    static const struct shadow_place place;

    stepped();
    gated_draw(task);
    if (!FAKE(task)->flag) {
        present_shadow(&place);
    }
    task->work->pos.x += 1.0F;
    if (FAKE(task)->flag) {
        present_shadow(&place);
    }
}

/* draws, and moves only while flag is set: a platform that waits, then
 * goes */
static void wait_step(struct task *task)
{
    stepped();
    gated_draw(task);
    if (FAKE(task)->flag) {
        task->work->pos.x += 1.0F;
    }
}

/* draws and moves, and keeps a pointer where another kind of task keeps an
 * angle, to a record it takes anew each step */
static void pointer_step(struct task *task)
{
    stepped();
    gated_draw(task);
    task->work->pos.x += 1.0F;
    task->work->ang.x =
        (Angle)(0x8c400000 + ((Uint32)task->work->ang.x & 0xffff) + 32);
}

/* the camera's task: it draws, and with flag set it moves on the later
 * steps alone, as a path camera's pose reaches camera_work. with kind set
 * it also turns ang.y by 0x60 so halfway interpolation crosses wrap */
static void camera_step(struct task *task)
{
    stepped();
    gated_draw(task);
    if (frame_step != 0 && FAKE(task)->flag) {
        task->work->pos.x += 1.0F;
        if (FAKE(task)->kind) {
            task->work->ang.y = (Angle)((task->work->ang.y + 0x60) & 0xffff);
        }
    }
}

/* one step's change to a word of task's pose: a turn of an angle, or a unit
 * of a place or a scale */
#define TURN_UNIT 0x100
static void pose_bump(struct task *task, int word)
{
    struct task_work *work = task->work;
    Angle *const turns[] = {&work->ang.x, &work->ang.y, &work->ang.z};
    Float *const places[] = {&work->pos.x, &work->pos.y, &work->pos.z,
                             &work->scl.x, &work->scl.y, &work->scl.z};

    if (word < 3) {
        *turns[word] += TURN_UNIT;
    } else {
        *places[word - 3] += 1.0F;
    }
}

/* draws, then changes the one word of its pose that flag names. with flag 2,
 * ang.z, it is the gear, which turns and never moves */
static void draw_bump_step(struct task *task)
{
    stepped();
    gated_draw(task);
    pose_bump(task, FAKE(task)->flag);
}

/* changes the word flag names, draws, then changes the word after it: its
 * pose changes on both sides of its draw */
static void bump_draw_bump_step(struct task *task)
{
    stepped();
    pose_bump(task, FAKE(task)->flag);
    gated_draw(task);
    pose_bump(task, (FAKE(task)->flag + 1) % POSE_WORDS);
}

/* draws, then moves 16 along x: a float 50,000,000 out counts by fours */
static void draw_stride_step(struct task *task)
{
    stepped();
    gated_draw(task);
    task->work->pos.x += 16.0F;
}

/* draws and moves, with a word in its ang.x that it changes once. with flag
 * 1 its step 1 step leaves an angle there, and with flag 2 an address of
 * RAM by P2's view */
static void pointer_once_step(struct task *task)
{
    stepped();
    gated_draw(task);
    task->work->pos.x += 1.0F;
    if (frame_step == 1 && FAKE(task)->flag == 1) {
        task->work->ang.x = 0x100;
    } else if (frame_step == 1 && FAKE(task)->flag == 2) {
        task->work->ang.x = (Angle)0xac400020;
    }
}

/* draws, places its shadow where it stands, then moves, on every step, as a
 * task whose step calls shadow_update does */
static void shadow_each_step(struct task *task)
{
    struct shadow_place place;

    stepped();
    gated_draw(task);
    memset(&place, 0, sizeof(place));
    place.pos = task->work->pos;
    present_shadow(&place);
    task->work->pos.x += 1.0F;
}

/* the family: it draws, runs its children and rises, and places none: each
 * child moves itself beside it. with flag set it takes its callback on step
 * 1, after its children's steps */
static void family_step(struct task *task)
{
    struct task *child;

    stepped();
    gated_draw(task);
    for (child = task->child; child != NULL; child = child->next) {
        present_run(child, child->step);
    }
    task->work->pos.y += 1.0F;
    if (frame_step == 1 && FAKE(task)->flag) {
        task->draw = gated_draw;
    }
}

/* draws nothing, and runs each child's step runs_first times on step 0 and
 * runs_later times on each later step */
static int runs_first, runs_later;
static void runner_step(struct task *task)
{
    struct task *child;
    int runs = frame_step == 0 ? runs_first : runs_later;
    int i;

    stepped();
    for (child = task->child; child != NULL; child = child->next) {
        for (i = 0; i < runs; i++) {
            present_run(child, child->step);
        }
    }
}

static struct fake *make_child(struct fake *parent,
                               void (*step)(struct task *task),
                               void (*draw)(struct task *task), Float x);

/* the lift, which makes its handle inside its step on the step flag names,
 * 1 for step 0 */
static void spawn_lift_step(struct task *task)
{
    struct task *child;

    stepped();
    gated_draw(task);
    if (FAKE(task)->flag == frame_step + 1) {
        make_child(FAKE(task), draw_step, gated_draw, 0.0F);
        FAKE(task)->flag = 0;
    }
    for (child = task->child; child != NULL; child = child->next) {
        present_run(child, child->step);
    }
    task->work->pos.y += 1.0F;
    for (child = task->child; child != NULL; child = child->next) {
        child->work->pos.y = task->work->pos.y + 10.0F;
    }
}

/* gives its other a child on step 1, with flag set */
static void adopt_step(struct task *task)
{
    stepped();
    if (FAKE(task)->flag && frame_step == 1) {
        make_child(FAKE(task)->other, draw_step, gated_draw, 0.0F);
        FAKE(task)->flag = 0;
    }
}

/* with flag set, on step 0 it deletes its other and makes a task that draws
 * and then moves in the slot. it then draws that task by name, with flag 1,
 * or runs its step, with flag 2 */
static void replace_step(struct task *task)
{
    struct fake *slot = FAKE(task)->other;

    stepped();
    if (FAKE(task)->flag && frame_step == 0) {
        task_destroy(&slot->task);
        memset(&slot->work, 0, sizeof(slot->work));
        slot->work.mode = 1;
        slot->work.pos.x = 500.0F;
        slot->task.work = &slot->work;
        slot->task.step = draw_move_step;
        slot->task.draw = gated_draw;
        if (FAKE(task)->flag == 1) {
            present_run(&slot->task, gated_draw);
        } else {
            present_run(&slot->task, slot->task.step);
        }
        FAKE(task)->flag = 0;
    }
}

/* draws itself, draws its other by name, then moves, as a player whose step
 * sprays a flake does */
static void self_other_step(struct task *task)
{
    stepped();
    gated_draw(task);
    present_run(&FAKE(task)->other->task, gated_draw);
    task->work->pos.x += 1.0F;
}

/* neither draws nor moves */
static void idle_step(struct task *task)
{
    (void)task;
    stepped();
}

/* draws, runs its other's step, moves, and with flag set draws again. its
 * other's step may delete it, or draw it by name */
static void outer_step(struct task *task)
{
    stepped();
    gated_draw(task);
    present_run(&FAKE(task)->other->task, FAKE(task)->other->task.step);
    if (task->work == NULL) {
        return;
    }
    task->work->pos.x += 1.0F;
    if (FAKE(task)->flag) {
        gated_draw(task);
    }
}

/* draws and moves. with flag set to a step, it deletes its other there, 1
 * for step 0 */
static void assassin_step(struct task *task)
{
    stepped();
    gated_draw(task);
    task->work->pos.x += 1.0F;
    if (FAKE(task)->flag == frame_step + 1) {
        task_destroy(&FAKE(task)->other->task);
        FAKE(task)->flag = 0;
    }
}

/* with flag set, on step 1 it gives its other another step that draws and
 * then moves, after that task's own */
static void restep_step(struct task *task)
{
    stepped();
    if (FAKE(task)->flag && frame_step == 1) {
        FAKE(task)->other->task.step = count_draw_move_step;
        FAKE(task)->flag = FALSE;
    }
}

/* the fields of the wider set, by number: a work's timer, its tick, and the
 * three words of its vars from F_VARS on */
enum { F_TIMER, F_TICK, F_VARS, FIELDS = F_VARS + 3 };

/* one step's count in the field of task's work that field names */
static void field_bump(struct task *task, int field)
{
    struct task_work *work = task->work;

    if (field == F_TIMER) {
        work->timer++;
    } else if (field == F_TICK) {
        work->tick++;
    } else {
        work->vars.l[field - F_VARS]++;
    }
}

/* the count in that field of work */
static int field_of(const struct task_work *work, int field)
{
    if (field == F_TIMER) {
        return work->timer;
    }
    if (field == F_TICK) {
        return work->tick;
    }
    return work->vars.l[field - F_VARS];
}

/* draws, then counts in the field flag names, and its pose stands: the spin
 * tube, which turns by its timer, and the gate, which slides by a word of
 * its vars */
static void draw_count_step(struct task *task)
{
    stepped();
    gated_draw(task);
    field_bump(task, FAKE(task)->flag);
}

/* draws, then moves and counts in each field. it changes its id and its
 * flags too, which share their words with the tick and the timer */
static void draw_all_step(struct task *task)
{
    int field;

    stepped();
    gated_draw(task);
    task->work->pos.x += 1.0F;
    for (field = 0; field < FIELDS; field++) {
        field_bump(task, field);
    }
    task->work->flags += 3;
    task->work->id += 5;
}

/* counts in its timer, draws, then counts in a word of its vars. with flag
 * set it moves after the draw too */
static void count_draw_count_step(struct task *task)
{
    stepped();
    task->work->timer++;
    gated_draw(task);
    task->work->vars.l[0]++;
    if (FAKE(task)->flag) {
        task->work->pos.x += 1.0F;
    }
}

/* draws, counts, draws again, then moves: its second draw finds the count
 * changed and the pose unmoved */
static void draw_count_draw_step(struct task *task)
{
    stepped();
    gated_draw(task);
    task->work->timer++;
    gated_draw(task);
    task->work->pos.x += 1.0F;
}

/* draws, then counts in its timer, with a word in its vars that kind names.
 * with kind 0 the word stands. with kind 1 it is another address of RAM each
 * step. with kind 2 it is an address of RAM and a count by turns. with kind
 * 3 it is a count 16 on each step. with kind 4 the word stands, and the
 * task's ang.x is another address of RAM each step, as pointer_step's is.
 * with flag set the task moves too */
static void vars_word_step(struct task *task)
{
    struct task_work *work = task->work;
    Uint32 word = (Uint32)work->vars.l[1];

    stepped();
    gated_draw(task);
    work->timer++;
    if (FAKE(task)->kind == 1) {
        word = 0x8c400000 + ((word + 32) & 0xffff);
    } else if (FAKE(task)->kind == 2) {
        word = RAM_WORD(word) ? (Uint32)work->timer : 0xac400020;
    } else if (FAKE(task)->kind == 3) {
        word += 16;
    } else if (FAKE(task)->kind == 4) {
        work->ang.x = (Angle)(0x8c400000 + ((Uint32)work->ang.x & 0xffff) + 32);
    }
    work->vars.l[1] = (Sint32)word;
    if (FAKE(task)->flag) {
        work->pos.x += 1.0F;
    }
}

/* draws, then counts in its timer, and moves where moves is set. with flag 1
 * it changes a state after step 1's count, and with flag 2 after step 0's:
 * its submode with kind 0, and its mode with kind 1. with kind 2 its submode
 * turns on each step, as a gate's does that opens and shuts by turns */
static void state_step(struct task *task)
{
    struct task_work *work = task->work;

    stepped();
    gated_draw(task);
    work->timer++;
    if (FAKE(task)->moves) {
        work->pos.x += 1.0F;
    }
    if (FAKE(task)->kind == 2) {
        work->submode ^= 1;
    } else if (FAKE(task)->flag != 0 && FAKE(task)->flag == 2 - frame_step) {
        if (FAKE(task)->kind == 0) {
            work->submode++;
        } else {
            work->mode++;
        }
        FAKE(task)->flag = 0;
    }
}

/* a callback that writes every byte of its work in the pass, and takes a
 * random number */
static void scrawl_draw(struct task *task)
{
    gated_draw(task);
    if (frame_redrawing) {
        memset(task->work, 0xa5, sizeof(struct task_work));
        _rnext = _rnext * 1103515245 + 12345;
    }
}

/* the sai: its step draws a jet whose material goes by its tick, then counts
 * the tick. with flag set it moves ahead of the draw, as a sai that drives
 * does. its callback draws the jet the last step drew, as sai_draw does: by
 * the tick before the frame's last, or by the work's own where
 * present_rewound says the pass gave it. jets holds the tick each picture's
 * jet went by, and asked what present_rewound answered. bystander is a task
 * the callback isn't drawing, or null */
static int jets[2];
static int asked;
static const struct task *bystander;
static void jet_draw(struct task *task)
{
    struct task_work *work = task->work;
    int back;

    if (frame_redrawing) {
        asked = present_rewound(task);
        HOLD(!present_rewound(bystander));
        back = !asked;
        work->tick -= back;
        jets[1] = work->tick;
        work->tick += back;
    }
    gated_draw(task);
}
static void jet_step(struct task *task)
{
    stepped();
    /* no step is given an earlier work */
    HOLD(!present_rewound(task));
    if (FAKE(task)->flag) {
        task->work->pos.x += 1.0F;
    }
    if (frame_step == 0) {
        jets[0] = task->work->tick;
    }
    gated_draw(task);
    task->work->tick++;
}

/* a callback that keeps what present_rewound answers it in the pass, for
 * the first ASKERS tasks */
#define ASKERS 16
static int answers[ASKERS];
static void asking_draw(struct task *task)
{
    if (frame_redrawing) {
        answers[ID(FAKE(task))] = present_rewound(task);
    }
    gated_draw(task);
}

/* a step run by name: no step finds present_rewound TRUE */
static void ask_step(struct task *task)
{
    HOLD(!present_rewound(task));
}

/* TRUE on the steps where task's step calls present_plain: each with kind 1,
 * the later ones with kind 2, and step 0 with kind 3 */
static int plain_now(const struct task *task)
{
    int kind = FAKE(task)->kind;

    return kind == 1 || (kind == 2 && frame_step != 0) ||
           (kind == 3 && frame_step == 0);
}

/* asks for the frame's last work on the steps plain_now names, then draws,
 * moves and counts */
static void plain_step(struct task *task)
{
    stepped();
    if (plain_now(task)) {
        present_plain();
        /* the call puts timer 1 back as it found it */
        HOLD(timer_register == TIMER_RUNS);
    }
    gated_draw(task);
    task->work->pos.x += 1.0F;
    task->work->timer++;
}

/* the Sky Deck shell: it draws by draw_model's gate alone, then moves, and
 * keeps where it moved to in a record outside its work, as the shell keeps
 * its trail's newest point. the record here is its motion's speed.x. heads
 * holds the trail's head each picture's draw found, for the first
 * TRAIL_TASKS tasks */
#define TRAIL_TASKS 16
static Float heads[2][TRAIL_TASKS];
static void trail_draw(struct task *task)
{
    if (!FRAME_DRAWS()) {
        return;
    }
    ungated_draw(task);
    heads[picture_now()][ID(FAKE(task))] = FAKE(task)->motion.speed.x;
}
static void trail_step(struct task *task)
{
    stepped();
    if (plain_now(task)) {
        present_plain();
    }
    trail_draw(task);
    task->work->pos.x += 10.0F;
    FAKE(task)->motion.speed.x = task->work->pos.x;
    task->work->timer++;
}

/* draws, then counts in its timer, or with kind 1 in the first word of its
 * vars, and moves where moves is set. with flag set, its step 1 step counts
 * in the last word of its vars too, which its step 0 step leaves alone */
static void lapse_step(struct task *task)
{
    stepped();
    gated_draw(task);
    field_bump(task, FAKE(task)->kind == 1 ? F_VARS : F_TIMER);
    if (FAKE(task)->moves) {
        task->work->pos.x += 1.0F;
    }
    if (FAKE(task)->flag && frame_step == 1) {
        task->work->vars.l[2]++;
    }
}

/* draws, and counts in its timer only while flag is set: a gate that waits,
 * then slides */
static void wait_count_step(struct task *task)
{
    stepped();
    gated_draw(task);
    if (FAKE(task)->flag) {
        task->work->timer++;
    }
}

/* writes its other's flags and id after that task's step, as the collisions
 * write a work's flags between its steps */
static void meddle_step(struct task *task)
{
    stepped();
    FAKE(task)->other->work.flags ^= 0x5a5a;
    FAKE(task)->other->work.id ^= 0x80;
}

/* changes its flags and its id, draws, then counts in the field kind names:
 * a step that clears a flag ahead of its draw, as many do */
static void flag_draw_count_step(struct task *task)
{
    stepped();
    task->work->flags ^= 0x4001;
    task->work->id += 3;
    gated_draw(task);
    field_bump(task, FAKE(task)->kind);
}

/* draws, then counts in its timer. with flag set it counts five ahead of a
 * first draw, takes the five back, draws again and counts: its first draw
 * finds the timer changed, and its last finds it as the step did */
static void restore_step(struct task *task)
{
    stepped();
    if (FAKE(task)->flag) {
        task->work->timer += 5;
        gated_draw(task);
        task->work->timer -= 5;
    }
    gated_draw(task);
    task->work->timer++;
}

/* draws, counts in its timer, then places a shadow: the shadow follows the
 * count, and the pose stands */
static void count_shadow_step(struct task *task)
{
    static const struct shadow_place place;

    stepped();
    gated_draw(task);
    task->work->timer++;
    present_shadow(&place);
}

/* draws, then counts in its timer. with flag set its step 1 step moves too,
 * as a platform that waits out a count and then goes */
static void count_then_go_step(struct task *task)
{
    stepped();
    gated_draw(task);
    task->work->timer++;
    if (FAKE(task)->flag && frame_step == 1) {
        task->work->pos.x += 1.0F;
    }
}

/* with flag set, on step 0 it deletes its other, makes a task of the same
 * kind in the slot and runs that task's step, which draws and stands. the
 * new task moves from step 1 on */
static void remake_same_step(struct task *task)
{
    struct fake *slot = FAKE(task)->other;

    stepped();
    if (FAKE(task)->flag && frame_step == 0) {
        task_destroy(&slot->task);
        memset(&slot->work, 0, sizeof(slot->work));
        slot->work.mode = 1;
        slot->work.pos.x = 500.0F;
        slot->task.work = &slot->work;
        slot->task.step = wait_step;
        slot->task.draw = gated_draw;
        slot->flag = FALSE;
        present_run(&slot->task, slot->task.step);
        slot->flag = TRUE;
        FAKE(task)->flag = 0;
    }
}

/* the bytes a call of present_read names, or null outside one. copy_watched
 * holds timer 1 stopped across present_read's keep of them, and counts the
 * keeps in read_copies */
static const void *naming;
static int read_copies;

/* name bytes of task's record at block by present_read, as a game source's
 * draw does ahead of its reads */
static void name(struct task *task, void *block, Uint32 bytes)
{
    Uint8 run = timer_register;

    naming = block;
    present_read(task, block, bytes);
    naming = NULL;
    /* the call puts timer 1 back as it found it */
    HOLD(timer_register == run);
}

/* the draw of a task that draws from its record, as the crane's draw reads
 * its claw: it names the record ahead of its gate, then draws. model_draw
 * notes what the draw read. answers keeps what present_rewound says of the
 * task in the pass */
static void read_draw(struct task *task)
{
    struct fake *fake = FAKE(task);

    if (fake->record != NULL) {
        name(task, fake->record, fake->bytes);
    }
    if (frame_redrawing && ID(fake) < ASKERS) {
        answers[ID(fake)] = present_rewound(task);
    }
    gated_draw(task);
}

/* what a reading task's step does on either side of its draw, in its kind */
enum {
    COUNTS_EARLY = 0x1, /* counts in its record's word 1, ahead of the draw */
    COUNTS_LATE = 0x2, /* counts in its record's word 0, after the draw */
    MOVES_EARLY = 0x4, /* moves along y, ahead of the draw */
    MOVES_LATE = 0x8, /* moves along x, after the draw */
    TICKS_EARLY = 0x10 /* counts in its work's timer, ahead of the draw */
};

/* draws by its callback, as the crane's run calls its draw, and moves and
 * counts as its kind says */
static void read_step(struct task *task)
{
    struct fake *fake = FAKE(task);
    int kind = fake->kind;

    stepped();
    if (kind & COUNTS_EARLY) {
        fake->record[1]++;
    }
    if (kind & MOVES_EARLY) {
        task->work->pos.y += 1.0F;
    }
    if (kind & TICKS_EARLY) {
        task->work->timer++;
    }
    task->draw(task);
    if (kind & COUNTS_LATE) {
        fake->record[0]++;
    }
    if (kind & MOVES_LATE) {
        task->work->pos.x += 1.0F;
    }
}

/* names its record as its step begins, counts in it, then draws, as a Kiki
 * that turns to face a player advances its frame ahead of its draw */
static void read_face_step(struct task *task)
{
    stepped();
    name(task, FAKE(task)->record, FAKE(task)->bytes);
    FAKE(task)->record[0]++;
    gated_draw(task);
}

/* draws by its callback, then as many times more as flag says, counts in
 * its record, and draws again: its last draw reads the count. with moves
 * set it moves ahead of them all */
static void read_again_step(struct task *task)
{
    struct fake *fake = FAKE(task);
    int i;

    stepped();
    if (fake->moves) {
        task->work->pos.y += 1.0F;
    }
    task->draw(task);
    for (i = 0; i < fake->flag; i++) {
        gated_draw(task);
    }
    fake->record[0]++;
    gated_draw(task);
}

/* draws by its callback, names its record a second time, then counts in
 * it, as a step with two draw points does. with flag 1 it counts between
 * the two calls too. with flag 2 the second call names the record's next
 * two words, which hold what its first two do. with flag 3 it counts
 * between the two on the later steps alone. with flag 4 the second call
 * names a word fewer */
static void read_twice_step(struct task *task)
{
    struct fake *fake = FAKE(task);
    int flag = fake->flag;

    stepped();
    task->draw(task);
    if (flag == 1 || (flag == 3 && frame_step != 0)) {
        fake->record[0]++;
    }
    if (flag == 2) {
        fake->record[2] = fake->record[0];
        fake->record[3] = fake->record[1];
    }
    name(task, flag == 2 ? fake->record + 2 : fake->record,
         flag == 4 ? fake->bytes - sizeof(Uint32) : fake->bytes);
    fake->record[0]++;
}

/* draws, then names its record, then counts in it: no draw follows the
 * call */
static void read_late_step(struct task *task)
{
    stepped();
    gated_draw(task);
    name(task, FAKE(task)->record, FAKE(task)->bytes);
    FAKE(task)->record[0]++;
}

/* draws by its callback on step 0 alone, and counts and moves on each step:
 * no later step names its record */
static void read_gated_step(struct task *task)
{
    stepped();
    if (frame_step == 0) {
        task->draw(task);
    }
    FAKE(task)->record[0]++;
    task->work->pos.x += 1.0F;
}

/* draws by its callback on step 0, and counts and moves on each step. a
 * later step names other bytes than step 0 did: with flag 1 two words on,
 * and with flag 2 a word fewer */
static void read_other_step(struct task *task)
{
    struct fake *fake = FAKE(task);

    stepped();
    if (frame_step == 0) {
        task->draw(task);
    } else if (fake->flag == 1) {
        name(task, fake->record + 2, fake->bytes);
    } else {
        name(task, fake->record, fake->bytes - sizeof(Uint32));
    }
    fake->record[0]++;
    task->work->pos.x += 1.0F;
}

/* a callback that names other bytes than its task's steps did: with flag 1
 * two words on, and with flag 2 a word fewer. the pass gives neither. its
 * draw reads the first two words alone, so with flag 1 it holds that the
 * two words on are as the call found them */
static void read_fickle_draw(struct task *task)
{
    struct fake *fake = FAKE(task);
    Uint32 on[2];

    if (!frame_redrawing) {
        read_draw(task);
        return;
    }
    if (fake->flag == 1) {
        memcpy(on, fake->record + 2, sizeof(on));
        name(task, fake->record + 2, fake->bytes);
        HOLD(memcmp(on, fake->record + 2, sizeof(on)) == 0);
    } else {
        name(task, fake->record, fake->bytes - sizeof(Uint32));
    }
    gated_draw(task);
}

/* a callback that names its record twice, then draws */
static void read_double_draw(struct task *task)
{
    name(task, FAKE(task)->record, FAKE(task)->bytes);
    read_draw(task);
}

/* draws by its callback, counts and moves, and keeps in its record's word 1
 * an address of RAM that it takes anew on each step, as a record's pointer
 * to what its task frees and makes again */
static void read_pointer_step(struct task *task)
{
    struct fake *fake = FAKE(task);

    stepped();
    task->draw(task);
    fake->record[0]++;
    fake->record[1] = 0x8c400000 + ((fake->record[1] + 32) & 0xffff);
    task->work->pos.x += 1.0F;
}

/* a draw that names what present_read refuses, by its task's flag: 1 a null
 * block, 2 a block a byte off a word's boundary, 3 one two bytes short of
 * two words, and 4 more bytes than a store's arithmetic holds. then it
 * draws */
static void read_bad_draw(struct task *task)
{
    struct fake *fake = FAKE(task);

    switch (fake->flag) {
    case 1:
        name(task, NULL, fake->bytes);
        break;
    case 2:
        name(task, (Uint8 *)fake->record + 1, fake->bytes);
        break;
    case 3:
        name(task, fake->record, fake->bytes - 2);
        break;
    default:
        name(task, fake->record, 0xfffffffcU);
        break;
    }
    gated_draw(task);
}

/* a callback that draws from its record, then writes the record and its
 * work in the pass, which the pass must put back */
static void read_scribble_draw(struct task *task)
{
    read_draw(task);
    if (frame_redrawing) {
        FAKE(task)->record[0] = 999;
        FAKE(task)->record[1] = 999;
        task->work->pos.x = 999.0F;
    }
}

/* draws by its callback, counts in its record and moves. with flag 1 it
 * changes a state after step 1's count, and with flag 2 after step 0's: its
 * submode with kind 0, and its mode with kind 1. with kind 2 its submode
 * turns on each step, and is step 0's again as the frame ends */
static void read_state_step(struct task *task)
{
    struct fake *fake = FAKE(task);

    stepped();
    task->draw(task);
    fake->record[0]++;
    task->work->pos.x += 1.0F;
    if (fake->kind == 2) {
        task->work->submode ^= 1;
    } else if (fake->flag != 0 && fake->flag == 2 - frame_step) {
        if (fake->kind == 0) {
            task->work->submode++;
        } else {
            task->work->mode++;
        }
        fake->flag = 0;
    }
}

/* draws by its callback, and counts in its record only while flag is set: a
 * panel that turns, then stops */
static void read_wait_step(struct task *task)
{
    stepped();
    task->draw(task);
    if (FAKE(task)->flag) {
        FAKE(task)->record[0]++;
    }
}

/* asks for the frame's last work by present_plain on the steps plain_now
 * names, then draws by its callback, counts in its record and moves */
static void read_plain_step(struct task *task)
{
    stepped();
    if (plain_now(task)) {
        present_plain();
    }
    task->draw(task);
    FAKE(task)->record[0]++;
    task->work->pos.x += 1.0F;
}

/* draws from a record it took from the heap, then counts in it. with flag
 * set to a step, 1 for step 0, it frees the record as that step ends, and
 * names and reads none from then on. with kind 0 it first names a null
 * block, as port.h asks of a step that frees the record it named. with kind
 * 1 it names none, which only a later step may do */
/* heap records retired by reads_freed: instead of calling free() without a
 * sanitizer, keep them allocated and filled with 0xa5 so copy_watched can HOLD
 * that no memcpy touches them and reads_freed can CHECK their bytes intact */
static Uint32 *poisoned_records[8];
static int poisoned_count;

static void poison_record(Uint32 *record)
{
    __builtin_memset(record, 0xa5, 2 * sizeof(Uint32));
    HOLD(poisoned_count < 8);
    if (poisoned_count < 8) {
        poisoned_records[poisoned_count++] = record;
    }
}

/* draws by its callback, counts in its record and retires it on flag's step */
static void read_free_step(struct task *task)
{
    struct fake *fake = FAKE(task);

    stepped();
    task->draw(task);
    if (fake->record == NULL) {
        return;
    }
    fake->record[0]++;
    if (fake->flag == frame_step + 1) {
        if (fake->kind == 0) {
            name(task, NULL, 0);
        }
        poison_record(fake->record);
        fake->record = NULL;
        fake->flag = 0;
    }
}

/* draws by its callback, counts in its record and moves. with flag set to a
 * step, 1 for step 0, it deletes itself as that step ends */
static void read_delete_step(struct task *task)
{
    struct fake *fake = FAKE(task);

    stepped();
    task->draw(task);
    fake->record[0]++;
    task->work->pos.x += 1.0F;
    if (fake->flag == frame_step + 1) {
        fake->flag = 0;
        task_destroy(task);
    }
}

/* names its other's record, draws itself, then counts in that record: a
 * call for another task than the one whose step runs */
static void read_herald_step(struct task *task)
{
    struct fake *other = FAKE(task)->other;

    stepped();
    name(&other->task, other->record, other->bytes);
    gated_draw(task);
    other->record[0]++;
}

/* the mirror: its step names its record, draws and counts in it. its
 * callback draws it with no call, then draws its other by that task's own
 * draw, as Twinkle Park's mirrors call a reflected task's callback */
static void read_mirror_step(struct task *task)
{
    struct fake *fake = FAKE(task);

    stepped();
    name(task, fake->record, fake->bytes);
    gated_draw(task);
    fake->record[0]++;
}
static void read_mirror_draw(struct task *task)
{
    struct fake *other = FAKE(task)->other;

    gated_draw(task);
    if (frame_redrawing) {
        other->task.draw(&other->task);
    }
}

/* names its record, runs its other's step and that task's other's, then
 * draws and counts in its record: the watches of the steps it runs take
 * reads' room above its own block's */
static void read_outer_step(struct task *task)
{
    struct fake *fake = FAKE(task);
    struct fake *inner = fake->other;

    stepped();
    name(task, fake->record, fake->bytes);
    present_run(&inner->task, inner->task.step);
    present_run(&inner->other->task, inner->other->task.step);
    gated_draw(task);
    fake->record[0]++;
}

/* draws by its callback and counts in its record, then runs its other's
 * step, which draws it by name */
static void read_named_step(struct task *task)
{
    struct fake *fake = FAKE(task);

    stepped();
    task->draw(task);
    fake->record[0]++;
    present_run(&fake->other->task, fake->other->task.step);
}

/* draws by its callback between present_untimed's begin and end, as a step
 * does whose draw runs on step 1 too, then counts in its record. timer 1 is
 * stopped there on step 1 as the draw names its record, and stays so */
static void read_span_step(struct task *task)
{
    int stopped_here = frame_split && frame_step == 1;

    stepped();
    present_untimed(TRUE);
    task->draw(task);
    HOLD(timer_register == (stopped_here ? (TIMER_RUNS & ~STR1) : TIMER_RUNS));
    present_untimed(FALSE);
    HOLD(timer_register == TIMER_RUNS);
    FAKE(task)->record[0]++;
}

/* a sprite as njDrawSprite3D draws one: present_sprite's, then sent. the
 * current matrix carries the task and its pos.x, as model_draw's does, so a
 * replayed sprite carries them too */
static NJS_TEXANIM sprite_frame;
static NJS_SPRITE sprite_3d = {{0.0F, 0.0F, 0.0F}, 1.0F, 1.0F, 0, NULL,
                               &sprite_frame};
static void sprite_draw(struct task *task)
{
    current[12] = task->work->pos.x;
    current[14] = (Float)ID(FAKE(task));
    if (!present_sprite(PRESENT_NJ_SPRITE, &sprite_3d, 0, 0, 0.0F, 0)) {
        return;
    }
    port_draws_sent++;
    port_sprites_sent++;
    sprite_note(current);
}

/* a sprite as njDrawSprite2D draws one, at a place that carries the task and
 * its pos.x */
static void flat_draw(struct task *task)
{
    NJS_SPRITE flat = sprite_3d;

    flat.p.x = (Float)ID(FAKE(task));
    flat.p.y = task->work->pos.x;
    if (!present_sprite(PRESENT_SPRITE_2D, &flat, 0, 0, -1.0F, 0)) {
        return;
    }
    port_draws_sent++;
    flat_note(&flat);
}

/* a draw as Ninja makes one by itself, as njDrawObject and njDrawLine3D do:
 * sent, and recorded nowhere. the current matrix carries the task and its
 * pos.x */
static void ninja_draw(struct task *task)
{
    current[12] = task->work->pos.x;
    current[13] = 0.0F;
    current[14] = (Float)ID(FAKE(task));
    port_draws_sent++;
    note(current);
}

/* what a task draws between present_untimed's begin and end, in its kind */
enum { SPAN_MODEL = 1, SPAN_SPRITE = 2, SPAN_FLAT = 4, SPAN_NINJA = 8 };

/* a draw the game gates to step 0, which a game source lets run on step 1
 * too: where FRAME_DRAWS says, between present_untimed's begin and end, as
 * aircraft_draw does. it draws what the task's kind names. the count in the
 * last word of the vars is a write a step reads, which stays step 0's, as
 * the aircraft's flames do */
static void span_draw(struct task *task)
{
    int kind = FAKE(task)->kind;

    if (!FRAME_DRAWS()) {
        return;
    }
    present_untimed(TRUE);
    /* timer 1 is stopped there on step 1, and runs there on step 0 */
    HOLD(frame_redrawing ||
         timer_register ==
             (frame_step == 1 ? (TIMER_RUNS & ~STR1) : TIMER_RUNS));
    if (kind & SPAN_MODEL) {
        model_draw(task);
    }
    if (kind & SPAN_SPRITE) {
        sprite_draw(task);
    }
    if (kind & SPAN_FLAT) {
        flat_draw(task);
    }
    if (kind & SPAN_NINJA) {
        ninja_draw(task);
    }
    if (frame_step == 0) {
        task->work->vars.l[2]++;
    }
    present_untimed(FALSE);
}

/* moves, then draws by span_draw, as a Sky Deck missile does. with flag set
 * to a step, it deletes itself after that step's draw, 1 for step 0 */
static void move_span_step(struct task *task)
{
    stepped();
    task->work->pos.x += 1.0F;
    span_draw(task);
    HOLD(timer_register == TIMER_RUNS);
    if (FAKE(task)->flag == frame_step + 1) {
        task_destroy(task);
    }
}

/* moves, draws a model behind the game's own gate, then draws by span_draw:
 * the model is none of what step 1 draws */
static void move_gated_span_step(struct task *task)
{
    stepped();
    task->work->pos.x += 1.0F;
    gated_draw(task);
    span_draw(task);
}

/* that task's callback: the model, and what span_draw draws */
static void gated_span_draw(struct task *task)
{
    gated_draw(task);
    span_draw(task);
}

/* moves, then draws its kind's sprites, or Ninja's own draw, behind the
 * game's own gate */
static void move_sprite_gated_step(struct task *task)
{
    stepped();
    task->work->pos.x += 1.0F;
    if (frame_step == 0) {
        if (FAKE(task)->kind & SPAN_SPRITE) {
            sprite_draw(task);
        }
        if (FAKE(task)->kind & SPAN_FLAT) {
            flat_draw(task);
        }
        if (FAKE(task)->kind & SPAN_NINJA) {
            ninja_draw(task);
        }
    }
}

/* moves, then draws a sprite on every step, as the shipped game's ungated
 * njDrawSprite3D does */
static void move_sprite_step(struct task *task)
{
    stepped();
    task->work->pos.x += 1.0F;
    sprite_draw(task);
}

/* the flag: a draw on step 0 alone shows the frame in the first word of its
 * vars, then steps it on by FLUTTER_STEP, back to 0 at FLUTTER_END, as a
 * flag's draw steps its flutter. the draw is the flag's callback too, and
 * shows the frame by HALFWAY_BACK. fluttered keeps what each picture's last
 * draw of it showed */
#define FLUTTER_STEP 1.0F
#define FLUTTER_END 3.0F
static Float fluttered[2];
static void flutter_draw(struct task *task)
{
    Float *frame = &task->work->vars.f[0];

    if (frame_step != 0) {
        return;
    }
    fluttered[picture_now()] = HALFWAY_BACK(*frame, FLUTTER_STEP);
    model_draw(task);
    *frame += FLUTTER_STEP;
    if (*frame >= FLUTTER_END) {
        *frame = 0.0F;
    }
}
static void flutter_step(struct task *task)
{
    stepped();
    flutter_draw(task);
}

/* the walker: it walks WALK_STEP along x on step 0 alone, as logic SEGA's
 * code runs once a frame does, then draws. its callback shows it half a
 * step on from where the frame left it. it writes that to its work only
 * where present_drawing says the pass puts the work back */
#define WALK_STEP 2.0F
static void walker_draw(struct task *task)
{
    if (present_drawing(task)) {
        task->work->pos.x += WALK_STEP * 0.5F;
    }
    gated_draw(task);
}
static void walker_step(struct task *task)
{
    stepped();
    if (frame_step == 0) {
        task->work->pos.x += WALK_STEP;
    }
    walker_draw(task);
}

/* a mirror's callback: it draws itself, then its other by that task's
 * callback, as Twinkle Park's mirrors draw what they reflect. the pass puts
 * back no work around that call, and a walker there finds present_drawing
 * FALSE */
static void mirror_draw(struct task *task)
{
    struct task *other = &FAKE(task)->other->task;

    gated_draw(task);
    if (frame_redrawing) {
        other->draw(other);
    }
}

/* the bytes a land's model keeps its scroll in, between two guards. the
 * scroll lies two bytes off a word's boundary, as a model's UVs can.
 * material is another of its models' material, and tile the texture that
 * shows, among the material's other words */
static Sint16 scroll[4];
#define SCROLL scroll[1]
static Uint32 material[6];
#define tile material[2]
/* what each picture's draw of the land read of them, the land's draws, and
 * what each picture's draw of the sky read of the scroll. replay_seen is the
 * scroll as the pass's replay of a kept draw last found it */
static Sint16 scroll_seen[2];
static Uint32 tile_seen[2];
static int land_draws[2];
static Sint16 sky_seen[2];
static Sint16 replay_seen;
/* the copies copy_watched saw present_found make */
static int found_copies;
/* TRUE while frame runs a frame's steps and the present_step after each,
 * which timer 1 times for SEGA's extra step */
static int stepping;
/* the welder's two models, each of two points and two normals, with its
 * index in r, and the motion whose one weld names them */
#define WELD_MODELS 2
static NJS_POINT3 weld_points[WELD_MODELS][2];
static NJS_VECTOR weld_normals[WELD_MODELS][2];
static NJS_MODEL weld_models[WELD_MODELS];
static NJS_OBJECT weld_base, weld_objects[WELD_MODELS];
static NJS_ACTION weld_action;
static struct motion_entry weld_entry;
static struct weld weld_table[2];
static struct motion weld_motion;
/* what the replay's draw of each model read: its first point's x and its
 * first normal's y. WELD_LIVE where it drew the model itself */
#define WELD_LIVE (-1.0F)
static Float weld_seen[WELD_MODELS][2];

/* what present.c calls */
/* its copies by the runtime's memcpy. one that reads the scroll or the
 * material on a step is present_found's keep of a block, which timer 1
 * stops across. so it does across one that reads the bytes a call of
 * present_read names, that call's keep of them. the copy that makes the
 * tasks step 0 named the candidates comes past the steps */
static void *copy_watched(void *to, const void *from, size_t bytes)
{
    int i;

    for (i = 0; i < poisoned_count; i++) {
        const char *p = (const char *)poisoned_records[i];
        const char *p_end = p + 2 * sizeof(Uint32);
        const char *f = (const char *)from;
        const char *t = (const char *)to;

        HOLD(bytes == 0 || f + bytes <= p || f >= p_end);
        HOLD(bytes == 0 || t + bytes <= p || t >= p_end);
    }
    if (!frame_redrawing &&
        (from == (const void *)&SCROLL || from == (const void *)material)) {
        HOLD(!(timer_register & STR1));
        found_copies++;
    }
    if (!frame_redrawing && naming != NULL && from == naming) {
        HOLD(!(timer_register & STR1));
        read_copies++;
    }
    HOLD(from != (const void *)named || !stepping);
    return __builtin_memcpy(to, from, bytes);
}
Uint32 syTmrGetCount(void)
{
    return clock_now;
}
/* as task.c's: present_forget first, then the task has no step, callback or
 * work */
void task_destroy(struct task *task)
{
    present_forget(task);
    task->step = NULL;
    task->draw = NULL;
    task->work = NULL;
}
/* each root in order, then its children, as task.c's walk draws them. a
 * destroyed task's slot is in no list, so the walk passes it */
void task_draw_all(void)
{
    struct task *child;
    int i;

    for (i = 0; i < fake_count; i++) {
        if (fakes[i].task.parent != NULL ||
            (fakes[i].task.step == NULL && fakes[i].task.draw == NULL)) {
            continue;
        }
        present_draw(&fakes[i].task, fakes[i].task.draw);
        for (child = fakes[i].task.child; child != NULL; child = child->next) {
            present_draw(child, child->draw);
        }
    }
}
/* the replay's draw of a kept model. its address came back through 32 bits,
 * so the test compares it and never reads through it. the replay follows
 * the pass's callbacks, and reads the land's scroll as the tail finds it. a
 * copy of a welded model lies in first_held, so the test finds it there by
 * those 32 bits, and reads its points and normals */
void draw_model(NJS_MODEL *got)
{
    Uint32 low = (Uint32)(unsigned long)got;
    Uint32 at = low - (Uint32)(unsigned long)first_held;
    const NJS_MODEL *copy;
    int i;

    if (low == (Uint32)(unsigned long)&model) {
        note(current);
        replay_seen = SCROLL;
    }
    for (i = 0; i < WELD_MODELS; i++) {
        if (low == (Uint32)(unsigned long)&weld_models[i]) {
            note(current);
            weld_seen[i][0] = weld_seen[i][1] = WELD_LIVE;
        }
    }
    if (at < sizeof(first_held)) {
        copy = (const NJS_MODEL *)(first_held + at);
        i = (int)copy->r;
        HOLD(i >= 0 && i < WELD_MODELS);
        if (i >= 0 && i < WELD_MODELS) {
            note(current);
            weld_seen[i][0] = copy->points[0].x;
            weld_seen[i][1] = copy->normals[0].y;
        }
    }
}
void njGetMatrix(NJS_MATRIX *m)
{
    memcpy(*m, current, sizeof(NJS_MATRIX));
}
void njSetMatrix(NJS_MATRIX *md, NJS_MATRIX *ms)
{
    memcpy(md != NULL ? *md : current, *ms, sizeof(NJS_MATRIX));
}
/* every draw here is made under one view, so a move is no move: the product
 * is the kept matrix */
void njMultiMatrix(NJS_MATRIX *md, NJS_MATRIX *ms)
{
    if (md == NULL) {
        memcpy(current, *ms, sizeof(NJS_MATRIX));
    }
}
Bool njInvertMatrix(NJS_MATRIX *m)
{
    (void)m;
    return TRUE;
}
void njSetView(NJS_VIEW *v)
{
    (void)v;
}
void njRotateViewXAbsolute(NJS_VIEW *v, Angle ang)
{
    (void)v, (void)ang;
}
void njRotateViewYRelative(NJS_VIEW *v, Angle ang)
{
    (void)v, (void)ang;
}
void njRotateViewZAbsolute(NJS_VIEW *v, Angle ang)
{
    (void)v, (void)ang;
}
/* a 2D polygon, recorded as sdk/ninja/njDrawPolygon2D.c's is, then sent:
 * a replay's records nothing */
void njDrawPolygon2D(NJS_POINT2COL *p, Int n, Float pri, Uint32 attr)
{
    if (!present_record(PRESENT_POLYGON_2D, p, n, 0, pri, attr)) {
        return;
    }
    quads_seen[picture_now()]++;
    quad_alpha[picture_now()] = p->col[0].argb.a;
}
/* the replay's draw of a kept njDrawSprite2D sprite, which carries its task
 * in its place */
void njDrawSprite2D(NJS_SPRITE *sp, Int n, Float pri, Uint32 attr)
{
    (void)n, (void)pri, (void)attr;
    flat_note(sp);
}
/* the replay's draw of a kept njDrawSprite3D sprite, under its kept matrix */
void njDrawSprite3D(NJS_SPRITE *sp, Int n, Uint32 attr)
{
    (void)sp, (void)n, (void)attr;
    sprite_note(current);
}
void njDrawPolygon(NJS_POLYGON_VTX *polygon, Int count, Int trans)
{
    (void)polygon, (void)count, (void)trans;
}
void njDrawTexture(NJS_TEXTURE_VTX *polygon, Int count, Int tex, Int flag)
{
    (void)polygon, (void)count, (void)tex, (void)flag;
}
void njDrawTextureMemList(NJS_TEXTURE_VTX *polygon, Int count, Int tex,
                          Int flag)
{
    (void)polygon, (void)count, (void)tex, (void)flag;
}
void sprite_draw_3d(NJS_SPRITE *sprite, Int entry, Uint32 attr)
{
    (void)sprite, (void)entry, (void)attr;
}
Float sprite_get_depth(void)
{
    return 0.0F;
}
void sprite_set_depth(Float depth)
{
    (void)depth;
}
void text_draw_cells(const struct text_cell *cells, Int count, Int side,
                     Float w, Uint32 color)
{
    (void)cells, (void)count, (void)side, (void)w, (void)color;
}
/* a table's entry is compared word by word, so the shading comes whole */
void draw_get_shading(struct draw_shading *shading)
{
    memset(shading, 0, sizeof(*shading));
}
void draw_put_shading(const struct draw_shading *shading)
{
    (void)shading;
}
NJS_VECTOR *port_easy_light(void)
{
    static NJS_VECTOR light;

    return &light;
}
void shadow_draw_placed(const struct shadow_place *place)
{
    shadows_seen[picture_now()]++;
    shadow_x[picture_now()] = place->pos.x;
}
void particle_draw_all(void)
{
}
void bitmap_flush_queue(void)
{
}
void overlay_draw(void)
{
}
void overlay_mark(enum overlay_mark mark)
{
    (void)mark;
}
Angle angle_difference(Angle from, Angle to)
{
    return (Sint16)(to - from);
}
KMSTATUS kmRender(void)
{
    return 0;
}
/* the counts the first picture's flip takes, as a console's waits for the
 * TA and the bank */
static Uint32 flip_counts;
/* the first picture's flip, the only one present.c makes. no draw of the
 * second picture comes ahead of it */
KMSTATUS kmFlipFrameBuffer(void)
{
    HOLD(!later_drawn);
    flips++;
    frame_flips++;
    clock_now += flip_counts;
    return 0;
}

/* the frames */
/* a frame as stage.c's stage_run_action and frame.c's frame_wait run one:
 * steps steps, present_step after each, present_second after the last, then
 * the frame's end and its hold. each root's step runs in the tasks' order,
 * with the step read before the call, as task_step_level reads it. it
 * returns what the frame showed */
static enum present_shown frame(int steps)
{
    enum present_shown shown;
    void (*step)(struct task *task);
    long touched;
    Uint32 word;
    int held;
    int i;

    _nj_wait_vsync_out_ = clock_now;
    /* a host's MIDDLE_AHEAD: the middle vsync is still ahead */
    frame_countdown = 2;
    memset(seen, 0, sizeof(seen));
    memset(sprites_seen, 0, sizeof(sprites_seen));
    memset(flats_seen, 0, sizeof(flats_seen));
    flats_drawn = 0;
    memset(shadows_seen, 0, sizeof(shadows_seen));
    memset(quads_seen, 0, sizeof(quads_seen));
    memset(touches, 0, sizeof(touches));
    frame_flips = 0;
    later_drawn = FALSE;
    stepping = TRUE;
    for (frame_step = 0; frame_step < steps; frame_step++) {
        for (i = 0; i < fake_count; i++) {
            step = fakes[i].task.step;
            if (fakes[i].task.parent == NULL && step != NULL) {
                touched = timer_touches;
                present_run(&fakes[i].task, step);
                touches[frame_step][i] = timer_touches - touched;
                /* each hook puts timer 1 back as it found it, and leaves no
                 * watch behind. a step 0 step gives back the room its watch
                 * took for a block */
                HOLD(timer_register == TIMER_RUNS);
                HOLD(watching == NULL);
                HOLD(frame_step != 0 || reads_used == 0);
            }
        }
        if (loose != NULL) {
            loose(frame_step);
        }
        touched = timer_touches;
        present_step();
        /* present_step reads and writes no TSTR as a later step ends, as at
         * 30 fps: SEGA's extra step reads timer 1 after step 1's end */
        HOLD(frame_step == 0 || timer_touches == touched);
        /* a frame that shows one picture keeps no pose on its later steps */
        HOLD(frame_split || !rewinding);
        if (probe != NULL) {
            probe(frame_step);
        }
    }
    stepping = FALSE;
    present_second();
    if (after_pass != NULL) {
        after_pass();
    }
    shown = present_shown(0);
    clock_now = _nj_wait_vsync_out_ + 2 * present_vsync_counts;
    present_end(0);
    /* a frame's end leaves no slot, watch or flag for the next, and no block
     * or way to one: a slot holds a block's address, and no task has a slot.
     * no task's armed bit is left, which would stop timer 1 on the next
     * frame's later steps to look for a slot it hasn't */
    HOLD(rewinds_used == 0 && !rewinds_full && !rewinding && watching == NULL);
    HOLD(reads_used == 0 && giving == NULL);
    for (word = 0; word < sizeof(armed) / sizeof(armed[0]); word++) {
        HOLD(armed[word] == 0);
    }
    /* frame_wait asks for the hold once frame_end has ended the records.
     * present_hold says to hold the first picture, and to render and flip
     * nothing, just where present_second dropped the second: where the pass
     * stopped, or for another reason. no frame here runs late */
    held = present_hold();
    HOLD(held == (shown == HELD_STOPPED || shown == HELD_DROPPED));
    return shown;
}

/* start a case: no task, and the split not wanted for two frames. the first
 * may still split, as the last case's last frame planned it. the second's
 * end sets the pacing back. then the split is wanted. a fault the two
 * frames find is the case's */
static void start(void)
{
    fault = 0;
    memset(fakes, 0, sizeof(fakes));
    memset(player_tasks, 0, sizeof(player_tasks));
    memset(player_records, 0, sizeof(player_records));
    camera_work = NULL;
    bystander = NULL;
    fake_count = 0;
    poisoned_count = 0;
    probe = NULL;
    loose = NULL;
    after_pass = NULL;
    unloaded = NULL;
    texture_queue_count = 0;
    timer_register = TIMER_RUNS;
    port_split_wanted = FALSE;
    frame(2);
    frame(2);
    flips = 0;
    port_split_wanted = TRUE;
}

/* make a root task at pose (x, 0), with mode 1 */
static struct fake *make(void (*step)(struct task *task),
                         void (*draw)(struct task *task), Float x)
{
    struct fake *fake = &fakes[fake_count++];

    fake->task.step = step;
    fake->task.draw = draw;
    fake->task.work = &fake->work;
    fake->work.mode = 1;
    fake->work.pos.x = x;
    return fake;
}

/* make fake a task that draws from the first two words of its block, and
 * names them. its step takes kind */
static struct fake *reader(struct fake *fake, int kind)
{
    fake->record = fake->block;
    fake->bytes = 2 * sizeof(Uint32);
    fake->kind = kind;
    return fake;
}

/* make a root task that draws so */
static struct fake *make_reader(void (*step)(struct task *task),
                                void (*draw)(struct task *task), int kind)
{
    return reader(make(step, draw, 0.0F), kind);
}

/* make a root task in fakes' entry index, past those made so far. the
 * entries between hold no task */
static struct fake *make_at(int index, void (*step)(struct task *task),
                            void (*draw)(struct task *task), Float x)
{
    fake_count = index;
    return make(step, draw, x);
}

/* make parent's child, ahead of its other children as task_create_child
 * links one */
static struct fake *make_child(struct fake *parent,
                               void (*step)(struct task *task),
                               void (*draw)(struct task *task), Float x)
{
    struct fake *fake = make(step, draw, x);

    fake->task.parent = &parent->task;
    fake->task.next = parent->task.child;
    parent->task.child = &fake->task;
    return fake;
}

/* return the line of a check that fails. where a step or a callback found
 * a fault first, in test's own frames too, the fault's line goes in its
 * place */
#define CHECK(test)                                                            \
    do {                                                                       \
        if (!(test) || fault != 0) {                                           \
            return fault != 0 ? fault : __LINE__;                              \
        }                                                                      \
    } while (0)
/* picture's one draw of fake showed pose (x, y) */
#define SHOWS(picture, fake, px, py)                                           \
    CHECK(seen[picture][ID(fake)].draws == 1 &&                                \
          seen[picture][ID(fake)].x == (px) &&                                 \
          seen[picture][ID(fake)].y == (py))
#define SHOWS_NOTHING(picture, fake) CHECK(seen[picture][ID(fake)].draws == 0)
/* picture's one njDrawSprite3D sprite of fake, or its one njDrawSprite2D
 * sprite, showed the pos.x px */
#define SPRITES(picture, fake, px)                                             \
    CHECK(sprites_seen[picture][ID(fake)].draws == 1 &&                        \
          sprites_seen[picture][ID(fake)].x == (px))
#define FLATS(picture, fake, px)                                               \
    CHECK(flats_seen[picture][ID(fake)].draws == 1 &&                          \
          flats_seen[picture][ID(fake)].x == (px))
/* picture's one draw of fake showed value in word of its pose */
#define POSED(picture, fake, word, value)                                      \
    CHECK(seen[picture][ID(fake)].draws == 1 &&                                \
          seen[picture][ID(fake)].pose[word] == (value))
/* picture's one draw of fake read value in word of its record */
#define READ(picture, fake, word, value)                                       \
    CHECK(seen[picture][ID(fake)].draws == 1 &&                                \
          seen[picture][ID(fake)].block[word] == (Uint32)(value))
/* the work picture's last draw of fake found */
#define FOUND(picture, fake) (&seen[picture][ID(fake)].work)
/* picture's one draw of fake found value in field of its work */
#define COUNTED(picture, fake, field, value)                                   \
    CHECK(seen[picture][ID(fake)].draws == 1 &&                                \
          field_of(FOUND(picture, fake), field) == (value))

/* run frames until one shows both pictures. ENGAGE_FRAMES frames that fit
 * engage the split. the last of them keeps records and shows one picture:
 * its step 0 names each task whose step draws and then moves. the frame
 * after it, the first to split, arms each task named */
static int warm(void)
{
    int i;

    for (i = 0; i < ENGAGE_FRAMES; i++) {
        CHECK(frame(2) == HELD_NONE && flips == 0);
    }
    CHECK(engaged && planned && keeping == KEEP_FIRST);
    CHECK(frame(2) == SHOWN_BOTH && flips == 1);
    return 0;
}
#define WARM() PART(warm())
/* run a part of a case, and return the line of its first check that fails as
 * the case's own. warm() is such a part */
#define PART(call)                                                             \
    do {                                                                       \
        int part = (call);                                                     \
                                                                               \
        if (part != 0) {                                                       \
            return part;                                                       \
        }                                                                      \
    } while (0)

/* fake's slot's state, or -1 where it has none */
static int state_of(const struct fake *fake)
{
    const struct rewind *slot =
        rewinds_used != 0 ? rewind_slot(&fake->task, 0) : NULL;

    return slot == NULL ? -1 : slot->state;
}

/* a probe: the state of each of the first STATES tasks' slots after each
 * step, and rewinding */
#define STATES 16
static int states[3][STATES];
static int rewinding_at[3];
static void keep_states(int step)
{
    int i;

    for (i = 0; i < STATES; i++) {
        states[step][i] = i < fake_count ? state_of(&fakes[i]) : -1;
    }
    rewinding_at[step] = rewinding;
}

/* 1. the three orders. a task that moves and then draws shows a new pose in
 * each picture. so does one that draws and then moves, which the pass gives
 * the pose its step 1 step found. a task with no callback replays step 0's
 * draw. a picture changes nothing a step reads */
static int case_orders(void)
{
    struct fake *gear, *mover, *held, *counter, *mixed;
    Float b;

    start();
    gear = make(draw_move_step, gated_draw, 0.0F);
    mover = make(move_draw_step, gated_draw, 0.0F);
    held = make(draw_move_step, NULL, 0.0F);
    counter = make(count_draw_move_step, gated_draw, 0.0F);
    mixed = make(mixed_step, gated_draw, 0.0F);
    WARM();
    /* the frame warm() ran last split too */
    b = gear->work.pos.x - 2.0F;
    SHOWS(0, gear, b, 0.0F);
    SHOWS(1, gear, b + 1.0F, 0.0F);
    CHECK(frame(2) == SHOWN_BOTH && flips == 2 && fault == 0);
    b = gear->work.pos.x - 2.0F;
    SHOWS(0, gear, b, 0.0F);
    SHOWS(1, gear, b + 1.0F, 0.0F);
    SHOWS(0, mover, b + 1.0F, 0.0F);
    SHOWS(1, mover, b + 2.0F, 0.0F);
    SHOWS(0, held, b, 0.0F);
    SHOWS(1, held, b, 0.0F);
    /* the counter's timer moves before its draw and its pose after: the pose
     * alone decides, and the pass gives the one its step 1 step found */
    SHOWS(0, counter, b, 0.0F);
    SHOWS(1, counter, b + 1.0F, 0.0F);
    /* a pose that moves on both sides of the draw is left as the frame left
     * it, whichever word moves: case_words turns and scales a task */
    SHOWS(0, mixed, b + 1.0F, b);
    SHOWS(1, mixed, b + 2.0F, b + 2.0F);
    /* ten steps in, each stands where 30 fps leaves it */
    CHECK(b == 8.0F && gear->work.pos.x == 10.0F &&
          mover->work.pos.x == 10.0F && held->work.pos.x == 10.0F &&
          counter->work.pos.x == 10.0F && counter->work.timer == 10 &&
          mixed->work.pos.x == 10.0F && mixed->work.pos.y == 10.0F);
    return 0;
}

/* 2. a work another task writes between a task's steps */
static int case_written(void)
{
    struct fake *holder, *cube, *box, *mover, *nudger, *gear, *nudger2;
    Float h;

    start();
    holder = make(hold_step, NULL, 0.0F);
    cube = make(draw_step, gated_draw, 0.0F);
    box = make(draw_fall_step, gated_draw, 0.0F);
    mover = make(move_draw_step, gated_draw, 0.0F);
    nudger = make(nudge_step, NULL, 0.0F);
    gear = make(draw_move_step, gated_draw, 0.0F);
    nudger2 = make(nudge_step, NULL, 0.0F);
    holder->other = cube;
    nudger->other = mover;
    nudger2->other = gear;
    WARM();
    /* a second holder for the box would step between, so one holder holds
     * the cube in this frame and the box in the next */
    CHECK(frame(2) == SHOWN_BOTH && fault == 0);
    h = holder->work.pos.x;
    /* the cube moves only as its holder moves it, ahead of its step: both
     * pictures find it at the holder's hands, with or without a slot */
    SHOWS(0, cube, 100.0F + h - 1.0F, 50.0F);
    SHOWS(1, cube, 100.0F + h, 50.0F);
    /* it counts in its vars after its draw, and the pass gives it the count
     * its step 1 step found, with the pose that step found, where its
     * holder had put it */
    COUNTED(1, cube, F_VARS, cube->work.vars.l[0] - 1);
    /* the callback of a task that moves first, and that a later task moves
     * after its step, finds the frame's last pose */
    SHOWS(0, mover, h - 1.0F, 10.0F * (h - 2.0F));
    SHOWS(1, mover, h, 10.0F * h);
    /* a task that draws first shows the pose its step 1 step found: its own
     * step 0 move, and what the later task wrote after that step */
    SHOWS(0, gear, h - 2.0F, 10.0F * (h - 2.0F));
    SHOWS(1, gear, h - 1.0F, 10.0F * (h - 1.0F));
    holder->other = box;
    CHECK(frame(2) == SHOWN_BOTH && fault == 0);
    h = holder->work.pos.x;
    /* the box sinks after its draw, and its holder puts it back ahead of its
     * next step: the second picture finds it at the hands, not below them */
    SHOWS(0, box, 100.0F + h - 1.0F, 50.0F);
    SHOWS(1, box, 100.0F + h, 50.0F);
    CHECK(box->work.pos.y == 47.0F);
    return 0;
}

/* 3. the tasks that draw first and whose callbacks still find the frame's
 * last pose: a player, a task that moves a player by hand, and a parent and
 * its child */
static int case_families(void)
{
    struct fake *player, *riser, *hand, *lift, *handle, *carrier, *carried;
    struct fake *train, *car, *porter, *load, *family, *member;
    Float l;

    start();
    /* it draws, then moves, as an armed task does */
    player = make(draw_move_step, gated_draw, 0.0F);
    player->task.motion = &player->motion;
    player_tasks[0] = &player->task;
    player_records[0] = &player_record;
    riser = make(rise_step, gated_draw, 0.0F);
    hand = make(rise_step, gated_draw, 0.0F);
    hand->flag = TRUE;
    lift = make(lift_step, gated_draw, 0.0F);
    handle = make_child(lift, draw_step, gated_draw, 0.0F);
    carrier = make(carry_first_step, gated_draw, 0.0F);
    carried = make_child(carrier, draw_step, gated_draw, 0.0F);
    train = make(train_step, NULL, 0.0F);
    car = make_child(train, draw_move_step, gated_draw, 0.0F);
    porter = make(train_step, NULL, 0.0F);
    porter->flag = TRUE;
    load = make_child(porter, draw_move_step, gated_draw, 0.0F);
    family = make(family_step, gated_draw, 0.0F);
    member = make_child(family, draw_move_step, gated_draw, 0.0F);
    WARM();
    probe = keep_states;
    CHECK(frame(2) == SHOWN_BOTH && fault == 0);
    l = riser->work.pos.y - 2.0F;
    /* a child of a parent that draws nothing, which draws and then moves
     * itself as a cargo car does, is given the pose its step 1 step found,
     * as a task alone is */
    SHOWS(0, car, l, 0.0F);
    SHOWS(1, car, l + 1.0F, 0.0F);
    /* the same child under a parent the pass draws by its callback is given
     * none. it draws beside that parent, each at the frame's last pose,
     * though nothing places it */
    SHOWS(0, member, l, 0.0F);
    SHOWS(1, member, l + 2.0F, 0.0F);
    SHOWS(0, family, 0.0F, l);
    SHOWS(1, family, 0.0F, l + 2.0F);
    /* no watch takes it, so it has no slot, where the car's step armed
     * the car */
    CHECK(states[0][ID(car)] == REWIND_ARMED && states[0][ID(member)] == -1);
    /* nor is one its parent places between its steps */
    SHOWS(0, load, l, l);
    SHOWS(1, load, l + 2.0F, l + 2.0F);
    /* a task alone that draws, then rises: the pass gives it step 1's
     * start */
    SHOWS(0, riser, 0.0F, l);
    SHOWS(1, riser, 0.0F, l + 1.0F);
    /* one that moves a player by hand in its step 1 step is given none: its
     * rider would lead it */
    SHOWS(0, hand, 0.0F, l);
    SHOWS(1, hand, 0.0F, l + 2.0F);
    /* a parent's callback finds the frame's last pose, though its step draws
     * and then rises. so does that of the child it places after the child's
     * step, which never moves itself */
    SHOWS(0, lift, 0.0F, l);
    SHOWS(1, lift, 0.0F, l + 2.0F);
    SHOWS(0, handle, 0.0F, l + 10.0F);
    SHOWS(1, handle, 0.0F, l + 12.0F);
    /* the handle counts in its vars after its draw. a member of a family is
     * given none of the wider set either */
    COUNTED(1, handle, F_VARS, handle->work.vars.l[0]);
    /* so do those of a parent that moves first and the child it places
     * ahead of the child's step */
    SHOWS(0, carrier, 0.0F, l + 1.0F);
    SHOWS(1, carrier, 0.0F, l + 2.0F);
    SHOWS(0, carried, 0.0F, l + 11.0F);
    SHOWS(1, carried, 0.0F, l + 12.0F);
    /* a player that moves itself is given no earlier pose: the pass finds
     * the frame's last, two steps past the first picture's. rewind_arm
     * refuses it, and its own move would void a slot as a move by hand
     * does. case_player_turns holds the refusal alone */
    SHOWS(1, player, player->work.pos.x, player->work.pos.y);
    CHECK(seen[0][ID(player)].x == player->work.pos.x - 2.0F);
    return 0;
}

/* 4. a callback that writes its work, and takes a random number */
static int case_scribbles(void)
{
    struct fake *gear, *mover;
    struct task_work gear_work;
    unsigned long rnext;

    start();
    gear = make(draw_move_step, scribble_draw, 0.0F);
    mover = make(move_draw_step, scribble_draw, 0.0F);
    WARM();
    _rnext = rnext = 12345;
    CHECK(frame(2) == SHOWN_BOTH && fault == 0);
    SHOWS(1, gear, gear->work.pos.x - 1.0F, 0.0F);
    SHOWS(1, mover, mover->work.pos.x, 0.0F);
    /* the works the steps left, to the byte: the same work for each */
    memset(&gear_work, 0, sizeof(gear_work));
    gear_work.mode = 1;
    gear_work.pos.x = 10.0F;
    CHECK(memcmp(&gear->work, &gear_work, sizeof(gear_work)) == 0 &&
          memcmp(&mover->work, &gear_work, sizeof(gear_work)) == 0 &&
          _rnext == rnext);
    return 0;
}

/* 5. a task killed or deleted in the frame, and one made in its slot */
static int case_deaths(void)
{
    struct fake *victim, *killer, *goner, *maker, *early;
    Float x;

    start();
    victim = make(draw_move_step, gated_draw, 0.0F);
    killer = make(kill_step, NULL, 0.0F);
    killer->other = victim;
    goner = make(delete_step, gated_draw, 0.0F);
    maker = make(remake_step, NULL, 0.0F);
    maker->other = goner;
    early = make(delete_step, gated_draw, 0.0F);
    WARM();
    killer->flag = TRUE;
    goner->flag = 2;
    early->flag = 1;
    x = victim->work.pos.x;
    CHECK(frame(2) == SHOWN_BOTH && fault == 0);
    /* the pass calls no callback of a killed task, and gives its work no
     * earlier pose */
    SHOWS(0, victim, x, 0.0F);
    SHOWS_NOTHING(1, victim);
    CHECK(victim->work.pos.x == x + 2.0F);
    /* a task its step 1 step deleted draws nothing more, and nothing reads
     * its work, which is gone. the task made in its slot in that step drew
     * nothing on step 0, so the pass leaves it be */
    SHOWS(0, goner, x, 0.0F);
    SHOWS_NOTHING(1, goner);
    CHECK(goner->task.step == move_draw_step && goner->work.pos.x == 500.0F);
    /* a task its step 0 step deleted is never armed */
    SHOWS(0, early, x, 0.0F);
    SHOWS_NOTHING(1, early);
    /* the next frame destroys the killed task, and the remade one moves and
     * then draws. the frame's end emptied the slots, the deleted task's
     * among them. case_replaced makes a task in a slot the frame deleted */
    CHECK(frame(2) == SHOWN_BOTH && fault == 0);
    CHECK(victim->task.step == NULL);
    SHOWS_NOTHING(0, victim);
    SHOWS(0, goner, 501.0F, 0.0F);
    SHOWS(1, goner, 502.0F, 0.0F);
    return 0;
}

/* 6. a frame that takes SEGA's third step */
static int case_third(void)
{
    struct fake *gear, *mover, *held, *shade, *door;
    Float b;

    start();
    gear = make(draw_move_step, gated_draw, 0.0F);
    mover = make(move_draw_step, gated_draw, 0.0F);
    held = make(draw_move_step, NULL, 0.0F);
    shade = make(shadow_each_step, gated_draw, 0.0F);
    door = make(ungated_step, ungated_draw, 0.0F);
    WARM();
    /* two steps: the pass's draw of a task that places a shadow each step
     * lies over the shadow step 1 placed */
    b = shade->work.pos.x;
    CHECK(frame(2) == SHOWN_BOTH && fault == 0);
    SHOWS(1, shade, b + 1.0F, 0.0F);
    CHECK(shadows_seen[0] == 1 && shadow_x[0] == b);
    CHECK(shadows_seen[1] == 1 && shadow_x[1] == b + 1.0F);
    b = gear->work.pos.x;
    CHECK(frame(3) == SHOWN_BOTH && fault == 0);
    /* the pass follows step 2. a task that draws first shows what step 2
     * would have drawn: the pose its last step found. a task that moves
     * first shows the frame's last pose, and one with no callback step 0's
     * draw */
    SHOWS(0, gear, b, 0.0F);
    SHOWS(1, gear, b + 2.0F, 0.0F);
    SHOWS(0, mover, b + 1.0F, 0.0F);
    SHOWS(1, mover, b + 3.0F, 0.0F);
    SHOWS(1, held, b, 0.0F);
    CHECK(gear->work.pos.x == b + 3.0F && mover->work.pos.x == b + 3.0F);
    /* the second picture so mixes three moments. the shadow is step 1's,
     * the only later step's the split keeps, a step behind the model the
     * pass draws over it. a task step 1 drew itself shows step 1's start
     * too, and the pass leaves it to that draw */
    SHOWS(1, shade, b + 2.0F, 0.0F);
    CHECK(shadows_seen[1] == 1 && shadow_x[1] == b + 1.0F);
    SHOWS(0, door, b, 0.0F);
    SHOWS(1, door, b + 1.0F, 0.0F);
    return 0;
}

/* 7. more tasks that draw first than the slots take */
static int count_between;
static void count_slots(int step)
{
    if (step == 0) {
        count_between = rewinds_used;
    }
}
static int case_full(void)
{
    struct fake *gear[FULL_TASKS];
    Float b;
    int back = 0;
    int i;

    start();
    for (i = 0; i < FULL_TASKS; i++) {
        gear[i] = make(draw_move_step, gated_draw, 0.0F);
    }
    probe = count_slots;
    WARM();
    b = gear[0]->work.pos.x;
    CHECK(frame(2) == SHOWN_BOTH && fault == 0);
    /* the first REWIND_MOST to step take the slots. the callbacks of the
     * rest find the frame's last pose. no record is lost, and both pictures
     * show */
    CHECK(count_between == REWIND_MOST);
    for (i = 0; i < FULL_TASKS; i++) {
        SHOWS(0, gear[i], b, 0.0F);
        SHOWS(1, gear[i], i < REWIND_MOST ? b + 1.0F : b + 2.0F, 0.0F);
        back += seen[1][ID(gear[i])].x == b + 1.0F;
    }
    CHECK(back == REWIND_MOST);
    return 0;
}

/* 8. a frame whose step 1 draws nothing: frame_later_draws is FALSE */
static int drew_later;
static Float halfway_cam_x;
static Angle halfway_cam_ang_y;
static int halfway_cam_seen;
static Float after_pass_cam_x;
static Angle after_pass_cam_ang_y;

static void read_later(int step)
{
    if (step == 0) {
        drew_later = frame_later_draws;
    }
}

static void ungated_camera_draw(struct task *task)
{
    if (frame_redrawing && camera_work != NULL) {
        halfway_cam_x = camera_work->pos.x;
        halfway_cam_ang_y = camera_work->ang.y;
        halfway_cam_seen++;
    }
    ungated_draw(task);
}

static void check_camera_put_back(void)
{
    if (camera_work != NULL) {
        after_pass_cam_x = camera_work->pos.x;
        after_pass_cam_ang_y = camera_work->ang.y;
    }
}

static int case_later(void)
{
    struct fake *camera, *door, *gear, *mover;
    Float b;
    Float cam_x;

    start();
    camera = make(camera_step, gated_draw, 0.0F);
    camera->kind = 1;
    camera->work.ang.y = 0xff80;
    camera_work = camera->task.work;
    door = make(ungated_step, ungated_camera_draw, 0.0F);
    gear = make(draw_move_step, gated_draw, 0.0F);
    mover = make(move_draw_step, gated_draw, 0.0F);
    probe = read_later;
    WARM();
    /* the camera stands: step 1 draws the door itself, and the pass leaves it
     * to that draw, though it was armed */
    camera->flag = TRUE;
    b = door->work.pos.x;
    CHECK(frame(2) == SHOWN_BOTH && fault == 0 && drew_later);
    SHOWS(0, door, b, 0.0F);
    SHOWS(1, door, b + 1.0F, 0.0F);
    SHOWS(1, gear, b + 1.0F, 0.0F);
    /* the camera moved and turned across 0xffff -> 0x0000 over that frame's
     * later steps alone, and stands over this frame's step 0: step 1 draws
     * nothing, and the pass calls the door's callback with camera_work at the
     * halfway pose and angle, then puts camera_work back to what step 1 left */
    CHECK((camera->work.ang.y & 0xffff) == 0xffe0);
    cam_x = camera->work.pos.x;
    halfway_cam_seen = 0;
    after_pass = check_camera_put_back;
    b = door->work.pos.x;
    CHECK(frame(2) == SHOWN_BOTH && fault == 0 && !drew_later);
    CHECK(halfway_cam_seen == 1);
    CHECK(halfway_cam_x == cam_x + 0.5F);
    CHECK((halfway_cam_ang_y & 0xffff) == 0x0010);
    CHECK(after_pass_cam_x == cam_x + 1.0F);
    CHECK((after_pass_cam_ang_y & 0xffff) == 0x0040);
    CHECK(camera->work.pos.x == cam_x + 1.0F);
    CHECK((camera->work.ang.y & 0xffff) == 0x0040);
    after_pass = NULL;
    SHOWS(0, door, b, 0.0F);
    SHOWS(1, door, b + 1.0F, 0.0F);
    SHOWS(1, gear, b + 1.0F, 0.0F);
    SHOWS(1, mover, b + 2.0F, 0.0F);
    /* the pass calls no callback of the camera's task, whose step drew on
     * step 0 */
    CHECK(seen[0][ID(camera)].draws == 1);
    SHOWS_NOTHING(1, camera);
    return 0;
}

/* 9. a mode or a step that changes, and a draw another task's step makes
 * ahead of a task's own */
static int case_modes(void)
{
    struct fake *late, *early, *swapper, *drawer, *flake, *steady;
    struct fake *swapped, *restepper, *sooner, *flipper;
    Float b;

    start();
    late = make(mode_step, gated_draw, 0.0F);
    early = make(mode_step, gated_draw, 0.0F);
    swapper = make(swap_step, gated_draw, 0.0F);
    sooner = make(swap_step, gated_draw, 0.0F);
    flipper = make(flip_step, gated_draw, 0.0F);
    drawer = make(other_draw_step, NULL, 0.0F);
    flake = make(draw_move_step, gated_draw, 0.0F);
    drawer->other = flake;
    steady = make(draw_move_step, gated_draw, 0.0F);
    swapped = make(draw_move_step, gated_draw, 0.0F);
    restepper = make(restep_step, NULL, 0.0F);
    restepper->other = swapped;
    WARM();
    probe = keep_states;
    late->flag = 1;
    early->flag = 2;
    swapper->flag = 2;
    sooner->flag = 1;
    restepper->flag = TRUE;
    b = steady->work.pos.x;
    CHECK(frame(2) == SHOWN_BOTH && fault == 0);
    /* a task whose mode changes in the frame is given no earlier pose. nor
     * is one that takes another step, in its own step or by another task's
     * once its last step has kept a pose */
    SHOWS(1, late, b + 2.0F, 0.0F);
    SHOWS(1, early, b + 2.0F, 0.0F);
    SHOWS(1, swapper, b + 2.0F, 0.0F);
    SHOWS(1, sooner, b + 2.0F, 0.0F);
    SHOWS(1, swapped, b + 2.0F, 0.0F);
    /* a change step 0's step leaves voids the slot as step 1's step ends,
     * which finds another mode, or is another step. one that follows the
     * last step leaves the pose that step kept, which the pass doesn't
     * give */
    CHECK(states[0][ID(early)] == REWIND_ARMED &&
          states[1][ID(early)] == REWIND_VOID);
    CHECK(states[0][ID(sooner)] == REWIND_ARMED &&
          states[1][ID(sooner)] == REWIND_VOID);
    CHECK(states[1][ID(late)] == REWIND_TAKEN &&
          states[1][ID(swapped)] == REWIND_TAKEN);
    /* a task whose mode turns each step has, at the pass, the mode step 0
     * found. its step 1 step found another, so it is given no pose */
    CHECK(flipper->work.mode == 1);
    SHOWS(1, flipper, b + 2.0F, 0.0F);
    /* a task another task's step drew first takes present_record's fast
     * path in its own step, so nothing arms it, and its callback finds the
     * frame's last pose */
    CHECK(seen[0][ID(flake)].draws == 2);
    SHOWS(1, flake, b + 2.0F, 0.0F);
    SHOWS(1, steady, b + 1.0F, 0.0F);
    /* with its mode and its step steady again, the next frame arms each */
    CHECK(frame(2) == SHOWN_BOTH && fault == 0);
    SHOWS(1, late, b + 3.0F, 0.0F);
    SHOWS(1, early, b + 3.0F, 0.0F);
    SHOWS(1, swapper, b + 3.0F, 0.0F);
    SHOWS(1, sooner, b + 3.0F, 0.0F);
    SHOWS(1, swapped, b + 3.0F, 0.0F);
    SHOWS(1, flipper, b + 4.0F, 0.0F);
    /* a third step changes no mode a flag doesn't name */
    CHECK(frame(3) == SHOWN_BOTH && fault == 0);
    CHECK(late->work.mode == 2 && early->work.mode == 2);
    return 0;
}

/* 10. the draws a watch must see before a task is armed */
static int case_evidence(void)
{
    struct fake *twice, *ahead, *behind, *pointer, *waiter, *gear;
    Float b;

    start();
    twice = make(draw_move_draw_step, gated_draw, 0.0F);
    ahead = make(shadow_step, gated_draw, 0.0F);
    behind = make(shadow_step, gated_draw, 0.0F);
    behind->flag = TRUE;
    pointer = make(pointer_step, gated_draw, 0.0F);
    waiter = make(wait_step, gated_draw, 0.0F);
    gear = make(draw_move_step, gated_draw, 0.0F);
    WARM();
    b = gear->work.pos.x;
    CHECK(frame(2) == SHOWN_BOTH && fault == 0);
    SHOWS(1, gear, b + 1.0F, 0.0F);
    /* a step that draws, moves and draws again shows its moved pose in the
     * first picture already. it is no candidate's step, and its callback
     * finds the frame's last pose */
    CHECK(seen[0][ID(twice)].draws == 2 && seen[0][ID(twice)].x == b + 1.0F);
    SHOWS(1, twice, b + 2.0F, 0.0F);
    /* a shadow placed ahead of the move leaves the task armed. one placed
     * after it stands for the moved pose, and the task is given none */
    SHOWS(1, ahead, b + 1.0F, 0.0F);
    SHOWS(1, behind, b + 2.0F, 0.0F);
    /* a pose with a changed word that addresses RAM, here by P1's view as
     * each step begins and ends, isn't given. case_addresses holds the
     * other views and each side alone */
    SHOWS(1, pointer, b + 2.0F, 0.0F);
    /* a task that stands draws one pose */
    SHOWS(0, waiter, 0.0F, 0.0F);
    SHOWS(1, waiter, 0.0F, 0.0F);
    /* the frame it starts to move, its step names it a candidate, and its
     * callback finds the frame's last pose. the frames after arm it */
    waiter->flag = TRUE;
    CHECK(frame(2) == SHOWN_BOTH && fault == 0);
    SHOWS(0, waiter, 0.0F, 0.0F);
    SHOWS(1, waiter, 2.0F, 0.0F);
    CHECK(frame(2) == SHOWN_BOTH && fault == 0);
    SHOWS(0, waiter, 2.0F, 0.0F);
    SHOWS(1, waiter, 3.0F, 0.0F);
    /* the frame after it stops, it is a candidate still, and no step arms
     * it */
    waiter->flag = FALSE;
    CHECK(frame(2) == SHOWN_BOTH && fault == 0);
    SHOWS(0, waiter, 4.0F, 0.0F);
    SHOWS(1, waiter, 4.0F, 0.0F);
    return 0;
}

/* 11. each word of the pose. a task that draws and then changes one word, as
 * the gear turns ang.z, is given the pose its step 1 step found. one that
 * changes a word ahead of its draw is never armed, whichever word it is */
static Float word_now(const struct fake *fake, int word)
{
    const struct task_work *work = &fake->work;
    const Float words[POSE_WORDS] = {
        (Float)work->ang.x, (Float)work->ang.y, (Float)work->ang.z,
        work->pos.x,        work->pos.y,        work->pos.z,
        work->scl.x,        work->scl.y,        work->scl.z,
    };

    return words[word];
}
static int case_words(void)
{
    struct fake *after[POSE_WORDS], *around[POSE_WORDS];
    Float unit, next_unit, end, next_end;
    int w, n, o;

    start();
    for (w = 0; w < POSE_WORDS; w++) {
        after[w] = make(draw_bump_step, gated_draw, 0.0F);
        after[w]->flag = w;
        around[w] = make(bump_draw_bump_step, gated_draw, 0.0F);
        around[w]->flag = w;
    }
    WARM();
    CHECK(frame(2) == SHOWN_BOTH && fault == 0);
    for (w = 0; w < POSE_WORDS; w++) {
        n = (w + 1) % POSE_WORDS;
        unit = w < 3 ? (Float)TURN_UNIT : 1.0F;
        next_unit = n < 3 ? (Float)TURN_UNIT : 1.0F;
        end = word_now(after[w], w);
        CHECK(end == (Float)(2 * (ENGAGE_FRAMES + 2)) * unit);
        /* step 0's draw, then step 1's start, and no other word changed */
        POSED(0, after[w], w, end - 2.0F * unit);
        POSED(1, after[w], w, end - unit);
        for (o = 0; o < POSE_WORDS; o++) {
            if (o != w) {
                POSED(1, after[w], o, 0.0F);
            }
        }
        /* the frame's last pose, in the word ahead of the draw and in the
         * word after it */
        end = word_now(around[w], w);
        next_end = word_now(around[w], n);
        POSED(0, around[w], w, end - unit);
        POSED(0, around[w], n, next_end - 2.0F * next_unit);
        POSED(1, around[w], w, end);
        POSED(1, around[w], n, next_end);
    }
    return 0;
}

/* 12. a player that draws and then only turns. no player's place changes in
 * its step, so nothing but rewind_arm's refusal keeps the frame's last
 * angle for its callback. a task alone that does the same is given the
 * angle its step 1 step found, so the case sees a pose given */
static int case_player_turns(void)
{
    struct fake *player, *turner;
    Float end;

    start();
    player = make(draw_bump_step, gated_draw, 0.0F);
    player->flag = 1;
    player->task.motion = &player->motion;
    player_tasks[0] = &player->task;
    player_records[0] = &player_record;
    turner = make(draw_bump_step, gated_draw, 0.0F);
    turner->flag = 1;
    WARM();
    CHECK(frame(2) == SHOWN_BOTH && fault == 0);
    end = (Float)turner->work.ang.y;
    CHECK(end != 0.0F && (Float)player->work.ang.y == end);
    POSED(0, turner, 1, end - 2.0F * TURN_UNIT);
    POSED(1, turner, 1, end - TURN_UNIT);
    POSED(0, player, 1, end - 2.0F * TURN_UNIT);
    POSED(1, player, 1, end);
    return 0;
}

/* 13. a child whose parent runs its step by hand: once a step, twice in a
 * step, or on step 0 alone */
static int case_runs(void)
{
    struct fake *runner, *car;
    Float b;

    start();
    runner = make(runner_step, NULL, 0.0F);
    car = make_child(runner, draw_move_step, gated_draw, 0.0F);
    runs_first = runs_later = 1;
    WARM();
    /* once a step: the car is given the pose its step 1 step found */
    b = car->work.pos.x;
    CHECK(frame(2) == SHOWN_BOTH && fault == 0);
    SHOWS(0, car, b, 0.0F);
    SHOWS(1, car, b + 1.0F, 0.0F);
    /* twice on step 0: the second run's draw shows the moved pose in the
     * first picture. the second arming voids the slot, and the callback
     * finds the frame's last pose */
    runs_first = 2;
    b = car->work.pos.x;
    CHECK(frame(2) == SHOWN_BOTH && fault == 0);
    CHECK(seen[0][ID(car)].draws == 2 && seen[0][ID(car)].x == b + 1.0F);
    SHOWS(1, car, b + 3.0F, 0.0F);
    /* twice on step 1: the second take in one step voids the slot */
    runs_first = 1;
    runs_later = 2;
    b = car->work.pos.x;
    CHECK(frame(2) == SHOWN_BOTH && fault == 0);
    SHOWS(0, car, b, 0.0F);
    SHOWS(1, car, b + 3.0F, 0.0F);
    /* armed on step 0, and no later step runs it: the callback finds it
     * where step 0 left it, and never the pose of a slot no step filled */
    runs_later = 0;
    b = car->work.pos.x;
    CHECK(b != 0.0F);
    CHECK(frame(2) == SHOWN_BOTH && fault == 0);
    SHOWS(0, car, b, 0.0F);
    SHOWS(1, car, b + 1.0F, 0.0F);
    CHECK(car->work.pos.x == b + 1.0F);
    /* three steps, once each: nothing placed the car between its steps, so
     * its callback finds the pose step 2 found */
    runs_later = 1;
    b = car->work.pos.x;
    CHECK(frame(3) == SHOWN_BOTH && fault == 0);
    SHOWS(0, car, b, 0.0F);
    SHOWS(1, car, b + 2.0F, 0.0F);
    CHECK(car->work.pos.x == b + 3.0F);
    return 0;
}

/* 14. a task that takes a child in the frame. its callback and the child's
 * draw from each other's work, so both find the frame's last pose */
static int child_inside(int step)
{
    struct fake *lift, *handle;
    Float l;

    start();
    lift = make(spawn_lift_step, gated_draw, 0.0F);
    WARM();
    l = lift->work.pos.y;
    CHECK(frame(2) == SHOWN_BOTH && fault == 0);
    SHOWS(1, lift, 0.0F, l + 1.0F);
    /* the lift makes its handle inside its step. on step 0 that step still
     * arms it, and its step 1 step, which finds the child, voids the slot.
     * so does the step 1 step that makes the handle */
    probe = keep_states;
    lift->flag = step + 1;
    l = lift->work.pos.y;
    CHECK(frame(2) == SHOWN_BOTH && fault == 0);
    CHECK(lift->task.child != NULL);
    handle = FAKE(lift->task.child);
    CHECK(states[0][ID(lift)] == REWIND_ARMED);
    CHECK(states[1][ID(lift)] == REWIND_VOID);
    SHOWS(1, lift, 0.0F, l + 2.0F);
    if (step == 0) {
        SHOWS(1, handle, 0.0F, l + 12.0F);
    }
    return 0;
}
static int adopted(int after)
{
    struct fake *lift, *giver;
    Float l;

    start();
    giver = NULL;
    if (!after) {
        giver = make(adopt_step, NULL, 0.0F);
    }
    lift = make(spawn_lift_step, gated_draw, 0.0F);
    if (after) {
        giver = make(adopt_step, NULL, 0.0F);
    }
    giver->other = lift;
    WARM();
    /* another task gives the lift a child on step 1. ahead of the lift's
     * step, that step voids the slot. after it, the slot holds the pose the
     * step kept, and the pass, which finds the child, doesn't give it */
    probe = keep_states;
    giver->flag = TRUE;
    l = lift->work.pos.y;
    CHECK(frame(2) == SHOWN_BOTH && fault == 0);
    CHECK(lift->task.child != NULL);
    CHECK(states[1][ID(lift)] == (after ? REWIND_TAKEN : REWIND_VOID));
    SHOWS(1, lift, 0.0F, l + 2.0F);
    return 0;
}
static int case_children(void)
{
    PART(child_inside(0));
    PART(child_inside(1));
    PART(adopted(FALSE));
    PART(adopted(TRUE));
    return 0;
}

/* 15. a task deleted on step 0 once it is armed, and a task of its kind made
 * at its address in the same step. the deleted task's slot is void for the
 * frame's rest, so the new task's callback finds the frame's last pose: 501
 * where the maker drew it by name and step 1 stepped it, and 502 where the
 * maker ran its step too, which arms no void slot */
static int replaced(int how)
{
    struct fake *gear, *replacer;

    start();
    gear = make(draw_move_step, gated_draw, 0.0F);
    replacer = make(replace_step, NULL, 0.0F);
    replacer->other = gear;
    WARM();
    replacer->flag = how;
    CHECK(frame(2) == SHOWN_BOTH && fault == 0);
    CHECK(seen[0][ID(gear)].draws == 2 && seen[0][ID(gear)].x == 500.0F);
    SHOWS(1, gear, how == 1 ? 501.0F : 502.0F, 0.0F);
    return 0;
}
static int case_replaced(void)
{
    PART(replaced(1));
    PART(replaced(2));
    return 0;
}

/* whether probed has a slot as step 0 ends */
static struct task *probed;
static int probed_slot;
static void read_slot(int step)
{
    if (step == 0) {
        probed_slot = rewind_slot(probed, 0) != NULL;
    }
}

/* 16. a draw another task's step makes for a task by name */
static int case_named(void)
{
    struct fake *drawer, *prop, *flake, *sprayer, *relayed, *holder, *relay;
    struct fake *later, *late, *unseen, *blind, *last, *stand;
    Float b;

    start();
    drawer = make(self_other_step, gated_draw, 0.0F);
    prop = make(idle_step, NULL, 77.0F);
    drawer->other = prop;
    flake = make(draw_move_step, gated_draw, 0.0F);
    sprayer = make(self_other_step, gated_draw, 0.0F);
    sprayer->other = flake;
    relayed = make(outer_step, gated_draw, 0.0F);
    relayed->flag = TRUE;
    holder = make(idle_step, NULL, 0.0F);
    relay = make_child(holder, other_draw_step, gated_draw, 0.0F);
    relayed->other = relay;
    relay->other = relayed;
    later = make(draw_move_step, gated_draw, 0.0F);
    late = make(other_draw_step, NULL, 0.0F);
    late->flag = TRUE;
    late->other = later;
    unseen = make(draw_move_step, gated_draw, 0.0F);
    blind = make(other_draw_step, NULL, 0.0F);
    blind->other = unseen;
    last = make(self_other_step, gated_draw, 0.0F);
    stand = make(idle_step, NULL, 78.0F);
    last->other = stand;
    probed = &stand->task;
    probe = read_slot;
    WARM();
    b = drawer->work.pos.x;
    CHECK(frame(2) == SHOWN_BOTH && fault == 0);
    /* the draw a watched step makes for another task is no draw of its own
     * task: the drawer is given the pose its step 1 step found */
    SHOWS(0, drawer, b, 0.0F);
    SHOWS(1, drawer, b + 1.0F, 0.0F);
    SHOWS(1, sprayer, b + 1.0F, 0.0F);
    /* the flake's own step arms it, and then the sprayer's watched step
     * draws it by name where it has moved to. the first picture has that
     * pose, so the slot is void, and the callback finds the frame's last */
    CHECK(seen[0][ID(flake)].draws == 2 && seen[0][ID(flake)].x == b + 1.0F);
    SHOWS(1, flake, b + 2.0F, 0.0F);
    /* a step that draws, runs a watched step that draws it by name, moves
     * and draws again: the draw by name counts as a moved draw against its
     * watch, which misses the last draw. it is never armed */
    CHECK(seen[0][ID(relayed)].draws == 3 &&
          seen[0][ID(relayed)].x == b + 1.0F);
    SHOWS(1, relayed, b + 2.0F, 0.0F);
    /* a run by name on a later step is no step of the task's own: it keeps
     * no pose and voids none */
    SHOWS(1, later, b + 1.0F, 0.0F);
    /* a step with no watch, as a task with no callback's is, draws a task
     * by name after that task's own step armed it. the run by name voids
     * the slot, and the callback finds the frame's last pose, not the one
     * the first picture showed last */
    CHECK(seen[0][ID(unseen)].draws == 2 && seen[0][ID(unseen)].x == b + 1.0F);
    SHOWS(1, unseen, b + 2.0F, 0.0F);
    /* a task drawn by name that has no slot takes none for it, though
     * tasks ahead of it are armed */
    CHECK(!probed_slot);
    /* the frame after shows the same of each */
    b = drawer->work.pos.x;
    CHECK(frame(2) == SHOWN_BOTH && fault == 0);
    SHOWS(1, drawer, b + 1.0F, 0.0F);
    SHOWS(1, flake, b + 2.0F, 0.0F);
    SHOWS(1, relayed, b + 2.0F, 0.0F);
    SHOWS(1, later, b + 1.0F, 0.0F);
    return 0;
}

/* 17. a watched step that runs another watched step, which deletes the
 * first one's task on the step named, 0 or 1 */
static int nested(int step)
{
    struct fake *outer, *holder, *inner;
    Float b;

    start();
    outer = make(outer_step, gated_draw, 0.0F);
    holder = make(idle_step, NULL, 0.0F);
    inner = make_child(holder, assassin_step, gated_draw, 0.0F);
    outer->other = inner;
    inner->other = outer;
    WARM();
    b = outer->work.pos.x;
    CHECK(frame(2) == SHOWN_BOTH && fault == 0);
    /* each has its watch, one inside the other, and each is given the pose
     * its step 1 step found */
    SHOWS(1, outer, b + 1.0F, 0.0F);
    SHOWS(1, inner, b + 1.0F, 0.0F);
    /* the inner step deletes the outer task, inside the outer step. the
     * outer watch names no task then, and the pass draws nothing of it. on
     * step 0 the inner task's step runs no more, and its callback finds it
     * where step 0 left it. on step 1 it is given the pose that step found.
     * either is one step on */
    inner->flag = step + 1;
    b = inner->work.pos.x;
    CHECK(frame(2) == SHOWN_BOTH && fault == 0);
    SHOWS_NOTHING(1, outer);
    SHOWS(1, inner, b + 1.0F, 0.0F);
    return 0;
}
static int case_nested(void)
{
    PART(nested(0));
    PART(nested(1));
    return 0;
}

/* 18. a parent that takes its callback after its child's last step */
static int case_late_callback(void)
{
    struct fake *parent, *child;
    Float b;

    start();
    parent = make(family_step, NULL, 0.0F);
    child = make_child(parent, draw_move_step, gated_draw, 0.0F);
    WARM();
    /* under a parent with no callback, whose step 0 draw the pass replays,
     * the child is given the pose its step 1 step found */
    b = child->work.pos.x;
    CHECK(frame(2) == SHOWN_BOTH && fault == 0);
    SHOWS(1, child, b + 1.0F, 0.0F);
    SHOWS(1, parent, 0.0F, b);
    /* the parent takes its callback once the child's step 1 step has kept a
     * pose. the pass calls that callback, which finds the frame's last
     * pose, and gives the child no earlier one: the two draw as one */
    parent->flag = TRUE;
    b = child->work.pos.x;
    CHECK(frame(2) == SHOWN_BOTH && fault == 0);
    SHOWS(0, child, b, 0.0F);
    SHOWS(1, child, b + 2.0F, 0.0F);
    SHOWS(1, parent, 0.0F, b + 2.0F);
    /* the frame after, no watch takes the child */
    b = child->work.pos.x;
    CHECK(frame(2) == SHOWN_BOTH && fault == 0);
    SHOWS(1, child, b + 2.0F, 0.0F);
    SHOWS(1, parent, 0.0F, b + 2.0F);
    return 0;
}

/* 19. the words of a pose that address RAM, and those that only look so */
static int case_addresses(void)
{
    struct fake *before, *after, *far, *spinner, *gear;
    Float b, end;

    start();
    before = make(pointer_once_step, gated_draw, 0.0F);
    before->work.ang.x = (Angle)0x0c400000;
    after = make(pointer_once_step, gated_draw, 0.0F);
    after->work.ang.x = 0x100;
    far = make(draw_stride_step, gated_draw, 50000000.0F);
    spinner = make(draw_bump_step, gated_draw, 0.0F);
    spinner->flag = 2;
    spinner->work.ang.z = 0x2c000000;
    gear = make(draw_move_step, gated_draw, 0.0F);
    WARM();
    b = gear->work.pos.x;
    CHECK(frame(2) == SHOWN_BOTH && fault == 0);
    /* a word that addresses RAM and stands stops nothing */
    SHOWS(1, before, b + 1.0F, 0.0F);
    SHOWS(1, after, b + 1.0F, 0.0F);
    /* a place 50,000,000 out has the top byte 0x4c, and an angle of 11,264
     * turns 0x2c. each shares its low five bits with the three views of
     * RAM and addresses nothing, and each is given */
    SHOWS(1, far, far->work.pos.x - 16.0F, 0.0F);
    end = (Float)spinner->work.ang.z;
    POSED(0, spinner, 2, end - 2.0F * TURN_UNIT);
    POSED(1, spinner, 2, end - TURN_UNIT);
    /* a word that addressed RAM as the last step began, by the 0x0c view,
     * and holds an angle after it. a word that held an angle, and addresses
     * RAM by P2's view once that step ends. neither pose is given */
    before->flag = 1;
    after->flag = 2;
    b = gear->work.pos.x;
    CHECK(frame(2) == SHOWN_BOTH && fault == 0);
    SHOWS(1, gear, b + 1.0F, 0.0F);
    SHOWS(1, before, b + 2.0F, 0.0F);
    SHOWS(1, after, b + 2.0F, 0.0F);
    return 0;
}

/* 20. two tasks that share a bit of candidates */
static int case_shared(void)
{
    struct fake *gear, *waiter;
    int first = 0;
    int second = 0;
    int i, j;
    Float b;

    start();
    /* FAKES tasks pass the slots of marks, so two share one. the pair
     * whose later task comes first lies past FULL_TASKS: no two tasks of
     * another case share a bit */
    for (j = 1; j < FAKES && second == 0; j++) {
        for (i = 0; i < j; i++) {
            if (marks_slot(&fakes[i].task) == marks_slot(&fakes[j].task)) {
                first = i;
                second = j;
                break;
            }
        }
    }
    CHECK(second >= FULL_TASKS);
    gear = make_at(first, draw_move_step, gated_draw, 0.0F);
    waiter = make_at(second, wait_step, gated_draw, 0.0F);
    WARM();
    b = gear->work.pos.x;
    CHECK(frame(2) == SHOWN_BOTH && fault == 0);
    SHOWS(1, gear, b + 1.0F, 0.0F);
    /* the waiter stands. the gear's bit makes it a candidate, and it shows
     * one pose */
    SHOWS(0, waiter, 0.0F, 0.0F);
    SHOWS(1, waiter, 0.0F, 0.0F);
    /* the frame it starts to move, it is a candidate already, and is armed:
     * a frame sooner than case_evidence's waiter, whose bit is its own */
    waiter->flag = TRUE;
    CHECK(frame(2) == SHOWN_BOTH && fault == 0);
    SHOWS(0, waiter, 0.0F, 0.0F);
    SHOWS(1, waiter, 1.0F, 0.0F);
    return 0;
}

/* 21. a frame that keeps records and shows one picture */
static int case_held(void)
{
    struct fake *gear, *mover;
    Float b;

    start();
    gear = make(draw_move_step, gated_draw, 0.0F);
    mover = make(move_draw_step, gated_draw, 0.0F);
    WARM();
    /* a bitmap waits for its upload. the frame arms the gear on step 0,
     * shows one picture, and keeps no pose on step 1 */
    probe = keep_states;
    texture_queue_count = 1;
    b = gear->work.pos.x;
    CHECK(frame(2) == HELD_BITMAP && fault == 0 && flips == 1);
    CHECK(states[0][ID(gear)] == REWIND_ARMED &&
          states[1][ID(gear)] == REWIND_ARMED);
    CHECK(!rewinding_at[0] && !rewinding_at[1]);
    SHOWS(0, gear, b, 0.0F);
    SHOWS_NOTHING(1, gear);
    CHECK(gear->work.pos.x == b + 2.0F && mover->work.pos.x == b + 2.0F);
    /* the next frame splits, and the gear is given a pose at once: the held
     * frame's step 0 named it */
    texture_queue_count = 0;
    b = gear->work.pos.x;
    CHECK(frame(2) == SHOWN_BOTH && fault == 0 && flips == 2);
    SHOWS(0, gear, b, 0.0F);
    SHOWS(1, gear, b + 1.0F, 0.0F);
    SHOWS(1, mover, b + 2.0F, 0.0F);
    return 0;
}

/* the player's shapes, which its work's collision names */
#define PLAYER_SHAPES 2
static struct collision_work player_collision;
static struct collision_shape player_shapes[PLAYER_SHAPES];
/* the passes that called the player's callback */
static int player_passes;

/* a player's step: it draws, then moves, and steps its motion, its record
 * and a shape on from what it finds there */
static void player_step(struct task *task)
{
    stepped();
    gated_draw(task);
    task->work->pos.x += 1.0F;
    task->motion->speed.x += 1.0F;
    task->motion->record->action_speed += 1.0F;
    task->work->collision->shapes[1].center.x += 1.0F;
}

/* its callback, which in the pass steps on a field of its motion, its record
 * and a shape too, as Knuckles' steps his lean and moves a shape. the pass
 * puts each back as the callback ends */
static void player_draw(struct task *task)
{
    gated_draw(task);
    if (frame_redrawing) {
        task->motion->speed.x += 100.0F;
        task->motion->record->action_speed += 100.0F;
        task->work->collision->shapes[1].center.x += 100.0F;
        player_passes++;
    }
}

/* 22. frames that don't split keep no pose, and a split frame leaves every
 * work as 30 fps leaves it, as each step ends and as the frame ends. so it
 * leaves a player's motion, its record and its shapes */
#define REFERENCE_FRAMES 8
#define REFERENCE_TASKS 27
static struct task_work reference[REFERENCE_FRAMES][REFERENCE_TASKS];
static Uint32 reference_blocks[REFERENCE_FRAMES][REFERENCE_TASKS][BLOCK_WORDS];
static struct task_work step_reference[REFERENCE_FRAMES][3][REFERENCE_TASKS];
static Uint32 step_blocks[REFERENCE_FRAMES][3][REFERENCE_TASKS][BLOCK_WORDS];
/* the player's records past its work */
struct player_kept {
    struct task_motion motion;
    struct player record;
    struct collision_shape shapes[PLAYER_SHAPES];
};
static struct player_kept player_reference[REFERENCE_FRAMES];
static struct player_kept player_step_reference[REFERENCE_FRAMES][3];
/* the frame running and whether the split is wanted, for same_steps, and the
 * player */
static int same_frame;
static int same_wanted;
static struct fake *same_player;

/* keep the player's records past its work in kept, at 30 fps, or hold that
 * they are as kept */
static void player_same(struct player_kept *kept)
{
    struct player_kept now;

    memcpy(&now.motion, &same_player->motion, sizeof(now.motion));
    memcpy(&now.record, &player_record, sizeof(now.record));
    memcpy(now.shapes, player_shapes, sizeof(now.shapes));
    if (!same_wanted) {
        memcpy(kept, &now, sizeof(now));
    } else {
        HOLD(memcmp(kept, &now, sizeof(now)) == 0);
    }
}

/* a probe: each work and block once the step's present_step has run, ahead
 * of the next step, and the player's records. at 30 fps it keeps them, and
 * with the split wanted it holds that each is as 30 fps left it */
static void same_steps(int step)
{
    struct task_work *work;
    Uint32 *block;
    int j;

    player_same(&player_step_reference[same_frame][step]);
    for (j = 0; j < REFERENCE_TASKS; j++) {
        work = &step_reference[same_frame][step][j];
        block = step_blocks[same_frame][step][j];
        if (!same_wanted) {
            memcpy(work, &fakes[j].work, sizeof(struct task_work));
            memcpy(block, fakes[j].block, sizeof(fakes[j].block));
        } else {
            HOLD(memcmp(work, &fakes[j].work, sizeof(struct task_work)) == 0);
            HOLD(memcmp(block, fakes[j].block, sizeof(fakes[j].block)) == 0);
        }
    }
}
static int case_same(int wanted)
{
    struct fake *holder, *lift, *span, *fake;
    enum present_shown shown;
    int split = 0;
    Float x;
    int i, j;

    start();
    port_split_wanted = wanted;
    same_wanted = wanted;
    probe = same_steps;
    make(draw_move_step, gated_draw, 0.0F);
    make(move_draw_step, gated_draw, 0.0F);
    make(draw_move_step, NULL, 0.0F);
    holder = make(hold_step, NULL, 0.0F);
    holder->other = make(draw_fall_step, scribble_draw, 0.0F);
    lift = make(lift_step, gated_draw, 0.0F);
    make_child(lift, draw_step, gated_draw, 0.0F);
    make(ungated_step, ungated_draw, 0.0F);
    /* the tasks the pass gives the wider set, or refuses it */
    make(draw_count_step, gated_draw, 0.0F);
    make(draw_all_step, scrawl_draw, 0.0F);
    make(count_draw_count_step, scribble_draw, 0.0F)->flag = TRUE;
    fake = make(vars_word_step, scrawl_draw, 0.0F);
    fake->kind = 1;
    fake->flag = TRUE;
    fake = make(state_step, scrawl_draw, 0.0F);
    fake->kind = 2;
    fake->moves = TRUE;
    make(jet_step, jet_draw, 0.0F);
    make(plain_step, scrawl_draw, 0.0F)->kind = 2;
    make(lapse_step, scrawl_draw, 0.0F)->flag = TRUE;
    /* the tasks whose steps draw on step 1 too, between present_untimed's
     * begin and end */
    span = make(move_span_step, NULL, 0.0F);
    span->kind = SPAN_MODEL | SPAN_SPRITE | SPAN_FLAT;
    make(move_gated_span_step, gated_span_draw, 0.0F)->kind =
        SPAN_SPRITE | SPAN_FLAT;
    make(move_gated_span_step, NULL, 0.0F)->kind = SPAN_SPRITE;
    /* the tasks that draw from a record outside their work: one whose
     * callback writes the record once the pass gave it, one that counts in
     * it on both sides of its draw, and one whose block a later step
     * refuses */
    make_reader(read_step, read_scribble_draw, COUNTS_LATE | MOVES_LATE);
    make_reader(read_step, read_scribble_draw, COUNTS_EARLY | COUNTS_LATE);
    make_reader(read_twice_step, read_draw, 0)->flag = 3;
    /* the tasks that draw a value halfway in the pass: a flag whose draw
     * steps its frame after it draws, a walker whose callback writes its
     * work for the picture, and a mirror that draws another walker by that
     * walker's callback */
    make(flutter_step, flutter_draw, 0.0F);
    make(walker_step, walker_draw, 0.0F);
    fake = make(walker_step, walker_draw, 0.0F);
    make(draw_step, mirror_draw, 0.0F)->other = fake;
    /* a player whose callback the pass calls, with a value of its own in its
     * motion, its record and each shape */
    same_player = make(player_step, player_draw, 0.0F);
    same_player->task.motion = &same_player->motion;
    same_player->motion.record = &player_record;
    same_player->motion.speed.x = 3.0F;
    memset(&player_record, 0, sizeof(player_record));
    player_record.action_speed = 5.0F;
    memset(player_shapes, 0, sizeof(player_shapes));
    player_shapes[0].center.x = 7.0F;
    player_shapes[1].center.x = 11.0F;
    memset(&player_collision, 0, sizeof(player_collision));
    player_collision.count = PLAYER_SHAPES;
    player_collision.shapes = player_shapes;
    same_player->work.collision = &player_collision;
    player_tasks[0] = &same_player->task;
    player_records[0] = &player_record;
    player_passes = 0;
    CHECK(fake_count == REFERENCE_TASKS);
    for (i = 0; i < REFERENCE_FRAMES; i++) {
        same_frame = i;
        /* the fifth frame takes a third step at either rate */
        shown = frame(i == 5 ? 3 : 2);
        split += shown == SHOWN_BOTH;
        CHECK(fault == 0);
        player_same(&player_reference[i]);
        /* a frame that shows one picture draws what the shipped one does:
         * the span's model, sprite and 2D once each, at step 0's pose */
        if (shown != SHOWN_BOTH) {
            x = span->work.pos.x - (i == 5 ? 2.0F : 1.0F);
            SHOWS(0, span, x, 0.0F);
            SPRITES(0, span, x);
            FLATS(0, span, x);
        }
        for (j = 0; j < REFERENCE_TASKS; j++) {
            if (!wanted) {
                memcpy(&reference[i][j], &fakes[j].work,
                       sizeof(struct task_work));
                memcpy(reference_blocks[i][j], fakes[j].block,
                       sizeof(fakes[j].block));
                /* no pass ran, and no later step drew */
                CHECK(seen[1][j].draws == 0 && sprites_seen[1][j].draws == 0 &&
                      flats_seen[1][j].draws == 0);
            } else {
                CHECK(memcmp(&reference[i][j], &fakes[j].work,
                             sizeof(struct task_work)) == 0);
                CHECK(memcmp(reference_blocks[i][j], fakes[j].block,
                             sizeof(fakes[j].block)) == 0);
            }
        }
    }
    CHECK(wanted ? split == REFERENCE_FRAMES - ENGAGE_FRAMES && flips == split
                 : split == 0 && flips == 0);
    /* each split frame's pass called the player's callback */
    CHECK(player_passes == split);
    return 0;
}

/* 23. a watched step that runs another watched step, then moves and draws
 * again: its own watch is back for the second draw, which finds the pose
 * moved, so it is never armed */
static int case_outer_watch(void)
{
    struct fake *outer, *holder, *inner;
    Float b;

    start();
    outer = make(outer_step, gated_draw, 0.0F);
    outer->flag = TRUE;
    holder = make(idle_step, NULL, 0.0F);
    inner = make_child(holder, draw_move_step, gated_draw, 0.0F);
    outer->other = inner;
    WARM();
    b = outer->work.pos.x;
    CHECK(frame(2) == SHOWN_BOTH && fault == 0);
    CHECK(seen[0][ID(outer)].draws == 2 && seen[0][ID(outer)].x == b + 1.0F);
    SHOWS(1, outer, b + 2.0F, 0.0F);
    SHOWS(1, inner, b + 1.0F, 0.0F);
    return 0;
}

/* a draw that reads no work, and the step of a task that has none */
static int bare_draws[2];
static void bare_draw(struct task *task)
{
    (void)task;
    if ((frame_step == 0 || frame_redrawing) &&
        present_record(PRESENT_MODEL, &model, 0, 0, 0.0F, 0)) {
        port_draws_sent++;
        bare_draws[picture_now()]++;
    }
}
static void bare_step(struct task *task)
{
    stepped();
    if (frame_step == 0) {
        bare_draw(task);
    }
}

/* replaces its other, on step 0, by a task with no work at its address */
static void bare_replace_step(struct task *task)
{
    struct fake *slot = FAKE(task)->other;

    stepped();
    if (FAKE(task)->flag && frame_step == 0) {
        task_destroy(&slot->task);
        slot->task.step = bare_step;
        slot->task.draw = bare_draw;
        FAKE(task)->flag = 0;
    }
}

/* 24. a task with a callback and no work is never watched: each picture has
 * its one draw. nor is one made with no work at the address of an armed
 * task that step 0 deleted, which step 1 steps */
static int case_no_work(void)
{
    struct fake *bare, *gear, *doomed, *replacer;
    Float b;

    start();
    bare = make(bare_step, bare_draw, 0.0F);
    bare->task.work = NULL;
    gear = make(draw_move_step, gated_draw, 0.0F);
    doomed = make(draw_move_step, gated_draw, 0.0F);
    replacer = make(bare_replace_step, NULL, 0.0F);
    replacer->other = doomed;
    WARM();
    memset(bare_draws, 0, sizeof(bare_draws));
    b = gear->work.pos.x;
    CHECK(frame(2) == SHOWN_BOTH && fault == 0);
    SHOWS(1, gear, b + 1.0F, 0.0F);
    CHECK(bare_draws[0] == 1 && bare_draws[1] == 1);
    replacer->flag = TRUE;
    CHECK(frame(2) == SHOWN_BOTH && fault == 0);
    SHOWS(1, gear, b + 3.0F, 0.0F);
    CHECK(doomed->task.work == NULL && doomed->task.step == bare_step);
    CHECK(frame(2) == SHOWN_BOTH && fault == 0);
    return 0;
}

/* draws and moves. on step 1, with flag 1 it makes its other a player, and
 * with flag 2 it leaves the game without that player */
static void player_maker_step(struct task *task)
{
    stepped();
    gated_draw(task);
    task->work->pos.x += 1.0F;
    if (frame_step == 1 && FAKE(task)->flag) {
        player_tasks[1] =
            FAKE(task)->flag == 1 ? &FAKE(task)->other->task : NULL;
        FAKE(task)->flag = 0;
    }
}

/* 25. a step in which a player comes or goes is taken to have moved one by
 * hand: its task's callback finds the frame's last pose */
static int case_player_came(void)
{
    struct fake *maker, *body;
    Float b;

    start();
    maker = make(player_maker_step, gated_draw, 0.0F);
    body = make(idle_step, NULL, 0.0F);
    maker->other = body;
    WARM();
    b = maker->work.pos.x;
    CHECK(frame(2) == SHOWN_BOTH && fault == 0);
    SHOWS(1, maker, b + 1.0F, 0.0F);
    maker->flag = 1;
    b = maker->work.pos.x;
    CHECK(frame(2) == SHOWN_BOTH && fault == 0);
    SHOWS(1, maker, b + 2.0F, 0.0F);
    /* while the player stands, the step moves none, and its task is given
     * its pose */
    b = maker->work.pos.x;
    CHECK(frame(2) == SHOWN_BOTH && fault == 0);
    SHOWS(1, maker, b + 1.0F, 0.0F);
    maker->flag = 2;
    b = maker->work.pos.x;
    CHECK(frame(2) == SHOWN_BOTH && fault == 0 && player_tasks[1] == NULL);
    SHOWS(1, maker, b + 2.0F, 0.0F);
    return 0;
}

/* draws, runs its other's step, and moves. with flag set to a step, it then
 * deletes itself on that step */
static void run_then_die_step(struct task *task)
{
    stepped();
    gated_draw(task);
    present_run(&FAKE(task)->other->task, FAKE(task)->other->task.step);
    task->work->pos.x += 1.0F;
    if (FAKE(task)->flag == frame_step + 1) {
        task_destroy(task);
    }
}

/* 26. a watched step that deletes its own task after the watched step it
 * ran: no watch reads the deleted task's work, and the inner task is given
 * its pose all the same */
static int died_after_nested(int step)
{
    struct fake *outer, *holder, *inner;
    Float b;

    start();
    outer = make(run_then_die_step, gated_draw, 0.0F);
    holder = make(idle_step, NULL, 0.0F);
    inner = make_child(holder, draw_move_step, gated_draw, 0.0F);
    outer->other = inner;
    WARM();
    CHECK(frame(2) == SHOWN_BOTH && fault == 0);
    outer->flag = step + 1;
    b = inner->work.pos.x;
    CHECK(frame(2) == SHOWN_BOTH && fault == 0);
    SHOWS_NOTHING(1, outer);
    SHOWS(1, inner, b + 1.0F, 0.0F);
    return 0;
}
static int case_died_after_nested(void)
{
    PART(died_after_nested(0));
    PART(died_after_nested(1));
    return 0;
}

/* draws, places a shadow and moves, as a task with no callback may */
static void shadow_only_step(struct task *task)
{
    static const struct shadow_place place;

    stepped();
    gated_draw(task);
    present_shadow(&place);
    task->work->pos.x += 1.0F;
}

/* 27. a step with no watch places a shadow on step 0 */
static int case_unwatched_shadow(void)
{
    struct fake *plain;

    start();
    plain = make(shadow_only_step, NULL, 0.0F);
    WARM();
    CHECK(frame(2) == SHOWN_BOTH && fault == 0);
    CHECK(seen[0][ID(plain)].draws == 1);
    return 0;
}

/* 28. each field of the wider set. a task that draws and then counts in its
 * timer, its tick or a word of its vars is given the count its step 1 step
 * found, as one that moves is given its pose. a player is given none */
static int case_counts(void)
{
    struct fake *counter[FIELDS], *all, *player;
    int field, other, end;

    start();
    for (field = 0; field < FIELDS; field++) {
        counter[field] = make(draw_count_step, gated_draw, 0.0F);
        counter[field]->flag = field;
    }
    all = make(draw_all_step, gated_draw, 0.0F);
    player = make(draw_count_step, gated_draw, 0.0F);
    player->task.motion = &player->motion;
    player_tasks[0] = &player->task;
    player_records[0] = &player_record;
    WARM();
    CHECK(frame(2) == SHOWN_BOTH && fault == 0);
    end = 2 * (ENGAGE_FRAMES + 2);
    for (field = 0; field < FIELDS; field++) {
        CHECK(field_of(&counter[field]->work, field) == end);
        /* step 0's draw, then step 1's start, and no other field changed */
        COUNTED(0, counter[field], field, end - 2);
        COUNTED(1, counter[field], field, end - 1);
        for (other = 0; other < FIELDS; other++) {
            if (other != field) {
                COUNTED(1, counter[field], other, 0);
            }
        }
        SHOWS(1, counter[field], 0.0F, 0.0F);
        /* every field at once, with the pose, of a task that changes them
         * all */
        COUNTED(0, all, field, end - 2);
        COUNTED(1, all, field, end - 1);
    }
    SHOWS(0, all, (Float)(end - 2), 0.0F);
    SHOWS(1, all, (Float)(end - 1), 0.0F);
    /* a player's callback finds the frame's last count: rewind_arm refuses
     * it, and nothing else of the player's stands in the way */
    COUNTED(0, player, F_TIMER, end - 2);
    COUNTED(1, player, F_TIMER, end);
    /* each stands where 30 fps leaves it */
    CHECK(all->work.pos.x == (Float)end && all->work.timer == end &&
          player->work.timer == end);
    return 0;
}

/* 29. the fields that share a word. the tick shares its word with the mode,
 * the submode and the id, and the timer shares its word with the flags. the
 * callback of a task that changes its id and its flags after its draw finds
 * the tick and the timer its step 1 step found, beside the frame's last id
 * and flags */
static int case_flags(void)
{
    struct fake *all;
    const struct task_work *found;
    int end;

    start();
    all = make(draw_all_step, gated_draw, 0.0F);
    all->work.submode = 7;
    WARM();
    CHECK(frame(2) == SHOWN_BOTH && fault == 0);
    end = 2 * (ENGAGE_FRAMES + 2);
    CHECK(seen[0][ID(all)].draws == 1 && seen[1][ID(all)].draws == 1);
    /* the first picture's draw found each as step 0's step did */
    found = FOUND(0, all);
    CHECK(found->tick == end - 2 && found->timer == end - 2 &&
          found->id == 5 * (end - 2) && found->flags == 3 * (end - 2));
    found = FOUND(1, all);
    CHECK(found->tick == end - 1 && found->timer == end - 1);
    CHECK(found->id == 5 * end && found->flags == 3 * end);
    CHECK(found->mode == 1 && found->submode == 7);
    return 0;
}

/* 30. a field a draw found changed. a step that counts ahead of its draw, as
 * a task that moves first does, shows the count rightly from the frame's
 * last work. its task is given none of the wider set, the fields it changes
 * after its draws among it. it keeps the pose alone, by the pose's own
 * rule */
static int case_early(void)
{
    struct fake *counter, *mover, *still, *twice, *gear;
    int end;
    Float b;

    start();
    counter = make(count_draw_move_step, gated_draw, 0.0F);
    mover = make(count_draw_count_step, asking_draw, 0.0F);
    mover->flag = TRUE;
    still = make(count_draw_count_step, gated_draw, 0.0F);
    twice = make(draw_count_draw_step, gated_draw, 0.0F);
    gear = make(draw_move_step, asking_draw, 0.0F);
    CHECK(fake_count <= ASKERS);
    WARM();
    probe = keep_states;
    memset(answers, -1, sizeof(answers));
    CHECK(frame(2) == SHOWN_BOTH && fault == 0);
    end = 2 * (ENGAGE_FRAMES + 2);
    b = gear->work.pos.x - 2.0F;
    SHOWS(1, gear, b + 1.0F, 0.0F);
    /* the pose goes back, and the count ahead of the draw doesn't */
    SHOWS(1, counter, b + 1.0F, 0.0F);
    COUNTED(1, counter, F_TIMER, end);
    /* nor does a count after the draw, beside it */
    SHOWS(1, mover, b + 1.0F, 0.0F);
    COUNTED(1, mover, F_TIMER, end);
    COUNTED(1, mover, F_VARS, end);
    CHECK(states[0][ID(mover)] == REWIND_ARMED);
    /* present_rewound is FALSE for a task given the pose alone, whether it
     * counts ahead of its draw or never counts */
    CHECK(answers[ID(mover)] == FALSE && answers[ID(gear)] == FALSE);
    /* a task of that kind whose pose stands is given nothing, and takes no
     * slot */
    COUNTED(1, still, F_TIMER, end);
    COUNTED(1, still, F_VARS, end);
    CHECK(states[0][ID(still)] == -1);
    /* a step that draws, counts and draws again: its second draw finds the
     * count changed and the pose unmoved, so it keeps the pose alone */
    CHECK(seen[0][ID(twice)].draws == 2);
    SHOWS(1, twice, b + 1.0F, 0.0F);
    COUNTED(1, twice, F_TIMER, end);
    return 0;
}

/* 31. a word of the vars that changes and addresses RAM, as a pointer the
 * step takes anew. the task is given none of the wider set, though the word
 * addresses RAM on one side of its last step alone. it keeps the pose, by
 * the pose's own rule. a word that addresses RAM and stands stops nothing.
 * nor does one whose top byte only shares its low five bits with RAM's
 * views */
static int case_pointers(void)
{
    struct fake *pointer, *moving, *before, *after, *standing, *far, *posed;
    int end;

    start();
    posed = make(vars_word_step, gated_draw, 0.0F);
    posed->kind = 4;
    posed->flag = TRUE;
    pointer = make(vars_word_step, gated_draw, 0.0F);
    pointer->kind = 1;
    moving = make(vars_word_step, gated_draw, 0.0F);
    moving->kind = 1;
    moving->flag = TRUE;
    before = make(vars_word_step, gated_draw, 0.0F);
    before->kind = 2;
    after = make(vars_word_step, gated_draw, 0.0F);
    after->kind = 2;
    after->work.vars.l[1] = (Sint32)0x0c400000;
    standing = make(vars_word_step, gated_draw, 0.0F);
    standing->work.vars.l[1] = (Sint32)0x8c400000;
    far = make(vars_word_step, gated_draw, 0.0F);
    far->kind = 3;
    far->work.vars.l[1] = 0x4c000000;
    WARM();
    CHECK(frame(2) == SHOWN_BOTH && fault == 0);
    end = 2 * (ENGAGE_FRAMES + 2);
    /* the callback finds the frame's last count, and the frame's last
     * pointer */
    COUNTED(1, pointer, F_TIMER, end);
    CHECK(FOUND(1, pointer)->vars.l[1] == pointer->work.vars.l[1]);
    /* one that moves too keeps the pose its step 1 step found */
    SHOWS(1, moving, (Float)(end - 1), 0.0F);
    COUNTED(1, moving, F_TIMER, end);
    CHECK(FOUND(1, moving)->vars.l[1] == moving->work.vars.l[1]);
    /* a word that addressed RAM as the last step began, and holds a count
     * after it. a word that held a count, and addresses RAM by P2's view
     * once that step ends */
    CHECK(!RAM_WORD((Uint32)before->work.vars.l[1]) &&
          RAM_WORD((Uint32)after->work.vars.l[1]));
    COUNTED(1, before, F_TIMER, end);
    COUNTED(1, after, F_TIMER, end);
    /* a pointer that stands, and a count with the top byte 0x4c: each task
     * is given the count its step 1 step found */
    COUNTED(1, standing, F_TIMER, end - 1);
    COUNTED(1, far, F_TIMER, end - 1);
    CHECK(FOUND(1, far)->vars.l[1] == far->work.vars.l[1] - 16);
    /* a task that moves and counts, with a word of its pose that changes
     * and addresses RAM, is given nothing: neither the pose nor the count */
    SHOWS(1, posed, (Float)end, 0.0F);
    COUNTED(1, posed, F_TIMER, end);
    return 0;
}

/* 32. a submode that changes in the frame. the task is given none of the
 * wider set, and keeps the pose, by the pose's own rule, which reads no
 * submode. a task whose mode changes is given nothing */
static int case_submodes(void)
{
    struct fake *late, *early, *turner, *moving, *swinger, *moded, *steady;
    int end;

    start();
    late = make(state_step, gated_draw, 0.0F);
    early = make(state_step, gated_draw, 0.0F);
    turner = make(state_step, gated_draw, 0.0F);
    turner->kind = 2;
    moving = make(state_step, gated_draw, 0.0F);
    moving->moves = TRUE;
    swinger = make(state_step, gated_draw, 0.0F);
    swinger->kind = 2;
    swinger->moves = TRUE;
    moded = make(state_step, gated_draw, 0.0F);
    moded->kind = 1;
    moded->moves = TRUE;
    steady = make(state_step, gated_draw, 0.0F);
    WARM();
    probe = keep_states;
    late->flag = 1;
    early->flag = 2;
    moving->flag = 1;
    moded->flag = 1;
    CHECK(frame(2) == SHOWN_BOTH && fault == 0);
    end = 2 * (ENGAGE_FRAMES + 2);
    COUNTED(1, steady, F_TIMER, end - 1);
    /* a change that follows the last step's count leaves the slot what that
     * step kept, and the pass gives none of it */
    COUNTED(1, late, F_TIMER, end);
    CHECK(states[1][ID(late)] == REWIND_TAKEN);
    /* a change step 0's step leaves: step 1's step finds another submode,
     * and a task with no pose to keep has a void slot */
    COUNTED(1, early, F_TIMER, end);
    CHECK(states[0][ID(early)] == REWIND_ARMED &&
          states[1][ID(early)] == REWIND_VOID);
    /* a submode that turns each step is, at the pass, the one step 0's step
     * found. its step 1 step found another */
    CHECK(turner->work.submode == 0);
    COUNTED(1, turner, F_TIMER, end);
    CHECK(states[1][ID(turner)] == REWIND_VOID);
    /* a task that moves too keeps the pose its step 1 step found, whether
     * its submode changes once or on each step */
    SHOWS(1, moving, (Float)(end - 1), 0.0F);
    COUNTED(1, moving, F_TIMER, end);
    SHOWS(1, swinger, (Float)(end - 1), 0.0F);
    COUNTED(1, swinger, F_TIMER, end);
    CHECK(states[1][ID(swinger)] == REWIND_TAKEN);
    /* a mode that changes: the frame's last pose and count */
    SHOWS(1, moded, (Float)end, 0.0F);
    COUNTED(1, moded, F_TIMER, end);
    /* with its submode steady again, the next frame gives each its count */
    CHECK(frame(2) == SHOWN_BOTH && fault == 0);
    COUNTED(1, late, F_TIMER, end + 1);
    COUNTED(1, early, F_TIMER, end + 1);
    COUNTED(1, moving, F_TIMER, end + 1);
    COUNTED(1, moded, F_TIMER, end + 1);
    COUNTED(1, turner, F_TIMER, end + 2);
    /* in a frame of three steps each flag changes its state once, and a
     * third step changes none a flag doesn't name */
    late->flag = 1;
    early->flag = 2;
    CHECK(frame(3) == SHOWN_BOTH && fault == 0);
    CHECK(late->work.submode == 2 && early->work.submode == 2 &&
          moving->work.submode == 1 && moded->work.mode == 2 &&
          steady->work.submode == 0);
    return 0;
}

/* 33. a callback that writes every byte of its work, its collision and its
 * event among them, where the pass gave it the pose and the wider set. the
 * pass puts the frame's last work back whole */
static int case_scrawls(void)
{
    struct fake *all;
    struct task_work expect;
    unsigned long rnext;
    int end;

    start();
    all = make(draw_all_step, scrawl_draw, 0.0F);
    WARM();
    _rnext = rnext = 12345;
    CHECK(frame(2) == SHOWN_BOTH && fault == 0);
    end = 2 * (ENGAGE_FRAMES + 2);
    SHOWS(1, all, (Float)(end - 1), 0.0F);
    COUNTED(1, all, F_TIMER, end - 1);
    COUNTED(1, all, F_TICK, end - 1);
    COUNTED(1, all, F_VARS + 2, end - 1);
    /* the work the steps left, to the byte */
    memset(&expect, 0, sizeof(expect));
    expect.mode = 1;
    expect.id = 5 * end;
    expect.tick = end;
    expect.flags = 3 * end;
    expect.timer = end;
    expect.vars.l[0] = expect.vars.l[1] = expect.vars.l[2] = end;
    expect.pos.x = (Float)end;
    CHECK(memcmp(&all->work, &expect, sizeof(expect)) == 0 && _rnext == rnext);
    return 0;
}

/* 34. a callback that steps its tick back to what its last step drew, as
 * sai_draw does for the jet. present_rewound tells it whether the pass gave
 * the work that tick already. either way the jet goes by the tick the last
 * step found */
static struct fake *asker;
static void run_after_pass(void)
{
    present_run(&asker->task, ask_step);
}
static int rewound_beside(int beside)
{
    struct fake *counter = NULL;
    struct fake *sai;
    int end;

    start();
    if (beside) {
        /* a task ahead of the sai that the pass gives the wider set */
        counter = make(draw_count_step, gated_draw, 0.0F);
        bystander = &counter->task;
    }
    sai = make(jet_step, jet_draw, 0.0F);
    WARM();
    /* a sai that stands draws and then counts: the pass gives it the tick,
     * and its callback steps back nothing. a step run for it by name once
     * the pass has ended finds present_rewound FALSE */
    asker = sai;
    after_pass = run_after_pass;
    CHECK(frame(2) == SHOWN_BOTH && fault == 0);
    after_pass = NULL;
    end = sai->work.tick;
    CHECK(asked && jets[0] == end - 2 && jets[1] == end - 1);
    if (beside) {
        COUNTED(1, counter, F_TIMER, end - 1);
    }
    /* a sai that drives moves ahead of its draw, and is given nothing. its
     * callback finds the frame's last tick and steps it back. the answer of
     * the frame before, when the pass gave it the tick, doesn't hold over:
     * with no task beside it no task is armed, and rewind_give never runs */
    sai->flag = TRUE;
    CHECK(frame(2) == SHOWN_BOTH && fault == 0);
    end = sai->work.tick;
    CHECK(!asked && jets[0] == end - 2 && jets[1] == end - 1);
    CHECK(frame(2) == SHOWN_BOTH && fault == 0);
    end = sai->work.tick;
    CHECK(!asked && jets[1] == end - 1);
    /* the frame it stands again names it, and the frame after gives it the
     * tick */
    sai->flag = FALSE;
    CHECK(frame(2) == SHOWN_BOTH && fault == 0);
    end = sai->work.tick;
    CHECK(!asked && jets[1] == end - 1);
    CHECK(frame(2) == SHOWN_BOTH && fault == 0);
    end = sai->work.tick;
    CHECK(asked && jets[1] == end - 1);
    return 0;
}
static int case_rewound(void)
{
    PART(rewound_beside(FALSE));
    PART(rewound_beside(TRUE));
    return 0;
}

/* 35. a step that calls present_plain. its task is given no earlier pose and
 * none of the wider set, whichever of the frame's steps makes the call */
static int case_plain(void)
{
    struct fake *each, *later, *first, *twin, *outer, *holder, *inner;
    int end;

    start();
    each = make(plain_step, gated_draw, 0.0F);
    each->kind = 1;
    later = make(plain_step, gated_draw, 0.0F);
    later->kind = 2;
    first = make(plain_step, gated_draw, 0.0F);
    first->kind = 3;
    twin = make(plain_step, gated_draw, 0.0F);
    outer = make(outer_step, gated_draw, 0.0F);
    holder = make(idle_step, NULL, 0.0F);
    inner = make_child(holder, plain_step, NULL, 0.0F);
    inner->kind = 1;
    outer->other = inner;
    WARM();
    probe = keep_states;
    CHECK(frame(2) == SHOWN_BOTH && fault == 0);
    end = 2 * (ENGAGE_FRAMES + 2);
    /* the same step with no call is given both */
    SHOWS(1, twin, (Float)(end - 1), 0.0F);
    COUNTED(1, twin, F_TIMER, end - 1);
    /* a call on each step, or on step 0 alone: step 0 neither arms the task
     * nor names it, so it takes no slot */
    SHOWS(0, each, (Float)(end - 2), 0.0F);
    SHOWS(1, each, (Float)end, 0.0F);
    COUNTED(1, each, F_TIMER, end);
    CHECK(states[0][ID(each)] == -1 && states[1][ID(each)] == -1);
    SHOWS(1, first, (Float)end, 0.0F);
    COUNTED(1, first, F_TIMER, end);
    CHECK(states[0][ID(first)] == -1);
    /* a call on step 1 alone: step 0 armed the task, and the call voids its
     * slot */
    SHOWS(1, later, (Float)end, 0.0F);
    COUNTED(1, later, F_TIMER, end);
    CHECK(states[0][ID(later)] == REWIND_ARMED &&
          states[1][ID(later)] == REWIND_VOID);
    /* a call from a step with no watch of its own, which a watched step
     * runs, is no call of that step's task: the outer task is given its
     * pose */
    SHOWS(1, outer, (Float)(end - 1), 0.0F);
    return 0;
}

/* 36. the Sky Deck shell, which draws its trail from a record the pass can
 * give no earlier value of. where step 1 draws nothing, the pass would show
 * the shell where its step 1 step found it and the trail's head a step on.
 * the shell calls present_plain, so the pass shows both as the frame left
 * them. its twin, which makes no call, shows the gap */
static int case_trail(void)
{
    struct fake *camera, *shell, *twin;
    Float b;

    start();
    camera = make(camera_step, gated_draw, 0.0F);
    camera_work = camera->task.work;
    shell = make(trail_step, trail_draw, 0.0F);
    shell->kind = 1;
    twin = make(trail_step, trail_draw, 0.0F);
    CHECK(ID(twin) < TRAIL_TASKS);
    probe = read_later;
    WARM();
    /* the camera stands: step 1 draws each shell itself, where its step 1
     * step found it, with the head that step found, and the pass leaves it
     * to that draw */
    camera->flag = TRUE;
    b = shell->work.pos.x;
    CHECK(frame(2) == SHOWN_BOTH && fault == 0 && drew_later);
    SHOWS(1, shell, b + 10.0F, 0.0F);
    CHECK(heads[1][ID(shell)] == b + 10.0F);
    SHOWS(1, twin, b + 10.0F, 0.0F);
    CHECK(heads[1][ID(twin)] == b + 10.0F);
    /* the camera moved over that frame's later steps alone, and stands over
     * this frame's step 0: step 1 draws nothing, and the pass calls each
     * callback */
    b = shell->work.pos.x;
    CHECK(frame(2) == SHOWN_BOTH && fault == 0 && !drew_later);
    SHOWS(0, shell, b, 0.0F);
    CHECK(heads[0][ID(shell)] == b);
    SHOWS(1, shell, b + 20.0F, 0.0F);
    CHECK(heads[1][ID(shell)] == b + 20.0F);
    COUNTED(1, shell, F_TIMER, shell->work.timer);
    /* the twin is given the place its step 1 step found, and its head is a
     * step past it */
    SHOWS(1, twin, b + 10.0F, 0.0F);
    CHECK(heads[1][ID(twin)] == b + 20.0F);
    return 0;
}

/* 37. a field step 0's step leaves alone, which the last step changes. no
 * step that drew changed it, so nothing says which side of the last step's
 * draws the change lies. the task is given none of the wider set, and keeps
 * the pose */
static int case_lapse(void)
{
    struct fake *still, *moving, *steady, *wordy;
    int end;

    start();
    still = make(lapse_step, gated_draw, 0.0F);
    moving = make(lapse_step, gated_draw, 0.0F);
    moving->moves = TRUE;
    steady = make(lapse_step, gated_draw, 0.0F);
    wordy = make(lapse_step, gated_draw, 0.0F);
    wordy->kind = 1;
    WARM();
    CHECK(frame(2) == SHOWN_BOTH && fault == 0);
    end = 2 * (ENGAGE_FRAMES + 2);
    COUNTED(1, still, F_TIMER, end - 1);
    COUNTED(1, moving, F_TIMER, end - 1);
    COUNTED(1, wordy, F_VARS, end - 1);
    still->flag = moving->flag = wordy->flag = TRUE;
    CHECK(frame(2) == SHOWN_BOTH && fault == 0);
    end += 2;
    COUNTED(1, steady, F_TIMER, end - 1);
    CHECK(still->work.vars.l[2] == 1 && moving->work.vars.l[2] == 1);
    COUNTED(1, still, F_TIMER, end);
    COUNTED(1, still, F_VARS + 2, 1);
    /* each word of the vars is a field of its own: a task that counts in
     * the first word on every step, and in the last on its last step
     * alone, is given neither */
    COUNTED(1, wordy, F_VARS, end);
    COUNTED(1, wordy, F_VARS + 2, 1);
    SHOWS(1, moving, (Float)(end - 1), 0.0F);
    COUNTED(1, moving, F_TIMER, end);
    COUNTED(1, moving, F_VARS + 2, 1);
    /* a frame whose last step changes no such field gives the count again */
    still->flag = moving->flag = FALSE;
    CHECK(frame(2) == SHOWN_BOTH && fault == 0);
    end += 2;
    COUNTED(1, still, F_TIMER, end - 1);
    COUNTED(1, moving, F_TIMER, end - 1);
    return 0;
}

/* 38. a count that starts, and a frame of three steps. the frame a task
 * starts to count names it a candidate, and its callback finds the frame's
 * last count. the frames after arm it. in a frame that takes a third step,
 * the callback finds the count that step found */
static int case_count_starts(void)
{
    struct fake *waiter, *counter;
    int end;

    start();
    waiter = make(wait_count_step, gated_draw, 0.0F);
    counter = make(draw_count_step, gated_draw, 0.0F);
    WARM();
    /* a task that stands and counts nothing is given nothing */
    probe = keep_states;
    CHECK(frame(2) == SHOWN_BOTH && fault == 0);
    COUNTED(1, waiter, F_TIMER, 0);
    CHECK(states[0][ID(waiter)] == -1 &&
          states[0][ID(counter)] == REWIND_ARMED);
    waiter->flag = TRUE;
    CHECK(frame(2) == SHOWN_BOTH && fault == 0);
    COUNTED(0, waiter, F_TIMER, 0);
    COUNTED(1, waiter, F_TIMER, 2);
    CHECK(states[0][ID(waiter)] == -1);
    CHECK(frame(2) == SHOWN_BOTH && fault == 0);
    COUNTED(0, waiter, F_TIMER, 2);
    COUNTED(1, waiter, F_TIMER, 3);
    CHECK(states[1][ID(waiter)] == REWIND_TAKEN);
    /* three steps: the pass follows step 2, and gives what that step
     * found */
    end = counter->work.timer;
    CHECK(frame(3) == SHOWN_BOTH && fault == 0);
    COUNTED(0, counter, F_TIMER, end);
    COUNTED(1, counter, F_TIMER, end + 2);
    CHECK(counter->work.timer == end + 3 &&
          states[2][ID(counter)] == REWIND_TAKEN);
    return 0;
}

/* 39. the flags and the id are no field of the wider set, though they share
 * their words with the timer and the tick. a step that changes them ahead
 * of its draw and counts after it is given its count, whichever field it
 * counts in. so is a task whose flags and id another task writes after its
 * last step, as the collisions do */
static int case_unwatched(void)
{
    struct fake *timed, *ticked, *worded, *gate, *meddler;
    int end;

    start();
    timed = make(flag_draw_count_step, gated_draw, 0.0F);
    timed->kind = F_TIMER;
    ticked = make(flag_draw_count_step, gated_draw, 0.0F);
    ticked->kind = F_TICK;
    worded = make(flag_draw_count_step, gated_draw, 0.0F);
    worded->kind = F_VARS;
    gate = make(draw_count_step, gated_draw, 0.0F);
    gate->flag = F_VARS;
    meddler = make(meddle_step, NULL, 0.0F);
    meddler->other = gate;
    WARM();
    CHECK(frame(2) == SHOWN_BOTH && fault == 0);
    end = 2 * (ENGAGE_FRAMES + 2);
    COUNTED(1, timed, F_TIMER, end - 1);
    COUNTED(1, ticked, F_TICK, end - 1);
    COUNTED(1, worded, F_VARS, end - 1);
    COUNTED(1, gate, F_VARS, end - 1);
    /* each beside the frame's last flags and id */
    CHECK(FOUND(1, gate)->flags == gate->work.flags &&
          FOUND(1, gate)->id == gate->work.id &&
          FOUND(1, timed)->flags == timed->work.flags &&
          FOUND(1, ticked)->id == ticked->work.id);
    return 0;
}

/* 40. the evidence of every draw a candidate's step makes. a step whose
 * first draw finds its timer changed and whose last finds it as the step
 * began changed a field ahead of a draw. its task is given none of the wider
 * set, and takes no slot */
static int case_restored(void)
{
    struct fake *counter;
    int end;

    start();
    counter = make(restore_step, gated_draw, 0.0F);
    WARM();
    probe = keep_states;
    CHECK(frame(2) == SHOWN_BOTH && fault == 0);
    end = 2 * (ENGAGE_FRAMES + 2);
    COUNTED(1, counter, F_TIMER, end - 1);
    counter->flag = TRUE;
    CHECK(frame(2) == SHOWN_BOTH && fault == 0);
    end += 2;
    CHECK(seen[0][ID(counter)].draws == 2 && counter->work.timer == end);
    COUNTED(1, counter, F_TIMER, end);
    CHECK(states[0][ID(counter)] == -1);
    return 0;
}

/* 41. the evidence of every shadow. a task that places its shadow after it
 * counts is given none of the wider set in any frame: the shadow stands for
 * a draw that found the count changed */
static int case_shadow_count(void)
{
    struct fake *counter;
    int end, i;

    start();
    counter = make(count_shadow_step, gated_draw, 0.0F);
    WARM();
    end = 2 * (ENGAGE_FRAMES + 1);
    for (i = 0; i < 4; i++) {
        CHECK(frame(2) == SHOWN_BOTH && fault == 0);
        end += 2;
        CHECK(counter->work.timer == end);
        COUNTED(1, counter, F_TIMER, end);
    }
    return 0;
}

/* 42. the pose as the field step 0's step leaves alone. a task armed for its
 * timer whose last step starts to move is given neither the count nor the
 * pose that step found: no step drew the earlier count at the later place,
 * and nothing arms the task for its pose */
static int case_lapse_pose(void)
{
    struct fake *platform;
    int end;
    Float x;

    start();
    platform = make(count_then_go_step, gated_draw, 0.0F);
    WARM();
    CHECK(frame(2) == SHOWN_BOTH && fault == 0);
    end = 2 * (ENGAGE_FRAMES + 2);
    COUNTED(1, platform, F_TIMER, end - 1);
    platform->flag = TRUE;
    x = platform->work.pos.x;
    CHECK(frame(2) == SHOWN_BOTH && fault == 0);
    end += 2;
    CHECK(platform->work.pos.x == x + 1.0F && platform->work.timer == end);
    SHOWS(1, platform, x + 1.0F, 0.0F);
    COUNTED(1, platform, F_TIMER, end);
    return 0;
}

/* 43. a task deleted on step 0 once it is armed, with no draw by name and
 * no second arming to void its slot. a task of its kind made at its address
 * in the same step draws and stands on step 0, and moves on step 1 by the
 * step and in the mode the slot keeps. the deleted task's slot is void all
 * the same, and the new task's callback finds the frame's last pose, not
 * the 500 its step 1 step found */
static int case_forgotten(void)
{
    struct fake *old, *maker;

    start();
    old = make(wait_step, gated_draw, 0.0F);
    old->flag = TRUE;
    maker = make(remake_same_step, NULL, 0.0F);
    maker->other = old;
    WARM();
    probe = keep_states;
    maker->flag = TRUE;
    CHECK(frame(2) == SHOWN_BOTH && fault == 0);
    CHECK(old->work.pos.x == 501.0F);
    CHECK(states[0][ID(old)] == REWIND_VOID);
    SHOWS(1, old, 501.0F, 0.0F);
    return 0;
}

/* 44. more tasks that only count than the slots give such tasks, made ahead
 * of a gear and of a task that moves and counts. the first REWIND_COUNTS of
 * them take slots, and the callbacks of the rest find the frame's last
 * count. the gear, armed for its pose, takes a slot past them and is given
 * its pose. so does the task armed for its pose and its count, which is
 * given both. present_figures gives the slots as full, since a task found
 * none, and both pictures show: the slots hold no split off. with no more
 * counting tasks than REWIND_COUNTS, each is given its count, and the
 * figure is the percent of the slots taken. a task that only counts takes
 * no slot once REWIND_COUNTS gears have theirs, and a gear made after it
 * still does */
static struct present_figures figured;
static int figures_read;
static void read_figures(void)
{
    figures_read = present_figures(&figured);
}
static int crowded(int counters)
{
    struct fake *counter[REWIND_MOST];
    struct fake *gear, *lift;
    int taken = counters < REWIND_COUNTS ? counters : REWIND_COUNTS;
    int end, i;
    Float b;

    start();
    CHECK(counters <= REWIND_MOST && counters + 2 <= FULL_TASKS);
    for (i = 0; i < counters; i++) {
        counter[i] = make(draw_count_step, gated_draw, 0.0F);
    }
    gear = make(draw_move_step, gated_draw, 0.0F);
    lift = make(lapse_step, gated_draw, 0.0F);
    lift->moves = TRUE;
    probe = count_slots;
    WARM();
    after_pass = read_figures;
    figures_read = FALSE;
    b = gear->work.pos.x;
    CHECK(frame(2) == SHOWN_BOTH && fault == 0);
    end = 2 * (ENGAGE_FRAMES + 2);
    SHOWS(0, gear, b, 0.0F);
    SHOWS(1, gear, b + 1.0F, 0.0F);
    SHOWS(1, lift, b + 1.0F, 0.0F);
    COUNTED(1, lift, F_TIMER, end - 1);
    CHECK(count_between == taken + 2);
    for (i = 0; i < counters; i++) {
        COUNTED(1, counter[i], F_TIMER, i < REWIND_COUNTS ? end - 1 : end);
    }
    CHECK(figures_read && figured.out == STORES);
    CHECK(figured.full[STORE_REWINDS] ==
          (counters > REWIND_COUNTS ? 100
                                    : (Uint32)(taken + 2) * 100 / REWIND_MOST));
    return 0;
}
static int outnumbered(void)
{
    struct fake *gear[REWIND_COUNTS + 1];
    struct fake *counter;
    int end, i;
    Float b;

    start();
    for (i = 0; i < REWIND_COUNTS; i++) {
        gear[i] = make(draw_move_step, gated_draw, 0.0F);
    }
    counter = make(draw_count_step, gated_draw, 0.0F);
    gear[i] = make(draw_move_step, gated_draw, 0.0F);
    probe = count_slots;
    WARM();
    after_pass = read_figures;
    figures_read = FALSE;
    b = gear[0]->work.pos.x;
    CHECK(frame(2) == SHOWN_BOTH && fault == 0);
    end = 2 * (ENGAGE_FRAMES + 2);
    CHECK(count_between == REWIND_COUNTS + 1);
    for (i = 0; i <= REWIND_COUNTS; i++) {
        SHOWS(1, gear[i], b + 1.0F, 0.0F);
    }
    COUNTED(1, counter, F_TIMER, end);
    CHECK(figures_read && figured.full[STORE_REWINDS] == 100);
    return 0;
}
static int case_crowded(void)
{
    PART(crowded(REWIND_MOST));
    PART(crowded(REWIND_COUNTS));
    PART(crowded(REWIND_COUNTS / 4));
    PART(outnumbered());
    return 0;
}

/* the land's draw: it reads the scroll and the tile, as the land's draw
 * reads its models' UVs and materials */
static void land_draw(struct task *task)
{
    if (frame_step == 0) {
        model_draw(task);
        scroll_seen[picture_now()] = SCROLL;
        tile_seen[picture_now()] = tile;
        land_draws[picture_now()]++;
    }
}

/* the land: it draws ahead of the tasks that scroll and cycle its models */
static void land_step(struct task *task)
{
    stepped();
    land_draw(task);
}

/* a sky that draws on each step that draws, ahead of the task that scrolls
 * what it reads, as the Mystic Ruins' sky draws the station's sea */
static void sky_draw(struct task *task)
{
    if (FRAME_DRAWS()) {
        ungated_draw(task);
        sky_seen[picture_now()] = SCROLL;
    }
}
static void sky_step(struct task *task)
{
    stepped();
    sky_draw(task);
}

/* scrolls the land's model a unit a step, behind the land, as Mystic Ruins'
 * scroll_step does. with flag set it names the scroll on a split frame's
 * later steps, ahead of its write, between present_untimed's begin and end.
 * with flag 2 it then deletes itself on step 1. with flag 3 it names the
 * scroll twice, and with flag 4 it first names more bytes than a store
 * holds */
static void scroller_step(struct task *task)
{
    int flag = FAKE(task)->flag;

    stepped();
    if (flag && frame_split && frame_step != 0) {
        present_untimed(TRUE);
        if (flag == 4) {
            present_found(&SCROLL, 0xfffffffeU);
        }
        present_found(&SCROLL, sizeof(SCROLL));
        if (flag == 3) {
            present_found(&SCROLL, sizeof(SCROLL));
        }
        /* each call puts timer 1 back as it found it: stopped on step 1,
         * where present_untimed stops it */
        HOLD(timer_register ==
             (frame_step == 1 ? (TIMER_RUNS & ~STR1) : TIMER_RUNS));
        present_untimed(FALSE);
    }
    SCROLL++;
    if (flag == 2 && frame_step == 1) {
        task_destroy(task);
    }
}

/* cycles the land's texture behind the land: the next tile each kind steps,
 * as cycle_step's delay holds one. with flag set it names the material on
 * every step, with no test of its own of the frame or the step */
static void tile_step(struct task *task)
{
    stepped();
    if (FAKE(task)->flag) {
        present_found(material, sizeof(material));
        HOLD(timer_register == TIMER_RUNS);
    }
    if (++FAKE(task)->moves == FAKE(task)->kind) {
        FAKE(task)->moves = 0;
        tile++;
    }
}

/* a callback that, with flag set, takes the pass's time: the pass stops
 * ahead of the next */
static void slow_draw(struct task *task)
{
    gated_draw(task);
    if (frame_redrawing && FAKE(task)->flag) {
        clock_now += 2 * VSYNC_COUNTS;
    }
}

/* the bytes of first_held an entry for a block of bytes bytes takes */
#define FOUND_ROOM(bytes)                                                      \
    ((Uint32)((sizeof(struct found) + 2 * (bytes) + HELD_UNIT - 1) &           \
              ~(size_t)(HELD_UNIT - 1)))
/* a probe, and the pass's end: first_draws' top and whether a block is
 * named as each step ends and as the pass ends. where found_room isn't
 * negative, step 0's end first leaves that many bytes of first_held's
 * room */
#define PASS_END 3
static int found_room;
static Uint32 tops[PASS_END + 1];
static int named_at[PASS_END + 1];
static void read_founds(int step)
{
    if (step == 0 && found_room >= 0) {
        first_draws.top = draws_reach(&first_draws) + found_room;
    }
    tops[step] = first_draws.top;
    named_at[step] = founds != NULL;
}
static void read_founds_end(void)
{
    read_founds(PASS_END);
}

/* a frame of the land's, with what the last one showed forgotten */
static enum present_shown found_frame(int steps)
{
    memset(scroll_seen, 0, sizeof(scroll_seen));
    memset(tile_seen, 0, sizeof(tile_seen));
    memset(land_draws, 0, sizeof(land_draws));
    memset(sky_seen, 0, sizeof(sky_seen));
    memset(tops, 0, sizeof(tops));
    memset(named_at, 0, sizeof(named_at));
    return frame(steps);
}

/* the land, its sky, the tasks that scroll and cycle its models, and a
 * task with no callback behind them, whose step 0 draw the pass replays
 * from first_held's entries */
static struct fake *scroller, *tiler, *rider;
static void found_start(void)
{
    start();
    memset(scroll, 0, sizeof(scroll));
    memset(material, 0, sizeof(material));
    found_room = -1;
    found_copies = 0;
    make(land_step, land_draw, 0.0F);
    make(sky_step, sky_draw, 0.0F);
    scroller = make(scroller_step, NULL, 0.0F);
    tiler = make(tile_step, NULL, 0.0F);
    tiler->kind = 1;
    rider = make(draw_move_step, NULL, 0.0F);
    probe = read_founds;
    after_pass = read_founds_end;
}

/* the blocks a step names, and the room they take */
static int found_named(void)
{
    Uint32 one = FOUND_ROOM(sizeof(SCROLL));
    Uint32 t;
    Sint16 k;
    Float b;

    found_start();
    WARM();
    /* unnamed, the pass draws the scroll and the tile as the frame left
     * them: the state the next first picture shows. the sky drew the scroll
     * on step 1, a step short of that */
    k = SCROLL;
    t = tile;
    b = rider->work.pos.x;
    CHECK(found_frame(2) == SHOWN_BOTH && fault == 0);
    CHECK(land_draws[0] == 1 && land_draws[1] == 1);
    CHECK(scroll_seen[0] == k && scroll_seen[1] == k + 2);
    CHECK(tile_seen[0] == t && tile_seen[1] == t + 2);
    CHECK(sky_seen[0] == k && sky_seen[1] == k + 1);
    CHECK(!named_at[1] && !named_at[PASS_END] && tops[PASS_END] == tops[0]);
    SHOWS(0, rider, b, 0.0F);
    SHOWS(1, rider, b, 0.0F);
    /* named, the pass draws each as its writer's last step found it, as the
     * sky drew the scroll, and puts the frame's last back. step 0 names
     * nothing, though the last frame split. each block takes its entry of
     * first_held's room on step 1, under what step 0 kept there, and the
     * frame's end gives the room back */
    scroller->flag = 1;
    tiler->flag = 1;
    k = SCROLL;
    t = tile;
    b = rider->work.pos.x;
    CHECK(found_frame(2) == SHOWN_BOTH && fault == 0);
    CHECK(land_draws[0] == 1 && land_draws[1] == 1);
    CHECK(scroll_seen[0] == k && scroll_seen[1] == k + 1);
    CHECK(tile_seen[0] == t && tile_seen[1] == t + 1);
    CHECK(sky_seen[0] == k && sky_seen[1] == k + 1);
    CHECK(SCROLL == k + 2 && tile == t + 2);
    CHECK(!named_at[0] && named_at[1] && named_at[PASS_END]);
    CHECK(tops[0] - tops[1] == one + FOUND_ROOM(sizeof(material)) &&
          tops[PASS_END] == tops[1]);
    CHECK(founds == NULL && first_draws.top == sizeof(first_held));
    CHECK(found_copies == 2);
    /* the replay of the rider's draw, in the pass's tail, finds the
     * frame's last scroll, and its own entries whole */
    SHOWS(0, rider, b, 0.0F);
    SHOWS(1, rider, b, 0.0F);
    CHECK(replay_seen == k + 2);
    /* the material's other words stand */
    CHECK(material[0] == 0 && material[1] == 0 && material[3] == 0 &&
          material[4] == 0 && material[5] == 0);
    /* the next first picture shows the next state: a new one in each */
    CHECK(found_frame(2) == SHOWN_BOTH && fault == 0);
    CHECK(scroll_seen[0] == k + 2 && scroll_seen[1] == k + 3);
    CHECK(tile_seen[0] == t + 2 && tile_seen[1] == t + 3);
    /* three steps: what the frame's last step found. step 2's blocks take
     * the room step 1's give back */
    k = SCROLL;
    t = tile;
    CHECK(found_frame(3) == SHOWN_BOTH && fault == 0);
    CHECK(scroll_seen[0] == k && scroll_seen[1] == k + 2);
    CHECK(tile_seen[0] == t && tile_seen[1] == t + 2);
    CHECK(SCROLL == k + 3 && tile == t + 3);
    CHECK(named_at[2] && tops[2] == tops[1] && tops[PASS_END] == tops[1]);
    /* a block named twice goes back as the frame left it, and the bytes
     * beside it stand */
    scroller->flag = 3;
    tiler->flag = 0;
    k = SCROLL;
    CHECK(found_frame(2) == SHOWN_BOTH && fault == 0);
    CHECK(scroll_seen[1] == k + 1 && SCROLL == k + 2);
    CHECK(tops[0] - tops[1] == 2 * one);
    CHECK(scroll[0] == 0 && scroll[2] == 0 && scroll[3] == 0);
    /* a frame that keeps records and shows one picture names nothing: a
     * bitmap waits for its upload */
    scroller->flag = 1;
    tiler->flag = 1;
    texture_queue_count = 1;
    k = SCROLL;
    CHECK(found_frame(2) == HELD_BITMAP && fault == 0);
    CHECK(scroll_seen[0] == k && land_draws[1] == 0 && SCROLL == k + 2);
    CHECK(!named_at[1] && !named_at[PASS_END] && tops[PASS_END] == tops[0]);
    texture_queue_count = 0;
    k = SCROLL;
    CHECK(found_frame(2) == SHOWN_BOTH && fault == 0);
    CHECK(scroll_seen[0] == k && scroll_seen[1] == k + 1);
    /* nor does a frame that doesn't want the split. the frame after the
     * split is unwanted may still split, as the frame ahead of it planned */
    port_split_wanted = FALSE;
    found_frame(2);
    k = SCROLL;
    CHECK(found_frame(2) == SHOWN_UNWANTED && fault == 0);
    CHECK(scroll_seen[0] == k && land_draws[1] == 0 && SCROLL == k + 2);
    CHECK(!named_at[1] && !named_at[PASS_END] && tops[PASS_END] == tops[0]);
    return 0;
}

/* blocks with no room in first_held. each draws as the frame left it, both
 * pictures show, and the split holds: the store ran out of nothing a
 * picture needs */
static int found_full(void)
{
    Uint32 one = FOUND_ROOM(sizeof(SCROLL));
    Uint32 t;
    Sint16 k;
    Float b;

    found_start();
    scroller->flag = 1;
    tiler->flag = 1;
    WARM();
    /* a unit short of the scroll's entry: neither block is kept */
    found_room = (int)(one - HELD_UNIT);
    k = SCROLL;
    t = tile;
    b = rider->work.pos.x;
    CHECK(found_frame(2) == SHOWN_BOTH && fault == 0);
    CHECK(scroll_seen[0] == k && scroll_seen[1] == k + 2);
    CHECK(tile_seen[0] == t && tile_seen[1] == t + 2);
    CHECK(SCROLL == k + 2 && tile == t + 2);
    CHECK(!named_at[1] && !named_at[PASS_END] && tops[PASS_END] == tops[0]);
    SHOWS(1, rider, b, 0.0F);
    /* room for the scroll's entry alone: the tile draws as the frame left
     * it */
    found_room = (int)one;
    k = SCROLL;
    t = tile;
    b = rider->work.pos.x;
    CHECK(found_frame(2) == SHOWN_BOTH && fault == 0);
    CHECK(scroll_seen[0] == k && scroll_seen[1] == k + 1);
    CHECK(tile_seen[0] == t && tile_seen[1] == t + 2);
    CHECK(SCROLL == k + 2 && tile == t + 2);
    CHECK(named_at[1] && tops[0] - tops[1] == one);
    SHOWS(1, rider, b, 0.0F);
    /* more bytes than a store holds take no entry, and the block named
     * after them takes its own */
    found_room = -1;
    scroller->flag = 4;
    k = SCROLL;
    t = tile;
    CHECK(found_frame(2) == SHOWN_BOTH && fault == 0);
    CHECK(scroll_seen[1] == k + 1 && tile_seen[1] == t + 1);
    CHECK(SCROLL == k + 2 && tile == t + 2);
    CHECK(tops[0] - tops[1] == one + FOUND_ROOM(sizeof(material)));
    return 0;
}

/* a writer deleted once it has named its block, and a pass that stops */
static int found_gone(void)
{
    struct fake *slow;
    Uint32 t;
    Sint16 k;

    /* the pass leaves a deleted task's block as the frame left it, and
     * still gives the block a task ahead of it named */
    start();
    memset(scroll, 0, sizeof(scroll));
    memset(material, 0, sizeof(material));
    found_room = -1;
    make(land_step, land_draw, 0.0F);
    tiler = make(tile_step, NULL, 0.0F);
    tiler->kind = 1;
    tiler->flag = 1;
    scroller = make(scroller_step, NULL, 0.0F);
    scroller->flag = 1;
    probe = read_founds;
    after_pass = read_founds_end;
    WARM();
    scroller->flag = 2;
    k = SCROLL;
    t = tile;
    CHECK(found_frame(2) == SHOWN_BOTH && fault == 0);
    CHECK(scroller->task.step == NULL);
    CHECK(scroll_seen[0] == k && scroll_seen[1] == k + 2 && SCROLL == k + 2);
    CHECK(tile_seen[0] == t && tile_seen[1] == t + 1 && tile == t + 2);
    /* a pass that stops ahead of the land puts the frame's last back */
    start();
    memset(scroll, 0, sizeof(scroll));
    found_room = -1;
    slow = make(draw_move_step, slow_draw, 0.0F);
    make(land_step, land_draw, 0.0F);
    scroller = make(scroller_step, NULL, 0.0F);
    scroller->flag = 1;
    probe = read_founds;
    after_pass = read_founds_end;
    WARM();
    slow->flag = 1;
    k = SCROLL;
    CHECK(found_frame(2) == HELD_STOPPED && fault == 0);
    CHECK(named_at[1] && land_draws[1] == 0 && SCROLL == k + 2);
    return 0;
}

/* a frame whose step 1 draws nothing, as case_later's second: the pass
 * calls the sky's callback too, which finds the scroll as the land's does */
static int found_later(void)
{
    struct fake *camera;
    Sint16 k;

    start();
    memset(scroll, 0, sizeof(scroll));
    found_room = -1;
    camera = make(camera_step, gated_draw, 0.0F);
    camera_work = camera->task.work;
    make(land_step, land_draw, 0.0F);
    make(sky_step, sky_draw, 0.0F);
    scroller = make(scroller_step, NULL, 0.0F);
    scroller->flag = 1;
    probe = read_later;
    WARM();
    /* the camera stands, and the sky draws on step 1 itself */
    camera->flag = TRUE;
    k = SCROLL;
    CHECK(found_frame(2) == SHOWN_BOTH && fault == 0 && drew_later);
    CHECK(scroll_seen[1] == k + 1 && sky_seen[1] == k + 1);
    /* the camera moved over that frame's later steps alone, so this
     * frame's step 1 draws nothing, and the pass calls both callbacks */
    k = SCROLL;
    CHECK(found_frame(2) == SHOWN_BOTH && fault == 0 && !drew_later);
    CHECK(land_draws[1] == 1 && scroll_seen[1] == k + 1);
    CHECK(sky_seen[1] == k + 1 && SCROLL == k + 2);
    /* unnamed, both draw the scroll as the frame left it */
    scroller->flag = 0;
    k = SCROLL;
    CHECK(found_frame(2) == SHOWN_BOTH && fault == 0 && !drew_later);
    CHECK(scroll_seen[1] == k + 2 && sky_seen[1] == k + 2);
    return 0;
}

/* the pictures in a row that show each tile of a flipbook that holds one
 * for delay steps, over 24 split frames: the fewest and the most, but for
 * the run the frames start in and the one they end in */
static int tile_runs(int delay, int flag, int *least, int *most)
{
    Uint32 last = 0;
    int runs = 0;
    int run = 0;
    int i, picture;

    found_start();
    scroller->flag = flag;
    tiler->flag = flag;
    tiler->kind = delay;
    WARM();
    *least = 1000;
    *most = 0;
    for (i = 0; i < 24; i++) {
        CHECK(found_frame(2) == SHOWN_BOTH && fault == 0);
        for (picture = 0; picture < 2; picture++) {
            CHECK(land_draws[picture] == 1);
            if ((i != 0 || picture != 0) && tile_seen[picture] == last) {
                run++;
                continue;
            }
            if (runs++ > 1) {
                *least = run < *least ? run : *least;
                *most = run > *most ? run : *most;
            }
            last = tile_seen[picture];
            run = 1;
        }
    }
    CHECK(runs > 4);
    return 0;
}

/* a flipbook's pictures. one that holds each texture five steps, as Emerald
 * Coast's waves and the Mystic Ruins' station do, shows it in four pictures
 * and six by turns unnamed, and in five named. one that holds each two
 * steps or four shows it in as many pictures either way, as Emerald Coast's
 * sand does, which names nothing. a scroll shows each state in two pictures
 * unnamed, and in one named */
static int found_runs(void)
{
    static const struct {
        int delay;
        int flag;
        int least;
        int most;
    } rows[] = {
        {5, 0, 4, 6}, {5, 1, 5, 5}, {2, 0, 2, 2}, {2, 1, 2, 2},
        {4, 0, 4, 4}, {4, 1, 4, 4}, {1, 0, 2, 2}, {1, 1, 1, 1},
    };
    int least, most;
    Uint32 i;

    for (i = 0; i < sizeof(rows) / sizeof(rows[0]); i++) {
        PART(tile_runs(rows[i].delay, rows[i].flag, &least, &most));
        CHECK(least == rows[i].least && most == rows[i].most);
    }
    return 0;
}

/* a block longer than a word, as a run of UVs is, whose last word moves by a
 * step of its upper half. the land's scroll is two bytes and its tile a word
 * that stays under 0x10000, so no other check reads past a block's first
 * half */
#define UV_WORDS 4
static Uint32 uvs[UV_WORDS];
/* the block as the pass's draw read it, and as the writer's step found it */
static Uint32 uvs_seen[UV_WORDS];
static Uint32 uvs_found[UV_WORDS];

/* the land's callback, which reads the block */
static void uvs_draw(struct task *task)
{
    gated_draw(task);
    if (frame_redrawing) {
        memcpy(uvs_seen, uvs, sizeof(uvs));
    }
}
/* the land, which draws by its callback */
static void uv_land_step(struct task *task)
{
    stepped();
    task->draw(task);
}
/* the writer, which steps behind the land: it names the block, then moves
 * each word, the last by a step of its upper half */
static void uv_writer_step(struct task *task)
{
    int i;

    (void)task;
    stepped();
    present_found(uvs, sizeof(uvs));
    memcpy(uvs_found, uvs, sizeof(uvs));
    for (i = 0; i < UV_WORDS; i++) {
        uvs[i] += i == UV_WORDS - 1 ? 0x10000 : 1;
    }
}

/* each word of a long block: the pass draws every byte of it as the
 * writer's last step found it, and puts the frame's last back */
static int found_long(void)
{
    int f, i;

    start();
    memset(uvs, 0, sizeof(uvs));
    make(uv_land_step, uvs_draw, 0.0F);
    make(uv_writer_step, NULL, 0.0F);
    WARM();
    for (f = 0; f < 4; f++) {
        CHECK(frame(2) == SHOWN_BOTH && fault == 0);
        CHECK(memcmp(uvs_seen, uvs_found, sizeof(uvs)) == 0);
        for (i = 0; i < UV_WORDS; i++) {
            CHECK(uvs[i] == uvs_found[i] + (i == UV_WORDS - 1 ? 0x10000 : 1));
        }
    }
    return 0;
}

/* The jungle's five meshes. Each has its own UV list and the fifth
 * moves backwards. The land reads only through the mesh pointer. */
#define BANKS 5
#define PAIRS 266
static const int pairs[BANKS] = {48, 32, 14, 46, 126};
static NJS_MESHSET banks[BANKS];
static NJS_COLOR river[PAIRS];
static NJS_COLOR before_scroll[PAIRS], second_view[PAIRS];
static int borrowed[BANKS];
static int phase;

static void river_draw(struct task *task)
{
    int i, at = 0;

    gated_draw(task);
    for (i = 0; i < BANKS; i++) {
        if (frame_redrawing) {
            borrowed[i] = banks[i].vertuv != river + at;
            memcpy(second_view + at, banks[i].vertuv,
                   pairs[i] * sizeof(NJS_COLOR));
        } else {
            HOLD(banks[i].vertuv == river + at);
        }
        at += pairs[i];
    }
}

static void river_step(struct task *task)
{
    int i, j, at = 0;
    int delta;

    stepped();
    memcpy(before_scroll, river, sizeof(river));
    present_untimed(TRUE);
    if (FAKE(task)->flag == 1) {
        present_found_uv(banks, 0x40000001U);
    }
    for (i = 0; i < BANKS; i++) {
        present_found_uv(&banks[i], pairs[i]);
    }
    present_untimed(FALSE);
    HOLD(timer_register == TIMER_RUNS);
    phase = (phase + 1) & 255;
    delta = phase ? 1 : -255;
    for (i = 0; i < BANKS; i++) {
        HOLD(banks[i].vertuv == river + at);
        for (j = 0; j < pairs[i]; j++) {
            river[at++].tex.v += i == BANKS - 1 ? -delta : delta;
        }
    }
    if (FAKE(task)->flag == 2 && frame_step == 1) {
        task_destroy(task);
    }
}

static int found_uv(void)
{
    struct fake *writer;
    Uint32 room = 0;
    int i, f, at = 0;

    start();
    for (i = 0; i < BANKS; i++) {
        banks[i].vertuv = river + at;
        at += pairs[i];
        room += (sizeof(struct found) + 2 * sizeof(NJS_COLOR *) +
                 pairs[i] * sizeof(NJS_COLOR) + HELD_UNIT - 1) &
                ~(size_t)(HELD_UNIT - 1);
    }
    CHECK(at == PAIRS && room < FOUND_ROOM(sizeof(river)));
    for (i = 0; i < PAIRS; i++) {
        river[i].color = UV(i, 32767 - i);
    }
    make(uv_land_step, river_draw, 0.0F);
    writer = make(river_step, NULL, 0.0F);
    probe = read_founds;
    found_room = (int)room;
    WARM();
    phase = 253;
    for (f = 0; f < 4; f++) {
        CHECK(found_frame(f % 2 ? 2 : 3) == SHOWN_BOTH && fault == 0);
        CHECK(!memcmp(second_view, before_scroll, sizeof(river)));
        CHECK(tops[0] - tops[1] == room);
        for (i = 0, at = 0; i < BANKS; i++) {
            CHECK(borrowed[i] && banks[i].vertuv == river + at);
            at += pairs[i];
        }
    }
    /* An impossible count takes no room. The last list alone falls
     * back to its live coordinates when the store is one unit short. */
    writer->flag = 1;
    found_room -= HELD_UNIT;
    CHECK(found_frame(2) == SHOWN_BOTH && fault == 0);
    for (i = 0; i < BANKS; i++) {
        CHECK(borrowed[i] == (i != BANKS - 1));
    }
    at = PAIRS - pairs[BANKS - 1];
    CHECK(!memcmp(second_view, before_scroll, at * sizeof(NJS_COLOR)));
    CHECK(!memcmp(second_view + at, river + at,
                  pairs[BANKS - 1] * sizeof(NJS_COLOR)));
    writer->flag = 2;
    found_room = -1;
    CHECK(found_frame(2) == SHOWN_BOTH && fault == 0);
    CHECK(!memcmp(second_view, river, sizeof(river)));
    return 0;
}

/* 45. bytes a task draws from, which a task behind it writes each step: the
 * land's scroll and its textures. unnamed, the pass draws them as the frame
 * left them, and each state shows in two pictures. named by present_found,
 * the pass draws them as the writer's last step found them, and puts the
 * frame's last back */
static int case_found(void)
{
    PART(found_named());
    PART(found_full());
    PART(found_gone());
    PART(found_later());
    PART(found_runs());
    PART(found_long());
    PART(found_uv());
    return 0;
}

/* a probe: what read_later keeps, and with nobody set, on step 1, an
 * njDrawSprite2D sprite that no task's step draws, between present_untimed's
 * begin and end. NOBODY is the entry of flats_seen that counts it */
#define NOBODY (FAKES - 1)
static int nobody;
static void spans_probe(int step)
{
    NJS_SPRITE flat = sprite_3d;

    read_later(step);
    if (nobody && step == 1 && FRAME_DRAWS()) {
        present_untimed(TRUE);
        flat.p.x = (Float)NOBODY;
        if (present_sprite(PRESENT_SPRITE_2D, &flat, 0, 0, -1.0F, 0)) {
            flat_note(&flat);
        }
        present_untimed(FALSE);
    }
}

/* step 1 draws: each task that draws there shows its own step 1's pose in
 * the second picture, once */
static int spans_drawn(void)
{
    struct fake *gated, *lamp, *spark, *both, *late, *called, *mixed;
    struct fake *sign, *gated_sign, *called_sign, *block;
    struct fake *gated_ripple, *ripple;
    Float b, at;
    int count;

    start();
    gated = make(move_sprite_gated_step, NULL, 0.0F);
    gated->kind = SPAN_SPRITE;
    lamp = make(move_span_step, NULL, 0.0F);
    lamp->kind = SPAN_SPRITE;
    spark = make(move_sprite_step, NULL, 0.0F);
    both = make(move_span_step, NULL, 0.0F);
    both->kind = SPAN_MODEL | SPAN_SPRITE;
    late = make(move_span_step, NULL, 0.0F);
    late->kind = SPAN_MODEL;
    called = make(move_gated_span_step, gated_span_draw, 0.0F);
    called->kind = SPAN_SPRITE;
    mixed = make(move_gated_span_step, NULL, 0.0F);
    mixed->kind = SPAN_SPRITE | SPAN_FLAT;
    sign = make(move_span_step, NULL, 0.0F);
    sign->kind = SPAN_FLAT;
    gated_sign = make(move_sprite_gated_step, NULL, 0.0F);
    gated_sign->kind = SPAN_FLAT;
    called_sign = make(move_gated_span_step, gated_span_draw, 0.0F);
    called_sign->kind = SPAN_FLAT;
    block = make(trail_step, trail_draw, 0.0F);
    CHECK(ID(block) < TRAIL_TASKS);
    gated_ripple = make(move_sprite_gated_step, NULL, 0.0F);
    gated_ripple->kind = SPAN_NINJA;
    ripple = make(move_span_step, NULL, 0.0F);
    ripple->kind = SPAN_NINJA;
    nobody = TRUE;
    probe = spans_probe;
    WARM();
    count = lamp->work.vars.l[2];
    CHECK(frame(2) == SHOWN_BOTH && flips == 2 && fault == 0);
    b = lamp->work.pos.x - 2.0F;
    /* a sprite behind the game's own gate, of a task with no callback: the
     * second picture replays step 0's */
    SPRITES(0, gated, b + 1.0F);
    SPRITES(1, gated, b + 1.0F);
    /* the same sprite drawn on step 1 too is the second picture's own. it
     * stands for step 0's there, and no first picture replays it */
    SPRITES(0, lamp, b + 1.0F);
    SPRITES(1, lamp, b + 2.0F);
    /* a sprite drawn on every step with no such begin and end shows beside
     * the other half's in each picture, as the shipped frame shows two. the
     * replayed one is each picture's last */
    CHECK(sprites_seen[0][ID(spark)].draws == 2 &&
          sprites_seen[0][ID(spark)].x == b);
    CHECK(sprites_seen[1][ID(spark)].draws == 2 &&
          sprites_seen[1][ID(spark)].x == b + 1.0F);
    /* a model drawn there keeps the pass off its task: one draw a picture,
     * each at its own step's pose. so with a sprite beside it, as the Sky
     * Deck aircraft's lamps are */
    SHOWS(0, late, b + 1.0F, 0.0F);
    SHOWS(1, late, b + 2.0F, 0.0F);
    SHOWS(0, both, b + 1.0F, 0.0F);
    SHOWS(1, both, b + 2.0F, 0.0F);
    SPRITES(0, both, b + 1.0F);
    SPRITES(1, both, b + 2.0F);
    /* a task with a callback that draws its sprite there alone: the pass
     * still calls the callback, whose model draws and whose sprite doesn't */
    SHOWS(0, called, b + 1.0F, 0.0F);
    SHOWS(1, called, b + 2.0F, 0.0F);
    SPRITES(0, called, b + 1.0F);
    SPRITES(1, called, b + 2.0F);
    /* a task with no callback that draws its sprites there alone: the pass
     * still replays step 0's model */
    SHOWS(1, mixed, b + 1.0F, 0.0F);
    SPRITES(1, mixed, b + 2.0F);
    FLATS(1, mixed, b + 2.0F);
    /* njDrawSprite2D's sprite goes as njDrawSprite3D's does */
    FLATS(0, sign, b + 1.0F);
    FLATS(1, sign, b + 2.0F);
    FLATS(0, gated_sign, b + 1.0F);
    FLATS(1, gated_sign, b + 1.0F);
    FLATS(0, called_sign, b + 1.0F);
    FLATS(1, called_sign, b + 2.0F);
    SHOWS(1, called_sign, b + 2.0F, 0.0F);
    /* a task that draws first, with a callback, as a Red Mountain step block
     * is: step 1 draws it where that step found it, with the record outside
     * its work as that step found it, and the pass calls no callback */
    at = block->work.pos.x - 20.0F;
    SHOWS(0, block, at, 0.0F);
    SHOWS(1, block, at + 10.0F, 0.0F);
    CHECK(heads[1][ID(block)] == at + 10.0F);
    /* a draw Ninja makes itself is kept for no replay. behind the game's
     * own gate, with no callback, the second picture shows none of it.
     * drawn on step 1 too, it shows once in each picture, as the Egg
     * Walker's stomp ripple does */
    SHOWS(0, gated_ripple, b + 1.0F, 0.0F);
    SHOWS_NOTHING(1, gated_ripple);
    SHOWS(0, ripple, b + 1.0F, 0.0F);
    SHOWS(1, ripple, b + 2.0F, 0.0F);
    /* the next first picture replays the one sprite drawn with no begin and
     * end, and the one no task's step drew, which marks no task */
    CHECK(later_draws.count == 1 && later_flats.count == 1);
    CHECK(flats_seen[1][NOBODY].draws == 1);
    /* the write the draw holds to step 0 ran once */
    CHECK(lamp->work.vars.l[2] == count + 1);
    /* a frame of three steps: the second picture shows what step 1 drew,
     * and a third step draws nothing */
    b = lamp->work.pos.x;
    CHECK(frame(3) == SHOWN_BOTH && fault == 0);
    CHECK(flats_seen[0][NOBODY].draws == 1);
    SPRITES(0, lamp, b + 1.0F);
    SPRITES(1, lamp, b + 2.0F);
    SHOWS(1, late, b + 2.0F, 0.0F);
    SHOWS(1, both, b + 2.0F, 0.0F);
    SPRITES(1, both, b + 2.0F);
    FLATS(1, sign, b + 2.0F);
    SPRITES(1, called, b + 2.0F);
    SHOWS(1, ripple, b + 2.0F, 0.0F);
    CHECK(lamp->work.pos.x == b + 3.0F && lamp->work.vars.l[2] == count + 2);
    nobody = FALSE;
    return 0;
}

/* step 1 draws nothing, frame_later_draws being FALSE: the pass draws each
 * task as it draws one whose step never draws on step 1 */
static int spans_held(void)
{
    struct fake *camera, *lamp, *both, *late, *called, *sign, *called_sign;
    struct fake *block, *ripple;
    Float b, at;

    start();
    camera = make(camera_step, gated_draw, 0.0F);
    camera_work = camera->task.work;
    lamp = make(move_span_step, NULL, 0.0F);
    lamp->kind = SPAN_SPRITE;
    both = make(move_span_step, NULL, 0.0F);
    both->kind = SPAN_MODEL | SPAN_SPRITE;
    late = make(move_span_step, NULL, 0.0F);
    late->kind = SPAN_MODEL;
    called = make(move_gated_span_step, gated_span_draw, 0.0F);
    called->kind = SPAN_SPRITE;
    sign = make(move_span_step, NULL, 0.0F);
    sign->kind = SPAN_FLAT;
    called_sign = make(move_gated_span_step, gated_span_draw, 0.0F);
    called_sign->kind = SPAN_FLAT;
    block = make(trail_step, trail_draw, 0.0F);
    CHECK(ID(block) < TRAIL_TASKS);
    ripple = make(move_span_step, NULL, 0.0F);
    ripple->kind = SPAN_NINJA;
    probe = spans_probe;
    WARM();
    camera->flag = TRUE;
    b = lamp->work.pos.x;
    CHECK(frame(2) == SHOWN_BOTH && fault == 0 && drew_later);
    SPRITES(1, lamp, b + 2.0F);
    /* the camera moved over that frame's later steps alone, and stands over
     * this frame's step 0 */
    b = lamp->work.pos.x;
    at = block->work.pos.x;
    CHECK(frame(2) == SHOWN_BOTH && fault == 0 && !drew_later);
    /* a task with no callback: the replay of step 0's draws */
    SPRITES(0, lamp, b + 1.0F);
    SPRITES(1, lamp, b + 1.0F);
    SHOWS(1, late, b + 1.0F, 0.0F);
    SHOWS(1, both, b + 1.0F, 0.0F);
    SPRITES(1, both, b + 1.0F);
    FLATS(1, sign, b + 1.0F);
    /* a task with a callback: the callback's draws, its sprite among them */
    SHOWS(1, called, b + 2.0F, 0.0F);
    SPRITES(1, called, b + 2.0F);
    FLATS(1, called_sign, b + 2.0F);
    /* the block's callback is given the place its step 1 step found, and
     * the record outside its work is a step past it */
    SHOWS(1, block, at + 10.0F, 0.0F);
    CHECK(heads[1][ID(block)] == at + 20.0F);
    /* a draw Ninja makes itself has no replay: the first picture alone
     * shows it */
    SHOWS(0, ripple, b + 1.0F, 0.0F);
    SHOWS_NOTHING(1, ripple);
    CHECK(later_draws.count == 0 && later_flats.count == 0);
    return 0;
}

/* tasks with no destructor that delete themselves on step 1, after an
 * njDrawSprite3D sprite there or an njDrawSprite2D one. their marks go with
 * them, but the second picture still shows step 1's sprite alone, where a
 * task is made in the freed slot too */
static int spans_deleted(void)
{
    struct fake *gone, *sign, *maker;
    Float b;

    start();
    gone = make(move_span_step, NULL, 0.0F);
    gone->kind = SPAN_SPRITE;
    sign = make(move_span_step, NULL, 0.0F);
    sign->kind = SPAN_FLAT;
    maker = make(remake_step, NULL, 0.0F);
    maker->other = gone;
    WARM();
    gone->flag = 2;
    sign->flag = 2;
    b = gone->work.pos.x;
    CHECK(frame(2) == SHOWN_BOTH && fault == 0);
    SPRITES(0, gone, b + 1.0F);
    SPRITES(1, gone, b + 2.0F);
    FLATS(0, sign, b + 1.0F);
    FLATS(1, sign, b + 2.0F);
    /* nothing of them waits for the next first picture */
    CHECK(frame(2) == SHOWN_BOTH && fault == 0);
    CHECK(sprites_seen[0][ID(gone)].draws == 0 &&
          sprites_seen[1][ID(gone)].draws == 0);
    CHECK(flats_seen[0][ID(sign)].draws == 0 &&
          flats_seen[1][ID(sign)].draws == 0);
    return 0;
}

/* draws its model behind the game's gate and its sprite by span_draw, then
 * moves: it draws first, so it is armed */
static void draw_span_move_step(struct task *task)
{
    stepped();
    gated_draw(task);
    span_draw(task);
    task->work->pos.x += 1.0F;
}

/* a task armed for its pose whose step draws a sprite on step 1 too, as a
 * lamp's flash would: its callback draws the model at the pose its step 1
 * found, and the second picture's one sprite is step 1's own */
static int spans_armed(void)
{
    struct fake *lamp;
    Float b;
    int f;

    start();
    lamp = make(draw_span_move_step, gated_span_draw, 0.0F);
    lamp->kind = SPAN_SPRITE;
    WARM();
    probe = keep_states;
    for (f = 0; f < 3; f++) {
        b = lamp->work.pos.x;
        CHECK(frame(2) == SHOWN_BOTH && fault == 0);
        CHECK(states[1][ID(lamp)] == REWIND_TAKEN);
        SHOWS(0, lamp, b, 0.0F);
        SPRITES(0, lamp, b);
        SHOWS(1, lamp, b + 1.0F, 0.0F);
        SPRITES(1, lamp, b + 1.0F);
        /* nothing waits for the next first picture */
        CHECK(later_draws.count == 0);
    }
    return 0;
}

/* 46. a draw the game gates to step 0, which a game source lets run on step
 * 1 too, where FRAME_DRAWS says, between present_untimed's begin and end. a
 * task with no callback so shows a new pose in each picture. a sprite
 * njDrawSprite2D or njDrawSprite3D draws there is the second picture's own:
 * it stands for those its task drew on step 0, a callback draws none of
 * that kind, and no first picture replays it. each picture so has one,
 * where step 1 deletes a task with no destructor after it too, as
 * spans_deleted shows. the task's other draws go as the pass draws any
 * task's. a draw Ninja makes itself, which nothing replays, shows in the
 * second picture only so */
static int case_spans(void)
{
    PART(spans_drawn());
    PART(spans_held());
    PART(spans_deleted());
    PART(spans_armed());
    return 0;
}

/* a probe: what keep_states keeps, and reads' words taken as each step
 * ends */
static int reads_at[3];
static void keep_reads(int step)
{
    keep_states(step);
    reads_at[step] = reads_used;
}

/* the orders of a step that draws from a record outside its work. the pass
 * gives the callback the record as the last step's draw would have read it,
 * and puts the frame's last bytes back */
static int reads_orders(void)
{
    struct fake *box, *lift, *walker, *early, *both, *twin, *face, *kiki;
    struct fake *drifter;
    Float x, y;
    int c;

    start();
    box = make_reader(read_step, read_draw, COUNTS_LATE);
    lift = make_reader(read_step, read_draw, COUNTS_LATE | MOVES_LATE);
    walker = make_reader(read_step, read_draw, MOVES_EARLY | COUNTS_LATE);
    early = make_reader(read_step, read_draw, COUNTS_EARLY);
    both = make_reader(read_step, read_draw, COUNTS_EARLY | COUNTS_LATE);
    twin = make_reader(read_step, gated_draw, COUNTS_LATE);
    face = make_reader(read_face_step, read_draw, 0);
    kiki = make_reader(read_step, read_draw, TICKS_EARLY | COUNTS_LATE);
    drifter = make_reader(read_step, read_draw, COUNTS_EARLY | MOVES_LATE);
    CHECK(ID(drifter) < ASKERS);
    WARM();
    /* the frame warm() ran last split too: the frame ahead of it named each
     * task whose step drew its record and then changed it, and it armed
     * them */
    c = (int)box->record[0];
    READ(0, box, 0, c - 2);
    READ(1, box, 0, c - 1);
    probe = keep_reads;
    read_copies = 0;
    x = lift->work.pos.x;
    y = walker->work.pos.y;
    CHECK(frame(2) == SHOWN_BOTH && fault == 0);
    /* a box whose panel turns after its draw, and whose pose stands: each
     * picture reads a new turn, and the record is the frame's last after
     * the frame. it is armed for its block alone, and the pass gives it
     * none of the wider set */
    READ(0, box, 0, c);
    READ(1, box, 0, c + 1);
    CHECK(box->record[0] == (Uint32)c + 2);
    CHECK(states[0][ID(box)] == REWIND_ARMED &&
          states[1][ID(box)] == REWIND_TAKEN && !answers[ID(box)]);
    /* a task that draws, then counts in its record and moves: both go */
    SHOWS(0, lift, x, 0.0F);
    SHOWS(1, lift, x + 1.0F, 0.0F);
    READ(1, lift, 0, c + 1);
    /* a task that moves ahead of its draw and counts in its record after
     * it: the callback finds the frame's last pose, which its last step's
     * draw would have shown, and the record that draw would have read */
    SHOWS(0, walker, 0.0F, y + 1.0F);
    SHOWS(1, walker, 0.0F, y + 2.0F);
    READ(0, walker, 0, c);
    READ(1, walker, 0, c + 1);
    /* a record counted ahead of the draw is right already: no task is
     * armed for it, and the callback reads the frame's last */
    READ(0, early, 1, c + 1);
    READ(1, early, 1, c + 2);
    CHECK(states[0][ID(early)] == -1);
    /* a record counted on both sides of the draw: the callback reads each
     * word as step 1's draw would have, the early one after that step's
     * count and the late one ahead of it */
    READ(0, both, 0, c);
    READ(0, both, 1, c + 1);
    READ(1, both, 0, c + 1);
    READ(1, both, 1, c + 2);
    CHECK(both->record[0] == (Uint32)c + 2 && both->record[1] == (Uint32)c + 2);
    /* the box's twin, whose draw names nothing, shows each state twice */
    READ(0, twin, 0, c);
    READ(1, twin, 0, c + 2);
    /* a step that names its record as it begins, counts and then draws:
     * its draw finds the record changed, so it is armed for none */
    READ(0, face, 0, c + 1);
    READ(1, face, 0, c + 2);
    CHECK(states[0][ID(face)] == -1);
    /* a step that counts in its work ahead of its draw takes none of the
     * wider set, and its block all the same */
    READ(1, kiki, 0, c + 1);
    COUNTED(1, kiki, F_TIMER, kiki->work.timer);
    /* a task armed for its pose, whose record is counted ahead of its
     * draw, is given the pose */
    SHOWS(1, drifter, x + 1.0F, 0.0F);
    READ(1, drifter, 1, c + 2);
    /* each task that names a record under a watch keeps it once on step 0,
     * in room the step gives back. each of the five armed for a block
     * keeps it once more on step 1, to the frame's end, and no other task
     * does, armed for its pose or not. timer 1 is stopped across each
     * keep, as copy_watched holds */
    CHECK(read_copies == 8 + 5);
    CHECK(reads_at[0] == 0 && reads_at[1] == 5 * 2);
    /* three steps: the record as the frame's last step's draw would have
     * read it, kept where step 1 kept it */
    c = (int)box->record[0];
    CHECK(frame(3) == SHOWN_BOTH && fault == 0);
    READ(0, box, 0, c);
    READ(1, box, 0, c + 2);
    READ(1, both, 0, c + 2);
    READ(1, both, 1, c + 3);
    CHECK(box->record[0] == (Uint32)c + 3);
    CHECK(reads_at[1] == 5 * 2 && reads_at[2] == 5 * 2);
    return 0;
}

/* what a watch must see before it arms a task for a block: a draw that
 * follows the call, and the block unchanged at each draw and each later
 * call */
static int reads_evidence(void)
{
    struct fake *again, *moved, *thrice, *clean, *dirty, *second, *later;
    struct fake *shorter, *after, *plain, *named, *holder, *drawer, *herald;
    struct fake *subject, *span;
    Float x;
    int c, d, l;

    start();
    again = make_reader(read_again_step, read_draw, 0);
    moved = make_reader(read_again_step, read_draw, 0);
    moved->moves = TRUE;
    thrice = make_reader(read_again_step, read_draw, 0);
    thrice->moves = TRUE;
    thrice->flag = 1;
    clean = make_reader(read_twice_step, read_draw, 0);
    dirty = make_reader(read_twice_step, read_draw, 0);
    dirty->flag = 1;
    second = make_reader(read_twice_step, read_draw, 0);
    second->flag = 2;
    later = make_reader(read_twice_step, read_draw, 0);
    later->flag = 3;
    shorter = make_reader(read_twice_step, read_draw, 0);
    shorter->flag = 4;
    after = make_reader(read_late_step, read_draw, 0);
    /* it calls present_plain on step 0 alone */
    plain = make_reader(read_plain_step, read_draw, 3);
    named = make_reader(read_named_step, read_draw, 0);
    holder = make(idle_step, NULL, 0.0F);
    drawer = make_child(holder, other_draw_step, gated_draw, 0.0F);
    drawer->other = named;
    named->other = drawer;
    herald = make(read_herald_step, gated_draw, 0.0F);
    subject = make_reader(idle_step, read_draw, 0);
    herald->other = subject;
    span = make_reader(read_span_step, read_draw, 0);
    WARM();
    probe = keep_states;
    c = (int)again->record[0];
    d = (int)dirty->record[0];
    l = (int)later->record[0];
    x = plain->work.pos.x;
    CHECK(frame(2) == SHOWN_BOTH && fault == 0);
    /* a step that draws, counts in its record and draws again shows the
     * count in the first picture already, and is armed for no block. so
     * with a pose it moves ahead of its draws: the watch of a candidate
     * sees each draw while the block's verdict stands, though the pose's
     * fell at the first */
    CHECK(seen[0][ID(again)].draws == 2 && seen[0][ID(moved)].draws == 2 &&
          seen[0][ID(thrice)].draws == 3);
    READ(1, again, 0, c + 2);
    READ(1, moved, 0, c + 2);
    READ(1, thrice, 0, c + 2);
    /* a second call that finds the record as the first did is a draw point
     * like it */
    READ(1, clean, 0, c + 1);
    /* one that finds it changed, or names another address or another
     * length, leaves no block: step 0 neither arms the task nor names it */
    READ(1, dirty, 0, d + 4);
    READ(1, second, 0, c + 2);
    READ(1, shorter, 0, c + 2);
    CHECK(states[0][ID(dirty)] == -1 && states[0][ID(second)] == -1 &&
          states[0][ID(shorter)] == -1);
    /* so on a later step, of a task step 0 armed: the slot gives no block,
     * and with nothing else to give it is void */
    READ(0, later, 0, l);
    READ(1, later, 0, l + 3);
    CHECK(states[0][ID(later)] == REWIND_ARMED &&
          states[1][ID(later)] == REWIND_VOID);
    /* a call no draw follows arms no task */
    READ(1, after, 0, c + 2);
    CHECK(states[0][ID(after)] == -1);
    /* a step that calls present_plain, on step 0 alone, is neither armed
     * nor named: its callback finds the frame's last block and pose */
    READ(1, plain, 0, c + 2);
    SHOWS(1, plain, x + 2.0F, 0.0F);
    CHECK(states[0][ID(plain)] == -1 && states[1][ID(plain)] == -1);
    /* a task another task's step draws by name, inside its own step and
     * after its count, shows the count in the first picture */
    CHECK(seen[0][ID(named)].draws == 2);
    READ(1, named, 0, c + 2);
    /* a call for another task than the one whose step runs names nothing:
     * the step's own task is never armed */
    CHECK(states[0][ID(herald)] == -1 && states[1][ID(herald)] == -1);
    /* a call between present_untimed's begin and end leaves timer 1
     * stopped there, as read_span_step holds */
    READ(1, span, 0, c + 1);
    return 0;
}

/* a record that starts to turn, and stops. the frame it starts names its
 * task a candidate, and the frames after arm it. the frame it stops arms no
 * task, and the callback's call takes nothing */
static int reads_stopped(void)
{
    struct fake *waiter;

    start();
    waiter = make_reader(read_wait_step, read_draw, 0);
    WARM();
    probe = keep_states;
    CHECK(frame(2) == SHOWN_BOTH && fault == 0);
    READ(0, waiter, 0, 0);
    READ(1, waiter, 0, 0);
    CHECK(states[0][ID(waiter)] == -1);
    waiter->flag = TRUE;
    CHECK(frame(2) == SHOWN_BOTH && fault == 0);
    READ(0, waiter, 0, 0);
    READ(1, waiter, 0, 2);
    CHECK(states[0][ID(waiter)] == -1);
    CHECK(frame(2) == SHOWN_BOTH && fault == 0);
    READ(0, waiter, 0, 2);
    READ(1, waiter, 0, 3);
    CHECK(states[1][ID(waiter)] == REWIND_TAKEN);
    waiter->flag = FALSE;
    CHECK(frame(2) == SHOWN_BOTH && fault == 0);
    READ(0, waiter, 0, 4);
    READ(1, waiter, 0, 4);
    CHECK(waiter->record[0] == 4 && states[0][ID(waiter)] == -1);
    return 0;
}

/* blocks the pass gives no earlier bytes of. each draws as the frame left
 * it, and its task's pose goes as it would with no call */
static int reads_refused(void)
{
    struct fake *gated, *far, *brief, *fickle, *curt, *pointer, *null, *off;
    struct fake *odd, *wild, *sub_late, *sub_early, *sub_turn, *mode_late;
    struct fake *doubled;
    Float x;
    int c;

    start();
    gated = make_reader(read_gated_step, read_draw, 0);
    far = make_reader(read_other_step, read_draw, 0);
    far->flag = 1;
    far->block[2] = 500;
    brief = make_reader(read_other_step, read_draw, 0);
    brief->flag = 2;
    fickle = make_reader(read_step, read_fickle_draw, COUNTS_LATE | MOVES_LATE);
    fickle->flag = 1;
    fickle->block[2] = 500;
    fickle->block[3] = 600;
    curt = make_reader(read_step, read_fickle_draw, COUNTS_LATE | MOVES_LATE);
    curt->flag = 2;
    pointer = make_reader(read_pointer_step, read_draw, 0);
    null = make_reader(read_step, read_bad_draw, COUNTS_LATE | MOVES_LATE);
    null->flag = 1;
    off = make_reader(read_step, read_bad_draw, COUNTS_LATE);
    off->flag = 2;
    odd = make_reader(read_step, read_bad_draw, COUNTS_LATE);
    odd->flag = 3;
    wild = make_reader(read_step, read_bad_draw, COUNTS_LATE);
    wild->flag = 4;
    sub_late = make_reader(read_state_step, read_draw, 0);
    sub_early = make_reader(read_state_step, read_draw, 0);
    sub_turn = make_reader(read_state_step, read_draw, 2);
    mode_late = make_reader(read_state_step, read_draw, 1);
    doubled = make_reader(read_step, read_double_draw, COUNTS_LATE);
    WARM();
    probe = keep_states;
    sub_late->flag = 1;
    sub_early->flag = 2;
    mode_late->flag = 1;
    c = (int)gated->record[0];
    x = gated->work.pos.x;
    CHECK(frame(2) == SHOWN_BOTH && fault == 0);
    /* a task whose last step named no block */
    READ(0, gated, 0, c);
    READ(1, gated, 0, c + 2);
    SHOWS(1, gated, x + 1.0F, 0.0F);
    /* a later step that names another address than step 0 did, or another
     * length */
    READ(1, far, 0, c + 2);
    SHOWS(1, far, x + 1.0F, 0.0F);
    CHECK(far->record[0] == (Uint32)c + 2 && far->block[2] == 500);
    READ(1, brief, 0, c + 2);
    SHOWS(1, brief, x + 1.0F, 0.0F);
    /* a callback that names another address than its task's steps did, or
     * another length: nothing is exchanged, and nothing put back */
    READ(1, fickle, 0, c + 2);
    SHOWS(1, fickle, x + 1.0F, 0.0F);
    CHECK(fickle->record[0] == (Uint32)c + 2 && fickle->block[2] == 500 &&
          fickle->block[3] == 600);
    READ(1, curt, 0, c + 2);
    CHECK(curt->record[0] == (Uint32)c + 2);
    /* a word of the block that changed and addresses RAM */
    READ(1, pointer, 0, c + 2);
    SHOWS(1, pointer, x + 1.0F, 0.0F);
    /* a null block, one off a word's boundary, one that ends off it, and
     * one longer than the store's arithmetic holds. none is read, and none
     * arms its task */
    READ(1, null, 0, c + 2);
    SHOWS(1, null, x + 1.0F, 0.0F);
    READ(1, off, 0, c + 2);
    READ(1, odd, 0, c + 2);
    READ(1, wild, 0, c + 2);
    CHECK(states[0][ID(off)] == -1 && states[0][ID(odd)] == -1 &&
          states[0][ID(wild)] == -1);
    /* a submode that changes in the frame, after the last step's count or
     * ahead of that step: the pose alone goes. so where the last step found
     * another submode than step 0's step did, and left step 0's. a mode
     * that changes leaves nothing */
    READ(1, sub_late, 0, c + 2);
    SHOWS(1, sub_late, x + 1.0F, 0.0F);
    READ(1, sub_early, 0, c + 2);
    SHOWS(1, sub_early, x + 1.0F, 0.0F);
    CHECK(sub_turn->work.submode == 0);
    READ(1, sub_turn, 0, c + 2);
    SHOWS(1, sub_turn, x + 1.0F, 0.0F);
    READ(1, mode_late, 0, c + 2);
    SHOWS(1, mode_late, x + 2.0F, 0.0F);
    /* a callback that names its block twice takes it once */
    READ(1, doubled, 0, c + 1);
    CHECK(doubled->record[0] == (Uint32)c + 2);
    /* with its submode or its mode steady again, the next frame gives each
     * its block */
    CHECK(frame(2) == SHOWN_BOTH && fault == 0);
    READ(1, sub_late, 0, c + 3);
    READ(1, sub_early, 0, c + 3);
    READ(1, mode_late, 0, c + 3);
    SHOWS(1, mode_late, x + 3.0F, 0.0F);
    /* a third step changes no state a flag doesn't name */
    CHECK(frame(3) == SHOWN_BOTH && fault == 0);
    CHECK(sub_late->work.submode == 1 && sub_early->work.submode == 1 &&
          mode_late->work.mode == 2);
    return 0;
}

/* a callback that writes its record and its work once it has drawn. the
 * pass puts back the frame's last of both */
static int reads_scribbled(void)
{
    struct fake *vandal;
    Float x;
    int c;

    start();
    vandal =
        make_reader(read_step, read_scribble_draw, COUNTS_LATE | MOVES_LATE);
    WARM();
    c = (int)vandal->record[0];
    x = vandal->work.pos.x;
    CHECK(frame(2) == SHOWN_BOTH && fault == 0);
    READ(1, vandal, 0, c + 1);
    SHOWS(1, vandal, x + 1.0F, 0.0F);
    CHECK(vandal->record[0] == (Uint32)c + 2 && vandal->record[1] == 0 &&
          vandal->work.pos.x == x + 2.0F);
    return 0;
}

/* records too long for reads' room. wide holds three, of which reads takes
 * two. vast is a word longer than reads */
#define WIDE_WORDS 200
static Uint32 wide[3][WIDE_WORDS];
static Uint32 vast[READS_WORDS + 1];

/* blocks with no room in reads, and tasks with no slot. each draws its
 * record as the frame left it, and both pictures show */
static int reads_full(void)
{
    struct fake *big[3];
    struct fake *panel[REWIND_COUNTS + 1];
    struct fake *giant, *gear;
    Float x;
    int c, i;

    /* the third task's block finds no room on step 1. its callback reads
     * the frame's last, and is given its pose. present_figures gives the
     * slots as full */
    start();
    CHECK(2 * WIDE_WORDS <= READS_WORDS && 3 * WIDE_WORDS > READS_WORDS);
    memset(wide, 0, sizeof(wide));
    for (i = 0; i < 3; i++) {
        big[i] = make_reader(read_step, read_draw,
                             i == 2 ? COUNTS_LATE | MOVES_LATE : COUNTS_LATE);
        big[i]->record = wide[i];
        big[i]->bytes = sizeof(wide[i]);
    }
    probe = keep_reads;
    WARM();
    after_pass = read_figures;
    figures_read = FALSE;
    c = (int)wide[0][0];
    x = big[2]->work.pos.x;
    CHECK(frame(2) == SHOWN_BOTH && fault == 0);
    READ(1, big[0], 0, c + 1);
    READ(1, big[1], 0, c + 1);
    READ(1, big[2], 0, c + 2);
    SHOWS(1, big[2], x + 1.0F, 0.0F);
    CHECK(reads_at[0] == 0 && reads_at[1] == 2 * WIDE_WORDS);
    CHECK(figures_read && figured.out == STORES &&
          figured.full[STORE_REWINDS] == 100);
    /* a third step keeps each block where step 1 kept it, and takes no more
     * room */
    c = (int)wide[0][0];
    CHECK(frame(3) == SHOWN_BOTH && fault == 0);
    READ(1, big[0], 0, c + 2);
    READ(1, big[2], 0, c + 3);
    CHECK(reads_at[1] == 2 * WIDE_WORDS && reads_at[2] == 2 * WIDE_WORDS);
    /* a block longer than reads is refused on step 0: its task is never
     * armed, and takes no slot and no room */
    start();
    memset(vast, 0, sizeof(vast));
    giant = make_reader(read_step, read_draw, COUNTS_LATE);
    giant->record = vast;
    giant->bytes = sizeof(vast);
    probe = keep_reads;
    WARM();
    c = (int)vast[0];
    CHECK(frame(2) == SHOWN_BOTH && fault == 0);
    READ(1, giant, 0, c + 2);
    CHECK(states[0][ID(giant)] == -1 && reads_at[0] == 0 && reads_at[1] == 0);
    /* a task armed for its block alone takes a slot as one that only counts
     * does: the first REWIND_COUNTS do, and the gear made after them all
     * still takes one for its pose */
    start();
    CHECK(REWIND_COUNTS + 2 <= FULL_TASKS);
    for (i = 0; i <= REWIND_COUNTS; i++) {
        panel[i] = make_reader(read_step, read_draw, COUNTS_LATE);
    }
    gear = make(draw_move_step, gated_draw, 0.0F);
    WARM();
    c = (int)panel[0]->record[0];
    x = gear->work.pos.x;
    CHECK(frame(2) == SHOWN_BOTH && fault == 0);
    for (i = 0; i <= REWIND_COUNTS; i++) {
        READ(1, panel[i], 0, i < REWIND_COUNTS ? c + 1 : c + 2);
    }
    SHOWS(1, gear, x + 1.0F, 0.0F);
    return 0;
}

/* make a root task that draws from a record of two words it takes from the
 * heap, and frees as read_free_step says */
static struct fake *make_heap_reader(int kind)
{
    struct fake *fake = make_reader(read_free_step, read_draw, kind);

    fake->record = calloc(2, sizeof(Uint32));
    return fake;
}

/* a record that is retired, and a task that is deleted. a kind whose record
 * is gone makes no call, and the presenter reads or writes through no address
 * it kept: retired records stay allocated and filled with 0xa5 so copy_watched
 * faults on any memcpy touching them and every byte is checked still 0xa5 */
static int reads_freed(void)
{
    struct fake *late, *bare, *soon, *gone, *first, *last;
    Float x;
    int c;
    int i;
    size_t j;

    start();
    late = make_heap_reader(0);
    bare = make_heap_reader(1);
    soon = make_heap_reader(0);
    gone = make_heap_reader(0);
    CHECK(late->record != NULL && bare->record != NULL &&
          soon->record != NULL && gone->record != NULL);
    WARM();
    c = (int)late->record[0];
    CHECK(frame(2) == SHOWN_BOTH && fault == 0);
    READ(1, late, 0, c + 1);
    READ(1, bare, 0, c + 1);
    READ(1, soon, 0, c + 1);
    READ(1, gone, 0, c + 1);
    /* one record retired between two frames, whose slot and whose room in
     * reads the frame's end let go. one retired as step 0 ends, once its step
     * has told present_read. two retired as step 1 ends, once that step's
     * call kept them, one of them with no word to present_read: the pass
     * gives the callback a slot, and the callback makes no call */
    late->flag = 2;
    bare->flag = 2;
    soon->flag = 1;
    poison_record(gone->record);
    gone->record = NULL;
    CHECK(frame(2) == SHOWN_BOTH && fault == 0);
    CHECK(late->record == NULL && bare->record == NULL && soon->record == NULL);
    CHECK(seen[1][ID(late)].draws == 1 && seen[1][ID(bare)].draws == 1 &&
          seen[1][ID(soon)].draws == 1 && seen[1][ID(gone)].draws == 1);
    CHECK(frame(2) == SHOWN_BOTH && fault == 0);
    CHECK(poisoned_count == 4);
    for (i = 0; i < poisoned_count; i++) {
        const unsigned char *bytes = (const unsigned char *)poisoned_records[i];

        for (j = 0; j < 2 * sizeof(Uint32); j++) {
            CHECK(bytes[j] == 0xa5);
        }
        free(poisoned_records[i]);
    }
    poisoned_count = 0;
    /* a task its step deletes once it has named its record, on step 0 and
     * on step 1: no watch and no slot names it again, and the pass calls no
     * callback of it */
    start();
    first = make_reader(read_delete_step, read_draw, 0);
    last = make_reader(read_delete_step, read_draw, 0);
    WARM();
    probe = keep_reads;
    first->flag = 1;
    last->flag = 2;
    c = (int)first->block[0];
    x = first->work.pos.x;
    CHECK(frame(2) == SHOWN_BOTH && fault == 0);
    SHOWS(0, first, x, 0.0F);
    SHOWS_NOTHING(1, first);
    SHOWS_NOTHING(1, last);
    CHECK(first->task.step == NULL && last->task.step == NULL);
    CHECK(first->block[0] == (Uint32)c + 1 && last->block[0] == (Uint32)c + 2);
    CHECK(states[1][ID(last)] == REWIND_VOID && reads_at[0] == 0);
    CHECK(frame(2) == SHOWN_BOTH && fault == 0);
    return 0;
}

/* a record two tasks draw from, steps that run other watched steps, and
 * the families no watch takes */
static int reads_shared(void)
{
    struct fake *mirror, *reflected, *outer, *holder, *first, *second;
    struct fake *parent, *lift, *member;
    int c, o;

    start();
    mirror = make_reader(read_mirror_step, read_mirror_draw, 0);
    reflected = make_reader(idle_step, read_draw, 0);
    reflected->record = mirror->block;
    mirror->other = reflected;
    outer = make_reader(read_outer_step, read_draw, 0);
    outer->block[0] = 1000;
    holder = make(idle_step, NULL, 0.0F);
    first = reader(make_child(holder, read_step, read_draw, 0.0F), COUNTS_LATE);
    second =
        reader(make_child(holder, read_step, read_draw, 0.0F), COUNTS_LATE);
    outer->other = first;
    first->other = second;
    parent = make_reader(read_step, read_draw, COUNTS_LATE);
    make_child(parent, idle_step, NULL, 0.0F);
    lift = make(lift_step, gated_draw, 0.0F);
    member = reader(make_child(lift, read_step, read_draw, 0.0F), COUNTS_LATE);
    WARM();
    probe = keep_states;
    c = (int)mirror->record[0];
    o = (int)outer->record[0];
    CHECK(frame(2) == SHOWN_BOTH && fault == 0);
    /* the mirror is armed for its record, and its callback takes none. the
     * task it draws by that task's own draw names the same record, inside
     * the mirror's callback: a call from no callback of its own task, which
     * takes nothing. both read the frame's last */
    CHECK(states[1][ID(mirror)] == REWIND_TAKEN);
    READ(0, mirror, 0, c);
    READ(1, mirror, 0, c + 2);
    READ(1, reflected, 0, c + 2);
    CHECK(mirror->record[0] == (Uint32)c + 2);
    /* a step that names its record, runs two watched steps that each name
     * their own, and then draws: each watch keeps its block above the outer
     * one's, and each task is given its own */
    READ(0, outer, 0, o);
    READ(1, outer, 0, o + 1);
    READ(1, first, 0, c + 1);
    READ(1, second, 0, c + 1);
    /* a task with a child, and the child of a task with a callback, take
     * no watch: each reads the frame's last */
    READ(1, parent, 0, c + 2);
    READ(1, member, 0, c + 2);
    return 0;
}

/* a slot void by step 0's end, as a task's is where another task's step
 * draws it by name after its own step: a later step keeps no room in reads
 * for its block, which the pass never gives */
static int reads_void(void)
{
    struct fake *reader, *namer;

    start();
    reader = make_reader(read_step, read_draw, COUNTS_LATE | MOVES_LATE);
    namer = make(other_draw_step, NULL, 0.0F);
    namer->other = reader;
    /* the namer draws the reader on its later steps alone, where gated_draw
     * draws nothing */
    namer->flag = TRUE;
    probe = keep_reads;
    WARM();
    CHECK(frame(2) == SHOWN_BOTH && fault == 0);
    /* armed for its pose and its block, which step 1 keeps */
    CHECK(states[0][ID(reader)] == REWIND_ARMED && reads_at[1] == 2);
    namer->flag = FALSE;
    CHECK(frame(2) == SHOWN_BOTH && fault == 0);
    CHECK(states[0][ID(reader)] == REWIND_VOID && reads_at[1] == 0);
    return 0;
}

/* 47. bytes a task draws from outside its work, which its kind names by
 * present_read: in its step ahead of the step's draws, and in its callback
 * ahead of its reads. where the step draws them and then changes them, the
 * pass gives the callback the bytes as the task's last step's draws would
 * have read them, and puts the frame's last back. a block the presenter
 * can't keep or give draws as the frame left it */
static int case_reads(void)
{
    PART(reads_orders());
    PART(reads_evidence());
    PART(reads_stopped());
    PART(reads_refused());
    PART(reads_scribbled());
    PART(reads_full());
    PART(reads_freed());
    PART(reads_shared());
    PART(reads_void());
    return 0;
}

/* TRUE where a and b share a bit of armed and of candidates */
static int bit_shared(const struct fake *a, const struct fake *b)
{
    return marks_slot(&a->task) == marks_slot(&b->task);
}

/* moves, then draws twice */
static void move_draw_twice_step(struct task *task)
{
    stepped();
    task->work->pos.x += 1.0F;
    gated_draw(task);
    gated_draw(task);
}

/* 48. what the split costs a task's step in stops of timer 1, counted as
 * reads and writes of TSTR. at 30 fps no step makes one. on step 0 a watch
 * that sees a task's first draw alone sees no more of a step that draws
 * twice. a later step makes one only for a task armed, or for one that
 * shares an armed task's bit and looks for a slot it hasn't */
static int case_touches(void)
{
    struct fake *gear, *waiter, *mover, *twice;
    int f, i;

    start();
    port_split_wanted = FALSE;
    make(draw_move_step, gated_draw, 0.0F);
    make(move_draw_step, gated_draw, 0.0F);
    make(draw_move_draw_step, gated_draw, 0.0F);
    make(draw_move_step, NULL, 0.0F);
    for (f = 0; f < 2 * ENGAGE_FRAMES; f++) {
        frame(2);
        CHECK(fault == 0 && flips == 0);
        for (i = 0; i < fake_count; i++) {
            CHECK(touches[0][i] == 0 && touches[1][i] == 0);
        }
    }

    /* split, with no task armed */
    start();
    mover = make(move_draw_step, gated_draw, 0.0F);
    twice = make(move_draw_twice_step, gated_draw, 0.0F);
    make(draw_move_draw_step, gated_draw, 0.0F);
    make(draw_move_step, NULL, 0.0F);
    WARM();
    for (f = 0; f < 3; f++) {
        CHECK(frame(2) == SHOWN_BOTH && fault == 0);
        CHECK(touches[0][ID(twice)] == touches[0][ID(mover)]);
        for (i = 0; i < fake_count; i++) {
            CHECK(touches[1][i] == 0);
        }
    }

    /* split, with a gear armed and a platform that waits once it has gone */
    start();
    gear = make(draw_move_step, gated_draw, 0.0F);
    waiter = make(wait_step, gated_draw, 0.0F);
    waiter->flag = TRUE;
    mover = make(move_draw_step, gated_draw, 0.0F);
    WARM();
    CHECK(frame(2) == SHOWN_BOTH && fault == 0);
    CHECK(touches[1][ID(gear)] != 0 && touches[1][ID(waiter)] != 0);
    waiter->flag = FALSE;
    for (f = 0; f < 3; f++) {
        CHECK(frame(2) == SHOWN_BOTH && fault == 0);
    }
    CHECK(touches[1][ID(gear)] != 0);
    CHECK(bit_shared(waiter, gear) || touches[1][ID(waiter)] == 0);
    CHECK(bit_shared(mover, gear) || touches[1][ID(mover)] == 0);
    return 0;
}

/* 49. port.h's HALFWAY_BACK: half a step back in the second picture's pass,
 * but for a value below half a step, and the value itself outside the
 * pass */
static int case_halfway_back(void)
{
    Float value = 3.0F;
    Float wrapped = 0.25F;

    frame_redrawing = FALSE;
    CHECK(HALFWAY_BACK(value, 1.0F) == 3.0F);
    frame_redrawing = TRUE;
    CHECK(HALFWAY_BACK(value, 1.0F) == 2.5F);
    CHECK(HALFWAY_BACK(value, 0.5F) == 2.75F);
    CHECK(HALFWAY_BACK(wrapped, 1.0F) == 0.25F);
    CHECK(HALFWAY_BACK(wrapped, 0.5F) == 0.0F);
    frame_redrawing = FALSE;
    return 0;
}

/* the flag, a walker, and a mirror that draws another walker, over frames
 * whose split is wanted or not */
static int halfway_run(int wanted)
{
    struct fake *flag, *walker, *reflected, *mirror;
    Float b, x, y;
    int f;

    start();
    flag = make(flutter_step, flutter_draw, 0.0F);
    walker = make(walker_step, walker_draw, 0.0F);
    reflected = make(walker_step, walker_draw, 0.0F);
    mirror = make(draw_step, mirror_draw, 0.0F);
    mirror->other = reflected;
    port_split_wanted = wanted;
    if (wanted) {
        WARM();
    }
    for (f = 0; f < 2 * (int)FLUTTER_END; f++) {
        b = flag->work.vars.f[0];
        x = walker->work.pos.x;
        y = reflected->work.pos.x;
        fluttered[0] = fluttered[1] = -1.0F;
        CHECK(frame(2) == (wanted ? SHOWN_BOTH : SHOWN_UNWANTED));
        CHECK(fault == 0);
        CHECK(fluttered[0] == b);
        SHOWS(0, walker, x + WALK_STEP, 0.0F);
        SHOWS(0, reflected, y + WALK_STEP, 0.0F);
        if (!wanted) {
            CHECK(fluttered[1] == -1.0F);
            SHOWS_NOTHING(1, walker);
            SHOWS_NOTHING(1, reflected);
        } else {
            CHECK(b + FLUTTER_STEP < FLUTTER_END
                      ? fluttered[1] == b + FLUTTER_STEP * 0.5F
                      : b != 0.0F && fluttered[1] == 0.0F);
            SHOWS(1, walker, x + WALK_STEP * 1.5F, 0.0F);
            /* the mirror draws the walker after the walker's callback */
            CHECK(seen[1][ID(reflected)].draws == 2 &&
                  seen[1][ID(reflected)].x == y + WALK_STEP);
        }
        CHECK(flag->work.vars.f[0] ==
              (b + FLUTTER_STEP < FLUTTER_END ? b + FLUTTER_STEP : 0.0F));
        CHECK(walker->work.pos.x == x + WALK_STEP);
        CHECK(reflected->work.pos.x == y + WALK_STEP);
    }
    return 0;
}

/* 50. values that change on step 0 alone, drawn halfway in the second
 * picture. the flag's draw steps its frame after it draws, so the pass
 * shows the frame halfway between the two first pictures, and as the frame
 * left it where it started over. the walker walks ahead of its draw, so its
 * callback shows it half a step on, in its work, which the pass puts back.
 * a mirror that draws a walker by that walker's callback shows the walker
 * as the frame left it, and the walker writes nothing there. no step finds
 * a halfway value, and at 30 fps each draw shows what its step finds */
static int case_halfway(void)
{
    PART(halfway_run(TRUE));
    PART(halfway_run(FALSE));
    return 0;
}

/* the 2D entries of flats that are layers' markers */
static int markers(const struct flats *flats)
{
    int count = 0;
    int i;

    for (i = 0; i < flats->count; i++) {
        count += flats->flat[i].kind == FLAT_LAYER;
    }
    return count;
}

/* 51. the hud, which the stage loop draws past its last step through
 * present_hud, and the 2D the main loop draws after it, as the fade's cover.
 * the hud shows a count the steps move and a blink its own draw steps on,
 * as the ring count's is. after a split frame, the next first picture draws
 * the hud again from what its step 0 left, with the blink half a frame on,
 * in the hud's place, ahead of the cover it replays. no step finds the
 * blink changed. a hud the loop draws as shipped shows the last frame's
 * count in the first picture, and a frame that doesn't split keeps no
 * marker of the hud. the hud is a layer: a frame whose tasks fill marks
 * still keeps its marker, which takes none of marks, and a frame whose hud
 * drew nothing keeps it too, so the next first picture draws the hud where
 * its step 0 shows it */
#define HUD_BLINK 2.0F
static struct fake *hud_counter, *hud_shown, *hud_blinker, *hud_cover;
static Float hud_blink;
static int hud_redraws;
static int hud_through;
/* TRUE where the hud is hidden, and its draw draws nothing */
static int hud_hidden_test;
/* TRUE where tasks no case makes fill marks ahead of the hud */
static int hud_fill;
/* what the presenter found of the stores once the hud had drawn */
static int hud_lost;
static Uint32 hud_marks;
/* an njDrawSprite2D sprite with no task, which carries fake and value */
static void hud_flat(const struct fake *fake, Float value)
{
    NJS_SPRITE flat = sprite_3d;

    flat.p.x = (Float)ID(fake);
    flat.p.y = value;
    if (present_sprite(PRESENT_SPRITE_2D, &flat, 0, 0, -1.0F, 0)) {
        port_draws_sent++;
        flat_note(&flat);
    }
}
static void hud_draw_test(void)
{
    if (hud_hidden_test) {
        return;
    }
    hud_blink += HUD_BLINK;
    hud_flat(hud_shown, hud_counter->work.pos.x);
    hud_flat(hud_blinker, hud_blink);
}
/* rand()'s next state after state */
#define RANDOM_NEXT(state) ((state) * 1103515245 + 12345)
/* TRUE where the hud's redraw takes a random number, as one that picks a
 * look by rand() would */
static int hud_random;
static void hud_redraw_test(void (*draw)(void))
{
    Float blink = hud_blink;

    hud_redraws++;
    if (hud_random) {
        _rnext = RANDOM_NEXT(_rnext);
    }
    hud_blink -= HUD_BLINK * 0.5F;
    draw();
    hud_blink = blink;
}
static void hud_after_pass(void)
{
    int i;

    /* the fakes past those a case makes stand for tasks the frame marked.
     * hud_full_run checks that they fill marks */
    for (i = FAKES - 1; hud_fill && i >= fake_count && marks_used < MARKS_MOST;
         i--) {
        marks_add(&fakes[i].task, DREW_LATER);
    }
    if (hud_through) {
        present_hud(hud_draw_test, hud_redraw_test);
    } else {
        hud_draw_test();
    }
    hud_lost = lost;
    hud_marks = marks_used;
    hud_flat(hud_cover, -1.0F);
}
/* the hud's draws, the cover and the blink in a frame of each kind */
static int hud_run(int through)
{
    Float count, blink;
    int redraws;
    int f;
    int i;

    start();
    hud_counter = make(move_draw_step, gated_draw, 0.0F);
    hud_shown = make(NULL, NULL, 0.0F);
    hud_blinker = make(NULL, NULL, 0.0F);
    hud_cover = make(NULL, NULL, 0.0F);
    hud_blink = 0.0F;
    hud_redraws = 0;
    hud_through = through;
    hud_fill = FALSE;
    after_pass = hud_after_pass;
    /* the frame that engages the split keeps its later 2D and shows one
     * picture, so it keys none of the hud's 2D. the first split frame's
     * first picture replays it */
    for (f = 0; f < ENGAGE_FRAMES; f++) {
        CHECK(frame(2) == HELD_NONE && flips == 0);
    }
    CHECK(engaged && planned && later_flats.count == 3);
    for (i = 0; i < 3; i++) {
        CHECK(later_flats.flat[i].task == NULL);
    }
    count = hud_counter->work.pos.x;
    blink = hud_blink;
    CHECK(frame(2) == SHOWN_BOTH && flips == 1 && fault == 0);
    CHECK(hud_redraws == 0);
    FLATS(0, hud_shown, count);
    FLATS(0, hud_blinker, blink);
    for (f = 0; f < 3; f++) {
        count = hud_counter->work.pos.x;
        blink = hud_blink;
        redraws = hud_redraws;
        CHECK(frame(2) == SHOWN_BOTH && fault == 0);
        if (through) {
            CHECK(hud_redraws == redraws + 1);
            FLATS(0, hud_shown, count + 1.0F);
            FLATS(0, hud_blinker, blink + HUD_BLINK * 0.5F);
        } else {
            CHECK(hud_redraws == redraws);
            FLATS(0, hud_shown, count);
            FLATS(0, hud_blinker, blink);
        }
        FLATS(0, hud_cover, -1.0F);
        CHECK(flats_seen[0][ID(hud_shown)].order <
                  flats_seen[0][ID(hud_blinker)].order &&
              flats_seen[0][ID(hud_blinker)].order <
                  flats_seen[0][ID(hud_cover)].order);
        FLATS(1, hud_shown, count + 2.0F);
        FLATS(1, hud_blinker, blink + HUD_BLINK);
        FLATS(1, hud_cover, -1.0F);
        CHECK(hud_counter->work.pos.x == count + 2.0F &&
              hud_blink == blink + HUD_BLINK);
        /* the hud's marker and its two draws, then the cover */
        CHECK(later_flats.count == (through ? 4 : 3) &&
              markers(&later_flats) == through);
        CHECK(!through || (later_flats.flat[0].kind == FLAT_LAYER &&
                           later_flats.flat[0].count == 2));
        for (i = 0; i < later_flats.count; i++) {
            CHECK(later_flats.flat[i].task == NULL);
        }
    }
    /* at 30 fps the loop draws the hud once a frame, and nothing draws it
     * again */
    port_split_wanted = FALSE;
    CHECK(frame(2) == SHOWN_UNWANTED && fault == 0);
    blink = hud_blink;
    redraws = hud_redraws;
    CHECK(frame(2) == SHOWN_UNWANTED && fault == 0);
    CHECK(hud_redraws == redraws && hud_blink == blink + HUD_BLINK);
    FLATS(1, hud_shown, hud_counter->work.pos.x);
    after_pass = NULL;
    return 0;
}
/* a split frame whose tasks take every entry of marks ahead of the hud. its
 * marker is an entry of the 2D's store, so the hud keeps it */
static int hud_full_run(void)
{
    Float count, blink;
    int redraws;
    int f;
    int i;

    start();
    hud_counter = make(move_draw_step, gated_draw, 0.0F);
    hud_shown = make(NULL, NULL, 0.0F);
    hud_blinker = make(NULL, NULL, 0.0F);
    hud_cover = make(NULL, NULL, 0.0F);
    hud_blink = 0.0F;
    hud_redraws = 0;
    hud_through = TRUE;
    hud_fill = FALSE;
    after_pass = hud_after_pass;
    for (f = 0; f < ENGAGE_FRAMES; f++) {
        CHECK(frame(2) == HELD_NONE && flips == 0);
    }
    CHECK(frame(2) == SHOWN_BOTH && fault == 0);
    /* that frame kept the hud's marker, so this one's first picture draws it
     * again. this one's tasks then take every entry of marks, and the hud
     * keeps its marker all the same. no record is lost, and the split stays
     * engaged */
    hud_fill = TRUE;
    redraws = hud_redraws;
    CHECK(frame(2) == SHOWN_BOTH && fault == 0);
    CHECK(hud_redraws == redraws + 1);
    CHECK(hud_marks == MARKS_MOST && hud_lost == 0);
    CHECK(engaged && records_fit && later_flats.count == 4 &&
          markers(&later_flats) == 1);
    for (i = 0; i < 4; i++) {
        CHECK(later_flats.flat[i].task == NULL);
    }
    /* the next first picture draws the hud again from what its step 0 left */
    hud_fill = FALSE;
    count = hud_counter->work.pos.x;
    blink = hud_blink;
    redraws = hud_redraws;
    CHECK(frame(2) == SHOWN_BOTH && fault == 0);
    CHECK(hud_redraws == redraws + 1);
    FLATS(0, hud_shown, count + 1.0F);
    FLATS(0, hud_blinker, blink + HUD_BLINK * 0.5F);
    FLATS(0, hud_cover, -1.0F);
    after_pass = NULL;
    return 0;
}

/* a split frame whose hud is hidden: its draw draws nothing, and the hud
 * keeps its marker. the next first picture's room prices its redraw at the
 * hud's most. that picture draws the hud where its step 0 shows it again,
 * and then draws nothing where it is hidden still */
static int hud_hidden_run(void)
{
    Float count, blink;
    int redraws;

    start();
    hud_counter = make(move_draw_step, gated_draw, 0.0F);
    hud_shown = make(NULL, NULL, 0.0F);
    hud_blinker = make(NULL, NULL, 0.0F);
    hud_cover = make(NULL, NULL, 0.0F);
    hud_blink = 0.0F;
    hud_redraws = 0;
    hud_through = TRUE;
    hud_fill = FALSE;
    hud_hidden_test = FALSE;
    after_pass = hud_after_pass;
    WARM();
    hud_hidden_test = TRUE;
    CHECK(frame(2) == SHOWN_BOTH && fault == 0);
    CHECK(flats_seen[1][ID(hud_shown)].draws == 0);
    CHECK(later_flats.count == 2 && later_flats.flat[0].kind == FLAT_LAYER &&
          later_flats.flat[0].count == 0);
    CHECK(first_room() == (Uint32)(FIRST_ROOM(PRESENT_VSYNC_COUNTS) +
                                   later_draws.count * SPRITE_ROOM +
                                   (later_flats.count + HUD_MOST) * FLAT_ROOM));
    /* still hidden: the redraw draws nothing */
    redraws = hud_redraws;
    CHECK(frame(2) == SHOWN_BOTH && fault == 0);
    CHECK(hud_redraws == redraws + 1);
    CHECK(flats_seen[0][ID(hud_shown)].draws == 0);
    /* shown again by the next frame: its first picture draws the hud */
    hud_hidden_test = FALSE;
    count = hud_counter->work.pos.x;
    blink = hud_blink;
    redraws = hud_redraws;
    CHECK(frame(2) == SHOWN_BOTH && fault == 0);
    CHECK(hud_redraws == redraws + 1);
    FLATS(0, hud_shown, count + 1.0F);
    FLATS(0, hud_blinker, blink + HUD_BLINK * 0.5F);
    FLATS(1, hud_shown, count + 2.0F);
    after_pass = NULL;
    return 0;
}
/* the state of rand() each step of the frame running found, and the last
 * frame's last */
static unsigned long random_found[3];
static unsigned long random_last;
/* takes a random number on each step, and draws */
static void random_step(struct task *task)
{
    stepped();
    gated_draw(task);
    random_found[frame_step] = _rnext;
    _rnext = RANDOM_NEXT(_rnext);
}
/* a redraw that takes a random number. the first picture draws it between
 * step 0 and step 1, outside the pass, and puts rand()'s state back after
 * it: each step takes the number the step ahead of it left, as at 30 fps,
 * where nothing between them takes one */
static int hud_random_run(void)
{
    int f;

    start();
    hud_counter = make(random_step, gated_draw, 0.0F);
    hud_shown = make(NULL, NULL, 0.0F);
    hud_blinker = make(NULL, NULL, 0.0F);
    hud_cover = make(NULL, NULL, 0.0F);
    hud_blink = 0.0F;
    hud_redraws = 0;
    hud_through = TRUE;
    hud_fill = FALSE;
    hud_random = TRUE;
    after_pass = hud_after_pass;
    _rnext = 1;
    for (f = 0; f < ENGAGE_FRAMES; f++) {
        CHECK(frame(2) == HELD_NONE && flips == 0);
    }
    CHECK(frame(2) == SHOWN_BOTH && fault == 0 && hud_redraws == 0);
    random_last = random_found[1];
    for (f = 0; f < 3; f++) {
        CHECK(frame(2) == SHOWN_BOTH && fault == 0);
        CHECK(hud_redraws == f + 1);
        CHECK(random_found[0] == RANDOM_NEXT(random_last));
        CHECK(random_found[1] == RANDOM_NEXT(random_found[0]));
        random_last = random_found[1];
    }
    CHECK(_rnext == RANDOM_NEXT(random_last));
    hud_random = FALSE;
    after_pass = NULL;
    return 0;
}
static int case_hud(void)
{
    PART(hud_run(TRUE));
    PART(hud_run(FALSE));
    PART(hud_full_run());
    PART(hud_hidden_run());
    PART(hud_random_run());
    return 0;
}

/* delete slot's task and make another in its entry, as task_alloc gives the
 * next task made the slot task_destroy freed last. the new task moves and
 * then draws, and has a callback */
static void reborn(struct fake *slot)
{
    task_destroy(&slot->task);
    memset(&slot->work, 0, sizeof(slot->work));
    slot->work.mode = 1;
    slot->work.pos.x = 500.0F;
    slot->task.work = &slot->work;
    slot->task.step = move_draw_step;
    slot->task.draw = gated_draw;
    slot->other = NULL;
    slot->flag = 0;
}

/* draws. with other set it then runs other's step, which may delete it and
 * make another task in its slot. else with flag set to a step it does so
 * itself on that step, 1 for step 0 */
static void reborn_step(struct task *task)
{
    struct fake *fake = FAKE(task);

    stepped();
    gated_draw(task);
    if (fake->other != NULL) {
        present_run(&fake->other->task, fake->other->task.step);
    } else if (fake->flag == frame_step + 1) {
        reborn(fake);
    }
}

/* with flag set to a step, deletes its other on that step and makes another
 * task in its slot */
static void rebirth_step(struct task *task)
{
    stepped();
    if (FAKE(task)->flag == frame_step + 1) {
        reborn(FAKE(task)->other);
        FAKE(task)->flag = 0;
    }
}

/* a probe: the marks of reborn_parent and of the task in reborn_slot's
 * entry as step 0 ends, 0 for none */
static struct fake *reborn_parent, *reborn_slot;
static Uint32 reborn_marks[2];
static void read_reborn(int step)
{
    const Uint32 *mark;

    if (step != 0) {
        return;
    }
    mark = reborn_parent != NULL ? marks_find(&reborn_parent->task) : NULL;
    reborn_marks[0] = mark != NULL ? *mark : 0;
    mark = marks_find(&reborn_slot->task);
    reborn_marks[1] = mark != NULL ? *mark : 0;
}

/* a task its own step deletes on step 0, with no callback or with one, or
 * that a parent's step runs, or that a step it runs deletes, by how from 0
 * to 3. a task made in its slot at once takes no mark of the step, so the
 * pass calls no callback of it until its own step draws. a parent's step
 * takes the deleted task's counts for none of its own */
static int reborn_run(int how)
{
    struct fake *parent = NULL, *holder, *killer = NULL, *slot;

    start();
    if (how >= 2) {
        parent = make(family_step, gated_draw, 0.0F);
        slot = make_child(parent, reborn_step, gated_draw, 0.0F);
    } else {
        slot = make(reborn_step, how == 0 ? NULL : gated_draw, 0.0F);
    }
    if (how == 3) {
        holder = make(idle_step, NULL, 0.0F);
        killer = make_child(holder, rebirth_step, NULL, 0.0F);
        killer->other = slot;
        slot->other = killer;
    }
    reborn_parent = parent;
    reborn_slot = slot;
    probe = read_reborn;
    WARM();
    if (killer != NULL) {
        killer->flag = 1;
    } else {
        slot->flag = 1;
    }
    CHECK(frame(2) == SHOWN_BOTH && fault == 0);
    /* the deleted task drew in the first picture. the task made in its slot
     * drew nothing in the step that made it, and moved on step 1 */
    SHOWS(0, slot, 0.0F, 0.0F);
    SHOWS_NOTHING(1, slot);
    CHECK((reborn_marks[1] & (DREW_FIRST | DREW_OTHER)) == 0);
    CHECK((reborn_marks[1] >> SPENT_SHIFT) == 0);
    CHECK(slot->task.step == move_draw_step && slot->work.pos.x == 501.0F);
    /* the parent took for its own the counts of its own step alone */
    CHECK(parent == NULL || ((reborn_marks[0] & DREW_FIRST) &&
                             (reborn_marks[0] >> SPENT_SHIFT) == STEP_COUNTS));
    /* in the next frame its own step draws on step 0, and the pass calls its
     * callback */
    CHECK(frame(2) == SHOWN_BOTH && fault == 0);
    SHOWS(0, slot, 502.0F, 0.0F);
    SHOWS(1, slot, 503.0F, 0.0F);
    probe = NULL;
    return 0;
}

/* 52. a task deleted in a step measured on step 0, whose slot a task made
 * in that step takes */
static int case_reborn(void)
{
    int how;

    for (how = 0; how < 4; how++) {
        PART(reborn_run(how));
    }
    return 0;
}

/* a record a step takes for its work in place of the one it had */
static struct task_work spare_work;
/* draws, then moves. with flag set it then lets its work go on the step
 * kind names, and leaves its task none, with flag 1, or takes spare_work
 * for it, a copy whose pos.x is 100 on, with flag 2 */
static void release_step(struct task *task)
{
    struct fake *fake = FAKE(task);

    stepped();
    if (task->work == NULL) {
        return;
    }
    gated_draw(task);
    task->work->pos.x += 1.0F;
    if (fake->flag != 0 && frame_step == fake->kind) {
        if (fake->flag == 2) {
            spare_work = *task->work;
            spare_work.pos.x += 100.0F;
            task->work = &spare_work;
        } else {
            task->work = NULL;
        }
        fake->flag = 0;
    }
}
/* its callback, which draws while its task has a work */
static void release_draw(struct task *task)
{
    if (task->work != NULL) {
        gated_draw(task);
    }
}

/* a task armed each frame whose step lets its work go, with flag 1, or
 * takes another record for it, with flag 2, on step step, its task alive */
static int released_run(int flag, int step)
{
    struct fake *fake;
    Float b;

    start();
    fake = make(release_step, release_draw, 0.0F);
    probe = keep_states;
    WARM();
    CHECK(states[0][ID(fake)] == REWIND_ARMED);
    fake->flag = flag;
    fake->kind = step;
    b = fake->work.pos.x;
    CHECK(frame(2) == SHOWN_BOTH && fault == 0);
    SHOWS(0, fake, b, 0.0F);
    if (step == 0) {
        /* step 0 found another work than its watch began with, or none:
         * nothing arms or names the task */
        CHECK(states[0][ID(fake)] == -1 && states[1][ID(fake)] == -1);
        CHECK(!bit_set(candidates, &fake->task));
    } else {
        /* the later step found so: its slot is void */
        CHECK(states[0][ID(fake)] == REWIND_ARMED &&
              states[1][ID(fake)] == REWIND_VOID);
    }
    /* the pass calls the callback with the frame's last work, the record
     * taken in place, a step past the copy it took and 100 on, or none */
    if (flag == 2) {
        SHOWS(1, fake, b + 102.0F, 0.0F);
        CHECK(fake->task.work == &spare_work);
    } else {
        SHOWS_NOTHING(1, fake);
        CHECK(fake->task.work == NULL);
    }
    CHECK(frame(2) == SHOWN_BOTH && fault == 0);
    probe = NULL;
    return 0;
}

/* 53. a step that lets its work go, or takes another record for it, and
 * leaves its task alive: no watch reads a work its step let go, and no work
 * is armed or kept by what a watch found of the one before it */
static int case_released(void)
{
    int flag, step;

    for (flag = 1; flag <= 2; flag++) {
        for (step = 0; step < 2; step++) {
            PART(released_run(flag, step));
        }
    }
    return 0;
}

/* the camera's task, as camera_step's, but with flag set it moves on step 0
 * alone, as a camera that poses itself once a frame does */
static void camera_first_step(struct task *task)
{
    stepped();
    gated_draw(task);
    if (frame_step == 0 && FAKE(task)->flag) {
        task->work->pos.x += 1.0F;
    }
}

/* a probe that, with shadows_over set, places one shadow more on step 1
 * than shadows holds */
static int shadows_over;
static void place_over(int step)
{
    static const struct shadow_place place;
    int i;

    for (i = 0; shadows_over && step == 1 && i <= SHADOWS_MOST; i++) {
        present_shadow(&place);
    }
}

/* 54. second pictures dropped, with no frame late. a pass that stops drops
 * its picture for time, which counts as a miss: a lone one leaves the next
 * frame its first picture, as a frame late does, and a second within the
 * split's last SETTLE_FRAMES frames ends the split, which a lighter scene
 * takes back. a picture dropped for a store takes the store's hold, and one
 * dropped where the camera moved over step 0 alone counts as no miss */
static int case_drops(void)
{
    struct fake *slow, *camera;
    int f;

    start();
    slow = make(draw_move_step, slow_draw, 0.0F);
    make(draw_move_step, gated_draw, 0.0F);
    probe = place_over;
    shadows_over = FALSE;
    WARM();
    CHECK(engaged && calm == SETTLE_FRAMES);
    slow->flag = TRUE;
    CHECK(frame(2) == HELD_STOPPED && fault == 0 && engaged && calm == 0);
    /* the next frame's step 0 shows its first picture though its shares
     * hold the second half too short, as after any held frame */
    slow->flag = FALSE;
    CHECK(frame(2) == SHOWN_BOTH && fault == 0 && engaged);
    for (f = 1; f < SETTLE_FRAMES; f++) {
        CHECK(frame(2) == SHOWN_BOTH && fault == 0 && engaged);
    }
    CHECK(calm == SETTLE_FRAMES);
    /* passes that stop frame after frame end the split at the second */
    slow->flag = TRUE;
    CHECK(frame(2) == HELD_STOPPED && fault == 0 && engaged);
    CHECK(frame(2) == HELD_STOPPED && fault == 0 && !engaged);
    for (f = 0; f < SETTLE_FRAMES; f++) {
        CHECK(frame(2) != SHOWN_BOTH && fault == 0 && !engaged);
    }
    /* a lighter scene: the shares age back, and the split engages again */
    slow->flag = FALSE;
    for (f = 0; f < 40 * SETTLE_FRAMES && frame(2) != SHOWN_BOTH; f++) {
        CHECK(fault == 0);
    }
    CHECK(f < 40 * SETTLE_FRAMES && engaged);
    /* a store that runs out holds the split off for REFIT_FRAMES, as it did,
     * and calm stays as the frames left it */
    for (f = 0; f < SETTLE_FRAMES; f++) {
        CHECK(frame(2) == SHOWN_BOTH && fault == 0);
    }
    shadows_over = TRUE;
    CHECK(frame(2) == HELD_DROPPED && fault == 0);
    shadows_over = FALSE;
    CHECK(!engaged && !records_fit && held_store == STORE_SHADOWS &&
          refit_wait == REFIT_FRAMES && calm == SETTLE_FRAMES);
    probe = NULL;
    /* a camera that moves over step 0 alone holds each first picture, and
     * the split stays engaged */
    start();
    camera = make(camera_first_step, gated_draw, 0.0F);
    camera_work = camera->task.work;
    WARM();
    camera->flag = TRUE;
    for (f = 0; f < 2 * SETTLE_FRAMES; f++) {
        CHECK(frame(2) == HELD_DROPPED && fault == 0 && engaged);
    }
    CHECK(calm == SETTLE_FRAMES);
    camera->flag = FALSE;
    CHECK(frame(2) == SHOWN_BOTH && fault == 0);
    return 0;
}

/* three words a writer names on its later steps, and the words as the
 * reader's callback found them in the pass, and how often it did */
#define TRIO 3
static Uint32 trio[TRIO];
static Uint32 trio_seen[TRIO];
static int trio_calls;
/* the reader, which steps ahead of the writer: its callback reads the
 * words in the pass */
static void trio_draw(struct task *task)
{
    gated_draw(task);
    if (frame_redrawing) {
        memcpy(trio_seen, trio, sizeof(trio));
        trio_calls++;
    }
}
static void trio_reader_step(struct task *task)
{
    stepped();
    task->draw(task);
}
/* the writer: on step 1 of a split frame it names words 0 and 1, and on
 * step 2 words 1 and 2 with kind 1, words 0 and 1 again with kind 2, and
 * none with kind 0. it then counts in each word */
static void trio_writer_step(struct task *task)
{
    int kind = FAKE(task)->kind;
    int i;

    stepped();
    if (frame_split && frame_step == 1) {
        present_found(&trio[0], 2 * sizeof(Uint32));
    } else if (frame_split && frame_step == 2 && kind != 0) {
        present_found(&trio[kind == 1 ? 1 : 0], 2 * sizeof(Uint32));
    }
    for (i = 0; i < TRIO; i++) {
        trio[i]++;
    }
}

/* a frame of three steps whose step 2 names none of step 1's words, some of
 * them or the same, by kind, with a pass that stops ahead of the reader's
 * callback where stop is TRUE */
static int trio_run(int kind, int stop)
{
    struct fake *slow, *writer;
    Uint32 c;
    int named;
    int i;

    start();
    memset(trio, 0, sizeof(trio));
    found_room = -1;
    slow = make(draw_move_step, slow_draw, 0.0F);
    make(trio_reader_step, trio_draw, 0.0F);
    writer = make(trio_writer_step, NULL, 0.0F);
    writer->kind = kind;
    probe = read_founds;
    after_pass = read_founds_end;
    WARM();
    slow->flag = stop;
    c = trio[0];
    trio_calls = 0;
    memset(trio_seen, 0, sizeof(trio_seen));
    CHECK(found_frame(3) == (stop ? HELD_STOPPED : SHOWN_BOTH) && fault == 0);
    /* step 1 named two words, which took their room */
    CHECK(named_at[1] && tops[1] < tops[0]);
    if (kind == 0) {
        /* step 2 named none: its end left step 1's words and their room as
         * they were, as at 30 fps. the pass gave the room back, and gives
         * none of them */
        CHECK(named_at[2] && tops[2] == tops[1]);
        CHECK(!named_at[PASS_END] && tops[PASS_END] == tops[0]);
    } else {
        CHECK(named_at[2] && tops[2] == tops[1]);
    }
    /* the callback finds each word step 2 named as step 2 found it, and
     * each other word as the frame left it */
    CHECK(trio_calls == (stop ? 0 : 1));
    for (i = 0; !stop && i < TRIO; i++) {
        named = kind == 1 ? i >= 1 : kind == 2 ? i <= 1 : FALSE;
        CHECK(trio_seen[i] == (named ? c + 2 : c + 3));
    }
    /* the frame's last words stand after the pass, and after one that
     * stopped */
    for (i = 0; i < TRIO; i++) {
        CHECK(trio[i] == c + 3);
    }
    probe = NULL;
    after_pass = NULL;
    return 0;
}

/* 55. a third step that names no block, some of step 1's or the same: the
 * pass gives the blocks the frame's last step named, and none where it
 * named none */
static int case_trio(void)
{
    int kind;

    for (kind = 0; kind < 3; kind++) {
        PART(trio_run(kind, FALSE));
        PART(trio_run(kind, TRUE));
    }
    return 0;
}

/* draws by its callback, then counts in its record and its work's timer */
static void nest_step(struct task *task)
{
    stepped();
    task->draw(task);
    FAKE(task)->record[0]++;
    task->work->timer++;
}
/* its callback: in the pass it asks present_rewound, draws its other
 * through present_draw, as a mirror may draw what it reflects, and asks
 * again. it then names its record and draws */
static int nest_answers[2];
static void nest_draw(struct task *task)
{
    struct fake *fake = FAKE(task);

    if (frame_redrawing) {
        nest_answers[0] = present_rewound(task);
        present_draw(&fake->other->task, fake->other->task.draw);
        nest_answers[1] = present_rewound(task);
    }
    name(task, fake->record, fake->bytes);
    gated_draw(task);
}

/* a callback given the wider set and a block that draws another task
 * through present_draw: the other's callback takes its own answer, and the
 * outer one keeps its answer and takes its block after the other returns.
 * the other is given the wider set too, where inner_rewound is TRUE, and
 * nothing where it moves and then draws */
static int nested_callback_run(int inner_rewound)
{
    struct fake *outer, *inner, *box;
    struct task_work work;
    int c, t;

    start();
    outer = make_reader(nest_step, nest_draw, 0);
    inner = make(inner_rewound ? draw_count_step : move_draw_step, asking_draw,
                 0.0F);
    inner->flag = F_TIMER;
    outer->other = inner;
    box = make_reader(read_step, read_draw, COUNTS_LATE);
    CHECK(ID(inner) < ASKERS && ID(box) < ASKERS);
    probe = keep_states;
    WARM();
    c = (int)outer->record[0];
    t = outer->work.timer;
    CHECK(frame(2) == SHOWN_BOTH && fault == 0);
    CHECK(states[1][ID(outer)] == REWIND_TAKEN);
    CHECK(answers[ID(inner)] == inner_rewound);
    CHECK(nest_answers[0] && nest_answers[1]);
    READ(1, outer, 0, c + 1);
    COUNTED(1, outer, F_TIMER, t + 1);
    CHECK(outer->record[0] == (Uint32)c + 2 && outer->work.timer == t + 2);
    CHECK(seen[1][ID(inner)].draws == 2);
    /* a task armed for its block alone: its callback finds the frame's last
     * work and the earlier block, and the frame's last of both after it */
    work = box->work;
    c = (int)box->record[0];
    CHECK(states[1][ID(box)] == REWIND_TAKEN);
    READ(1, box, 0, c - 1);
    CHECK(memcmp(FOUND(1, box), &work, sizeof(work)) == 0);
    CHECK(answers[ID(box)] == FALSE);
    probe = NULL;
    return 0;
}

/* a callback that names its record first: in the pass it names the record,
 * draws its other through present_draw, or itself where it has no other,
 * and reads the record after that call. a call of it inside that call
 * reads the record too. nest_read keeps what the outer call read after its
 * present_draw, and what the inner call read */
static int nest_depth;
static Uint32 nest_read[2];
static void nest_first_draw(struct task *task)
{
    struct fake *fake = FAKE(task);
    struct fake *other = fake->other != NULL ? fake->other : fake;

    name(task, fake->record, fake->bytes);
    if (frame_redrawing && nest_depth == 0) {
        nest_depth++;
        present_draw(&other->task, other->task.draw);
        nest_depth--;
        nest_read[0] = fake->record[0];
    } else if (frame_redrawing) {
        nest_read[1] = fake->record[0];
    }
    gated_draw(task);
}
/* the other's callback: in the pass, while the outer call runs, it draws
 * its own other, the outer call's task, through present_draw */
static void nest_back_draw(struct task *task)
{
    struct fake *fake = FAKE(task);

    if (frame_redrawing && nest_depth != 0) {
        present_draw(&fake->other->task, fake->other->task.draw);
    }
    gated_draw(task);
}

/* a callback armed for its block names it, then draws a task whose callback
 * draws it again, or draws itself where self is TRUE. the inner call finds
 * the earlier block the outer call took, and leaves it to the outer call,
 * which finds it still after its present_draw. the frame's last stands
 * after the pass */
static int nested_again_run(int self)
{
    struct fake *outer, *back;
    Uint32 c;

    start();
    outer = make_reader(nest_step, nest_first_draw, 0);
    if (!self) {
        back = make(draw_step, nest_back_draw, 0.0F);
        back->other = outer;
        outer->other = back;
    }
    probe = keep_states;
    WARM();
    c = outer->record[0];
    memset(nest_read, 0, sizeof(nest_read));
    CHECK(frame(2) == SHOWN_BOTH && fault == 0);
    CHECK(states[1][ID(outer)] == REWIND_TAKEN);
    CHECK(seen[1][ID(outer)].draws == 2);
    CHECK(nest_read[1] == c + 1 && nest_read[0] == c + 1);
    CHECK(outer->record[0] == c + 2);
    probe = NULL;
    return 0;
}

/* 56. a callback that draws another task through present_draw, and one
 * drawn again inside its own call */
static int case_nested_callback(void)
{
    PART(nested_callback_run(TRUE));
    PART(nested_callback_run(FALSE));
    PART(nested_again_run(FALSE));
    PART(nested_again_run(TRUE));
    return 0;
}

/* a store of the test's own, and a 2D draw's points that a copy can't read:
 * a draw refused for its count reads none of them */
static Uint8 bound_held[4 * HELD_LINE] __attribute__((aligned(HELD_LINE)));
static struct task *bound_tasks[4];
static const NJS_POINT2COL unreadable;
/* points and colors enough to fill a store's words, and cells */
static NJS_POINT2 bound_points[FLAT_WORDS / 3];
static NJS_COLOR bound_colors[FLAT_WORDS / 3];
static Uint32 bound_cells[FLAT_WORDS];

/* 57. the stores' tests of a count or a length: one that fits to the word
 * fits, one a unit or a vertex past the room fills the store, and one whose
 * size wraps int or a word fills it too, with nothing read and no bound of
 * the store moved */
static int case_bounds(void)
{
    struct draws list = {bound_held, bound_tasks, 4, 0, {{0}}, 0, 0, 0};
    static struct flats flats;
    static NJS_POINT3 vertices[2];
    static NJS_MODEL big, small;
    struct welded named = {2, {&big, &small}};
    NJS_POINT2COL points;
    struct welded *was = welded;
    Uint32 room;

    /* a draw's room in the test's store: two lines past the line its next
     * draw takes */
    room = 2 * HELD_LINE;
    list.top = draws_reach(&list) + room;
    CHECK(store_take(&list, room + 1) == NULL && list.top == HELD_LINE + room);
    CHECK(store_take(&list, 0xfffffff8U) == NULL);
    CHECK(store_take(&list, 0xffffffffU) == NULL);
    CHECK(list.top == HELD_LINE + room);
    CHECK(store_take(&list, room) == bound_held + HELD_LINE);
    CHECK(list.top == HELD_LINE && store_take(&list, 0) != NULL);
    CHECK(store_take(&list, 1) == NULL && list.top == HELD_LINE);
    /* a top under the line the next draw takes has no room */
    list.count = 3;
    CHECK(store_take(&list, 0) == NULL && list.top == HELD_LINE);
    /* a welded model whose points' size wraps a word is no copy, and one
     * that fits is */
    list.count = 0;
    list.top = sizeof(bound_held);
    big.nbPoint = 0x20000000;
    big.points = NULL;
    big.normals = (NJS_VECTOR *)vertices;
    small.nbPoint = 2;
    small.points = vertices;
    welded = &named;
    CHECK(welded_copy(&list, &big) == NULL && list.top == sizeof(bound_held));
    big.nbPoint = -1;
    CHECK(welded_copy(&list, &big) == NULL && list.top == sizeof(bound_held));
    CHECK(welded_copy(&list, &small) != NULL && list.top < sizeof(bound_held));
    welded = was;
    /* 2D: untextured points take three words each. FLAT_WORDS / 3 fit an
     * empty store, and one more fills it. so does a count whose words wrap
     * int, which reads none of its points */
    memset(&flats, 0, sizeof(flats));
    keep_flat(&flats, PRESENT_POLYGON_2D, &unreadable, 0x55555556, 0, 0.0F, 0);
    CHECK(flats.full && flats.count == 0 && flats.used == 0);
    flats.full = FALSE;
    keep_flat(&flats, PRESENT_POLYGON_2D, &unreadable, -1, 0, 0.0F, 0);
    CHECK(flats.full && flats.count == 0 && flats.used == 0);
    flats.full = FALSE;
    keep_flat(&flats, PRESENT_POLYGON_2D, &unreadable, 0x40000000, 0, 0.0F,
              NJD_USE_TEXTURE);
    CHECK(flats.full && flats.count == 0 && flats.used == 0);
    flats.full = FALSE;
    flats.used = 3;
    keep_flat(&flats, PRESENT_POLYGON_2D, &unreadable, FLAT_WORDS / 3, 0, 0.0F,
              0);
    CHECK(flats.full && flats.count == 0 && flats.used == 3);
    flats.full = FALSE;
    flats.used = 0;
    points.p = bound_points;
    points.col = bound_colors;
    points.tex = NULL;
    points.num = FLAT_WORDS / 3;
    keep_flat(&flats, PRESENT_POLYGON_2D, &points, FLAT_WORDS / 3, 0, 0.0F, 0);
    CHECK(!flats.full && flats.count == 1 && flats.used == FLAT_WORDS);
    flats.count = flats.used = 0;
    keep_flat(&flats, PRESENT_TEXT, bound_cells, FLAT_WORDS / 2, 0, 0.0F, 0);
    CHECK(!flats.full && flats.count == 1 && flats.used == FLAT_WORDS);
    keep_flat(&flats, PRESENT_TEXT, bound_cells, 1, 0, 0.0F, 0);
    CHECK(flats.full && flats.count == 1 && flats.used == FLAT_WORDS);
    return 0;
}

/* an njDrawSprite3D sprite no task's step draws, on each step whose bit of
 * loose_steps is set, ahead of the step's present_step. its matrix carries
 * NOBODY and the step's number */
static int loose_steps;
static void loose_sprite(int step)
{
    if (loose_steps & (1 << step)) {
        current[12] = (Float)step;
        current[14] = (Float)NOBODY;
        if (present_sprite(PRESENT_NJ_SPRITE, &sprite_3d, 0, 0, 0.0F, 0)) {
            port_draws_sent++;
            port_sprites_sent++;
            sprite_note(current);
        }
    }
}

/* 58. njDrawSprite3D sprites that no task's step draws, as a stage loop's
 * own draws are: each shows in its own picture, and once in the other
 * half's, as the shipped frame shows both halves' */
static int case_loose(void)
{
    start();
    make(draw_move_step, gated_draw, 0.0F);
    loose = loose_sprite;
    loose_steps = 0;
    WARM();
    /* step 1's: the second picture draws it, and the next first picture
     * replays it, once */
    loose_steps = 1 << 1;
    CHECK(frame(2) == SHOWN_BOTH && fault == 0);
    CHECK(sprites_seen[0][NOBODY].draws == 0);
    CHECK(sprites_seen[1][NOBODY].draws == 1 && sprites_seen[1][NOBODY].x == 1);
    loose_steps = 0;
    CHECK(frame(2) == SHOWN_BOTH && fault == 0);
    CHECK(sprites_seen[0][NOBODY].draws == 1 && sprites_seen[0][NOBODY].x == 1);
    CHECK(sprites_seen[1][NOBODY].draws == 0);
    /* step 0's: the first picture draws it, and the second replays it,
     * once */
    loose_steps = 1 << 0;
    CHECK(frame(2) == SHOWN_BOTH && fault == 0);
    CHECK(sprites_seen[0][NOBODY].draws == 1 && sprites_seen[0][NOBODY].x == 0);
    CHECK(sprites_seen[1][NOBODY].draws == 1 && sprites_seen[1][NOBODY].x == 0);
    loose_steps = 0;
    CHECK(frame(2) == SHOWN_BOTH && fault == 0);
    CHECK(sprites_seen[0][NOBODY].draws == 0 &&
          sprites_seen[1][NOBODY].draws == 0);
    loose = NULL;
    return 0;
}

/* draws an njDrawSprite3D sprite on each step, then runs its children's
 * steps */
static void sprite_parent_step(struct task *task)
{
    struct task *child;

    stepped();
    sprite_draw(task);
    for (child = task->child; child != NULL; child = child->next) {
        present_run(child, child->step);
    }
}
/* its callback, which counts its calls in the pass */
static int sprite_parent_calls;
static void sprite_parent_draw(struct task *task)
{
    if (frame_redrawing) {
        sprite_parent_calls++;
    }
    sprite_draw(task);
}
/* a probe: the parent's marks as step 0 ends */
static struct fake *sprite_parent;
static Uint32 sprite_parent_marks;
static void read_sprite_parent(int step)
{
    const Uint32 *mark;

    if (step == 0) {
        mark = marks_find(&sprite_parent->task);
        sprite_parent_marks = mark != NULL ? *mark : 0;
    }
}

/* 59. a task whose own step draws njDrawSprite3D sprites alone, on every
 * step, around a step it runs that draws a model on step 0. its own sends
 * mark it: it takes no DREW_OTHER for its child's model, and the pass calls
 * no callback of it, whose step's sprites stand for all it would draw. the
 * child's callback draws as any other's */
static int case_sprite_parent(void)
{
    struct fake *child;
    Float b;

    start();
    sprite_parent = make(sprite_parent_step, sprite_parent_draw, 0.0F);
    child = make_child(sprite_parent, move_draw_step, gated_draw, 0.0F);
    probe = read_sprite_parent;
    WARM();
    sprite_parent_calls = 0;
    b = child->work.pos.x;
    CHECK(frame(2) == SHOWN_BOTH && fault == 0);
    CHECK((sprite_parent_marks & DREW_FIRST) &&
          !(sprite_parent_marks & DREW_OTHER));
    CHECK(sprite_parent_calls == 0);
    /* step 0's sprite replays beside step 1's, as the shipped frame shows
     * the two */
    CHECK(sprites_seen[1][ID(sprite_parent)].draws == 2);
    SHOWS(0, child, b + 1.0F, 0.0F);
    SHOWS(1, child, b + 2.0F, 0.0F);
    probe = NULL;
    return 0;
}

/* names bytes bytes of its record, keeps what its watch made of the call,
 * draws, then counts in its record and moves */
static int empty_read[3];
static void empty_step(struct task *task)
{
    struct fake *fake = FAKE(task);

    stepped();
    name(task, fake->record, fake->bytes);
    empty_read[frame_step] = watching != NULL ? watching->read : 9;
    gated_draw(task);
    fake->record[0]++;
    task->work->pos.x += 1.0F;
}

/* 60. a block of no bytes, which port.h's present_read refuses as it
 * refuses a null one: the watch takes it for no block, and the task is
 * armed for its pose alone */
static int case_empty(void)
{
    struct fake *fake;
    Float x;
    int c;

    start();
    fake = make_reader(empty_step, gated_draw, 0);
    fake->bytes = 0;
    probe = keep_states;
    WARM();
    c = (int)fake->record[0];
    x = fake->work.pos.x;
    CHECK(frame(2) == SHOWN_BOTH && fault == 0);
    CHECK(empty_read[0] == -1);
    CHECK(states[0][ID(fake)] == REWIND_ARMED &&
          states[1][ID(fake)] == REWIND_TAKEN);
    /* the pass gives the pose step 1 found, and the record as the frame
     * left it */
    SHOWS(1, fake, x + 1.0F, 0.0F);
    READ(1, fake, 0, c + 2);
    probe = NULL;
    return 0;
}

/* a pass's end: present_idle as the frame is about to end */
static Uint32 idle_seen;
static void read_idle(void)
{
    idle_seen = present_idle();
}

/* 61. present_idle: the counts the first picture's flip took, whatever
 * vsync falls in them, and 0 in a frame that shows one picture */
static int case_idle(void)
{
    start();
    make(draw_move_step, gated_draw, 0.0F);
    after_pass = read_idle;
    WARM();
    flip_counts = 7;
    CHECK(frame(2) == SHOWN_BOTH && fault == 0 && idle_seen == 7);
    flip_counts = VSYNC_COUNTS + 3;
    CHECK(frame(2) == SHOWN_BOTH && fault == 0 &&
          idle_seen == VSYNC_COUNTS + 3);
    flip_counts = 0;
    texture_queue_count = 1;
    CHECK(frame(2) == HELD_BITMAP && fault == 0 && idle_seen == 0);
    texture_queue_count = 0;
    after_pass = NULL;
    return 0;
}

/* a pass's end: read_founds_end's, and the frame's figures */
static void read_found_figures(void)
{
    read_founds_end();
    read_figures();
}

/* 62. blocks present_found finds no room for: both pictures show, and the
 * split holds, but present_figures counts the blocks and gives the store
 * they take their room in as full, for the readout */
static int case_unfound(void)
{
    Uint32 one = FOUND_ROOM(sizeof(SCROLL));

    found_start();
    scroller->flag = 1;
    tiler->flag = 1;
    after_pass = read_found_figures;
    WARM();
    /* room for neither block */
    found_room = (int)(one - HELD_UNIT);
    figures_read = FALSE;
    CHECK(found_frame(2) == SHOWN_BOTH && fault == 0 && engaged);
    CHECK(!named_at[1] && figures_read);
    CHECK(figured.unfound == 2 && figured.full[STORE_DRAWS] == 100);
    CHECK(figured.out == STORES);
    /* room for the scroll's alone */
    found_room = (int)one;
    CHECK(found_frame(2) == SHOWN_BOTH && fault == 0 && engaged);
    CHECK(named_at[1] && figured.unfound == 1 &&
          figured.full[STORE_DRAWS] == 100);
    /* room for both */
    found_room = -1;
    CHECK(found_frame(2) == SHOWN_BOTH && fault == 0 && engaged);
    CHECK(figured.unfound == 0 && figured.full[STORE_DRAWS] < 100);
    after_pass = NULL;
    probe = NULL;
    return 0;
}

/* the layers of the test's own, each an njDrawSprite2D sprite that carries
 * its fake and a value, as hud_flat draws one. the early layer draws by
 * step 0's end, from early_level, which moves once a frame after its draw,
 * as a fade's level does: the second picture draws it halfway to the next
 * first picture's. the late layer draws past the pass from its counter's
 * pos.x, which the steps move, as the hud's counts move: the next first
 * picture draws it as that frame's step 0 left it. an owned layer draws in
 * its owner's step 0. a layer whose shown is FALSE draws nothing as shipped.
 * each emit draws one sprite for another picture, the most its layer names.
 * layer_calls counts each emit's calls by picture, and layer_value keeps
 * the last value one took */
static struct fake *early_layer, *late_layer, *late_counter, *owned_layer;
static struct fake *layer_before, *layer_after;
static Float early_level;
static int early_shown, late_shown;
static int layer_calls[3];
static Uint32 layer_value;
static void early_emit(enum present_picture picture, Uint32 value)
{
    layer_calls[picture]++;
    layer_value = value;
    if (picture == PICTURE_SHIPPED) {
        if (early_shown) {
            hud_flat(early_layer, early_level);
        }
    } else {
        /* value is the level the shipped draw read */
        hud_flat(early_layer, ((Float)value + early_level) * 0.5F);
    }
}
static void late_emit(enum present_picture picture, Uint32 value)
{
    layer_calls[picture]++;
    layer_value = value;
    if (picture != PICTURE_SHIPPED || late_shown) {
        hud_flat(late_layer, late_counter->work.pos.x);
    }
}
static void owned_emit(enum present_picture picture, Uint32 value)
{
    layer_calls[picture]++;
    layer_value = value;
    /* the owner moves a unit a step, after its draw */
    hud_flat(owned_layer, picture == PICTURE_SHIPPED
                              ? owned_layer->work.pos.x
                              : owned_layer->work.pos.x - 1.0F);
}
/* by step 0's end: a flat, the early layer at its level, and a flat, then
 * the level moves */
static void early_loose(int step)
{
    if (step != 0) {
        return;
    }
    hud_flat(layer_before, 1.0F);
    present_layer(early_emit, (Uint32)early_level, 1);
    hud_flat(layer_after, 2.0F);
    early_level += 1.0F;
}
/* past the pass: the late layer */
static void late_after_pass(void)
{
    present_layer(late_emit, 7, 1);
}
/* draws the owned layer on step 0, moves, and with flag set to a step
 * deletes itself on that step */
static void owned_step(struct task *task)
{
    stepped();
    if (frame_step == 0) {
        present_layer(owned_emit, 3, 1);
    }
    task->work->pos.x += 1.0F;
    if (FAKE(task)->flag == frame_step + 1) {
        task_destroy(task);
    }
}
static void owned_destructor(struct task *task)
{
    (void)task;
}

/* a probe: the room the pass's tail takes, as step 1 ends */
static Uint32 tail_priced;
static void read_tail_price(int step)
{
    if (step == 1) {
        tail_priced = tail_price();
    }
}

/* a layer drawn by step 0's end. the second picture draws it once, by its
 * emit, in place of the replay of its span, between the flats around it. at
 * 30 fps and in a frame that shows one picture the shipped draw runs once and
 * nothing else; at 30 fps no marker is kept */
static int layers_early(void)
{
    Float level;
    Uint32 priced;
    int f;

    start();
    early_layer = make(NULL, NULL, 0.0F);
    layer_before = make(NULL, NULL, 0.0F);
    layer_after = make(NULL, NULL, 0.0F);
    early_level = 10.0F;
    early_shown = TRUE;
    memset(layer_calls, 0, sizeof(layer_calls));
    loose = early_loose;
    probe = read_tail_price;
    WARM();
    for (f = 0; f < 3; f++) {
        level = early_level;
        memset(layer_calls, 0, sizeof(layer_calls));
        CHECK(frame(2) == SHOWN_BOTH && fault == 0);
        CHECK(layer_calls[PICTURE_SHIPPED] == 1 &&
              layer_calls[PICTURE_SECOND] == 1 &&
              layer_calls[PICTURE_FIRST] == 0 && layer_value == (Uint32)level);
        FLATS(0, early_layer, level);
        FLATS(1, early_layer, level + 0.5F);
        FLATS(1, layer_before, 1.0F);
        FLATS(1, layer_after, 2.0F);
        CHECK(flats_seen[1][ID(layer_before)].order <
                  flats_seen[1][ID(early_layer)].order &&
              flats_seen[1][ID(early_layer)].order <
                  flats_seen[1][ID(layer_after)].order);
    }
    /* a layer that drew nothing as shipped keeps its place: the second
     * picture draws it by its emit, and the pass's tail prices the emit at the
     * layer's most, as where the shipped draw drew it */
    priced = tail_priced;
    early_shown = FALSE;
    level = early_level;
    CHECK(frame(2) == SHOWN_BOTH && fault == 0);
    CHECK(flats_seen[0][ID(early_layer)].draws == 0);
    FLATS(1, early_layer, level + 0.5F);
    CHECK(tail_priced == priced);
    probe = NULL;
    early_shown = TRUE;
    /* a frame that shows one picture: the shipped draw alone */
    texture_queue_count = 1;
    memset(layer_calls, 0, sizeof(layer_calls));
    CHECK(frame(2) == HELD_BITMAP && fault == 0);
    CHECK(layer_calls[PICTURE_SHIPPED] == 1 &&
          layer_calls[PICTURE_SECOND] == 0 && layer_calls[PICTURE_FIRST] == 0);
    texture_queue_count = 0;
    /* at 30 fps the same, and no marker is kept */
    port_split_wanted = FALSE;
    CHECK(frame(2) != SHOWN_BOTH && fault == 0);
    CHECK(frame(2) == SHOWN_UNWANTED && fault == 0);
    memset(layer_calls, 0, sizeof(layer_calls));
    level = early_level;
    CHECK(frame(2) == SHOWN_UNWANTED && fault == 0);
    CHECK(layer_calls[PICTURE_SHIPPED] == 1 &&
          layer_calls[PICTURE_SECOND] == 0 && layer_calls[PICTURE_FIRST] == 0);
    CHECK(keeping == KEEP_NONE && first_flats.count == 0);
    FLATS(0, early_layer, level);
    loose = NULL;
    return 0;
}

/* a probe: the markers each half's 2D held after each step */
static int markers_first[3], markers_later[3];
static void read_markers(int step)
{
    markers_first[step] = markers(&first_flats);
    markers_later[step] = markers(&later_flats);
}

/* a layer drawn past the pass. the next first picture draws it once, by its
 * emit, from what that frame's step 0 left. no picture keeps what an emit
 * draws, and a span that drew nothing keeps its place. a frame that doesn't
 * split keeps no marker past step 0, and the next first picture replays its
 * 2D */
static int layers_late(void)
{
    Float x;
    Uint32 room;
    int f;

    start();
    late_counter = make(move_draw_step, gated_draw, 0.0F);
    late_layer = make(NULL, NULL, 0.0F);
    late_shown = TRUE;
    after_pass = late_after_pass;
    probe = read_markers;
    WARM();
    for (f = 0; f < 3; f++) {
        x = late_counter->work.pos.x;
        memset(layer_calls, 0, sizeof(layer_calls));
        CHECK(frame(2) == SHOWN_BOTH && fault == 0);
        CHECK(layer_calls[PICTURE_SHIPPED] == 1 &&
              layer_calls[PICTURE_FIRST] == 1 &&
              layer_calls[PICTURE_SECOND] == 0 && layer_value == 7);
        FLATS(0, late_layer, x + 1.0F);
        FLATS(1, late_layer, x + 2.0F);
        /* the first picture's emit is kept in neither half: the frame keeps
         * the late layer's marker and its one draw alone */
        CHECK(markers_first[0] == 0 && markers_later[0] == 0 &&
              markers_later[1] == 0);
        CHECK(later_flats.count == 2 &&
              later_flats.flat[0].kind == FLAT_LAYER &&
              later_flats.flat[0].count == 1);
    }
    /* a span that drew nothing keeps its marker, and the next first picture
     * draws the layer. that picture's room prices the emit at the layer's
     * most, as where the span drew it */
    room = first_room();
    late_shown = FALSE;
    CHECK(frame(2) == SHOWN_BOTH && fault == 0);
    CHECK(later_flats.count == 1 && later_flats.flat[0].count == 0);
    CHECK(first_room() == room);
    late_shown = TRUE;
    x = late_counter->work.pos.x;
    CHECK(frame(2) == SHOWN_BOTH && fault == 0);
    FLATS(0, late_layer, x + 1.0F);
    /* a frame that shows one picture keeps no marker past step 0. the next
     * first picture replays the layer's 2D as that frame drew it */
    texture_queue_count = 1;
    x = late_counter->work.pos.x;
    CHECK(frame(2) == HELD_BITMAP && fault == 0);
    CHECK(markers(&later_flats) == 0 && later_flats.count == 1);
    texture_queue_count = 0;
    memset(layer_calls, 0, sizeof(layer_calls));
    CHECK(frame(2) == SHOWN_BOTH && fault == 0);
    CHECK(layer_calls[PICTURE_FIRST] == 0);
    FLATS(0, late_layer, x + 2.0F);
    after_pass = NULL;
    probe = NULL;
    return 0;
}

/* a layer its owner draws on step 0. where step 1 deletes the owner with no
 * destructor, the second picture replays the span and calls no emit; with
 * one, it shows nothing of the layer */
static int layers_owned(int destructor)
{
    Float x;

    start();
    owned_layer = make(owned_step, NULL, 0.0F);
    if (destructor) {
        owned_layer->task.destructor = owned_destructor;
    }
    WARM();
    x = owned_layer->work.pos.x;
    memset(layer_calls, 0, sizeof(layer_calls));
    CHECK(frame(2) == SHOWN_BOTH && fault == 0);
    CHECK(layer_calls[PICTURE_SECOND] == 1 && layer_value == 3);
    FLATS(0, owned_layer, x);
    FLATS(1, owned_layer, x + 1.0F);
    owned_layer->flag = 2;
    x = owned_layer->work.pos.x;
    memset(layer_calls, 0, sizeof(layer_calls));
    CHECK(frame(2) == SHOWN_BOTH && fault == 0);
    CHECK(owned_layer->task.step == NULL);
    CHECK(layer_calls[PICTURE_SHIPPED] == 1 &&
          layer_calls[PICTURE_SECOND] == 0);
    FLATS(0, owned_layer, x);
    if (destructor) {
        CHECK(flats_seen[1][ID(owned_layer)].draws == 0);
    } else {
        FLATS(1, owned_layer, x);
    }
    return 0;
}

/* a callback that draws the late layer in the pass too */
static void layer_callback_draw(struct task *task)
{
    gated_draw(task);
    if (frame_redrawing) {
        present_layer(late_emit, 9, 1);
    }
}

/* a layer a callback draws in the pass: the shipped draw alone, which the
 * picture keeps as its own, and no marker for the next first picture */
static int layers_pass(void)
{
    struct fake *drawer;

    start();
    late_counter = make(move_draw_step, gated_draw, 0.0F);
    late_layer = make(NULL, NULL, 0.0F);
    late_shown = TRUE;
    drawer = make(draw_move_step, layer_callback_draw, 0.0F);
    WARM();
    memset(layer_calls, 0, sizeof(layer_calls));
    CHECK(frame(2) == SHOWN_BOTH && fault == 0);
    CHECK(seen[1][ID(drawer)].draws == 1);
    CHECK(layer_calls[PICTURE_SHIPPED] == 1 && layer_value == 9);
    CHECK(markers(&later_flats) == 0);
    FLATS(1, late_layer, late_counter->work.pos.x);
    memset(layer_calls, 0, sizeof(layer_calls));
    CHECK(frame(2) == SHOWN_BOTH && fault == 0);
    CHECK(layer_calls[PICTURE_FIRST] == 0 &&
          flats_seen[0][ID(late_layer)].draws == 0);
    return 0;
}

/* draws the 2D that leaves first_flats room for the flat ahead of the early
 * layer, and none for its marker */
static void full_loose(int step)
{
    int i;

    if (step == 0) {
        for (i = 0; i < FLATS_MOST - 1; i++) {
            hud_flat(layer_before, 1.0F);
        }
    }
    early_loose(step);
}

/* a layer whose marker finds no room: the store is full, and the frame shows
 * one picture rather than a second that replays the span */
static int layers_full(void)
{
    start();
    early_layer = make(NULL, NULL, 0.0F);
    layer_before = make(NULL, NULL, 0.0F);
    layer_after = make(NULL, NULL, 0.0F);
    early_level = 10.0F;
    early_shown = TRUE;
    loose = early_loose;
    WARM();
    loose = full_loose;
    probe = read_markers;
    memset(layer_calls, 0, sizeof(layer_calls));
    CHECK(frame(2) == HELD_FULL && fault == 0);
    CHECK(markers_first[0] == 0);
    CHECK(first_flats.full == FALSE && records_fit == FALSE);
    CHECK(layer_calls[PICTURE_SHIPPED] == 1 &&
          layer_calls[PICTURE_SECOND] == 0);
    loose = NULL;
    probe = NULL;
    return 0;
}

/* the owner of a layer drawn on step 1 too, and its emit, which draws it at
 * its pos.x */
static struct fake *untimed_layer;
static void untimed_emit(enum present_picture picture, Uint32 value)
{
    layer_calls[picture]++;
    layer_value = value;
    flat_draw(&untimed_layer->task);
}
/* moves a unit, then draws the layer where FRAME_DRAWS says, on step 1
 * between present_untimed's begin and end, as a game source draws its task
 * for the second picture */
static void untimed_step(struct task *task)
{
    stepped();
    task->work->pos.x += 1.0F;
    if (!FRAME_DRAWS()) {
        return;
    }
    present_untimed(TRUE);
    present_layer(untimed_emit, 5, 1);
    present_untimed(FALSE);
}

/* a layer its owner draws on step 0 and, between present_untimed's begin and
 * end, on step 1. step 1's 2D is the second picture's own and stands for step
 * 0's, and no first picture replays it: each picture shows the layer once, as
 * its own step drew it, and no picture calls the emit in a span's place. step
 * 1 keeps no marker, so the next first picture draws nothing over step 0's
 * own draw */
static int layers_untimed(void)
{
    Float x;
    int f;

    start();
    untimed_layer = make(untimed_step, NULL, 0.0F);
    WARM();
    for (f = 0; f < 3; f++) {
        x = untimed_layer->work.pos.x;
        memset(layer_calls, 0, sizeof(layer_calls));
        CHECK(frame(2) == SHOWN_BOTH && fault == 0);
        CHECK(layer_calls[PICTURE_SHIPPED] == 2 &&
              layer_calls[PICTURE_SECOND] == 0 &&
              layer_calls[PICTURE_FIRST] == 0 && layer_value == 5);
        FLATS(0, untimed_layer, x + 1.0F);
        FLATS(1, untimed_layer, x + 2.0F);
        CHECK(markers(&later_flats) == 0);
    }
    return 0;
}

/* a layer whose emit lies outside 1ST_READ.BIN's code, as a module's does.
 * with no owner it keeps no marker, which nothing would retire as the module
 * unloads: the shipped draw runs once, and the next first picture replays
 * its 2D as the last frame left it, as at 30 fps. an owned one keeps its
 * marker, which its owner's death retires */
static int layers_module(void)
{
    Float x;

    start();
    late_counter = make(move_draw_step, gated_draw, 0.0F);
    late_layer = make(NULL, NULL, 0.0F);
    late_shown = TRUE;
    after_pass = late_after_pass;
    unloaded = (const void *)late_emit;
    WARM();
    x = late_counter->work.pos.x;
    memset(layer_calls, 0, sizeof(layer_calls));
    CHECK(frame(2) == SHOWN_BOTH && fault == 0);
    CHECK(layer_calls[PICTURE_SHIPPED] == 1 &&
          layer_calls[PICTURE_FIRST] == 0 && layer_calls[PICTURE_SECOND] == 0);
    CHECK(markers(&later_flats) == 0 && later_flats.count == 1);
    FLATS(0, late_layer, x);
    FLATS(1, late_layer, x + 2.0F);
    start();
    owned_layer = make(owned_step, NULL, 0.0F);
    unloaded = (const void *)owned_emit;
    WARM();
    x = owned_layer->work.pos.x;
    memset(layer_calls, 0, sizeof(layer_calls));
    CHECK(frame(2) == SHOWN_BOTH && fault == 0);
    CHECK(layer_calls[PICTURE_SHIPPED] == 1 &&
          layer_calls[PICTURE_SECOND] == 1);
    FLATS(0, owned_layer, x);
    FLATS(1, owned_layer, x + 1.0F);
    unloaded = NULL;
    return 0;
}

/* 63. layers, 2D drawn by port.h's present_layer: a marker ahead of the
 * layer's span, and the layer's emit in its place in the picture that would
 * replay the span, for a layer drawn by step 0's end and one drawn past the
 * pass. each emit draws once a picture, in the 2D's order, and nothing keeps
 * what it draws. a span that drew nothing keeps its place, the owner's death
 * retires its marker, a marker that finds no room holds the split off, and
 * at 30 fps, in a frame that shows one picture, in the pass and between
 * present_untimed's begin and end the shipped draw runs once alone */
static int case_layers(void)
{
    PART(layers_early());
    PART(layers_late());
    PART(layers_owned(FALSE));
    PART(layers_owned(TRUE));
    PART(layers_pass());
    PART(layers_full());
    PART(layers_untimed());
    PART(layers_module());
    return 0;
}

/* src/draw/fade.c, whole, whose steps draw the fade by present_layer. it
 * names a VARS of its own, as present.c does, and a fade task's destructor
 * that reads none of its parameter. engine/tests/host gives the bodies of
 * its tables from the disc, as zeros. what it calls of the game, the
 * streams and the textures takes nothing here */
#pragma push_macro("VARS")
#undef VARS
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Wunused-parameter"
#include "draw/fade.c"
#pragma GCC diagnostic pop
#undef VARS
#pragma pop_macro("VARS")
NJS_TEXLIST game_over_texlist, coming_soon_texlist;
void stream_destroy(void)
{
}
void texture_load_pvm(char *name, NJS_TEXLIST *texlist)
{
    (void)name, (void)texlist;
}
void njSetBackColor(Uint32 c1, Uint32 c2, Uint32 c3)
{
    (void)c1, (void)c2, (void)c3;
}
void njColorBlendingMode(Int target, Int mode)
{
    (void)target, (void)mode;
}
Sint32 njSetTexture(NJS_TEXLIST *texlist)
{
    (void)texlist;
    return 0;
}
Sint32 njSetTextureNum(Uint32 n)
{
    (void)n;
    return 0;
}
Sint32 njReleaseTexture(NJS_TEXLIST *texlist)
{
    (void)texlist;
    return 0;
}
void task_kill(struct task *task)
{
    (void)task;
}
struct task *task_create(Uint16 flags, int level,
                         void (*step)(struct task *task))
{
    (void)flags, (void)level, (void)step;
    return NULL;
}

/* the fade's step, as the stage loops call it ahead of step 0, and what it
 * returned. fade_starting starts the fade past the pass, once, as a frame
 * of play does where its act ends */
static Sint16 (*fade_step)(void);
static Sint16 fade_result;
static void (*fade_starting)(void);
static void fade_loose(int step)
{
    if (step == 0 && fade_step != NULL) {
        fade_result = fade_step();
    }
}
static void fade_after_pass(void)
{
    if (fade_starting != NULL) {
        fade_starting();
        fade_starting = NULL;
    }
}
/* the alpha fade_draw gives level */
#define FADE_ALPHA(level) ((level) > 255 ? 255 : (level))

/* the fade to black, from clear. each step draws the level it found, then
 * moves it on by FADE_RATE until it passes 255 - FADE_RATE, so the first
 * picture shows the level the step found and the next first picture the
 * next. the second picture shows the quad halfway between the two, and
 * where the fade has stopped, at the level it stopped at. at 30 fps each
 * frame draws the quad once, at the level its step found */
static int fade_out_run(void)
{
    int level, next;
    int f;

    start();
    make(draw_move_step, gated_draw, 0.0F);
    fade_step = NULL;
    fade_starting = NULL;
    loose = fade_loose;
    after_pass = fade_after_pass;
    fade_cover.argb.a = 0;
    WARM();
    /* the act ends: fade_out_start draws the quad at the cover's alpha past
     * the pass, and the next first picture replays it. the step's first
     * call holds, and draws nothing */
    fade_starting = fade_out_start;
    CHECK(frame(2) == SHOWN_BOTH && fault == 0);
    CHECK(quads_seen[1] == 1 && quad_alpha[1] == 0);
    fade_step = fade_out_step;
    CHECK(frame(2) == SHOWN_BOTH && fault == 0);
    CHECK(quads_seen[0] == 1 && quad_alpha[0] == 0 && quads_seen[1] == 0);
    for (f = 0; f < 60 && fade_result == 0; f++) {
        level = fade_level;
        next = level < 255 - FADE_RATE ? level + FADE_RATE : level;
        CHECK(frame(2) == SHOWN_BOTH && fault == 0);
        CHECK(fade_level == next);
        CHECK(quads_seen[0] == 1 && quad_alpha[0] == level);
        CHECK(quads_seen[1] == 1 && quad_alpha[1] == (level + next) / 2);
        CHECK(level == next || (quad_alpha[1] > level && quad_alpha[1] < next));
    }
    /* the fade ended black: the cover is the step's, and it returned -1 */
    CHECK(fade_result == -1 && fade_cover.argb.a == 255 && fade_level == 252);
    /* at 30 fps, from clear again */
    fade_cover.argb.a = 0;
    fade_out_start();
    fade_step = fade_out_step;
    fade_result = 0;
    port_split_wanted = FALSE;
    CHECK(frame(2) != SHOWN_BOTH && fault == 0);
    CHECK(frame(2) == SHOWN_UNWANTED && fault == 0);
    for (f = 0; f < 3; f++) {
        level = fade_level;
        CHECK(frame(2) == SHOWN_UNWANTED && fault == 0);
        CHECK(quads_seen[0] == 1 && quad_alpha[0] == level &&
              quads_seen[1] == 0 && fade_level == level + FADE_RATE);
    }
    fade_step = NULL;
    fade_stop();
    loose = NULL;
    after_pass = NULL;
    return 0;
}

/* the fade from black. fade_in_start sets the level FADE_IN_BLACK_STEPS
 * moves past 255 and holds it FADE_IN_HOLD steps: both pictures show black.
 * each step after draws the level it found and then moves it back by
 * FADE_RATE, and the second picture shows the quad halfway between the two
 * first pictures'. the step draws nothing once the level is FADE_RATE or
 * less, so the last second picture shows it halfway to nothing */
static int fade_in_run(void)
{
    int level, next;
    int f;

    start();
    make(draw_move_step, gated_draw, 0.0F);
    fade_step = NULL;
    fade_starting = fade_in_start;
    loose = fade_loose;
    after_pass = fade_after_pass;
    WARM();
    fade_step = fade_in_step;
    for (f = 0; f < FADE_IN_HOLD; f++) {
        CHECK(frame(2) == SHOWN_BOTH && fault == 0);
        CHECK(fade_level == FADE_IN_LEVEL);
        CHECK(quads_seen[0] >= 1 && quad_alpha[0] == 255);
        CHECK(quads_seen[1] == 1 && quad_alpha[1] == 255);
    }
    for (f = 0; f < 60 && fade_level > FADE_RATE; f++) {
        level = fade_level;
        next =
            level - FADE_RATE > FADE_RATE ? FADE_ALPHA(level - FADE_RATE) : 0;
        CHECK(frame(2) == SHOWN_BOTH && fault == 0);
        CHECK(fade_level == level - FADE_RATE);
        CHECK(quads_seen[0] == 1 && quad_alpha[0] == FADE_ALPHA(level));
        CHECK(quads_seen[1] == 1 &&
              quad_alpha[1] == (FADE_ALPHA(level) + next) / 2);
    }
    CHECK(fade_level == 3);
    /* the fade has lifted: no quad */
    CHECK(frame(2) == SHOWN_BOTH && fault == 0);
    CHECK(quads_seen[0] == 0 && quads_seen[1] == 0 && fading == 0);
    fade_step = NULL;
    loose = NULL;
    after_pass = NULL;
    return 0;
}

/* 64. the fade, src/draw/fade.c, which the stage loops step ahead of step 0
 * and which draws its quad by present_layer: the second picture shows the
 * quad halfway between the two first pictures', each way, and nothing the
 * steps read moves */
static int case_fade(void)
{
    PART(fade_out_run());
    PART(fade_in_run());
    return 0;
}

/* draws an njDrawSprite3D sprite and an njDrawSprite2D one on every step, as
 * the shipped game's ungated draws do, then moves. with flag set to a step,
 * it deletes itself on that step, after its draws */
static void sprites_delete_step(struct task *task)
{
    stepped();
    sprite_draw(task);
    flat_draw(task);
    task->work->pos.x += 1.0F;
    if (FAKE(task)->flag == frame_step + 1) {
        task_destroy(task);
    }
}
/* a destructor, which may release what its task's draws take */
static void sprites_destructor(struct task *task)
{
    (void)task;
}

/* two tasks that draw sprites on every step, gone on step 1 after their
 * draws: one deletes itself, and another task kills the other. with no
 * destructor the second picture shows step 1's sprites and the replay of
 * step 0's, and the next first picture the replay of step 1's. with one, no
 * picture replays them: the second picture shows step 1's alone, and the
 * next first picture none */
static int destroyed_run(int destructor)
{
    struct fake *gone, *victim, *killer;
    struct fake *both[2];
    Float b;
    int i;

    start();
    gone = make(sprites_delete_step, NULL, 0.0F);
    victim = make(sprites_delete_step, NULL, 0.0F);
    killer = make(kill_step, NULL, 0.0F);
    killer->other = victim;
    if (destructor) {
        gone->task.destructor = sprites_destructor;
        victim->task.destructor = sprites_destructor;
    }
    both[0] = gone;
    both[1] = victim;
    WARM();
    gone->flag = 2;
    killer->flag = TRUE;
    b = gone->work.pos.x;
    CHECK(frame(2) == SHOWN_BOTH && fault == 0);
    CHECK(gone->task.step == NULL && victim->task.step == task_destroy);
    for (i = 0; i < 2; i++) {
        if (destructor) {
            SPRITES(1, both[i], b + 1.0F);
            FLATS(1, both[i], b + 1.0F);
        } else {
            CHECK(sprites_seen[1][ID(both[i])].draws == 2 &&
                  sprites_seen[1][ID(both[i])].x == b);
            CHECK(flats_seen[1][ID(both[i])].draws == 2 &&
                  flats_seen[1][ID(both[i])].x == b);
        }
    }
    /* the killed task's step destroys it on the next frame's step 0 */
    CHECK(frame(2) == SHOWN_BOTH && fault == 0);
    CHECK(victim->task.step == NULL);
    for (i = 0; i < 2; i++) {
        if (destructor) {
            CHECK(sprites_seen[0][ID(both[i])].draws == 0 &&
                  flats_seen[0][ID(both[i])].draws == 0);
        } else {
            SPRITES(0, both[i], b + 1.0F);
            FLATS(0, both[i], b + 1.0F);
        }
        CHECK(sprites_seen[1][ID(both[i])].draws == 0 &&
              flats_seen[1][ID(both[i])].draws == 0);
    }
    return 0;
}

/* 65. a task deleted or killed on step 1 after its njDrawSprite3D sprites
 * and its njDrawSprite2D ones. the pictures replay them where it has no
 * destructor, and no picture does where it has one, which may release what
 * they take */
static int case_destroyed(void)
{
    PART(destroyed_run(FALSE));
    PART(destroyed_run(TRUE));
    return 0;
}

/* the welder, as Chaos 4: on every step its weld writes its models' first
 * points and normals at its pos.x, as motion_weld does as the model is
 * posed. on step 0 it then names them by present_welded, and draws each, as
 * draw_model does. it then moves. it has no callback */
static void weld_step(struct task *task)
{
    int i;

    stepped();
    for (i = 0; i < WELD_MODELS; i++) {
        weld_points[i][0].x = task->work->pos.x;
        weld_normals[i][0].y = task->work->pos.x;
    }
    if (frame_step == 0) {
        present_welded(&weld_motion);
        for (i = 0; i < WELD_MODELS; i++) {
            current[12] = task->work->pos.x;
            current[13] = task->work->pos.y;
            current[14] = (Float)ID(FAKE(task));
            if (present_record(PRESENT_MODEL, &weld_models[i], 0, 0, 0.0F, 0)) {
                port_draws_sent++;
                note(current);
            }
        }
    }
    task->work->pos.x += 1.0F;
}

/* 66. models a weld wrote on step 0, as Chaos 4's are. its step names them
 * by present_welded and draws them on step 0, and each step welds them
 * anew. the pass replays its task's step 0 draws, and the second picture's
 * replay draws a copy of each model's points and normals as step 0 welded
 * them, not the model, which step 1 has welded at its own pose since */
static int case_welded(void)
{
    struct fake *welder;
    Float b;
    int i;

    start();
    for (i = 0; i < WELD_MODELS; i++) {
        weld_models[i].points = weld_points[i];
        weld_models[i].normals = weld_normals[i];
        weld_models[i].nbPoint = 2;
        weld_models[i].r = (Float)i;
        weld_objects[i].model = &weld_models[i];
    }
    weld_action.object = &weld_base;
    weld_entry.action = &weld_action;
    weld_table[0].base = &weld_base;
    weld_table[0].object_a = &weld_objects[0];
    weld_table[0].object_b = &weld_objects[1];
    weld_table[0].kind = WELD_BOTH;
    weld_motion.actions = &weld_entry;
    weld_motion.welds = weld_table;
    welder = make(weld_step, NULL, 0.0F);
    WARM();
    for (i = 0; i < WELD_MODELS; i++) {
        weld_seen[i][0] = weld_seen[i][1] = 0.0F;
    }
    b = welder->work.pos.x;
    CHECK(frame(2) == SHOWN_BOTH && fault == 0);
    CHECK(weld_points[0][0].x == b + 1.0F && weld_normals[1][0].y == b + 1.0F);
    CHECK(seen[0][ID(welder)].draws == WELD_MODELS &&
          seen[1][ID(welder)].draws == WELD_MODELS);
    for (i = 0; i < WELD_MODELS; i++) {
        CHECK(weld_seen[i][0] == b && weld_seen[i][1] == b);
    }
    return 0;
}

/* a task whose step 0 and step 1 take extra TMU0 counts, simulating a 240 MHz
 * SH-4 clock alongside 1.2x-scaled PVR render_time and ta_time */
static Uint32 overclock_step0_extra, overclock_step1_extra;
static void overclock_step(struct task *task)
{
    stepped();
    clock_now +=
        frame_step == 0 ? overclock_step0_extra : overclock_step1_extra;
    gated_draw(task);
    task->work->pos.x += 1.0F;
}

/* 67. 240 MHz overclocked TMU0 budget (present_vsync_counts = 15641): PVR
 * render_time and ta_time measured in 1.2x faster TMU0 ticks fail pvr_fits
 * and first_fits against hardcoded 13034, but engage the split and show both
 * pictures once calibrated to 15641 */
static int case_overclock(void)
{
    struct fake *mover;
    Float b;
    int f;

    start();
    mover = make(overclock_step, gated_draw, 0.0F);
    overclock_step0_extra = 9500 - STEP_COUNTS;
    overclock_step1_extra = 2000 - STEP_COUNTS;
    kmiIntStatisticData.ta_time = 3100;
    kmiIntStatisticData.render_time = 12200;
    /* against uncalibrated 13034, both first_fits and pvr_fits refuse */
    present_vsync_counts = VSYNC_COUNTS;
    CHECK(frame(2) == HELD_FIRST && fault == 0);
    overclock_step0_extra = 0;
    CHECK(frame(2) == HELD_PVR && fault == 0);
    /* with the calibrated 240 MHz VBlank budget (15641), both halves and PVR
     * deadlines fit cleanly, engaging the split and showing both pictures */
    overclock_step0_extra = 9500 - STEP_COUNTS;
    present_vsync_counts = 15641;
    for (f = 0; f < ENGAGE_FRAMES; f++) {
        CHECK(frame(2) == HELD_NONE && fault == 0);
    }
    CHECK(engaged && planned);
    for (f = 0; f < 3; f++) {
        b = mover->work.pos.x;
        CHECK(frame(2) == SHOWN_BOTH && fault == 0);
        SHOWS(0, mover, b, 0.0F);
        SHOWS(1, mover, b + 1.0F, 0.0F);
    }
    present_vsync_counts = VSYNC_COUNTS;
    overclock_step0_extra = overclock_step1_extra = 0;
    kmiIntStatisticData.ta_time = 0;
    kmiIntStatisticData.render_time = 0;
    return 0;
}

int main(void)
{
    static const struct {
        const char *name;
        int (*run)(void);
    } cases[] = {
        {"orders", case_orders},
        {"written", case_written},
        {"families", case_families},
        {"scribbles", case_scribbles},
        {"deaths", case_deaths},
        {"third", case_third},
        {"full", case_full},
        {"later", case_later},
        {"modes", case_modes},
        {"evidence", case_evidence},
        {"words", case_words},
        {"player_turns", case_player_turns},
        {"runs", case_runs},
        {"children", case_children},
        {"replaced", case_replaced},
        {"named", case_named},
        {"nested", case_nested},
        {"late_callback", case_late_callback},
        {"addresses", case_addresses},
        {"shared", case_shared},
        {"held", case_held},
        {"outer_watch", case_outer_watch},
        {"no_work", case_no_work},
        {"player_came", case_player_came},
        {"died_after_nested", case_died_after_nested},
        {"unwatched_shadow", case_unwatched_shadow},
        {"counts", case_counts},
        {"flags", case_flags},
        {"early", case_early},
        {"pointers", case_pointers},
        {"submodes", case_submodes},
        {"scrawls", case_scrawls},
        {"rewound", case_rewound},
        {"plain", case_plain},
        {"trail", case_trail},
        {"lapse", case_lapse},
        {"count_starts", case_count_starts},
        {"unwatched", case_unwatched},
        {"restored", case_restored},
        {"shadow_count", case_shadow_count},
        {"lapse_pose", case_lapse_pose},
        {"forgotten", case_forgotten},
        {"crowded", case_crowded},
        {"found", case_found},
        {"spans", case_spans},
        {"reads", case_reads},
        {"touches", case_touches},
        {"halfway_back", case_halfway_back},
        {"halfway", case_halfway},
        {"hud", case_hud},
        {"reborn", case_reborn},
        {"released", case_released},
        {"drops", case_drops},
        {"trio", case_trio},
        {"nested_callback", case_nested_callback},
        {"bounds", case_bounds},
        {"loose", case_loose},
        {"sprite_parent", case_sprite_parent},
        {"empty", case_empty},
        {"idle", case_idle},
        {"unfound", case_unfound},
        {"layers", case_layers},
        {"fade", case_fade},
        {"destroyed", case_destroyed},
        {"welded", case_welded},
        {"overclock", case_overclock},
    };
    int line;
    Uint32 i;

    /* a fault found after a case's last check fails the case */
    for (i = 0; i < sizeof(cases) / sizeof(cases[0]); i++) {
        line = cases[i].run();
        if (line == 0) {
            line = fault;
        }
        if (line != 0) {
            fprintf(stderr, "present: %s: line %d\n", cases[i].name, line);
            return 1;
        }
    }
    line = case_same(FALSE);
    if (line == 0 && fault == 0) {
        line = case_same(TRUE);
    }
    if (line == 0) {
        line = fault;
    }
    if (line != 0) {
        fprintf(stderr, "present: same: line %d\n", line);
        return 1;
    }
    return 0;
}
