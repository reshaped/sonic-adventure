/* ALERTWND's first screen: at boot, with no memory card in any port, a
 * dialog says that the game cannot be saved until one is inserted. A or
 * Start closes it. the module's head, its table of entry points, is here */
#include <ninja.h>
#include <sg_xpt.h>

#include "advertise/buttons.h"
#include "advertise/dialog.h"
#include "alertwnd/alertwnd.h"
#include "alertwnd/card_notice.h"
#include "alertwnd/pal_choice.h"
#include "draw/fade.h"
#include "draw/screen.h"
#include "main.h"
#include "system/frame.h"
#include "system/language.h"
#include "system/pad.h"
#include "system/task.h"
#include "system/texture.h"
#include "system/timer.h"

#define TEXT_1_LENGTH 38
#define TEXT_2_LENGTH 42
#define TEXT_3_LENGTH 22
#define TEXT_4_LENGTH 40
#define TEXT_5_LENGTH 40
#define TEXT_6_LENGTH 22
#define TEXT_7_LENGTH 25
#define TEXT_8_LENGTH 19
#define TEXT_9_LENGTH 26
#define TEXT_10_LENGTH 15
#define TEXT_11_LENGTH 25
#define TEXT_12_LENGTH 32
#define TEXT_13_LENGTH 7
#define TEXT_14_LENGTH 37
#define TEXT_15_LENGTH 30
#define TEXT_16_LENGTH 11
#define TEXT_17_LENGTH 33
#define TEXT_18_LENGTH 32
#define TEXT_19_LENGTH 7
#define TEXT_20_LENGTH 33
#define TEXT_21_LENGTH 30
#define TEXT_22_LENGTH 19
#define TEXT_23_LENGTH 23
#define TEXT_24_LENGTH 18
#define TEXT_25_LENGTH 28
#define TEXT_26_LENGTH 29
#define TEXT_27_LENGTH 23
#include "alertwnd/card_notice/text.inc"

/* the entry table, at the module's start. #pragma section HEAD puts it in
 * DHEAD, SHC's name for HEAD's data. the main loop reads it at MODULE_AREA */
#pragma section HEAD
struct alertwnd_screen alertwnd_entries[ALERTWND_SCREEN_COUNT] = {
    {card_notice_start, card_notice_end, card_notice_step},
    {pal_choice_start, pal_choice_end, pal_choice_step},
};
#pragma section

/* the notice's lines in each text language, and the dialogs that show them,
 * centred on the screen */
static char *japanese_notice_lines[5] = {TEXT_1, TEXT_2, TEXT_3, TEXT_4,
                                         TEXT_5};
static char *english_notice_lines[5] = {TEXT_6, TEXT_7, TEXT_8, TEXT_9,
                                        TEXT_10};
static char *french_notice_lines[6] = {TEXT_11, TEXT_12, TEXT_13,
                                       TEXT_14, TEXT_15, TEXT_16};
static char *german_notice_lines[6] = {TEXT_17, TEXT_18, TEXT_19,
                                       TEXT_20, TEXT_21, TEXT_22};
static char *spanish_notice_lines[5] = {TEXT_23, TEXT_24, TEXT_25, TEXT_26,
                                        TEXT_27};
static const struct dialog_spec japanese_notice = {
    japanese_notice_lines, 5, 1, 320.0F, 240.0F, 10.0F, -1, -16};
static const struct dialog_spec english_notice = {
    english_notice_lines, 5, 1, 320.0F, 240.0F, 10.0F, -1, -16};
static const struct dialog_spec french_notice = {
    french_notice_lines, 6, 1, 320.0F, 240.0F, 10.0F, -1, -16};
static const struct dialog_spec spanish_notice = {
    spanish_notice_lines, 5, 1, 320.0F, 240.0F, 10.0F, -1, -16};
static const struct dialog_spec german_notice = {
    german_notice_lines, 6, 1, 320.0F, 240.0F, 10.0F, -1, -16};
static const struct dialog_spec *notices[TEXT_LANGUAGES] = {
    &japanese_notice, &english_notice, &french_notice, &spanish_notice,
    &german_notice};

/* the notice's dialog, until A or Start closes it */
static struct task *notice_dialog = NULL;

int card_notice_start(void)
{
    NJS_COLOR color;

    frame_pacing_init(1, 1);
    heap_init();
    task_init();
    njSetBackColor(0xff000000, 0xff000000, 0xff000000);
    color.argb.a = 0;
    color.argb.r = 0;
    color.argb.g = 0;
    color.argb.b = 0;
    fade_set_cover(&color);
    texture_release_characters();
    njReleaseTextureAll();
    screen_quad_init();
    texture_load_pvm("adv_window", &screen_box_texlist);
    notice_dialog = dialog_create(3, notices[text_language]);
    return 0;
}

int card_notice_end(void)
{
    njReleaseTexture(&screen_box_texlist);
    return 0;
}

int card_notice_step(void)
{
    int result;

    result = 0;
    pad_scan();
    pad_enable();
    task_step_all();
    njTextureFilterMode(NJD_TEXTUREFILTER_BILINEAR);
    njFogDisable();
    task_draw_all();
    draw_off = FALSE;
    /* A or Start closes the dialog, once it shows */
    if (pad_choose_pressed()) {
        if (notice_dialog == NULL ||
            dialog_mode(notice_dialog) == DIALOG_SHOWN) {
            if (notice_dialog == NULL || dialog_close(notice_dialog)) {
                result = -1;
                notice_dialog = NULL;
            }
        }
    }
    if (pad_quit_pressed(0)) {
        result = OVERLAY_RESET;
        task_destroy_all();
    }
    return result;
}
