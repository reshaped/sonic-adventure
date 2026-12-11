#if REGION <= REGION_EUROPE
/* mode select, the first screen with a menu, over the game's title. its items
 * are adventure, trial, options and internet */
#else
/* mode select, the first screen with a menu, over the game's title. its items
 * are adventure, trial, options and internet. the internet item is locked
 * until internet_open holds, and a message says so while the cursor is on
 * it */
#endif
#include <ninja.h>
#include <sg_xpt.h>
#include <sofdec.h>

#include "advertise/card_screen.h"
#include "advertise/draw.h"
#include "advertise/menus.h"
#include "advertise/mode_select.h"
#if REGION > REGION_JAPAN
#include "advertise/records.h"
#endif
#include "advertise/screen.h"
#include "advertise/sound.h"
#include "advertise/textures.h"
#include "advertise/trial.h"
#include "draw/screen.h"
#include "hud/menu.h"
#include "main.h"
#include "object/common.h"
#include "sound/stream.h"
#if REGION > REGION_JAPAN
#if REGION != REGION_EUROPE
#include "system/bitmap.h"
#endif
#include "system/language.h"
#endif
#include "system/task.h"

#if REGION > REGION_JAPAN
#if REGION != REGION_EUROPE
#define TEXT_1_LENGTH 64
#define TEXT_2_LENGTH 58
#define TEXT_3_LENGTH 55
#define TEXT_4_LENGTH 60
#define TEXT_5_LENGTH 66
#define TEXT_6_LENGTH 63
#define TEXT_7_LENGTH 59
#define TEXT_8_LENGTH 60
#define TEXT_9_LENGTH 70
#define TEXT_10_LENGTH 68
#define TEXT_11_LENGTH 67
#define TEXT_12_LENGTH 61
#define TEXT_13_LENGTH 64
#define TEXT_14_LENGTH 61
#define TEXT_15_LENGTH 69
#include "advertise/mode_select/text.inc"
#endif
#include "advertise/mode_select/values.inc"

#endif
/* MODE_MENU's items, and TRIAL_MENU's */
enum mode_item {
    ITEM_ADVENTURE,
    ITEM_TRIAL,
    ITEM_OPTIONS,
    ITEM_INTERNET,
    ITEM_BACK /* MODE_MENU's cancel, past its four items */
};
#if REGION <= REGION_JAPAN
enum trial_item { ITEM_ACTION, ITEM_MINI_GAME };

#elif REGION <= REGION_EUROPE
enum trial_item { ITEM_ACTION, ITEM_MINI_GAME, ITEM_EMBLEMS };

#else
enum trial_item { ITEM_ACTION, ITEM_MINI_GAME, ITEM_EMBLEMS };

/* the cable_mode that picks the first set of the internet item's messages.
 * US main.c takes cable_mode from a call that gives 1 for a VGA box */
#define CABLE_MESSAGES 2

#endif
/* once the title's music has ended, IDLE_STEPS steps with no move of the
 * cursor close the menu, and DEMO_STEPS later the demo starts */
#define IDLE_STEPS 480
#define DEMO_STEPS 20

enum mode_state {
    MODE_SHOW,
    MODE_CHOOSING,
    MODE_ASK_TRIAL,
    MODE_IDLE, /* closing the menu for the demo */
    MODE_DEMO, /* waiting for the demo */
    MODE_REOPEN,
    MODE_DONE
};

struct mode_select {
    enum screen_mode mode;
    int back;
    int next;
#if REGION > REGION_JAPAN
    int other; /* the emblem view, which TRIAL_MENU's third item opens */
#endif
    Float z;
    Float fade;
    Uint32 tint;
    enum mode_state state;
    /* the item chosen, or -1 while MODE_MENU waits. MODE_MENU opens again
     * with the cursor on it */
    int item;
    Sint16 timer;
#if REGION <= REGION_JAPAN
    Sint8 unk_22;
#else
    Sint8 unk_26;
#endif
};

#if REGION > REGION_EUROPE
/* a message for bitmap_show_pages_while: its state, then its pages and the
 * NULL that ends them */
