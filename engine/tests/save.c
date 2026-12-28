/* the game's saves, src/save/save.c, and the toggles' chord,
 * src/system/port.c, on a host with a game of the test's own. a save keeps
 * 16:9 and 60 fps as they stood when it was stored or reset. its load gives
 * each toggle that state, but for a toggle the player has set by the chord
 * since boot. engine-test runs this. it returns 0, or prints the line of the
 * first check that fails and returns 1 */
#include <stdio.h>

#include <ninja.h>
#include <shinobi.h>

#include "hud/hud.h"
#include "progress/progress.h"
#include "save/card.h"
#include "save/minigame.h"
#include "save/save.h"
#include "stage/stage.h"
#include "system/chord.h"
#include "system/timer.h"

/* what a save keeps and loads of the game's progress, which no check reads */
int play_time;
Sint8 lives;
int save_slot;
Uint8 event_flags[FLAG_COUNT];
Sint8 events_played[EVENT_COUNT];
Uint8 dat_8c7a2718[CHARACTER_COUNT];
Sint8 stage_clears[CHARACTER_COUNT][STAGE_COUNT];
struct story_record story_records[CHARACTER_COUNT];
int get_character(void)
{
    return CHARACTER_SONIC;
}
void set_character_number(Sint16 character)
{
    (void)character;
}

/* what save_reset and save_reset_all call */
void board_reset_icecap_scores(struct save *save)
{
    (void)save;
}
void board_reset_sunaboard_scores(struct save *save)
{
    (void)save;
}
void cart_reset_times(struct save *save)
{
    (void)save;
}
void ring_reset(void)
{
}

/* what port.c reads of the game, and calls of a machine's overlay */
NJS_SCREEN _nj_screen_;
Bool draw_off;
Float port_view_aspect = 1.0F;
int overlay_page(void)
{
    return FALSE;
}
void overlay_note(int toggle)
{
    (void)toggle;
}

#define CHECK(test)                                                            \
    do {                                                                       \
        if (!(test)) {                                                         \
            return __LINE__;                                                   \
        }                                                                      \
    } while (0)

/* the saves: one with 16:9 on, one with 60 fps on and one with neither. the
 * second holds SAVE_NO_MESSAGES too, a bit no load gives a toggle */
enum { WIDE_SAVE, FAST_SAVE, NEITHER_SAVE };

static void load(int slot)
{
    save_slot = slot;
    save_load();
}

/* the flags that writer, save_store, save_update or save_reset, leaves in
 * slot, or -1 where a save then fails its checksum */
static int store(int slot, void (*writer)(void))
{
    save_slot = slot;
    writer();
    return save_check_all(saves) ? (Uint8)saves[slot].flags : -1;
}

/* hold the chord with a press of direction, then let go of it all */
static void chord(Uint32 direction)
{
    PDS_PERIPHERAL pad = {0};

    pad.on = PDD_DGT_TL | PDD_DGT_TR | direction;
    port_chord(&pad);
    pad.on = 0;
    port_chord(&pad);
}

/* a boot: each toggle off, and none set by the player */
static void boot(void)
{
    int i;

    for (i = 0; i < TOGGLES; i++) {
        port_toggles[i] = FALSE;
        port_chosen[i] = FALSE;
    }
}

static int check(void)
{
    int slot;

    /* the chord turns 16:9 on, and a reset writes every save. each keeps
     * 16:9 on and 60 fps off, and its checksum. at the next boot, a load of
     * one turns 16:9 on again */
    chord(PDD_DGT_KR);
    save_reset_all();
    for (slot = 0; slot < SAVE_COUNT; slot++) {
        CHECK(saves[slot].flags == SAVE_WIDE);
    }
    CHECK(save_check_all(saves));
    boot();
    load(NEITHER_SAVE);
    CHECK(port_toggles[TOGGLE_WIDE] && !port_toggles[TOGGLE_FAST]);
    /* a write stores both toggles as they stand, and seals the save by its
     * checksum. it keeps the save's other flags, but where it resets the
     * save. the chord turns 16:9 off and 60 fps on for the second save, then
     * 60 fps off for the third */
    CHECK(store(WIDE_SAVE, save_reset) == SAVE_WIDE);
    chord(PDD_DGT_KR);
    chord(PDD_DGT_KD);
    saves[FAST_SAVE].flags |= SAVE_NO_MESSAGES;
    CHECK(store(FAST_SAVE, save_store) == (SAVE_NO_MESSAGES | SAVE_FAST));
    chord(PDD_DGT_KD);
    CHECK(store(NEITHER_SAVE, save_update) == 0);
    /* at a boot the player has set neither toggle. each load gives both its
     * save's states, so a save turns off what the one before turned on */
    boot();
    load(WIDE_SAVE);
    CHECK(port_toggles[TOGGLE_WIDE] && !port_toggles[TOGGLE_FAST]);
    load(FAST_SAVE);
    CHECK(!port_toggles[TOGGLE_WIDE] && port_toggles[TOGGLE_FAST]);
    /* the chord turns 16:9 on, the one toggle the player has set. a load of
     * the save with neither leaves 16:9 on, and turns 60 fps off */
    chord(PDD_DGT_KR);
    load(NEITHER_SAVE);
    CHECK(port_toggles[TOGGLE_WIDE] && !port_toggles[TOGGLE_FAST]);
    /* at the next boot the chord turns 60 fps on alone. a load of the save
     * with 16:9 turns it on, and leaves 60 fps on */
    boot();
    chord(PDD_DGT_KD);
    load(WIDE_SAVE);
    CHECK(port_toggles[TOGGLE_WIDE] && port_toggles[TOGGLE_FAST]);
    /* the chord turns 16:9 off, and the player has set both. a load of the
     * save that holds the opposite of each leaves both, and a store keeps
     * them */
    chord(PDD_DGT_KR);
    load(WIDE_SAVE);
    CHECK(!port_toggles[TOGGLE_WIDE] && port_toggles[TOGGLE_FAST]);
    CHECK(store(NEITHER_SAVE, save_store) == SAVE_FAST);
    return 0;
}

int main(void)
{
    int line = check();

    if (line != 0) {
        fprintf(stderr, "save: line %d\n", line);
    }
    return line != 0;
}
