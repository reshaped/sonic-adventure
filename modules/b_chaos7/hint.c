/* Tikal's hint in the Perfect Chaos fight */
#include <sg_xpt.h>

#include "b_chaos7/hint.h"
#include "event/script.h"
#include "object/tikal.h"
#include "stage/stage.h"
#if REGION > REGION_JAPAN
#include "system/language.h"
#endif
#include "system/task.h"

#if REGION <= REGION_JAPAN
#define TEXT_1_LENGTH 55
#define TEXT_2_LENGTH 30
#else
#define TEXT_1_LENGTH 56
#define TEXT_2_LENGTH 31
#define TEXT_3_LENGTH 68
#define TEXT_4_LENGTH 36
#define TEXT_5_LENGTH 49
#define TEXT_6_LENGTH 37
#define TEXT_7_LENGTH 73
#define TEXT_8_LENGTH 39
#define TEXT_9_LENGTH 46
#define TEXT_10_LENGTH 34
#endif
#include "b_chaos7/hint/text.inc"

/* a hint can show once the task has run more than HINT_DELAY steps. after a
 * hint shows, the task waits HINT_WAIT steps before it looks again */
#define HINT_DELAY 60
#define HINT_WAIT 720

#if REGION <= REGION_JAPAN
#define VOICE_HINT 855
#else
#define VOICE_HINT 1968
#endif

struct hint_vars {
    Uint32 wait;
    Sint32 steps;
};

#define VARS(work) ((struct hint_vars *)&(work)->vars)

#if REGION <= REGION_JAPAN
static const struct script_page chaos7_hint_pages[] = {
    {TEXT_1, 240},
    {TEXT_2, 120},
    {NULL, 0},
};
#else
/* the hint's pages in each language of text_language */
static const struct script_page chaos7_hint_pages[TEXT_LANGUAGES][3] = {
    {{TEXT_1, 240}, {TEXT_2, 120}, {NULL, 0}},
    {{TEXT_3, 240}, {TEXT_4, 120}, {NULL, 0}},
    {{TEXT_5, 240}, {TEXT_6, 120}, {NULL, 0}},
    {{TEXT_7, 240}, {TEXT_8, 120}, {NULL, 0}},
    {{TEXT_9, 240}, {TEXT_10, 120}, {NULL, 0}},
};

/* the pages by text_language */
static struct script_page *chaos7_hint_language_pages[TEXT_LANGUAGES] = {
    (struct script_page *)chaos7_hint_pages[TEXT_JAPANESE],
    (struct script_page *)chaos7_hint_pages[TEXT_ENGLISH],
    (struct script_page *)chaos7_hint_pages[TEXT_FRENCH],
    (struct script_page *)chaos7_hint_pages[TEXT_SPANISH],
    (struct script_page *)chaos7_hint_pages[TEXT_GERMAN],
};
#endif

/* a flag for each hint, set once that hint has shown. of the four, only hint 0
 * is used */
static Sint32 chaos7_hints_shown[4] = {0};

/* show the hint on how to hit Chaos once the stage has counted a retry.
 * Tikal's light brings it to player 0. each hint shows once while the module
 * stays loaded */
void chaos7_hint_step(struct task *task)
{
    struct task_work *work = task->work;
    int hint = -1;

    VARS(work)->steps++;
    if (VARS(work)->wait > 0) {
        VARS(work)->wait--;
        return;
    }
    if (stage_get_retries() >= 1 && VARS(work)->steps > HINT_DELAY) {
        hint = 0;
    }
    if (hint >= 0) {
        if (chaos7_hints_shown[hint]) {
            return;
        }
        chaos7_hints_shown[hint] = 1;
        VARS(work)->wait = HINT_WAIT;
        switch (hint) {
        case 0:
#if REGION <= REGION_JAPAN
            tikal_hint_create((struct script_page *)chaos7_hint_pages,
                              VOICE_HINT);
#else
            tikal_hint_create(chaos7_hint_language_pages[text_language],
                              VOICE_HINT);
#endif
            break;
        }
    }
}
