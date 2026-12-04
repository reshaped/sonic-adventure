/* the animal's barrier in a split frame's two pictures, src/animal/animal.c
 * on a host with a game of the test's own, in the style of
 * engine/tests/present.c. it includes animal.c whole, so it reads the
 * animal's record and its found store. each case makes an animal and runs
 * frames as a split frame runs them: step 0, which draws the first picture,
 * the later steps, which draw nothing, and the second picture's pass, which
 * calls the task's callback. play_time then counts the frame's steps, as
 * the main loop's play_time_count does. it checks the scale each picture
 * drew the barrier at, and the place and the turns the second picture drew
 * it by, as each draw of the barrier took them from the calls ahead of it.
 * engine-test runs this, and tests/test_animal.py builds it again for make
 * test. it returns 0, or prints the case and line of the first check that
 * fails and returns 1 */
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

/* the game's rand gives 15 bits */
#undef RAND_MAX
#define RAND_MAX 0x7fff

#include "system/port.h"

/* Mach-O names a section by a segment and a section, so port.h's
 * LINKED_LAST_DATA, which names an ELF section for tools/ld.py, names none
 * here. port.h's guard keeps its own definition from coming back */
#undef LINKED_LAST_DATA
#define LINKED_LAST_DATA(name)

#include "animal/animal.c"

/* what animal.c reads of the game */
int frame_step;
int frame_redrawing;
int play_time;
struct task_work *player_work[PLAYER_COUNT];
Sint16 world_count;
struct world_object world_objects[WORLD_OBJECTS];
NJS_OBJECT al_barria_object;
NJS_TEXLIST al_barria_texlist;
#define KIND(name)                                                             \
    NJS_ACTION name##_action;                                                  \
    NJS_TEXLIST name##_texlist
KIND(goma);
KIND(pen);
KIND(rako);
KIND(kuja);
KIND(tuba);
KIND(oum);
KIND(banb);
KIND(usa);
KIND(wara);
KIND(gori);
KIND(lion);
KIND(zou);
KIND(mogu);
KIND(koar);
KIND(suka);

/* the test's one task, and its player */
static struct task task;
static struct task_work work;
static struct task_motion motion;
static struct collision_work collision;
static struct task_work player;
static NJS_MOTION walk;
static Uint16 stage_act;
/* the world objects animal_collide finds, and what each is: 0 for none in
 * reach, 1 for a floor the animal rests on, 2 for a wall across x */
static int found_objects;
static int found_kind;
/* how many times each picture drew the barrier, and the place, the scale,
 * and the orbit and the heading its last draw_tree took */
static int draws[2];
static NJS_POINT3 placed[2];
static NJS_VECTOR drawn[2];
static Angle turned[2];
static Angle headed[2];
/* the barrier's transform as the calls since its njSetTexture give it, and
 * which of its parts those calls have given: its place, its scale and its
 * turns. a draw of the barrier that comes ahead of any part counts in torn,
 * which main checks */
#define PART_PLACE 0x1
#define PART_SCALE 0x2
#define PART_TURNS 0x4
static int barrier_set;
static NJS_POINT3 given_place;
static NJS_VECTOR given_scale;
static Angle given_orbit;
static Angle given_heading;
static int given;
static int torn;
/* the slots claimed in the found store ahead of each frame's step 0: crowd
 * by other animals, after one by the test's own task where stale is TRUE,
 * as an animal of the frame that an earlier one's task slot held. then
 * whether the test's animal held a slot as its last frame ended, and a
 * squashed one */
static int crowd;
static int stale;
static int slotted;
static int found_squashed;

