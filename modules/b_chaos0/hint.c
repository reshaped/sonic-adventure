/* Chaos 0's hints: to use the homing attack, once the player has lost a
 * life, and where to hit him, once the fight runs long */
#include <sg_xpt.h>

#include "b_chaos0/hint.h"
#include "chaos/chaos.h"
#include "draw/motion.h"
#include "event/script.h"
#include "object/tikal.h"
#include "stage/stage.h"
#if REGION > REGION_JAPAN
#include "system/language.h"
#endif
#include "system/task.h"

#if REGION <= REGION_JAPAN
#define TEXT_1_LENGTH 69
#define TEXT_2_LENGTH 26
#else
#define TEXT_1_LENGTH 70
#define TEXT_2_LENGTH 67
#define TEXT_3_LENGTH 63
#define TEXT_4_LENGTH 79
#define TEXT_5_LENGTH 61
#define TEXT_6_LENGTH 27
#define TEXT_7_LENGTH 35
#define TEXT_8_LENGTH 35
#define TEXT_9_LENGTH 36
#define TEXT_10_LENGTH 19
#endif
#include "b_chaos0/hint/text.inc"

/* the hints, in the order they're tested in. once the wait is over, each
 * step tries only the last hint that's due, which shows unless it has
 * already */
enum chaos0_hint { HINT_HOMING, HINT_CORE };

/* no hint shows within HINT_WAIT steps of the last. HINT_CORE is due once
 * the hints' task has run more than CORE_TIME steps, while his health is
 * still CORE_HEALTH or more */
#define HINT_WAIT 600
#define CORE_TIME 3600
#define CORE_HEALTH 3.0F

#if REGION <= REGION_JAPAN
#define HOMING_VOICE 181
#define CORE_VOICE 182
#else
#define HOMING_VOICE 179
#define CORE_VOICE 180
#endif

struct hint_vars {
    Uint32 wait; /* the steps before another hint can show */
    Sint32 steps; /* the steps the task has run */
};

#define HINT_VARS(work) ((struct hint_vars *)&(work)->vars)

#if REGION <= REGION_JAPAN
/* TRUE once each hint has shown, by enum chaos0_hint. the hints use two of
 * its four */
static Bool chaos0_hint_shown[4] = {FALSE};
#else
/* TRUE once each hint has shown, by enum chaos0_hint. the hints use two of
 * its three */
static Bool chaos0_hint_shown[3] = {FALSE};
#endif

static const struct script_page chaos0_homing_pages[2] = {
    {TEXT_1, 180},
    {NULL, 0},
};

#if REGION <= REGION_JAPAN
static const struct script_page chaos0_core_pages[2] = {
    {TEXT_2, 120},
    {NULL, 0},
};
#else
static const struct script_page chaos0_homing_pages_english[2] = {
    {TEXT_2, 180},
    {NULL, 0},
};

static const struct script_page chaos0_homing_pages_french[2] = {
    {TEXT_3, 180},
    {NULL, 0},
};

static const struct script_page chaos0_homing_pages_spanish[2] = {
    {TEXT_4, 180},
    {NULL, 0},
};

static const struct script_page chaos0_homing_pages_german[2] = {
    {TEXT_5, 180},
    {NULL, 0},
};

static const struct script_page chaos0_core_pages[2] = {
    {TEXT_6, 120},
    {NULL, 0},
};

static const struct script_page chaos0_core_pages_english[2] = {
    {TEXT_7, 120},
    {NULL, 0},
};

static const struct script_page chaos0_core_pages_french[2] = {
    {TEXT_8, 120},
    {NULL, 0},
};

static const struct script_page chaos0_core_pages_spanish[2] = {
    {TEXT_9, 120},
    {NULL, 0},
};

static const struct script_page chaos0_core_pages_german[2] = {
    {TEXT_10, 120},
    {NULL, 0},
};
#endif

#if REGION <= REGION_JAPAN
void chaos0_hint_step(struct task *task)
{
    struct task_work *work = task->work;
    int hint = -1;

    HINT_VARS(work)->steps++;
    if (HINT_VARS(work)->wait > 0) {
        HINT_VARS(work)->wait--;
        return;
    }
    if (stage_get_retries() >= 1) {
        hint = HINT_HOMING;
    }
    if (HINT_VARS(work)->steps > CORE_TIME &&
        chaos_record->health >= CORE_HEALTH) {
        hint = HINT_CORE;
    }
    if (hint < 0) {
        return;
    }
    if (chaos0_hint_shown[hint]) {
        return;
    }
    chaos0_hint_shown[hint] = TRUE;
    HINT_VARS(work)->wait = HINT_WAIT;
    switch (hint) {
    case HINT_HOMING:
        tikal_hint_create((struct script_page *)chaos0_homing_pages,
                          HOMING_VOICE);
        break;
    case HINT_CORE:
        tikal_hint_create((struct script_page *)chaos0_core_pages, CORE_VOICE);
        break;
    }
}
#else
void chaos0_hint_step(struct task *task)
{
    struct task_work *work = task->work;
    int hint = -1;

    HINT_VARS(work)->steps++;
    if (HINT_VARS(work)->wait > 0) {
        HINT_VARS(work)->wait--;
        return;
    }
    if (stage_get_retries() >= 1) {
        hint = HINT_HOMING;
    }
    if (HINT_VARS(work)->steps > CORE_TIME &&
        chaos_record->health >= CORE_HEALTH) {
        hint = HINT_CORE;
    }
    if (hint < 0) {
        return;
    }
    if (chaos0_hint_shown[hint]) {
        return;
    }
    chaos0_hint_shown[hint] = TRUE;
    HINT_VARS(work)->wait = HINT_WAIT;
    switch (hint) {
    case HINT_HOMING:
        switch (text_language) {
        case TEXT_JAPANESE:
            tikal_hint_create((struct script_page *)chaos0_homing_pages,
                              HOMING_VOICE);
            break;
        case TEXT_ENGLISH:
            tikal_hint_create((struct script_page *)chaos0_homing_pages_english,
                              HOMING_VOICE);
            break;
        case TEXT_FRENCH:
            tikal_hint_create((struct script_page *)chaos0_homing_pages_french,
                              HOMING_VOICE);
            break;
        case TEXT_SPANISH:
            tikal_hint_create((struct script_page *)chaos0_homing_pages_spanish,
                              HOMING_VOICE);
            break;
        case TEXT_GERMAN:
            tikal_hint_create((struct script_page *)chaos0_homing_pages_german,
                              HOMING_VOICE);
            break;
        }
        break;
    case HINT_CORE:
        switch (text_language) {
        case TEXT_JAPANESE:
            tikal_hint_create((struct script_page *)chaos0_core_pages,
                              CORE_VOICE);
            break;
        case TEXT_ENGLISH:
            tikal_hint_create((struct script_page *)chaos0_core_pages_english,
                              CORE_VOICE);
            break;
        case TEXT_FRENCH:
            tikal_hint_create((struct script_page *)chaos0_core_pages_french,
                              CORE_VOICE);
            break;
        case TEXT_SPANISH:
            tikal_hint_create((struct script_page *)chaos0_core_pages_spanish,
                              CORE_VOICE);
            break;
        case TEXT_GERMAN:
            tikal_hint_create((struct script_page *)chaos0_core_pages_german,
                              CORE_VOICE);
            break;
        }
        break;
    }
}
#endif
