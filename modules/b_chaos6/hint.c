/* Chaos 6's hints, which Tikal gives. Sonic's and Knuckles' say that Chaos
 * can be frozen and what freezes him. Big's say where to cast the lure and
 * when */
#include <sg_xpt.h>

#include "b_chaos6/hint.h"
#include "chaos/chaos.h"
#include "draw/motion.h"
#include "event/script.h"
#include "object/tikal.h"
#include "player/player.h"
#include "stage/stage.h"
#if REGION > REGION_JAPAN
#include "system/language.h"
#endif
#include "system/task.h"

#if REGION <= REGION_JAPAN
#define TEXT_1_LENGTH 57
#define TEXT_2_LENGTH 51
#define TEXT_3_LENGTH 69
#define TEXT_4_LENGTH 51
#define TEXT_5_LENGTH 32
#define TEXT_6_LENGTH 49
#else
#define TEXT_1_LENGTH 58
#define TEXT_2_LENGTH 58
#define TEXT_3_LENGTH 47
#define TEXT_4_LENGTH 58
#define TEXT_5_LENGTH 46
#define TEXT_6_LENGTH 52
#define TEXT_7_LENGTH 70
#define TEXT_8_LENGTH 46
#define TEXT_9_LENGTH 54
#define TEXT_10_LENGTH 59
#define TEXT_11_LENGTH 43
#define TEXT_12_LENGTH 52
#define TEXT_13_LENGTH 37
#define TEXT_14_LENGTH 43
#define TEXT_15_LENGTH 37
#define TEXT_16_LENGTH 45
#define TEXT_17_LENGTH 33
#define TEXT_18_LENGTH 50
#define TEXT_19_LENGTH 31
#define TEXT_20_LENGTH 38
#define TEXT_21_LENGTH 24
#define TEXT_22_LENGTH 20
#define TEXT_23_LENGTH 28
#define TEXT_24_LENGTH 44
#define TEXT_25_LENGTH 24
#define TEXT_26_LENGTH 21
#endif
#include "b_chaos6/hint/text.inc"

/* the hints, in the order each step tests them. a step takes the last one
 * due, and shows it unless it has shown already */
enum chaos6_hint { HINT_FREEZE, HINT_SATELLITES, HINT_LURE, HINT_NEAR };

/* the steps after a hint before the next can show */
#define HINT_WAIT 600
/* the freeze, satellites and near hints are each due once the hints' task
 * has run more than its _TIME steps. the lure hint is due from the first
 * step. the freeze and satellites hints also need the boss's health at
 * least at their _HEALTH. after a retry, the freeze hint, at any health, and
 * the near hint are due from the first step */
#define FREEZE_TIME 5400
#define FREEZE_HEALTH 6.0F
#define SATELLITES_TIME 7200
#define SATELLITES_HEALTH 3.0F
#define NEAR_TIME 7200

#if REGION <= REGION_JAPAN
#define FREEZE_VOICE 186
#define SATELLITES_VOICE 845
#define LURE_VOICE 848
#define NEAR_VOICE 850
#else
#define FREEZE_VOICE 184
#define SATELLITES_VOICE 1959
#define LURE_VOICE 1962
#define NEAR_VOICE 1964
#endif

struct hint_vars {
    Uint32 wait; /* the steps left before the next hint can show */
    Sint32 steps; /* the steps the task has run */
};

#define HINT_VARS(work) ((struct hint_vars *)&(work)->vars)

#if REGION > REGION_JAPAN
/* each hint's pages in each language of text_language */
#endif
static const struct script_page chaos6_freeze_pages[2] = {
    {TEXT_1, 180},
    {NULL, 0},
};

#if REGION <= REGION_JAPAN
static const struct script_page chaos6_satellites_pages[3] = {
    {TEXT_2, 180},
    {TEXT_3, 180},
    {NULL, 0},
};
#else
static const struct script_page chaos6_freeze_pages_english[2] = {
    {TEXT_2, 180},
    {NULL, 0},
};

