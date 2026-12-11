/* Chaos 2's hints: hit his head when he is open, hit his core by gliding or
 * spinning rather than punching, and punch his drops back */
#include <sg_xpt.h>

#include "b_chaos2/hint.h"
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
#define TEXT_1_LENGTH 43
#define TEXT_2_LENGTH 61
#define TEXT_3_LENGTH 61
#else
#define TEXT_1_LENGTH 44
#define TEXT_2_LENGTH 41
#define TEXT_3_LENGTH 51
#define TEXT_4_LENGTH 55
#define TEXT_5_LENGTH 44
#define TEXT_6_LENGTH 62
#define TEXT_7_LENGTH 72
#define TEXT_8_LENGTH 77
#define TEXT_9_LENGTH 68
#define TEXT_10_LENGTH 70
#define TEXT_11_LENGTH 62
#define TEXT_12_LENGTH 42
#define TEXT_13_LENGTH 42
#define TEXT_14_LENGTH 47
#define TEXT_15_LENGTH 49
#endif
#include "b_chaos2/hint/text.inc"

/* the hints, in the order the step tests them. once the wait is over, the
 * step shows the last of them that is due and hasn't shown yet */
enum chaos2_hint { HINT_HEAD, HINT_CORE, HINT_DROPS, HINTS };

/* no hint shows within HINT_WAIT steps of the last. HINT_HEAD is due once
 * the player has lost a life. it is due too once the hints' task has run
 * more than HINT_TIME steps while his health is still STRONG_HEALTH or
 * more. HINT_CORE is due once both hold. HINT_DROPS is due once the player
 * has lost a life and his health is down to WEAK_HEALTH */
#define HINT_WAIT 600
#define HINT_TIME 3600
#define STRONG_HEALTH 4.0F
#define WEAK_HEALTH 2.0F

/* the steps each hint's page shows for */
#define PAGE_STEPS 180

#if REGION <= REGION_JAPAN
#define HEAD_VOICE 183
#define CORE_VOICE 843
#define DROPS_VOICE 184
#else
#define HEAD_VOICE 181
#define CORE_VOICE 1957
#define DROPS_VOICE 182
#endif

struct hint_vars {
    Uint32 wait; /* the steps before another hint can show */
    Sint32 steps; /* the steps the task has run */
};

#define HINT_VARS(work) ((struct hint_vars *)&(work)->vars)

#if REGION <= REGION_JAPAN
/* TRUE once each hint has shown, by enum chaos2_hint */
static Bool chaos2_hint_shown[HINTS] = {FALSE};
#else
/* each hint's page in each language of text_language */
static const struct script_page chaos2_head_pages[TEXT_LANGUAGES][2] = {
    {{TEXT_1, PAGE_STEPS}, {NULL, 0}}, {{TEXT_2, PAGE_STEPS}, {NULL, 0}},
    {{TEXT_3, PAGE_STEPS}, {NULL, 0}}, {{TEXT_4, PAGE_STEPS}, {NULL, 0}},
    {{TEXT_5, PAGE_STEPS}, {NULL, 0}},
};
#endif

#if REGION <= REGION_JAPAN
static const struct script_page chaos2_head_pages[2] = {
    {TEXT_1, PAGE_STEPS},
    {NULL, 0},
};
#else
static const struct script_page chaos2_core_pages[TEXT_LANGUAGES][2] = {
    {{TEXT_6, PAGE_STEPS}, {NULL, 0}},  {{TEXT_7, PAGE_STEPS}, {NULL, 0}},
    {{TEXT_8, PAGE_STEPS}, {NULL, 0}},  {{TEXT_9, PAGE_STEPS}, {NULL, 0}},
    {{TEXT_10, PAGE_STEPS}, {NULL, 0}},
};
#endif

#if REGION <= REGION_JAPAN
static const struct script_page chaos2_core_pages[2] = {
    {TEXT_2, PAGE_STEPS},
    {NULL, 0},
};
#else
static const struct script_page chaos2_drops_pages[TEXT_LANGUAGES][2] = {
    {{TEXT_11, PAGE_STEPS}, {NULL, 0}}, {{TEXT_12, PAGE_STEPS}, {NULL, 0}},
    {{TEXT_13, PAGE_STEPS}, {NULL, 0}}, {{TEXT_14, PAGE_STEPS}, {NULL, 0}},
    {{TEXT_15, PAGE_STEPS}, {NULL, 0}},
};
#endif