struct mode_message {
    int state;
    char *pages[3];
};
#define MESSAGE_SHOWN 1
#define MESSAGE_CLOSED (-1)

#endif
/* MODE_MENU's labels, as menus.c's mode_items holds them. nothing reads this
 * copy */
/* NOLINTNEXTLINE(clang-diagnostic-unused-const-variable) */
static const Uint8 mode_item_textures[] = {
    TITLE_ADVENTURE,
    TITLE_TRIAL,
    TITLE_OPTIONS,
    TITLE_INTERNET,
};
static const int mode_item_modes[] = {
    MENU_MODE_ADVENTURE,
    MENU_MODE_TRIAL,
    MENU_MODE_OPTIONS,
    MENU_MODE_INTERNET,
#ifdef NONMATCHING
    /* keeps the value the tag in mode_select_run names: ITEM_BACK's row, the
     * fifth, holds MENU_MODE_ADVENTURE */
    MENU_MODE_ADVENTURE,
#endif
};

#if REGION <= REGION_JAPAN
static struct task *mode_select_task;

void mode_menu_draw(struct menu_view *view)
{
    njSetTexture(&ava_title_texlist);
    screen_quad_color(0xffffffff);
    screen_quad_draw_scaled(QUAD_CENTERED | TITLE_WINDOW,
                            view->x + (10.0F * view->scale_x),
                            view->y + (10.0F * view->scale_y), view->z + 0.3F,
                            view->scale_x * 3.969F, view->scale_y * 3.469F);
}
#elif REGION <= REGION_EUROPE
/* TRIAL_MENU's window: its offset from the menu by the menu's scale, and
 * its scale */
static Float trial_window_x = 10.0F;
static Float trial_window_y = 10.0F;
static Float trial_window_scale_x = 3.969F;
static Float trial_window_scale_y = {VALUE_1};

static struct task *mode_select_task;
void mode_menu_draw(struct menu_view *view)
{
    njSetTexture(&ava_title_texlist);
    screen_quad_color(0xffffffff);
    screen_quad_draw_scaled(QUAD_CENTERED | TITLE_WINDOW,
                            view->x + (10.0F * view->scale_x),
                            view->y + (10.0F * view->scale_y), view->z + 0.3F,
                            view->scale_x * 3.969F, view->scale_y * 3.469F);
}
#else
/* what the locked internet item says, by text_language: a set for
 * CABLE_MESSAGES and a set for any other cable. both sets open with the same
 * page */
static struct mode_message japanese_cable_message = {0, {TEXT_1, TEXT_2, NULL}};
static struct mode_message english_cable_message = {0, {TEXT_3, TEXT_4, NULL}};
static struct mode_message french_cable_message = {0, {TEXT_5, TEXT_6, NULL}};
static struct mode_message spanish_cable_message = {0, {TEXT_7, TEXT_8, NULL}};
static struct mode_message german_cable_message = {0, {TEXT_9, TEXT_10, NULL}};
static struct mode_message *cable_messages[TEXT_LANGUAGES] = {
    &japanese_cable_message, &english_cable_message, &french_cable_message,
    &spanish_cable_message,  &german_cable_message,
};
static struct mode_message japanese_message = {0, {TEXT_1, TEXT_11, NULL}};
static struct mode_message english_message = {0, {TEXT_3, TEXT_12, NULL}};
static struct mode_message french_message = {0, {TEXT_5, TEXT_13, NULL}};
static struct mode_message spanish_message = {0, {TEXT_7, TEXT_14, NULL}};
static struct mode_message german_message = {0, {TEXT_9, TEXT_15, NULL}};
static struct mode_message *messages[TEXT_LANGUAGES] = {
    &japanese_message, &english_message, &french_message,
    &spanish_message,  &german_message,
};
/* TRIAL_MENU's window: its offset from the menu by the menu's scale, and
 * its scale */