static const struct script_page chaos6_freeze_pages_french[2] = {
    {TEXT_3, 180},
    {NULL, 0},
};
#endif

#if REGION <= REGION_JAPAN
static const struct script_page chaos6_lure_pages[2] = {
    {TEXT_4, 180},
    {NULL, 0},
};
#else
static const struct script_page chaos6_freeze_pages_spanish[2] = {
    {TEXT_4, 180},
    {NULL, 0},
};
#endif

#if REGION <= REGION_JAPAN
static const struct script_page chaos6_near_pages[3] = {
    {TEXT_5, 120},
    {TEXT_6, 180},
    {NULL, 0},
};
#else
static const struct script_page chaos6_freeze_pages_german[2] = {
    {TEXT_5, 180},
    {NULL, 0},
};

static const struct script_page chaos6_satellites_pages[3] = {
    {TEXT_6, 180},
    {TEXT_7, 180},
    {NULL, 0},
};
#endif

#if REGION <= REGION_JAPAN
/* chaos6_hint_shown[hint] is TRUE once hint has shown */
static Sint8 chaos6_hint_shown[4] = {FALSE};
#else
static const struct script_page chaos6_satellites_pages_english[2] = {
    {TEXT_8, 180},
    {NULL, 0},
};

static const struct script_page chaos6_satellites_pages_french[2] = {
    {TEXT_9, 180},
    {NULL, 0},
};

static const struct script_page chaos6_satellites_pages_spanish[2] = {
    {TEXT_10, 180},
    {NULL, 0},
};

static const struct script_page chaos6_satellites_pages_german[2] = {
    {TEXT_11, 180},
    {NULL, 0},
};

static const struct script_page chaos6_lure_pages[2] = {
    {TEXT_12, 180},
    {NULL, 0},
};

static const struct script_page chaos6_lure_pages_english[2] = {
    {TEXT_13, 180},
    {NULL, 0},
};

static const struct script_page chaos6_lure_pages_french[2] = {
    {TEXT_14, 180},
    {NULL, 0},
};

static const struct script_page chaos6_lure_pages_spanish[2] = {
    {TEXT_15, 180},
    {NULL, 0},
};

static const struct script_page chaos6_lure_pages_german[2] = {
    {TEXT_16, 180},
    {NULL, 0},
};

static const struct script_page chaos6_near_pages[3] = {
    {TEXT_17, 120},
    {TEXT_18, 180},
    {NULL, 0},
};

static const struct script_page chaos6_near_pages_english[3] = {
    {TEXT_19, 120},
    {TEXT_20, 180},
    {NULL, 0},
};

static const struct script_page chaos6_near_pages_french[3] = {
    {TEXT_21, 120},
    {TEXT_22, 180},
    {NULL, 0},
};

static const struct script_page chaos6_near_pages_spanish[3] = {
    {TEXT_23, 120},
    {TEXT_24, 180},
    {NULL, 0},
};

static const struct script_page chaos6_near_pages_german[3] = {
    {TEXT_25, 120},
    {TEXT_26, 180},
    {NULL, 0},
};