#if REGION <= REGION_JAPAN
static const struct script_page chaos2_drops_pages[2] = {
    {TEXT_3, PAGE_STEPS},
    {NULL, 0},
};
#else
/* each hint's pages by text_language */
static struct script_page *chaos2_head_language_pages[TEXT_LANGUAGES] = {
    (struct script_page *)chaos2_head_pages[TEXT_JAPANESE],
    (struct script_page *)chaos2_head_pages[TEXT_ENGLISH],
    (struct script_page *)chaos2_head_pages[TEXT_FRENCH],
    (struct script_page *)chaos2_head_pages[TEXT_SPANISH],
    (struct script_page *)chaos2_head_pages[TEXT_GERMAN],
};
static struct script_page *chaos2_core_language_pages[TEXT_LANGUAGES] = {
    (struct script_page *)chaos2_core_pages[TEXT_JAPANESE],
    (struct script_page *)chaos2_core_pages[TEXT_ENGLISH],
    (struct script_page *)chaos2_core_pages[TEXT_FRENCH],
    (struct script_page *)chaos2_core_pages[TEXT_SPANISH],
    (struct script_page *)chaos2_core_pages[TEXT_GERMAN],
};
static struct script_page *chaos2_drops_language_pages[TEXT_LANGUAGES] = {
    (struct script_page *)chaos2_drops_pages[TEXT_JAPANESE],
    (struct script_page *)chaos2_drops_pages[TEXT_ENGLISH],
    (struct script_page *)chaos2_drops_pages[TEXT_FRENCH],
    (struct script_page *)chaos2_drops_pages[TEXT_SPANISH],
    (struct script_page *)chaos2_drops_pages[TEXT_GERMAN],
};
#endif

#if REGION > REGION_JAPAN
/* TRUE once each hint has shown, by enum chaos2_hint. in US it follows the
 * page tables in D */
static Bool chaos2_hint_shown[HINTS] = {FALSE};

#endif
void chaos2_hint_step(struct task *task)
{
    struct task_work *work = task->work;
    int hint = -1;

    HINT_VARS(work)->steps++;
    if (HINT_VARS(work)->wait > 0) {
        HINT_VARS(work)->wait--;
        return;
    }
    if (!chaos2_hint_shown[HINT_HEAD]) {
        if (stage_get_retries() >= 1 ||
            (HINT_VARS(work)->steps > HINT_TIME &&
             chaos_record->health >= STRONG_HEALTH)) {
            hint = HINT_HEAD;
        }
    }
    if (!chaos2_hint_shown[HINT_CORE]) {
        if (stage_get_retries() >= 1 && HINT_VARS(work)->steps > HINT_TIME &&
            chaos_record->health >= STRONG_HEALTH) {
            hint = HINT_CORE;
        }
    }
    if (!chaos2_hint_shown[HINT_DROPS]) {
        if (stage_get_retries() >= 1 && chaos_record->health <= WEAK_HEALTH) {
            hint = HINT_DROPS;
        }
    }
    if (hint >= 0) {
        chaos2_hint_shown[hint] = TRUE;
        HINT_VARS(work)->wait = HINT_WAIT;
        switch (hint) {
        case HINT_HEAD:
#if REGION <= REGION_JAPAN
            tikal_hint_create((struct script_page *)chaos2_head_pages,
                              HEAD_VOICE);
            break;
        case HINT_CORE:
            tikal_hint_create((struct script_page *)chaos2_core_pages,
                              CORE_VOICE);
            break;
        case HINT_DROPS:
            tikal_hint_create((struct script_page *)chaos2_drops_pages,
                              DROPS_VOICE);
#else
            tikal_hint_create(chaos2_head_language_pages[text_language],
                              HEAD_VOICE);
            break;
        case HINT_CORE:
            tikal_hint_create(chaos2_core_language_pages[text_language],
                              CORE_VOICE);
            break;
        case HINT_DROPS:
            tikal_hint_create(chaos2_drops_language_pages[text_language],
                              DROPS_VOICE);
#endif
            break;
        }
    }
}