static Float trial_window_x = 10.0F;
static Float trial_window_y = 10.0F;
static Float trial_window_scale_x = 3.969F;
static Float trial_window_scale_y = {VALUE_1};
/* the message on screen, or NULL */
static struct mode_message *mode_message = NULL;

static struct task *mode_select_task;
/* internet_open's answer as the screen opened */
static Bool internet_ready;

void mode_menu_draw(struct menu_view *view)
{
    njSetTexture(&ava_title_texlist);
    screen_quad_color(0xffffffff);
    screen_quad_draw_scaled(QUAD_CENTERED | TITLE_WINDOW,
                            view->x + (10.0F * view->scale_x),
                            view->y + (10.0F * view->scale_y), view->z + 0.3F,
                            3.969F * view->scale_x, 3.469F * view->scale_y);
    if (mode_message != NULL) {
        if (view->cursor != ITEM_INTERNET) {
            mode_message->state = MESSAGE_CLOSED;
            mode_message = NULL;
        }
    } else if (!internet_ready && view->cursor == ITEM_INTERNET) {
        mode_message = cable_mode == CABLE_MESSAGES
                           ? cable_messages[text_language]
                           : messages[text_language];
        mode_message->state = MESSAGE_SHOWN;
        bitmap_show_pages_while((struct held_pages *)mode_message);
    }
}
#endif

#if REGION <= REGION_JAPAN
void trial_menu_draw(struct menu_view *view)
{
    njSetTexture(&ava_title_texlist);
    screen_quad_color(0xffffffff);
    screen_quad_draw_scaled(QUAD_CENTERED | TITLE_WINDOW,
                            view->x + (10.0F * view->scale_x),
                            view->y + (10.0F * view->scale_y), view->z + 0.3F,
                            view->scale_x * 3.969F, view->scale_y * 2.781F);
}
#else
void trial_menu_draw(struct menu_view *view)
{
    njSetTexture(&ava_title_texlist);
    screen_quad_color(0xffffffff);
    screen_quad_draw_scaled(QUAD_CENTERED | TITLE_WINDOW,
                            view->x + (trial_window_x * view->scale_x),
                            view->y + (trial_window_y * view->scale_y),
                            view->z + 0.3F,
                            trial_window_scale_x * view->scale_x,
                            trial_window_scale_y * view->scale_y);
}
#endif

static void mode_select_open(struct mode_select *work)
{
#if REGION > REGION_JAPAN
    /* take the languages the save in play keeps */
    if (!((record_text_language() == TEXT_LANGUAGES ||
           record_text_language() == text_language) &&
          record_voice_language() == voice_language)) {
        if (record_text_language() == TEXT_LANGUAGES) {
            text_language = TEXT_ENGLISH;
        } else {
            text_language = record_text_language();
        }
        voice_language = record_voice_language();
    }
#endif
    textures_load_screen(SCREEN_MODE);
    advertise_music_play(TUNE_TITLE);
    /* @hack spelling: copy, a copy of work. SHC then keeps work on the
     * stack (MOV.L R4,@R15 at 0x8c908c04) and loads it for the two stores
     * (MOV.L @R15,R4 at 0x8c908c10). without it, SHC keeps work in R14, the
     * function runs 4 bytes short, the functions after it move, and 25 of 32
     * words differ */
    {
        struct mode_select *copy = work;

        copy->item = ITEM_ADVENTURE;
        copy->state = MODE_SHOW;
    }
    /* @hack spelling: mode_visits through a pointer to menu_state. SHC then
     * pools &menu_state, and reads the field at a displacement (MOV.B
     * @(12,R4),R0 at 0x8c908c1c). through menu_state, the pool holds the
     * field's address, the function runs 2 bytes longer, the functions after it
     * move, and 19 of 32 words differ */
    {
        struct menu_state *state = &menu_state;

        state->mode_visits++;
    }
    card_screen_next_mode();
    /* @hack spelling: back set through mode_select_task, whose extra is work.
     * SHC then reads mode_select_task and stores through its extra (MOV.L
     * @(44,R2),R1 at 0x8c908c2a). through work, SHC keeps work in R14, the
     * function runs 8 bytes short, the functions after it move, and 23 of 32
     * words differ */
    ((struct mode_select *)mode_select_task->extra)->back = SCREEN_CARD;
    work->timer = 0;
#if REGION > REGION_EUROPE
    internet_ready = internet_open();
    mode_message = NULL;
#endif
}