int rand(void)
{
    return 0x1234;
}
void *heap_calloc(int count, int size)
{
    return calloc(count, size);
}
void heap_free(void *mem)
{
    free(mem);
}
struct task *task_create(Uint16 flags, int level,
                         void (*step)(struct task *task))
{
    (void)flags, (void)level;
    memset(&task, 0, sizeof(task));
    memset(&work, 0, sizeof(work));
    memset(&motion, 0, sizeof(motion));
    task.step = step;
    task.work = &work;
    task.motion = &motion;
    return &task;
}
void task_destroy(struct task *gone)
{
    gone->step = NULL;
}
void task_kill(struct task *gone)
{
    gone->step = task_destroy;
}
void player_look_at_task(Uint8 slot, struct task *at, int steps)
{
    (void)slot, (void)at, (void)steps;
}
int player_get_character(Uint8 slot)
{
    (void)slot;
    return CHARACTER_SONIC;
}
Uint16 stage_get_stage_act(void)
{
    return stage_act;
}
void collision_init(struct task *owner, const struct collision_shape *shapes,
                    Uint8 kind, int unused, Uint8 count)
{
    (void)shapes, (void)kind, (void)unused, (void)count;
    memset(&collision, 0, sizeof(collision));
    owner->work->collision = &collision;
}
void collision_register(struct task_work *registered)
{
    (void)registered;
}
Bool placement_try_leave(struct task *leaving)
{
    (void)leaving;
    return FALSE;
}
Float shadow_draw(struct task_work *shaded, Float scale)
{
    (void)scale;
    return shaded->pos.y - 10.0F;
}
Bool carry_set_kind(struct task_work *carried, struct task_motion *record,
                    enum carry_kind kind)
{
    (void)carried, (void)record, (void)kind;
    return TRUE;
}
Angle angle_approach(Angle from, Angle to, Angle step)
{
    (void)from, (void)step;
    return to;
}
void animal_flash_create(NJS_POINT3 *pos, int color)
{
    (void)pos, (void)color;
}
void animal_sparks_create(NJS_POINT3 *pos, int color, int grounded)
{
    (void)pos, (void)color, (void)grounded;
}
void animal_icon_add(Sint8 kind)
{
    (void)kind;
}
void dust_create(NJS_POINT3 *pos, const NJS_VECTOR *speed, Float scale)
{
    (void)pos, (void)speed, (void)scale;
}
int sound_play(int se, int id, int priority, int volume)
{
    (void)se, (void)id, (void)priority, (void)volume;
    return 0;
}
int sound_play_at(int se, int id, int priority, int volume, Float x, Float y,
                  Float z)
{
    (void)se, (void)id, (void)priority, (void)volume, (void)x, (void)y, (void)z;
    return 0;
}
/* model.c's gate: a draw_in_view draw draws on a frame's first step alone.
 * the pass runs at frame_step 0 */
Bool draw_in_view(Float x, Float y, Float z, Float radius)
{
    (void)x, (void)y, (void)z, (void)radius;
    return frame_step == 0;
}
void draw_action(NJS_ACTION *action, Float frame)
{
    (void)action, (void)frame;
}
/* a draw of the barrier takes the transform the calls ahead of it gave, and
 * the next draw takes only what the calls after this one give */
void draw_tree(NJS_OBJECT *object)
{
    if (object == &al_barria_object) {
        draws[frame_redrawing]++;
        torn += given != (PART_PLACE | PART_SCALE | PART_TURNS);
        given = 0;
        placed[frame_redrawing] = given_place;
        drawn[frame_redrawing] = given_scale;
        turned[frame_redrawing] = given_orbit;
        headed[frame_redrawing] = given_heading;
    }
}
Float njSin(Angle n)
{
    return sinf((Float)n * (2.0F * 3.14159265F / 65536.0F));
}
Float njCos(Angle n)
{
    return cosf((Float)n * (2.0F * 3.14159265F / 65536.0F));
}
void njUnitMatrix(NJS_MATRIX *m)
{
    (void)m;
}
void njRotateY(NJS_MATRIX *m, Angle ang)
{
    (void)m, (void)ang;
}
/* the barrier turns by its orbit about x and its heading about z */
void njRotateXYZ(NJS_MATRIX *m, Angle angx, Angle angy, Angle angz)
{
    (void)m, (void)angy;
    if (barrier_set) {
        given_orbit = angx;
        given_heading = angz;
        given |= PART_TURNS;
    }
}
void njCalcVector(NJS_MATRIX *m, NJS_VECTOR *vs, NJS_VECTOR *vd)
{
    (void)m;
    *vd = *vs;
}
Float njUnitVector(NJS_VECTOR *v)
{
    Float length = sqrtf(v->x * v->x + v->y * v->y + v->z * v->z);

    if (length > 0.0F) {
        v->x /= length;
        v->y /= length;
        v->z /= length;
    }
    return length;
}
Bool njPushMatrix(NJS_MATRIX *m)
{
    (void)m;
    return TRUE;
}
Bool njPopMatrix(Uint32 n)
{
    (void)n;
    return TRUE;
}
void njTranslate(NJS_MATRIX *m, Float x, Float y, Float z)
{
    (void)m;
    if (barrier_set) {
        given_place.x = x;
        given_place.y = y;
        given_place.z = z;
        given |= PART_PLACE;
    }
}
/* the barrier's transform starts with its njSetTexture. the body's, which
 * the body's texture starts, gives none of it */