/* each hint's pages by text_language */
static struct script_page *chaos6_freeze_language_pages[TEXT_LANGUAGES] = {
    (struct script_page *)chaos6_freeze_pages,
    (struct script_page *)chaos6_freeze_pages_english,
    (struct script_page *)chaos6_freeze_pages_french,
    (struct script_page *)chaos6_freeze_pages_spanish,
    (struct script_page *)chaos6_freeze_pages_german,
};
static struct script_page *chaos6_satellites_language_pages[TEXT_LANGUAGES] = {
    (struct script_page *)chaos6_satellites_pages,
    (struct script_page *)chaos6_satellites_pages_english,
    (struct script_page *)chaos6_satellites_pages_french,
    (struct script_page *)chaos6_satellites_pages_spanish,
    (struct script_page *)chaos6_satellites_pages_german,
};
static struct script_page *chaos6_lure_language_pages[TEXT_LANGUAGES] = {
    (struct script_page *)chaos6_lure_pages,
    (struct script_page *)chaos6_lure_pages_english,
    (struct script_page *)chaos6_lure_pages_french,
    (struct script_page *)chaos6_lure_pages_spanish,
    (struct script_page *)chaos6_lure_pages_german,
};
static struct script_page *chaos6_near_language_pages[TEXT_LANGUAGES] = {
    (struct script_page *)chaos6_near_pages,
    (struct script_page *)chaos6_near_pages_english,
    (struct script_page *)chaos6_near_pages_french,
    (struct script_page *)chaos6_near_pages_spanish,
    (struct script_page *)chaos6_near_pages_german,
};

/* chaos6_hint_shown[hint] is TRUE once hint has shown. US 1.005's data has
 * 4 more zero bytes after the four flags (0x0ca4ab80), which no code names
 * and the linker's fill cannot give (the next object, kinds.c's, starts on
 * 4): the flags as 8 bytes hold them */
static Sint8 chaos6_hint_shown[8] = {FALSE};
#endif

Sint8 chaos6_hint_waiting;

void chaos6_hint_step(struct task *task)
{
    struct task_work *work = task->work;
    int hint = -1;

    HINT_VARS(work)->steps++;
    if (HINT_VARS(work)->wait > 0) {
        HINT_VARS(work)->wait--;
        chaos6_hint_waiting = TRUE;
        return;
    }
    chaos6_hint_waiting = FALSE;
    switch (get_character()) {
    case CHARACTER_SONIC:
    case CHARACTER_KNUCKLES:
        if (stage_get_retries() >= 1 ||
            (HINT_VARS(work)->steps > FREEZE_TIME &&
             chaos_record->health >= FREEZE_HEALTH)) {
            hint = HINT_FREEZE;
        }
        if (HINT_VARS(work)->steps > SATELLITES_TIME &&
            chaos_record->health >= SATELLITES_HEALTH) {
            hint = HINT_SATELLITES;
        }
        break;
    case CHARACTER_BIG:
        hint = HINT_LURE;
        if (stage_get_retries() >= 1 || HINT_VARS(work)->steps > NEAR_TIME) {
            hint = HINT_NEAR;
        }
        break;
    }
    if (hint < 0) {
        return;
    }
    if (chaos6_hint_shown[hint]) {
        return;
    }
    chaos6_hint_shown[hint] = TRUE;
    HINT_VARS(work)->wait = HINT_WAIT;
    switch (hint) {
    case HINT_FREEZE:
#if REGION <= REGION_JAPAN
        tikal_hint_create((struct script_page *)chaos6_freeze_pages,
                          FREEZE_VOICE);
        break;
    case HINT_SATELLITES:
        tikal_hint_create((struct script_page *)chaos6_satellites_pages,
                          SATELLITES_VOICE);
        break;
    case HINT_LURE:
        tikal_hint_create((struct script_page *)chaos6_lure_pages, LURE_VOICE);
        break;
    case HINT_NEAR:
        tikal_hint_create((struct script_page *)chaos6_near_pages, NEAR_VOICE);
#else
        tikal_hint_create(chaos6_freeze_language_pages[text_language],
                          FREEZE_VOICE);
        break;
    case HINT_SATELLITES:
        /* not in Knuckles' fight */
        if (get_character() != CHARACTER_KNUCKLES) {
            tikal_hint_create(chaos6_satellites_language_pages[text_language],
                              SATELLITES_VOICE);
        }
        break;
    case HINT_LURE:
        tikal_hint_create(chaos6_lure_language_pages[text_language],
                          LURE_VOICE);
        break;
    case HINT_NEAR:
        tikal_hint_create(chaos6_near_language_pages[text_language],
                          NEAR_VOICE);
#endif
        break;
    }
}