#if REGION <= REGION_JAPAN
static void mode_select_run(struct mode_select *work)
{
    Sint8 disabled[4];
    Sint8 trial_disabled[4];
    Sint8 count = 0;
    int result;

    if (trial_stage_total() + trial_mini_game_total() == 0) {
        disabled[count++] = ITEM_TRIAL;
    }
    if (!internet_open()) {
        disabled[count++] = ITEM_INTERNET;
    }
    disabled[count] = -1;
    switch (work->state) {
    case MODE_SHOW:
        advertise_menu_show(MODE_MENU, work->item, disabled);
        work->state = MODE_CHOOSING;
        /* fall through */
    case MODE_CHOOSING:
        /* @hack type: the result cast to Sint8 before item takes it, which
         * SHC sign-extends from its low byte (EXTS.B at 0x8c908d52); without
         * the cast, 84 of 277 words differ */
        /* NOLINTBEGIN(bugprone-signed-char-misuse) */
        if ((work->item = (Sint8)menu_result()) >= 0 &&
            textures_ready == TRUE) {
            /* NOLINTEND(bugprone-signed-char-misuse) */
            /* @bug memory: a choice of ITEM_BACK reads
             * mode_item_modes[4], past the table's four items (MOV.L
             * @(R0,R1),R3 at 0x8c908d72). the image holds 0 there, at
             * 0x8c90df24, so backing out sets menu_state.mode to
             * MENU_MODE_ADVENTURE */
            menu_state.mode = mode_item_modes[work->item];
            switch (work->item) {
            case ITEM_ADVENTURE:
                screen_go_wheel(SCREEN_GAME_BUG);
                work->state = MODE_DONE;
                break;
            case ITEM_TRIAL:
                count = 0;
                if (!trial_stage_total()) {
                    trial_disabled[count++] = ITEM_ACTION;
                }
                if (!trial_mini_game_total()) {
                    trial_disabled[count++] = ITEM_MINI_GAME;
                }
                trial_disabled[count] = -1;
                /* NOLINTNEXTLINE(clang-diagnostic-deprecated-non-prototype) */
                advertise_menu_popup(TRIAL_MENU, 0, trial_disabled);
                work->state = MODE_ASK_TRIAL;
                break;
            case ITEM_OPTIONS:
                screen_go(SCREEN_OPTIONS);
                work->state = MODE_DONE;
                break;
            case ITEM_INTERNET:
                ADVERTISE_WORK()->choice = MENU_INTERNET;
                screen_go(SCREEN_NONE);
                work->state = MODE_DONE;
                break;
            case ITEM_BACK:
                screen_go(work->back);
                work->state = MODE_DONE;
                break;
            }
        } else {
            if (advertise_music_state() == ADXT_STAT_PLAYEND) {
                if (menu_get_idle() >= IDLE_STEPS) {
                    work->state = MODE_IDLE;
                }
            } else {
                menu_set_idle(0);
            }
        }
        break;
    case MODE_ASK_TRIAL:
        /* @hack type: the result cast to Sint8 in the test and the switch,
         * which SHC sign-extends from its low byte (EXTS.B at 0x8c908e72 and
         * 0x8c908e78); without the casts, 17 of 277 words differ */
        if ((Sint8)(result = menu_result()) >= 0) {
            switch ((Sint8)result) {
            case ITEM_ACTION:
                screen_go_wheel(SCREEN_TRIAL_STAGE);
                menu_state.trial[0] = MENU_TRIAL_STAGE;
                work->state = MODE_DONE;
                break;
            case ITEM_MINI_GAME:
                screen_go_wheel(SCREEN_TRIAL_MINI_GAME);
                menu_state.trial[0] = MENU_TRIAL_MINI_GAME;
                work->state = MODE_DONE;
                break;
            default:
                work->state = MODE_REOPEN;
                break;
            }
        } else {
            if (advertise_music_state() == ADXT_STAT_PLAYEND) {
                if (menu_get_idle() >= IDLE_STEPS) {
                    work->state = MODE_IDLE;
                }
            } else {
                menu_set_idle(0);
            }
        }
        break;
    case MODE_IDLE:
        if (menu_close()) {
            work->timer = 0;
            work->state = MODE_DEMO;
        }
        break;
    case MODE_DEMO:
        if (work->timer++ >= DEMO_STEPS) {
            ADVERTISE_WORK()->choice = MENU_DEMO;
            screen_go(SCREEN_NONE);
            work->state = MODE_DONE;
        }
        break;
    case MODE_REOPEN:
        /* NOLINTNEXTLINE(clang-diagnostic-deprecated-non-prototype) */
        advertise_menu_popup(MODE_MENU, work->item, disabled);
        work->state = MODE_CHOOSING;
        break;
    case MODE_DONE:
        break;
    }
}
#elif REGION <= REGION_EUROPE
static void mode_select_run(struct mode_select *work)
{
    Sint8 disabled[4];
    Sint8 trial_disabled[4];
    Sint8 count = 0;
    int result;

    if (trial_stage_total() + trial_mini_game_total() == 0) {
        disabled[count++] = ITEM_TRIAL;
    }
    if (!internet_open()) {
        disabled[count++] = ITEM_INTERNET;
    }
    disabled[count] = -1;
    switch (work->state) {
    case MODE_SHOW:
        advertise_menu_show(MODE_MENU, work->item, disabled);
        work->state = MODE_CHOOSING;
        /* fall through */
    case MODE_CHOOSING:
        /* @hack type: the result cast to Sint8 before item takes it, which
         * SHC sign-extends from its low byte (EXTS.B at 0x8c908d52); without
         * the cast, 84 of 277 words differ */
        /* NOLINTBEGIN(bugprone-signed-char-misuse) */
        if ((work->item = (Sint8)menu_result()) >= 0 &&
            textures_ready == TRUE) {
            /* NOLINTEND(bugprone-signed-char-misuse) */
            /* @bug memory: a choice of ITEM_BACK reads
             * mode_item_modes[4], past the table's four items (MOV.L
             * @(R0,R1),R3 at 0x8c908d72). the image holds 0 there, at
             * 0x8c90df24, so backing out sets menu_state.mode to
             * MENU_MODE_ADVENTURE */
            menu_state.mode = mode_item_modes[work->item];
            switch (work->item) {
            case ITEM_ADVENTURE:
                screen_go_wheel(SCREEN_GAME_BUG);
                work->state = MODE_DONE;
                break;
            case ITEM_TRIAL:
                count = 0;
                if (!trial_stage_total()) {
                    trial_disabled[count++] = ITEM_ACTION;
                }
                if (!trial_mini_game_total()) {
                    trial_disabled[count++] = ITEM_MINI_GAME;
                }
                trial_disabled[count] = -1;
                /* NOLINTNEXTLINE(clang-diagnostic-deprecated-non-prototype) */
                advertise_menu_popup(TRIAL_MENU, 0, trial_disabled);
                work->state = MODE_ASK_TRIAL;
                break;
            case ITEM_OPTIONS:
                screen_go(SCREEN_OPTIONS);
                work->state = MODE_DONE;
                break;
            case ITEM_INTERNET:
                ADVERTISE_WORK()->choice = MENU_INTERNET;
                screen_go(SCREEN_NONE);
                work->state = MODE_DONE;
                break;
            case ITEM_BACK:
                screen_go(work->back);
                work->state = MODE_DONE;
                break;
            }
        } else {
            if (advertise_music_state() == ADXT_STAT_PLAYEND) {
                if (menu_get_idle() >= IDLE_STEPS) {
                    work->state = MODE_IDLE;
                }
            } else {
                menu_set_idle(0);
            }
        }
        break;
    case MODE_ASK_TRIAL:
        /* @hack type: the result cast to Sint8 in the test and the switch,
         * which SHC sign-extends from its low byte (EXTS.B at 0x8c908e72 and
         * 0x8c908e78); without the casts, 17 of 277 words differ */
        if ((Sint8)(result = menu_result()) >= 0) {
            switch ((Sint8)result) {
            case ITEM_ACTION:
                screen_go_wheel(SCREEN_TRIAL_STAGE);
                menu_state.trial[0] = MENU_TRIAL_STAGE;
                work->state = MODE_DONE;
                break;
            case ITEM_MINI_GAME:
                screen_go_wheel(SCREEN_TRIAL_MINI_GAME);
                menu_state.trial[0] = MENU_TRIAL_MINI_GAME;
                work->state = MODE_DONE;
                break;
            case ITEM_EMBLEMS:
                screen_go(work->other);
                work->state = MODE_DONE;
                break;
            default:
                work->state = MODE_REOPEN;
                break;
            }
        } else {
            if (advertise_music_state() == ADXT_STAT_PLAYEND) {
                if (menu_get_idle() >= IDLE_STEPS) {
                    work->state = MODE_IDLE;
                }
            } else {
                menu_set_idle(0);
            }
        }
        break;
    case MODE_IDLE:
        if (menu_close()) {
            work->timer = 0;
            work->state = MODE_DEMO;
        }
        break;
    case MODE_DEMO:
        if (work->timer++ >= DEMO_STEPS) {
            ADVERTISE_WORK()->choice = MENU_DEMO;
            screen_go(SCREEN_NONE);
            work->state = MODE_DONE;
        }
        break;
    case MODE_REOPEN:
        /* NOLINTNEXTLINE(clang-diagnostic-deprecated-non-prototype) */
        advertise_menu_popup(MODE_MENU, work->item, disabled);
        work->state = MODE_CHOOSING;
        break;
    case MODE_DONE:
        break;
    }
}
#else
static void mode_select_run(struct mode_select *work)
{
    Sint8 disabled[4];
    Sint8 trial_disabled[4];
    Sint8 count = 0;
    int result;

    if (trial_stage_total() + trial_mini_game_total() == 0) {
        disabled[count++] = ITEM_TRIAL;
    }
    disabled[count] = -1;
    switch (work->state) {
    case MODE_SHOW:
        advertise_menu_show_locked(MODE_MENU, work->item, disabled,
                                   internet_ready ? -1 : ITEM_INTERNET);
        work->state = MODE_CHOOSING;
        /* fall through */
    case MODE_CHOOSING:
        /* @hack type: the result cast to Sint8 before item takes it, which
         * SHC sign-extends from its low byte (EXTS.B at 0x8c908d52); without
         * the cast, 84 of 277 words differ */
        /* NOLINTBEGIN(bugprone-signed-char-misuse) */
        if ((work->item = (Sint8)menu_result()) >= 0 &&
            textures_ready == TRUE) {
            /* NOLINTEND(bugprone-signed-char-misuse) */
            /* @bug memory: a choice of ITEM_BACK reads
             * mode_item_modes[4], past the table's four items (MOV.L
             * @(R0,R1),R3 at 0x8c908d72). the image holds 0 there, at
             * 0x8c90df24, so backing out sets menu_state.mode to
             * MENU_MODE_ADVENTURE */
            if (mode_message != NULL) {
                mode_message->state = MESSAGE_CLOSED;
                mode_message = NULL;
            }
            menu_state.mode = mode_item_modes[work->item];
            switch (work->item) {
            case ITEM_ADVENTURE:
                screen_go_wheel(SCREEN_GAME_BUG);
                work->state = MODE_DONE;
                break;
            case ITEM_TRIAL:
                count = 0;
                if (!trial_stage_total()) {
                    trial_disabled[count++] = ITEM_ACTION;
                }
                if (!trial_mini_game_total()) {
                    trial_disabled[count++] = ITEM_MINI_GAME;
                }
                trial_disabled[count] = -1;
                /* NOLINTNEXTLINE(clang-diagnostic-deprecated-non-prototype) */
                advertise_menu_popup(TRIAL_MENU, 0, trial_disabled);
                work->state = MODE_ASK_TRIAL;
                break;
            case ITEM_OPTIONS:
                screen_go(SCREEN_OPTIONS);
                work->state = MODE_DONE;
                break;
            case ITEM_INTERNET:
                ADVERTISE_WORK()->choice = MENU_INTERNET;
                screen_go(SCREEN_NONE);
                work->state = MODE_DONE;
                break;
            case ITEM_BACK:
                screen_go(work->back);
                work->state = MODE_DONE;
                break;
            }
        } else {
            if (advertise_music_state() == ADXT_STAT_PLAYEND) {
                if (menu_get_idle() >= IDLE_STEPS) {
                    work->state = MODE_IDLE;
                }
            } else {
                menu_set_idle(0);
            }
        }
        break;
    case MODE_ASK_TRIAL:
        /* @hack type: the result cast to Sint8 in the test and the switch,
         * which SHC sign-extends from its low byte (EXTS.B at 0x8c908e72 and
         * 0x8c908e78); without the casts, 17 of 277 words differ */
        if ((Sint8)(result = menu_result()) >= 0) {
            switch ((Sint8)result) {
            case ITEM_ACTION:
                screen_go_wheel(SCREEN_TRIAL_STAGE);
                menu_state.trial[0] = MENU_TRIAL_STAGE;
                work->state = MODE_DONE;
                break;
            case ITEM_MINI_GAME:
                screen_go_wheel(SCREEN_TRIAL_MINI_GAME);
                menu_state.trial[0] = MENU_TRIAL_MINI_GAME;
                work->state = MODE_DONE;
                break;
            case ITEM_EMBLEMS:
                screen_go(work->other);
                work->state = MODE_DONE;
                break;
            default:
                work->state = MODE_REOPEN;
                break;
            }
        } else {
            if (advertise_music_state() == ADXT_STAT_PLAYEND) {
                if (menu_get_idle() >= IDLE_STEPS) {
                    work->state = MODE_IDLE;
                }
            } else {
                menu_set_idle(0);
            }
        }
        break;
    case MODE_IDLE:
        if (menu_close()) {
            work->timer = 0;
            work->state = MODE_DEMO;
        }
        break;
    case MODE_DEMO:
        if (work->timer++ >= DEMO_STEPS) {
            ADVERTISE_WORK()->choice = MENU_DEMO;
            screen_go(SCREEN_NONE);
            work->state = MODE_DONE;
        }
        break;
    case MODE_REOPEN:
        advertise_menu_popup_locked(MODE_MENU, work->item, disabled,
                                    internet_ready ? -1 : ITEM_INTERNET);
        work->state = MODE_CHOOSING;
        break;
    case MODE_DONE:
        break;
    }
}
#endif