Sint32 njSetTexture(NJS_TEXLIST *texlist)
{
    barrier_set = texlist == &al_barria_texlist;
    given = 0;
    return 0;
}
void njScale(NJS_MATRIX *m, Float sx, Float sy, Float sz)
{
    (void)m;
    if (barrier_set) {
        given_scale.x = sx;
        given_scale.y = sy;
        given_scale.z = sz;
        given |= PART_SCALE;
    }
}
void world_list_near(Float x, Float y, Float z, Float radius)
{
    (void)x, (void)y, (void)z, (void)radius;
    world_count = found_objects;
}
Bool polygon_find_sides(struct sides_query *query, NJS_OBJECT *object,
                        Uint32 flags)
{
    (void)object, (void)flags;
    memset(query->sides, 0, sizeof(query->sides));
    if (found_kind == 1) {
        /* a level floor a unit under the animal, within STAND_HEIGHT */
        query->sides[SIDE_BELOW].found = TRUE;
        query->sides[SIDE_BELOW].level = query->pos.y - 1.0F;
        query->sides[SIDE_BELOW].normal.y = 1.0F;
    } else if (found_kind == 2) {
        /* an upright wall that faces +x, at the animal's place */
        query->sides[SIDE_MINUS_X].found = TRUE;
        query->sides[SIDE_MINUS_X].level = query->pos.x;
        query->sides[SIDE_MINUS_X].normal.x = 1.0F;
    }
    return found_kind != 0;
}

/* make an animal that keeps its barrier, in a stage or a garden, and run its
 * first step, which starts it. it starts at play_time 0 and step 0, with
 * the found store empty, so its frames see the same game whatever case ran
 * ahead of it. the last one made is freed */
static struct animal *make(Uint16 stage)
{
    static struct animal *last;
    struct task_work *made;

    free(last);
    stage_act = stage << 8;
    found_objects = found_kind = 0;
    walk.nbFrame = 20;
    goma_action.motion = &walk;
    memset(&player, 0, sizeof(player));
    player_work[0] = &player;
    play_time = found_animals_frame = found_animals_held = 0;
    frame_step = 0;
    made = animal_create_staying(0.0F, 10.0F, 0.0F, animal_start_goma);
    task.step(&task);
    last = VARS(made)->animal;
    return last;
}

/* a frame of steps steps: crowd claims by other animals, step 0, which
 * draws the first picture, and the later steps. where pass is TRUE the
 * second picture's pass follows, which calls the callback at frame_step 0,
 * as a split frame's does. play_time then counts the steps. it returns
 * FALSE where the pass changed a byte of the work, the record, the motion
 * or the collision, which a step reads. of these, the game's pass puts back
 * an animal's work alone. it copies them by memcpy, which copies their
 * padding, as memcmp reads it and an assignment needn't copy it */
static int frame_of(struct animal *animal, int steps, int pass)
{
    static struct task others[FOUND_ANIMALS];
    struct found_animal *earlier;
    const struct found_animal *found;
    struct task_work kept_work;
    struct task_motion kept_motion;
    struct collision_work kept_collision;
    struct animal kept;
    int same = TRUE;
    int i;

    memset(draws, 0, sizeof(draws));
    if (stale && (earlier = animal_claim(&task)) != NULL) {
        /* the earlier animal's turn, which the test's animal never has */
        earlier->ang = earlier->orbit = 0x4000;
    }
    for (i = 0; i < crowd; i++) {
        animal_claim(&others[i]);
    }
    for (frame_step = 0; frame_step < steps; frame_step++) {
        task.step(&task);
    }
    if (pass) {
        memcpy(&kept_work, &work, sizeof(work));
        memcpy(&kept_motion, &motion, sizeof(motion));
        memcpy(&kept_collision, &collision, sizeof(collision));
        memcpy(&kept, animal, sizeof(kept));
        frame_redrawing = TRUE;
        frame_step = 0;
        task.draw(&task);
        frame_redrawing = FALSE;
        same = memcmp(&kept_work, &work, sizeof(work)) == 0 &&
               memcmp(&kept_motion, &motion, sizeof(motion)) == 0 &&
               memcmp(&kept_collision, &collision, sizeof(collision)) == 0 &&
               memcmp(&kept, animal, sizeof(kept)) == 0;
    }
    found = animal_found(&task);
    slotted = found != NULL;
    found_squashed = slotted && found->squashed;
    play_time += steps;
    return same;
}