static void mode_select_draw_title(Float z)
{
    njSetTexture(&ava_title_texlist);
    screen_quad_color(0xffffffff);
    screen_quad_draw(TITLE_PIECE_1, 0.0F, 0.0F, z - 4.0F);
    screen_quad_draw(TITLE_PIECE_2, 0.0F, 256.0F, z - 4.0F);
    screen_quad_draw(TITLE_PIECE_3, 256.0F, 0.0F, z - 4.0F);
    screen_quad_draw(TITLE_PIECE_4, 256.0F, 256.0F, z - 4.0F);
    screen_quad_draw(TITLE_PIECE_5, 512.0F, 0.0F, z - 4.0F);
    screen_quad_draw(TITLE_PIECE_6, 512.0F, 128.0F, z - 4.0F);
    screen_quad_draw(TITLE_PIECE_7, 512.0F, 256.0F, z - 4.0F);
    screen_quad_draw(TITLE_PIECE_8, 512.0F, 384.0F, z - 4.0F);
}

static void mode_select_init(struct task *task, struct screen_links *links)
{
    struct mode_select *work = task->extra;

    work->back = links->back;
    work->next = links->next;
#if REGION > REGION_JAPAN
    work->other = links->other;
#endif
    work->z = 53000.0F;
    /* @hack spelling: copy, a copy of work. SHC then holds work in R1 and 0
     * in R4 (MOV.L @(44,R4),R1 at 0x8c90901a, MOV #0,R4 at 0x8c90901e).
     * without it, work takes R4 and 0 takes R5, and 10 of 16 words differ */
    {
        struct mode_select *copy = work;

        copy->mode = SCREEN_HIDDEN;
#if REGION <= REGION_JAPAN
        copy->unk_22 = 0;
#else
        copy->unk_26 = 0;
#endif
        copy->item = ITEM_ADVENTURE;
        copy->state = MODE_SHOW;
    }
}

static void mode_select_step(struct task *task)
{
    struct mode_select *work = task->extra;

    if (ADVERTISE_WORK()->screen == SCREEN_MODE &&
        work->mode == SCREEN_HIDDEN) {
        mode_select_open(work);
        work->fade = 0.0F;
        work->mode = SCREEN_OPENING;
    }
    if (ADVERTISE_WORK()->last_screen == SCREEN_MODE &&
        work->mode == SCREEN_SHOWN) {
#if REGION > REGION_EUROPE
        if (mode_message != NULL) {
            mode_message->state = MESSAGE_CLOSED;
        }
#endif
        work->fade = 0.0F;
        work->mode = SCREEN_CLOSING;
    }
    switch (work->mode) {
    case SCREEN_HIDDEN:
        work->tint = 0;
        break;
    case SCREEN_OPENING:
        work->tint = color_fade_in(work->fade);
        work->fade += 0.1F;
        if (work->fade >= 1.0F) {
            work->mode = SCREEN_SHOWN;
        }
        break;
    case SCREEN_SHOWN:
#if REGION <= REGION_JAPAN
        work->unk_22 = 0;
#else
        work->unk_26 = 0;
#endif
        ADVERTISE_WORK()->mode_hidden = 0;
        work->tint = 0xffffffff;
        ADVERTISE_WORK()->shown = SCREEN_MODE;
        mode_select_run(work);
        break;
    case SCREEN_CLOSING:
        work->tint = color_fade_out(work->fade);
        work->fade += 0.1F;
        if (work->fade >= 1.0F) {
            ADVERTISE_WORK()->mode_hidden = 1;
            textures_switch(SCREEN_MODE);
            ADVERTISE_WORK()->closed = 1;
            work->mode = SCREEN_HIDDEN;
        }
        break;
    }
}