/* a split frame of two steps */
static int frame(struct animal *animal)
{
    return frame_of(animal, 2, TRUE);
}

static int same(const NJS_VECTOR *a, const NJS_VECTOR *b)
{
    return a->x == b->x && a->y == b->y && a->z == b->z;
}

#define CHECK(test)                                                            \
    do {                                                                       \
        if (!(test)) {                                                         \
            return __LINE__;                                                   \
        }                                                                      \
    } while (0)

/* 1. a barrier nothing presses: the second picture draws the scale the
 * frame's last wobble left, a new one in each picture */
static int case_free(void)
{
    struct animal *animal = make(1);
    int moved = 0;
    int i;

    for (i = 0; i < 20; i++) {
        CHECK(frame(animal));
        CHECK(draws[0] == 1 && draws[1] == 1);
        CHECK(slotted && !found_squashed);
        CHECK(same(&drawn[1], &animal->barrier_scale));
        moved += !same(&drawn[0], &drawn[1]);
    }
    /* the barrier starts out of round, so its wobble moves it */
    CHECK(moved > 10);
    return 0;
}

/* 2. a barrier that rests on a floor or against a wall, with one world
 * object or three in reach: animal_collide squashes it on step 0 alone, and
 * the second picture draws the scale the first drew */
static int pressed(int kind, int objects)
{
    struct animal *animal = make(1);
    NJS_VECTOR last = {0.0F, 0.0F, 0.0F};
    int i;

    for (i = 0; i < 5; i++) {
        CHECK(frame(animal));
    }
    found_kind = kind;
    found_objects = objects;
    for (i = 0; i < 40; i++) {
        CHECK(frame(animal));
        CHECK(draws[0] == 1 && draws[1] == 1);
        CHECK(slotted && found_squashed);
        CHECK(same(&drawn[0], &drawn[1]));
        /* the wobble went on under it: the record's scale is a step past
         * what both pictures drew */
        CHECK(!same(&drawn[1], &animal->barrier_scale));
        last = drawn[0];
    }
    /* the contact settles, as it does in the shipped game's one picture */
    CHECK(frame(animal));
    CHECK(draws[0] == 1 && draws[1] == 1);
    CHECK(fabsf(drawn[0].x - last.x) < 0.01F);
    /* a frame that takes SEGA's third step wobbles twice past its draw, and
     * the second picture still draws the scale the first drew */
    CHECK(frame_of(animal, 3, TRUE));
    CHECK(draws[0] == 1 && draws[1] == 1);
    CHECK(found_squashed && same(&drawn[0], &drawn[1]));
    /* the pass alone holds that scale: a draw outside it draws the
     * record's */
    memset(draws, 0, sizeof(draws));
    frame_step = 0;
    animal_draw(animal, &work);
    CHECK(draws[0] == 1 && draws[1] == 0);
    CHECK(same(&drawn[0], &animal->barrier_scale));
    /* once the contact ends, the pass draws the frame's last wobble again */
    found_kind = found_objects = 0;
    CHECK(frame(animal));
    CHECK(draws[0] == 1 && draws[1] == 1);
    CHECK(!found_squashed && same(&drawn[1], &animal->barrier_scale));
    CHECK(!same(&drawn[0], &drawn[1]));
    /* a pressed split frame, then a frame of one step and one picture with
     * the contact gone: that picture draws the record's scale, as the
     * shipped game's does */
    found_kind = kind;
    found_objects = objects;
    CHECK(frame(animal));
    CHECK(draws[0] == 1 && draws[1] == 1 && found_squashed);
    found_kind = found_objects = 0;
    CHECK(frame_of(animal, 1, FALSE));
    CHECK(draws[0] == 1 && draws[1] == 0);
    CHECK(slotted && !found_squashed &&
          same(&drawn[0], &animal->barrier_scale));
    return 0;
}
static int case_pressed(void)
{
    int line;

    if ((line = pressed(1, 1)) != 0 || (line = pressed(2, 1)) != 0 ||
        (line = pressed(1, 3)) != 0) {
        return line;
    }
    return 0;
}

/* 3. a garden's animal never squashes its barrier, claims no slot, and
 * draws it only while its count has ANIMAL_BARRIER's bit: both pictures
 * draw the record's scale with the bit set, and neither draws the barrier
 * with it clear. it moves on every step, here falling from where it
 * started, so the second picture draws it where the frame left it */