static void mode_select_draw(struct task *task)
{
    struct mode_select *work = task->extra;

    if (work->tint) {
        /* @hack spelling: the three calls as one expression. SHC then calls the
         * title's draw and returns (BSR at 0x8c90918a). as three statements,
         * the draw becomes a tail branch, the function runs 4 bytes longer, the
         * functions after it move, and 6 of 18 words differ */
        screen_blend_alpha(), screen_quad_tint(work->tint),
            mode_select_draw_title(work->z);
    }
}

struct task *mode_select_create(struct screen_links *links)
{
    struct task *task;
    struct mode_select *work;

    /* @hack spelling: the task assigned in the test. SHC then tests it in R0
     * (TST R0,R0 at 0x8c9091a8), and copies it to R14 after. assigned first,
     * it is copied to R14 and tested there, and 2 of 32 words differ */
    if ((mode_select_task = task = task_create(0, 4, mode_select_step))) {
        work = heap_calloc(1, sizeof(struct mode_select));
        task->extra = work;
        mode_select_init(task, links);
        task->step = mode_select_step;
        task->draw = mode_select_draw;
    }
    return task;
}

void mode_select_destroy(void)
{
    if (mode_select_task) {
        task_destroy(mode_select_task);
    }
}

void mode_select_back_card(void)
{
    ((struct mode_select *)mode_select_task->extra)->back = SCREEN_CARD;
}