static int case_garden(void)
{
    struct animal *animal = make(STAGE_ALIFE_SS);
    int i;

    CHECK(task.step == animal_garden_step);
    for (i = 0; i < 4; i++) {
        COUNT(&work) |= ANIMAL_BARRIER;
        CHECK(frame(animal));
        CHECK(draws[0] == 1 && draws[1] == 1);
        CHECK(!slotted);
        CHECK(same(&drawn[0], &animal->barrier_scale) &&
              same(&drawn[1], &animal->barrier_scale));
        CHECK(placed[1].x == work.pos.x && placed[1].y == work.pos.y + 1.2F &&
              placed[1].z == work.pos.z);
    }
    COUNT(&work) &= ~ANIMAL_BARRIER;
    CHECK(frame(animal));
    CHECK(draws[0] == 0 && draws[1] == 0);
    return 0;
}

/* 4. the passes change nothing a step reads: a barrier pressed and let go
 * over frames that show two pictures ends with the whole record and the
 * work's place and flags as the same frames leave them with one picture
 * each. the record is SEGA's, 108 bytes on the console */
#define SAME_FRAMES 40
static int run_same(int pass, struct animal *end, struct task_work *end_work)
{
    struct animal *animal = make(1);
    int i;

    for (i = 0; i < SAME_FRAMES; i++) {
        found_kind = i >= 5 && i < 30 ? 1 + (i & 1) : 0;
        found_objects = found_kind != 0 ? 1 + i % 3 : 0;
        CHECK(frame_of(animal, i == 20 ? 3 : 2, pass));
        CHECK(draws[0] == 1 && draws[1] == pass);
    }
    memcpy(end, animal, sizeof(*end));
    memcpy(end_work, &work, sizeof(*end_work));
    return 0;
}
static int case_same(void)
{
    struct animal one, two;
    struct task_work one_work, two_work;
    int line;

    if ((line = run_same(FALSE, &one, &one_work)) != 0 ||
        (line = run_same(TRUE, &two, &two_work)) != 0) {
        return line;
    }
    CHECK(memcmp(&one, &two, sizeof(struct animal)) == 0);
    CHECK(memcmp(&one_work.ang, &two_work.ang, sizeof(one_work.ang)) == 0 &&
          memcmp(&one_work.pos, &two_work.pos, sizeof(one_work.pos)) == 0 &&
          memcmp(&one_work.scl, &two_work.scl, sizeof(one_work.scl)) == 0);
    CHECK(FLAGS(&one_work) == FLAGS(&two_work) &&
          VARS(&one_work)->age == VARS(&two_work)->age &&
          one_work.mode == two_work.mode);
    return 0;
}

/* 5. the animal moves and turns on step 0 alone, ahead of its draw: the
 * second picture draws it half that move and turn on from the first, and
 * puts back the place, the heading and the orbit. a jump past HALFWAY_MOST
 * draws where the frame left it */
static int case_halfway(void)
{
    struct animal *animal = make(1);
    NJS_POINT3 from;
    NJS_POINT3 pos;
    NJS_VECTOR move;
    Angle orbit;
    Angle was;
    Angle was_ang;
    int halved = 0;
    int i;

    player.pos.x = 30.0F;
    for (i = 0; i < 30; i++) {
        from = work.pos;
        was = animal->orbit;
        was_ang = work.ang.y;
        CHECK(frame(animal));
        CHECK(draws[0] == 1 && draws[1] == 1);
        pos = work.pos;
        orbit = animal->orbit;
        /* the frame's move, from the place ahead of it */
        VECTOR_DIFF(&move, &pos, &from);
        /* the first picture drew the frame's last place: step 1 moves
         * nothing */
        CHECK(placed[0].x == pos.x && placed[0].z == pos.z);
        CHECK(placed[1].x == pos.x + move.x * 0.5F &&
              fabsf(placed[1].y - (placed[0].y + move.y * 0.5F)) < 0.0001F &&
              placed[1].z == pos.z + move.z * 0.5F);
        CHECK(turned[0] == orbit &&
              turned[1] == orbit + (Sint16)(orbit - was) / 2);
        CHECK(headed[1] - headed[0] == (Sint16)(work.ang.y - was_ang) / 2);
        halved +=
            move.x != 0.0F && turned[1] != turned[0] && headed[1] != headed[0];
    }
    CHECK(halved > 20);
    /* a jump: the pass draws the place the frame left */
    memset(draws, 0, sizeof(draws));
    for (frame_step = 0; frame_step < 2; frame_step++) {
        task.step(&task);
    }
    work.pos.x += 100.0F;
    pos = work.pos;
    frame_redrawing = TRUE;
    frame_step = 0;
    task.draw(&task);
    frame_redrawing = FALSE;
    CHECK(draws[1] == 1 && placed[1].x == pos.x && placed[1].z == pos.z);
    CHECK(memcmp(&pos, &work.pos, sizeof(pos)) == 0);
    /* outside the pass, as in SEGA's pause, the callback draws nothing */
    memset(draws, 0, sizeof(draws));
    frame_step = 0;
    task.draw(&task);
    CHECK(draws[0] == 0 && draws[1] == 0);
    /* outside the pass, a draw draws the record's */
    frame_step = 0;
    animal_draw(animal, &work);
    CHECK(draws[0] == 1 && draws[1] == 0);
    CHECK(placed[0].x == work.pos.x && turned[0] == animal->orbit);
    player.pos.x = 0.0F;
    return 0;
}

/* 6. a found store with no room left. the animal's claim finds none, and
 * voids the slot its task took earlier in the frame where stale is TRUE.
 * the second picture draws its place half a move on, but its heading, its
 * orbit and its squashed barrier as the frame left them, and changes no
 * byte of the work or the record. a frame with room for it draws it
 * halfway again */
static int full(int with_stale)
{
    struct animal *animal = make(1);
    NJS_POINT3 from;
    NJS_VECTOR move;
    Angle was;
    int turning = 0;
    int i;

    player.pos.x = 30.0F;
    for (i = 0; i < 5; i++) {
        CHECK(frame(animal));
    }
    found_kind = found_objects = 1;
    stale = with_stale;
    crowd = FOUND_ANIMALS - stale;
    for (i = 0; i < 10; i++) {
        from = work.pos;
        was = animal->orbit;
        CHECK(frame(animal));
        CHECK(draws[0] == 1 && draws[1] == 1);
        CHECK(!slotted && found_animals_held == FOUND_ANIMALS);
        /* the frame's move across, from the place ahead of it. the floor
         * moves the animal's height alone */
        VECTOR_DIFF(&move, &work.pos, &from);
        CHECK(placed[1].x == work.pos.x + move.x * 0.5F &&
              placed[1].z == work.pos.z + move.z * 0.5F);
        CHECK(turned[1] == turned[0] && headed[1] == headed[0]);
        turning += animal->orbit != was;
        /* the first picture drew the squash, and the second the wobble the
         * frame's later step left */
        CHECK(same(&drawn[1], &animal->barrier_scale) &&
              !same(&drawn[0], &drawn[1]));
    }
    CHECK(turning > 5);
    /* room for one more: the animal's claim takes it */
    stale = FALSE;
    crowd = FOUND_ANIMALS - 1;
    was = animal->orbit;
    CHECK(frame(animal));
    CHECK(draws[0] == 1 && draws[1] == 1);
    CHECK(slotted && found_squashed && same(&drawn[0], &drawn[1]));
    CHECK(turned[1] == turned[0] + (Sint16)(animal->orbit - was) / 2);
    /* a stale slot ahead of the animal's own, with room for both: the pass
     * draws by the newest */
    stale = TRUE;
    crowd = 0;
    was = animal->orbit;
    CHECK(frame(animal));
    CHECK(draws[0] == 1 && draws[1] == 1);
    CHECK(slotted && found_animals_held == 2);
    CHECK(turned[1] == turned[0] + (Sint16)(animal->orbit - was) / 2);
    stale = FALSE;
    found_kind = found_objects = 0;
    player.pos.x = 0.0F;
    return 0;
}
static int case_full(void)
{
    int line;

    if ((line = full(FALSE)) != 0 || (line = full(TRUE)) != 0) {
        return line;
    }
    return 0;
}

int main(void)
{
    static const struct {
        const char *name;
        int (*run)(void);
    } cases[] = {
        {"free", case_free}, {"pressed", case_pressed}, {"garden", case_garden},
        {"same", case_same}, {"halfway", case_halfway}, {"full", case_full},
    };
    int line;
    Uint32 i;

    for (i = 0; i < sizeof(cases) / sizeof(cases[0]); i++) {
        line = cases[i].run();
        /* a draw of the barrier ahead of a part of its transform fails here */
        if (line == 0 && torn != 0) {
            line = __LINE__;
        }
        if (line != 0) {
            fprintf(stderr, "animal: %s: line %d\n", cases[i].name, line);
            return 1;
        }
    }
    return 0;
}
