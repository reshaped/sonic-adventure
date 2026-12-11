#if REGION <= REGION_JAPAN
/* the options screen, which goes on to the sound test and the file screen,
 * and sets the events' messages and the speakers */
#else
/* the options screen, which goes on to the sound test, the TV setting and the
 * file screen, and sets the events' messages, the languages and the
 * speakers */
#endif
#include <ninja.h>
#include <sg_xpt.h>
#include <shinobi.h>

#include "advertise/back.h"
#include "advertise/buttons.h"
#include "advertise/card_screen.h"
#include "advertise/draw.h"
#include "advertise/drive_select.h"
#include "advertise/file_select.h"
#include "advertise/menus.h"
#include "advertise/mode_select.h"
#include "advertise/options.h"
#include "advertise/records.h"
#include "advertise/screen.h"
#include "advertise/sound.h"
#include "advertise/sound_config.h"
#include "advertise/textures.h"
#include "advertise/trial.h"
#include "draw/screen.h"
#include "hud/menu.h"
#if REGION > REGION_JAPAN
#include "main.h"
#include "system/language.h"
#endif
#include "system/pad.h"
#include "system/task.h"

#if REGION > REGION_JAPAN
#include "advertise/options/values.inc"

/* the items. the TV setting item shows only with an RGB cable */
#endif
enum option {
    OPTION_ITEM_SOUND_TEST,
    OPTION_ITEM_MESSAGES,
    OPTION_ITEM_SPEAKERS,
    OPTION_ITEM_FILE,
    OPTION_ITEM_BACK,
#if REGION > REGION_JAPAN
    OPTION_ITEM_LANGUAGE,
    OPTION_ITEM_TV_SETTING,
#endif
    OPTION_ITEMS
};
/* MESSAGES_MENU's items, and SPEAKERS_MENU's */
enum messages_item { MESSAGES_VOICE_TEXT, MESSAGES_VOICE_ONLY };
enum speakers_item { SPEAKERS_STEREO, SPEAKERS_MONO };
#if REGION > REGION_JAPAN
/* the language item asks VOICE_MENU for the voices' language, then TEXT_MENU
 * for the text's. TEXT_MENU's last item keeps the voices alone, with no
 * messages */
#define VOICE_MENU VOICE_LANGUAGE_MENU
#define TEXT_MENU TEXT_LANGUAGE_MENU
enum language_item {
    LANGUAGE_ENGLISH,
    LANGUAGE_JAPANESE,
    LANGUAGE_GERMAN,
    LANGUAGE_FRENCH,
    LANGUAGE_SPANISH,
    LANGUAGE_VOICE_ONLY
};
#endif

#if REGION <= REGION_JAPAN
/* the sound test and file items wait CHOICE_STEPS steps after the choice,
 * and call screen_go for their screens at the step after those */
#else
/* textures of ava_option past OPTION_TITLE: the language menus' pictures,
 * the TV setting picture's frames, and the language picture's */
#define OPTION_TEXT_MENU_PICTURE 34
#define OPTION_VOICE_MENU_PICTURE 35
#define OPTION_TV_SETTING_FRAME 36
#define OPTION_LANGUAGE_FRAME 40

/* the sound test, TV setting and file items wait CHOICE_STEPS steps after
 * the choice, and call screen_go for their screens at the step after those */
#endif
#define CHOICE_STEPS 10

#if REGION <= REGION_JAPAN
/* the pictures' animations, in steps. the sound test picture's CD shows each of
 * its CD_TEXTURES textures for CD_STEPS. the messages picture's Sonic shows
 * each of his SONIC_TEXTURES for SONIC_STEPS. "SONIC!" shows one more of its
 * LETTERS letters every LETTER_STEPS, and none for LETTER_STEPS once all have
 * shown */
#else
/* the pictures' animations, in steps. the sound test picture's CD shows each of
 * its CD_TEXTURES textures for CD_STEPS. the messages picture's Sonic shows
 * each of his SONIC_TEXTURES for SONIC_STEPS. "SONIC!" shows one more of its
 * LETTERS letters every LETTER_STEPS, and none for LETTER_STEPS once all have
 * shown. the TV setting picture counts TV_SETTING_FRAMES frames, and the
 * language picture LANGUAGE_FRAMES, each for the steps their statics give */
#endif
#define CD_STEPS 4
#define SONIC_STEPS 32
#define LETTER_STEPS 32
#define CD_TEXTURES 2
#define SONIC_TEXTURES 2
#define LETTERS 6
#if REGION > REGION_JAPAN
#define TV_SETTING_FRAMES 7
#define LANGUAGE_FRAMES 3
#endif

#if REGION <= REGION_JAPAN
enum options_state {
    OPTIONS_CHOOSING,
    OPTIONS_SOUND_TEST,
    OPTIONS_ASK_MESSAGES,
    OPTIONS_ASK_SPEAKERS,
    OPTIONS_FILE,
    OPTIONS_BACK,
    OPTIONS_DONE
};
#else
enum options_state {
    OPTIONS_CHOOSING,
    OPTIONS_SOUND_TEST,
    OPTIONS_ASK_MESSAGES,
    OPTIONS_ASK_VOICE,
    OPTIONS_ASK_TEXT,
    OPTIONS_TV_SETTING,
    OPTIONS_ASK_SPEAKERS,
    OPTIONS_FILE,
    OPTIONS_BACK,
    OPTIONS_DONE,
    /* a change between Japanese text and any other fades the screen out,
     * loads its textures again, and fades it back in */
    OPTIONS_RELOAD_OUT,
    OPTIONS_RELOAD_IN
};
#endif

#if REGION > REGION_JAPAN
struct option_item;

#endif
struct options {
    enum screen_mode mode;
    int back;
    int next;
    Float z;
    Float fade;
    Uint32 tint;
    enum options_state state;
    int cursor;
    Sint16 timer;
    Angle spin; /* the speakers' scale goes from 1 to 1.25 with its sine */
    Uint8 cd_timer;
    Uint8 cd; /* the CD texture shown */
    Uint8 sonic_timer;
    Uint8 sonic; /* Sonic's texture shown */
    Uint8 letter_timer;
    /* the last letter of "SONIC!" shown, or LETTERS while none is */
    Uint8 letters;
    Uint32 cursor_color;
    Float pulse;
    Angle blink;
    Uint8 alpha;
#if REGION > REGION_JAPAN
    Sint8 voice; /* the voices' language VOICE_MENU chose */
    Uint8 tv_setting_frame;
    Uint8 language_frame;
    Uint8 tv_setting_timer;
    Uint8 language_timer;
    const struct option_item *items; /* the items shown */
    Uint32 count; /* and how many */
    Float reload_fade;
#endif
};

struct option_item {
    Float x, y; /* the picture's top left */
    Float label_x, label_y; /* the label's middle, and the cursor's */
    /* the scale of the label's plate, and of the cursor at a pulse of 1 */
    Float scale_x, scale_y;
    Uint8 label; /* the label's texture in ava_option */
    void (*draw)(struct options *work); /* draws the picture */
    /* the item each direction moves the cursor to, or OPTION_ITEMS where it
     * stays */
    int up, down, left, right;
};

static void options_draw_sound_test(struct options *work);
static void options_draw_messages(struct options *work);
static void options_draw_speakers(struct options *work);
static void options_draw_file(struct options *work);
static void options_draw_back(struct options *work);
#if REGION > REGION_JAPAN
static void options_draw_language(struct options *work);
static void options_draw_tv_setting(struct options *work);
#endif

#if REGION <= REGION_JAPAN
static const struct option_item option_items[OPTION_ITEMS] = {
    {168.0F, 96.0F, 216.0F, 212.0F, 0.563F, 0.375F, OPTION_SOUND_TEST,
     options_draw_sound_test, OPTION_ITEMS, OPTION_ITEM_SPEAKERS, OPTION_ITEMS,
     OPTION_ITEM_MESSAGES},
    {376.0F, 96.0F, 424.0F, 212.0F, 0.563F, 0.375F, OPTION_MESSAGES,
     options_draw_messages, OPTION_ITEMS, OPTION_ITEM_FILE,
     OPTION_ITEM_SOUND_TEST, OPTION_ITEMS},
    {168.0F, 248.0F, 216.0F, 364.0F, 0.563F, 0.375F, OPTION_SPEAKERS,
     options_draw_speakers, OPTION_ITEM_SOUND_TEST, OPTION_ITEM_BACK,
     OPTION_ITEMS, OPTION_ITEM_FILE},
    {376.0F, 248.0F, 424.0F, 364.0F, 0.563F, 0.375F, OPTION_FILE,
     options_draw_file, OPTION_ITEM_MESSAGES, OPTION_ITEM_BACK,
     OPTION_ITEM_SPEAKERS, OPTION_ITEMS},
    {0.0F, 0.0F, 320.0F, 416.0F, 0.813F, 0.375F, OPTION_BACK, options_draw_back,
     OPTION_ITEM_SPEAKERS, OPTION_ITEMS, OPTION_ITEMS, OPTION_ITEMS},
};
#else
/* the items with an RGB cable, and with any other, where the TV setting
 * item is not shown */
static const struct option_item rgb_option_items[OPTION_ITEMS] = {
    {VALUE_1, VALUE_2, VALUE_3, VALUE_4, VALUE_5, VALUE_6, VALUE_7,
     options_draw_sound_test, VALUE_8, VALUE_9, VALUE_10, VALUE_11},
    {VALUE_12, VALUE_13, VALUE_14, VALUE_15, VALUE_16, VALUE_17, VALUE_18,
     options_draw_messages, VALUE_19, VALUE_20, VALUE_21, VALUE_22},
    {VALUE_23, VALUE_24, VALUE_25, VALUE_26, VALUE_27, VALUE_28, VALUE_29,
     options_draw_speakers, VALUE_30, VALUE_31, VALUE_32, VALUE_33},
    {VALUE_34, VALUE_35, VALUE_36, VALUE_37, VALUE_38, VALUE_39, VALUE_40,
     options_draw_file, VALUE_41, VALUE_42, VALUE_43, VALUE_44},
    {VALUE_45, VALUE_46, VALUE_47, VALUE_48, VALUE_49, VALUE_50, VALUE_51,
     options_draw_back, VALUE_52, VALUE_53, VALUE_54, VALUE_55},
    {VALUE_56, VALUE_57, VALUE_58, VALUE_59, VALUE_60, VALUE_61, VALUE_62,
     options_draw_language, VALUE_63, VALUE_64, VALUE_65, VALUE_66},
    {VALUE_67, VALUE_68, VALUE_69, VALUE_70, VALUE_71, VALUE_72, VALUE_73,
     options_draw_tv_setting, VALUE_74, VALUE_75, VALUE_76, VALUE_77},
};
static const struct option_item option_items[OPTION_ITEMS] = {
    {VALUE_78, VALUE_79, VALUE_80, VALUE_81, VALUE_82, VALUE_83, VALUE_84,
     options_draw_sound_test, VALUE_85, VALUE_86, VALUE_87, VALUE_88},
    {VALUE_89, VALUE_90, VALUE_91, VALUE_92, VALUE_93, VALUE_94, VALUE_95,
     options_draw_messages, VALUE_96, VALUE_97, VALUE_98, VALUE_99},
    {VALUE_100, VALUE_101, VALUE_102, VALUE_103, VALUE_104, VALUE_105,
     VALUE_106, options_draw_speakers, VALUE_107, VALUE_108, VALUE_109,
     VALUE_110},
    {VALUE_111, VALUE_112, VALUE_113, VALUE_114, VALUE_115, VALUE_116,
     VALUE_117, options_draw_file, VALUE_118, VALUE_119, VALUE_120, VALUE_121},
    {VALUE_122, VALUE_123, VALUE_124, VALUE_125, VALUE_126, VALUE_127,
     VALUE_128, options_draw_back, VALUE_129, VALUE_130, VALUE_131, VALUE_132},
    {VALUE_133, VALUE_134, VALUE_135, VALUE_136, VALUE_137, VALUE_138,
     VALUE_139, options_draw_language, VALUE_140, VALUE_141, VALUE_142,
     VALUE_143},
    {VALUE_144, VALUE_145, VALUE_146, VALUE_147, VALUE_148, VALUE_149,
     VALUE_150, options_draw_tv_setting, VALUE_151, VALUE_152, VALUE_153,
     VALUE_154},
};
#endif
static const Uint8 cd_textures[CD_TEXTURES] = {OPTION_SOUND_TEST_CD1,
                                               OPTION_SOUND_TEST_CD2};
static const Uint8 sonic_textures[SONIC_TEXTURES] = {OPTION_MESSAGES_SONIC1,
                                                     OPTION_MESSAGES_SONIC2};
static const Float letter_xs[LETTERS] = {19.0F, 29.0F, 42.0F,
                                         54.0F, 59.0F, 71.0F};
static const Uint8 letter_textures[LETTERS] = {
    OPTION_MESSAGES_S, OPTION_MESSAGES_O, OPTION_MESSAGES_N,
    OPTION_MESSAGES_I, OPTION_MESSAGES_C, OPTION_MESSAGES_BANG,
};

#if REGION > REGION_JAPAN
/* the steps each frame of the TV setting picture and of the language
 * picture shows for */
static int tv_setting_frame_steps = {VALUE_155};
static int language_frame_steps = {VALUE_156};
/* the box behind the items: its left, top, width and height */
static Float box_x = {VALUE_157};
static Float box_y = {VALUE_158};
static Float box_w = {VALUE_159};
static Float box_h = {VALUE_160};
/* the language menus' pictures: their offsets from the menu's middle, by the
 * menu's scale */
static Float voice_picture_x = {VALUE_161};
static Float text_picture_x = {VALUE_162};
static Float voice_picture_y = {VALUE_163};
static Float text_picture_y = {VALUE_164};

#endif
static struct task *options_task;

static void options_reset(struct options *work)
{
    work->state = OPTIONS_CHOOSING;
    work->blink = 0;
    work->pulse = 1.0F;
    work->alpha = 255;
    work->spin = 0;
    work->cd_timer = 0;
    work->cd = 0;
#if REGION > REGION_JAPAN
    work->tv_setting_frame = 0;
    work->language_frame = 0;
#endif
    work->sonic_timer = 0;
    work->sonic = 0;
    work->letter_timer = 0;
    work->letters = 0;
#if REGION > REGION_JAPAN
    if (cable_mode == SYE_CBL_CABLE_RGB) {
        work->items = rgb_option_items;
        work->count = OPTION_ITEMS;
    } else {
        work->items = option_items;
        work->count = OPTION_ITEM_TV_SETTING;
    }
#endif
}

static void options_open(struct options *work)
{
    textures_load_screen(SCREEN_OPTIONS);
    advertise_music_play(TUNE_OPTION);
    advertise_voice_summary(LINE_OPTIONS);
    options_reset(work);
    if (ADVERTISE_WORK()->last_screen == SCREEN_MODE) {
        work->cursor = OPTION_ITEM_SOUND_TEST;
    }
}

#if REGION <= REGION_JAPAN
static void options_animate(struct options *work)
{
    if (++work->cd_timer >= CD_STEPS) {
        work->cd_timer = 0;
        if (++work->cd >= CD_TEXTURES) {
            work->cd = 0;
        }
    }
    if (++work->sonic_timer >= SONIC_STEPS) {
        work->sonic_timer = 0;
        if (++work->sonic >= SONIC_TEXTURES) {
            work->sonic = 0;
        }
    }
    if (++work->letter_timer >= LETTER_STEPS) {
        work->letter_timer = 0;
        if (++work->letters >= LETTERS + 1) {
            work->letters = 0;
        }
    }
    work->spin += NJM_DEG_ANG(8);
}
#else
/* the item of the language menus for language, a text_language, or
 * TEXT_LANGUAGES for the voices alone. a voice_language counts as the
 * text_language of the same number */
static int options_language_item(Sint8 language)
{
    switch (language) {
    case TEXT_ENGLISH:
        return LANGUAGE_ENGLISH;
    case TEXT_JAPANESE:
        return LANGUAGE_JAPANESE;
    case TEXT_SPANISH:
        return LANGUAGE_SPANISH;
    case TEXT_FRENCH:
        return LANGUAGE_FRENCH;
    case TEXT_GERMAN:
        return LANGUAGE_GERMAN;
    case TEXT_LANGUAGES:
    default:
        return LANGUAGE_VOICE_ONLY;
    }
}

/* take the languages the save in play keeps. a change between Japanese text
 * and any other loads the screen's textures again */
static void options_take_languages(struct options *work)
{
    Sint8 was_japanese;
    Sint8 is_japanese;

    if (!(((Sint8)record_text_language() == TEXT_LANGUAGES ||
           (Sint8)record_text_language() == text_language) &&
          (Sint8)record_voice_language() == voice_language)) {
        /* @hack type: the language cast to a Sint8, so that SHC sign-extends
         * the byte. without it, 48 of options_take_languages's 76 words
         * differ */
        /* NOLINTNEXTLINE(bugprone-signed-char-misuse) */
        voice_language = (Sint8)record_voice_language();
        was_japanese = text_language == TEXT_JAPANESE ? TRUE : FALSE;
        if ((Sint8)record_text_language() == TEXT_LANGUAGES) {
            text_language = TEXT_ENGLISH;
        } else {
            /* @hack type: as voice_language's. without it, 33 of 76 words
             * differ */
            /* NOLINTNEXTLINE(bugprone-signed-char-misuse) */
            text_language = (Sint8)record_text_language();
        }
        is_japanese = text_language == TEXT_JAPANESE ? TRUE : FALSE;
        if (was_japanese != is_japanese && textures_ready == TRUE) {
            advertise_sound_stop();
            work->state = OPTIONS_RELOAD_OUT;
            work->reload_fade = 0.0F;
            textures_ready = FALSE;
        }
    }
}

static void options_animate(struct options *work)
{
    if (++work->tv_setting_timer >= tv_setting_frame_steps) {
        work->tv_setting_timer = 0;
        if (++work->tv_setting_frame >= TV_SETTING_FRAMES) {
            work->tv_setting_frame = 0;
        }
    }
    if (++work->language_timer >= language_frame_steps) {
        work->language_timer = 0;
        if (++work->language_frame >= LANGUAGE_FRAMES) {
            work->language_frame = 0;
        }
    }
    if (++work->cd_timer >= CD_STEPS) {
        work->cd_timer = 0;
        if (++work->cd >= CD_TEXTURES) {
            work->cd = 0;
        }
    }
    if (++work->sonic_timer >= SONIC_STEPS) {
        work->sonic_timer = 0;
        if (++work->sonic >= SONIC_TEXTURES) {
            work->sonic = 0;
        }
    }
    if (++work->letter_timer >= LETTER_STEPS) {
        work->letter_timer = 0;
        if (++work->letters >= LETTERS + 1) {
            work->letters = 0;
        }
    }
    work->spin += NJM_DEG_ANG(8);
}
#endif

#if REGION <= REGION_JAPAN
static void options_run(struct options *work)
{
    const struct option_item *item = &option_items[work->cursor];
    int result;

    menu_cursor_step(&work->alpha, &work->blink, &work->pulse);
    work->cursor_color = 0xffff0000;
    switch (work->state) {
    case OPTIONS_CHOOSING:
        work->cursor_color = menu_blend_color(
            0xff12b4ff, 0xffff0000, (njCos(work->blink) + 1.0F) * 0.5F);
        if (pad_choose_pressed() && textures_ready == TRUE) {
            work->timer = 0;
            switch (work->cursor) {
            case OPTION_ITEM_SOUND_TEST:
                work->state = OPTIONS_SOUND_TEST;
                break;
            case OPTION_ITEM_MESSAGES: {
                int voice_only = record_voice_only();

                /* NOLINTNEXTLINE(clang-diagnostic-deprecated-non-prototype) */
                advertise_menu_popup(MESSAGES_MENU, voice_only, NULL);
                work->state = OPTIONS_ASK_MESSAGES;
                break;
            }
            case OPTION_ITEM_SPEAKERS: {
                int speakers;

                sound_config_open();
                speakers = sound_config_get() == SYD_CFG_STEREO
                               ? SPEAKERS_STEREO
                               : SPEAKERS_MONO;
                /* NOLINTNEXTLINE(clang-diagnostic-deprecated-non-prototype) */
                advertise_menu_popup(SPEAKERS_MENU, speakers, NULL);
                work->state = OPTIONS_ASK_SPEAKERS;
                break;
            }
            case OPTION_ITEM_FILE:
                work->state = OPTIONS_FILE;
                se_choose();
                break;
            case OPTION_ITEM_BACK:
                work->state = OPTIONS_BACK;
                break;
            }
        } else if (pad_back_pressed() && textures_ready == TRUE) {
            work->state = OPTIONS_BACK;
        } else {
            if ((pad_press_repeat[0] & PDD_DGT_KU) &&
                item->up != OPTION_ITEMS) {
                work->pulse = 1.5F;
                work->cursor = item->up;
                se_move();
            } else if ((pad_press_repeat[0] & PDD_DGT_KD) &&
                       item->down != OPTION_ITEMS) {
                work->pulse = 1.5F;
                work->cursor = item->down;
                se_move();
            } else if ((pad_press_repeat[0] & PDD_DGT_KL) &&
                       item->left != OPTION_ITEMS) {
                work->pulse = 1.5F;
                work->cursor = item->left;
                se_move();
            } else if ((pad_press_repeat[0] & PDD_DGT_KR) &&
                       item->right != OPTION_ITEMS) {
                work->pulse = 1.5F;
                work->cursor = item->right;
                se_move();
            }
        }
        break;
    case OPTIONS_SOUND_TEST:
        if (++work->timer > CHOICE_STEPS) {
            screen_go(SCREEN_SOUND_TEST);
            work->state = OPTIONS_DONE;
        }
        break;
    case OPTIONS_ASK_MESSAGES:
        /* @hack type: the result cast to Sint8 in the test and the switch,
         * which SHC sign-extends from its low byte (EXTS.B at 0x8c906aac and
         * 0x8c906ab6); without the casts, 21 of 321 words differ */
        if ((Sint8)(result = menu_result()) >= 0) {
            switch ((Sint8)result) {
            case MESSAGES_VOICE_TEXT:
                record_set_voice_only(0);
                advertise_save_write();
                break;
            case MESSAGES_VOICE_ONLY:
                record_set_voice_only(1);
                advertise_save_write();
                break;
            }
            options_reset(work);
        }
        break;
    case OPTIONS_ASK_SPEAKERS:
        /* @hack type: the result cast to Sint8 in the test and the switch,
         * which SHC sign-extends from its low byte (EXTS.B at 0x8c906b22 and
         * 0x8c906b28); without the casts, 77 of 321 words differ */
        if ((Sint8)(result = menu_result()) >= 0) {
            switch ((Sint8)result) {
            case SPEAKERS_STEREO:
                sound_config_set(SYD_CFG_STEREO);
                break;
            case SPEAKERS_MONO:
                sound_config_set(SYD_CFG_MONO);
                break;
            }
            sound_config_close();
            options_reset(work);
        }
        break;
    case OPTIONS_FILE:
        if (++work->timer > CHOICE_STEPS) {
            card_screen_next_mode();
            mode_select_back_card();
            drive_select_back_options();
            file_select_next_options();
            screen_go(SCREEN_DRIVE);
            work->state = OPTIONS_DONE;
        }
        break;
    case OPTIONS_BACK:
        screen_go(work->back);
        se_cancel();
        work->state = OPTIONS_DONE;
        break;
    case OPTIONS_DONE:
        break;
    }
}
#else
/* @bug logic: the picture's x is taken from the menu's y */
void options_text_menu_draw(struct menu_view *view)
{
    Uint32 width;
    Uint32 height;
    Float half_w;
    Float half_h;

    njSetTexture(&ava_option_texlist);
    screen_quad_color(0xffffffff);
    screen_texture_size(&ava_option_texlist, OPTION_TEXT_MENU_PICTURE, &width,
                        &height);
    /* the sizes cast to int, which SHC converts as signed */
    half_w = (int)width * 0.5F;
    half_h = (int)height * 0.5F;
    screen_quad_draw_scaled(
        QUAD_CENTERED | OPTION_TEXT_MENU_PICTURE,
        ((text_picture_x * view->scale_x) - (half_w * view->scale_x)) + view->y,
        view->y + (half_h * view->scale_y) + (text_picture_y * view->scale_y),
        view->z - 6.0F, view->scale_x, view->scale_y);
}

/* @bug logic: the picture's x is taken from the menu's y */
void options_voice_menu_draw(struct menu_view *view)
{
    Uint32 width;
    Uint32 height;
    Float half_w;
    Float half_h;

    njSetTexture(&ava_option_texlist);
    screen_quad_color(0xffffffff);
    screen_texture_size(&ava_option_texlist, OPTION_VOICE_MENU_PICTURE, &width,
                        &height);
    /* the sizes cast to int, which SHC converts as signed */
    half_w = (int)width * 0.5F;
    half_h = (int)height * 0.5F;
    screen_quad_draw_scaled(
        QUAD_CENTERED | OPTION_VOICE_MENU_PICTURE,
        ((voice_picture_x * view->scale_x) - (half_w * view->scale_x)) +
            view->y,
        view->y + (half_h * view->scale_y) + (voice_picture_y * view->scale_y),
        view->z - 6.0F, view->scale_x, view->scale_y);
}

static void options_run(struct options *work)
{
    const struct option_item *item = &work->items[work->cursor];
    int result;
    int moved;

    menu_cursor_step(&work->alpha, &work->blink, &work->pulse);
    work->cursor_color = 0xffff0000;
    switch (work->state) {
    case OPTIONS_RELOAD_OUT:
        work->reload_fade += 0.1F;
        if (work->reload_fade >= 1.0F) {
            textures_switch(SCREEN_OPTIONS);
            textures_load_screen(SCREEN_OPTIONS);
            work->tint = 0x00ffffff;
            work->reload_fade = 0.0F;
            work->state = OPTIONS_RELOAD_IN;
        } else {
            work->tint = color_fade_out(work->reload_fade);
        }
        break;
    case OPTIONS_RELOAD_IN:
        work->reload_fade += 0.1F;
        if (work->reload_fade >= 1.0F) {
            work->tint = 0xffffffff;
            work->reload_fade = 0.0F;
            options_reset(work);
            textures_ready = TRUE;
            advertise_music_play(TUNE_OPTION);
        } else {
            work->tint = color_fade_in(work->reload_fade);
        }
        break;
    case OPTIONS_CHOOSING:
        work->cursor_color = menu_blend_color(
            0xff12b4ff, 0xffff0000, (njCos(work->blink) + 1.0F) * 0.5F);
        if (pad_choose_pressed() && textures_ready == TRUE) {
            work->timer = 0;
            switch (work->cursor) {
            case OPTION_ITEM_SOUND_TEST:
                work->state = OPTIONS_SOUND_TEST;
                break;
            case OPTION_ITEM_TV_SETTING:
                work->state = OPTIONS_TV_SETTING;
                break;
            case OPTION_ITEM_LANGUAGE: {
                Sint8 voice = record_voice_language();

                /* NOLINTNEXTLINE(clang-diagnostic-deprecated-non-prototype) */
                advertise_menu_popup(VOICE_MENU, options_language_item(voice),
                                     NULL);
                work->state = OPTIONS_ASK_VOICE;
                break;
            }
            case OPTION_ITEM_MESSAGES: {
                int voice_only = record_voice_only();

                /* NOLINTNEXTLINE(clang-diagnostic-deprecated-non-prototype) */
                advertise_menu_popup(MESSAGES_MENU, voice_only, NULL);
                work->state = OPTIONS_ASK_MESSAGES;
                break;
            }
            case OPTION_ITEM_SPEAKERS: {
                int speakers;

                sound_config_open();
                speakers = sound_config_get() == SYD_CFG_STEREO
                               ? SPEAKERS_STEREO
                               : SPEAKERS_MONO;
                /* NOLINTNEXTLINE(clang-diagnostic-deprecated-non-prototype) */
                advertise_menu_popup(SPEAKERS_MENU, speakers, NULL);
                work->state = OPTIONS_ASK_SPEAKERS;
                break;
            }
            case OPTION_ITEM_FILE:
                work->state = OPTIONS_FILE;
                se_choose();
                break;
            case OPTION_ITEM_BACK:
                work->state = OPTIONS_BACK;
                break;
            }
        } else if (pad_back_pressed() && textures_ready == TRUE) {
            work->state = OPTIONS_BACK;
        } else {
            moved = FALSE;
            if ((pad_press_repeat[0] & PDD_DGT_KU) &&
                item->up != OPTION_ITEMS) {
                work->pulse = 1.5F;
                work->cursor = item->up;
                item = &work->items[work->cursor];
                moved = TRUE;
            }
            if ((pad_press_repeat[0] & PDD_DGT_KD) &&
                item->down != OPTION_ITEMS) {
                work->pulse = 1.5F;
                work->cursor = item->down;
                item = &work->items[work->cursor];
                moved = TRUE;
            }
            if ((pad_press_repeat[0] & PDD_DGT_KL) &&
                item->left != OPTION_ITEMS) {
                work->pulse = 1.5F;
                work->cursor = item->left;
                item = &work->items[work->cursor];
                moved = TRUE;
            }
            if ((pad_press_repeat[0] & PDD_DGT_KR) &&
                item->right != OPTION_ITEMS) {
                work->pulse = 1.5F;
                work->cursor = item->right;
                item = &work->items[work->cursor];
                moved = TRUE;
            }
            if (moved) {
                se_move();
            }
        }
        break;
    case OPTIONS_SOUND_TEST:
        if (++work->timer > CHOICE_STEPS) {
            screen_go(SCREEN_SOUND_TEST);
            work->state = OPTIONS_DONE;
        }
        break;
    case OPTIONS_TV_SETTING:
        if (++work->timer > CHOICE_STEPS) {
            screen_go(SCREEN_TV_SETTING);
            work->state = OPTIONS_DONE;
        }
        break;
    case OPTIONS_ASK_MESSAGES:
        /* @hack type: the result cast to Sint8 in the test and the switch,
         * which SHC sign-extends from its low byte */
        if ((Sint8)(result = menu_result()) >= 0) {
            switch ((Sint8)result) {
            case MESSAGES_VOICE_TEXT:
                record_set_voice_only(0);
                advertise_save_write();
                break;
            case MESSAGES_VOICE_ONLY:
                record_set_voice_only(1);
                advertise_save_write();
                break;
            }
            options_reset(work);
        }
        break;
    case OPTIONS_ASK_VOICE:
        if ((Sint8)(result = menu_result()) >= 0) {
            switch ((Sint8)result) {
            case LANGUAGE_ENGLISH:
                work->voice = VOICE_ENGLISH;
                /* NOLINTNEXTLINE(clang-diagnostic-deprecated-non-prototype) */
                advertise_menu_popup(
                    TEXT_MENU, options_language_item(record_text_language()),
                    NULL);
                work->state = OPTIONS_ASK_TEXT;
                break;
            case LANGUAGE_JAPANESE:
                work->voice = VOICE_JAPANESE;
                /* NOLINTNEXTLINE(clang-diagnostic-deprecated-non-prototype) */
                advertise_menu_popup(
                    TEXT_MENU, options_language_item(record_text_language()),
                    NULL);
                work->state = OPTIONS_ASK_TEXT;
                break;
            default:
                options_reset(work);
                break;
            }
        }
        break;
    case OPTIONS_ASK_TEXT:
        if ((Sint8)(result = menu_result()) >= 0) {
            switch ((Sint8)result) {
            case LANGUAGE_ENGLISH:
                record_set_voice_language(work->voice);
                record_set_text_language(TEXT_ENGLISH);
                advertise_save_write();
                options_reset(work);
                options_take_languages(work);
                break;
            case LANGUAGE_JAPANESE:
                record_set_voice_language(work->voice);
                record_set_text_language(TEXT_JAPANESE);
                advertise_save_write();
                options_reset(work);
                options_take_languages(work);
                break;
            case LANGUAGE_GERMAN:
                record_set_voice_language(work->voice);
                record_set_text_language(TEXT_GERMAN);
                advertise_save_write();
                options_reset(work);
                options_take_languages(work);
                break;
            case LANGUAGE_FRENCH:
                record_set_voice_language(work->voice);
                record_set_text_language(TEXT_FRENCH);
                advertise_save_write();
                options_reset(work);
                options_take_languages(work);
                break;
            case LANGUAGE_SPANISH:
                record_set_voice_language(work->voice);
                record_set_text_language(TEXT_SPANISH);
                advertise_save_write();
                options_reset(work);
                options_take_languages(work);
                break;
            case LANGUAGE_VOICE_ONLY:
                record_set_voice_language(work->voice);
                record_set_text_language(TEXT_LANGUAGES);
                record_set_voice_only(1);
                advertise_save_write();
                options_reset(work);
                options_take_languages(work);
                break;
            default:
                /* NOLINTNEXTLINE(clang-diagnostic-deprecated-non-prototype) */
                advertise_menu_popup(
                    VOICE_MENU, options_language_item(record_voice_language()),
                    NULL);
                work->state = OPTIONS_ASK_VOICE;
                break;
            }
        }
        break;
    case OPTIONS_ASK_SPEAKERS:
        if ((Sint8)(result = menu_result()) >= 0) {
            switch ((Sint8)result) {
            case SPEAKERS_STEREO:
                sound_config_set(SYD_CFG_STEREO);
                break;
            case SPEAKERS_MONO:
                sound_config_set(SYD_CFG_MONO);
                break;
            }
            sound_config_close();
            options_reset(work);
        }
        break;
    case OPTIONS_FILE:
        if (++work->timer > CHOICE_STEPS) {
            card_screen_next_mode();
            mode_select_back_card();
            drive_select_back_options();
            file_select_next_options();
            screen_go(SCREEN_DRIVE);
            work->state = OPTIONS_DONE;
        }
        break;
    case OPTIONS_BACK:
        screen_go(work->back);
        se_cancel();
        work->state = OPTIONS_DONE;
        /* a return, not a break: SHC then merges the speakers item's store of
         * the state with the TV setting and language items', not with this
         * one (0x8c906d90); with a break, options_run runs 32 bytes short */
        return;
    case OPTIONS_DONE:
        break;
    }
}
#endif

static void options_draw_sound_test(struct options *work)
{
#if REGION <= REGION_JAPAN
    const struct option_item *item = &option_items[OPTION_ITEM_SOUND_TEST];
#else
    const struct option_item *item = &work->items[OPTION_ITEM_SOUND_TEST];
#endif

    screen_quad_color(0xffffffff);
    njSetTexture(&ava_option_texlist);
    screen_quad_draw(OPTION_SOUND_TEST_BACKING, item->x, item->y,
                     work->z - 8.0F);
    screen_quad_draw(QUAD_CENTERED | OPTION_SOUND_TEST_NOTE, item->x + 47.0F,
                     item->y + 40.0F, work->z - 12.0F);
    screen_quad_draw(cd_textures[work->cd], item->x + 8.0F, item->y + 51.0F,
                     work->z - 10.0F);
}

static void options_draw_messages(struct options *work)
{
#if REGION <= REGION_JAPAN
    const struct option_item *item = &option_items[OPTION_ITEM_MESSAGES];
#else
    const struct option_item *item = &work->items[OPTION_ITEM_MESSAGES];
#endif
    int i;

    screen_quad_color(0xffffffff);
    njSetTexture(&ava_option_texlist);
    screen_quad_draw(OPTION_MESSAGES_BACKING, item->x, item->y, work->z - 6.0F);
    screen_quad_draw(sonic_textures[work->sonic], item->x + 39.0F,
                     item->y + 42.0F, work->z - 8.0F);
    if (work->letters < LETTERS) {
        for (i = 0; i <= work->letters; i++) {
            screen_quad_draw(letter_textures[i], item->x + letter_xs[i],
                             item->y + 17.0F, work->z - 8.0F);
        }
    }
}

static void options_draw_speakers(struct options *work)
{
#if REGION <= REGION_JAPAN
    const struct option_item *item = &option_items[OPTION_ITEM_SPEAKERS];
#else
    const struct option_item *item = &work->items[OPTION_ITEM_SPEAKERS];
#endif
    Float scale;

    screen_quad_color(0xffffffff);
    njSetTexture(&ava_option_texlist);
    screen_quad_draw(OPTION_SPEAKERS_BACKING, item->x, item->y, work->z - 6.0F);
    scale = 1.0F + ((njSin(work->spin) + 1.0F) * 0.125F);
#if REGION <= REGION_JAPAN
    /* @hack redundant: the first speaker's scale times 1.0F, on each axis. SHC
     * then keeps 1 in FR14 (FLDI1 FR14 at 0x8c906d82) for the add above and the
     * products. passed scale itself, SHC loads 1 into FR3 for the add alone and
     * saves no FR14, and 111 of 117 words differ */
#else
    /* @hack redundant: the first speaker's scale times 1.0F, on each axis. SHC
     * then keeps 1 in FR14 for the add above and the products */
#endif
    screen_quad_draw_scaled(QUAD_CENTERED | OPTION_SPEAKER, item->x + 44.0F,
                            item->y + 33.0F, work->z - 8.0F, scale * 1.0F,
                            scale * 1.0F);
    screen_quad_draw_scaled(QUAD_CENTERED | OPTION_SPEAKER, item->x + 51.0F,
                            item->y + 69.0F, work->z - 10.0F, scale * 0.6F,
                            scale * 0.66F);
    screen_quad_draw_scaled(QUAD_CENTERED | OPTION_SPEAKER, item->x + 34.0F,
                            item->y + 59.0F, work->z - 12.0F, scale * 0.4F,
                            scale * 0.4F);
}

static void options_draw_file(struct options *work)
{
#if REGION <= REGION_JAPAN
    const struct option_item *item = &option_items[OPTION_ITEM_FILE];
#else
    const struct option_item *item = &work->items[OPTION_ITEM_FILE];
#endif

    screen_quad_color(0xffffffff);
    njSetTexture(&ava_option_texlist);
    screen_quad_draw(OPTION_FILE_BACKING, item->x, item->y, work->z - 6.0F);
    screen_quad_draw(QUAD_CENTERED | OPTION_FILE_CARD, item->x + 27.0F,
                     item->y + 32.0F, work->z - 8.0F);
    screen_quad_draw(QUAD_CENTERED | OPTION_FILE_CARD, item->x + 70.0F,
                     item->y + 64.0F, work->z - 8.0F);
    screen_quad_colors(0x78ff9100, 0x78ff0000, 0x78ff9100, 0x78ff0000);
    screen_quad_draw(QUAD_CENTERED | OPTION_FILE_ARROW, item->x + 65.0F,
                     item->y + 20.0F, work->z - 8.0F);
    screen_quad_draw(QUAD_FLIP_U | QUAD_FLIP_V | QUAD_CENTERED |
                         OPTION_FILE_ARROW,
                     item->x + 30.0F, item->y + 74.0F, work->z - 8.0F);
}

static void options_draw_back(struct options *work)
{
}

#if REGION <= REGION_JAPAN
static void options_draw_items(struct options *work)
{
    int i;
    Uint32 color;

    for (i = 0; i < OPTION_ITEMS; i++) {
        const struct option_item *item = &option_items[i];

        screen_quad_color(0xffffffff);
        njSetTexture(&ava_option_texlist);
        screen_quad_draw(item->label | QUAD_CENTERED, item->label_x,
                         item->label_y, work->z - 10.0F);
        if (work->cursor == i) {
            /* @hack type: alpha passed as a Sint8. SHC then passes the byte
             * as MOV.B loads it, in the JSR's slot (0x8c907014). as the
             * Uint8, SHC adds an EXTU.B, the function runs 2 bytes longer,
             * and 241 of 373 words differ */
            /* NOLINTNEXTLINE(clang-diagnostic-deprecated-non-prototype) */
            menu_draw_column_cursor((Sint8)work->alpha, item->label_x,
                                    item->label_y, work->z - 12.0F,
                                    work->pulse * item->scale_x,
                                    work->pulse * item->scale_y);
            color = work->cursor_color;
        } else {
            color = 0xff12b4ff;
        }
        menu_draw_column_item(color, item->label_x, item->label_y,
                              work->z - 8.0F, item->scale_x, item->scale_y);
    }
}
#else
static void options_draw_items(struct options *work)
{
    int i;
    Uint32 color;

    for (i = 0; (Uint32)i < work->count; i++) {
        const struct option_item *item = &work->items[i];

        screen_quad_color(0xffffffff);
        njSetTexture(&ava_option_texlist);
        screen_quad_draw(item->label | QUAD_CENTERED, item->label_x,
                         item->label_y, work->z - 10.0F);
        if (work->cursor == i) {
            /* @hack type: alpha passed as a Sint8. SHC then passes the byte
             * as MOV.B loads it, in the JSR's slot */
            /* NOLINTNEXTLINE(clang-diagnostic-deprecated-non-prototype) */
            menu_draw_column_cursor((Sint8)work->alpha, item->label_x,
                                    item->label_y, work->z - 12.0F,
                                    work->pulse * item->scale_x,
                                    work->pulse * item->scale_y);
            color = work->cursor_color;
        } else {
            color = 0xff12b4ff;
        }
        menu_draw_column_item(color, item->label_x, item->label_y,
                              work->z - 8.0F, item->scale_x, item->scale_y);
    }
}
#endif

#if REGION > REGION_JAPAN
static void options_draw_language(struct options *work)
{
    const struct option_item *item = &work->items[OPTION_ITEM_LANGUAGE];

    screen_quad_color(0xffffffff);
    njSetTexture(&ava_option_texlist);
    screen_quad_draw(work->language_frame + OPTION_LANGUAGE_FRAME, item->x,
                     item->y, work->z - 6.0F);
}

/* the TV setting picture's frames go 0, 1, 2, 1, then rest on 0 */
static void options_draw_tv_setting(struct options *work)
{
    const struct option_item *item = &work->items[OPTION_ITEM_TV_SETTING];
    Uint8 frame = work->tv_setting_frame;

    if (frame == 3) {
        frame = 1;
    }
    if (frame > 3) {
        frame = 0;
    }
    screen_quad_draw(frame + OPTION_TV_SETTING_FRAME, item->x, item->y,
                     work->z - 6.0F);
}

#endif
static void options_draw_frame(struct options *work)
{
    int i;

    screen_quad_color(0xffffffff);
    njSetTexture(&ava_option_texlist);
    screen_quad_draw(OPTION_TITLE, 40.0F, 42.0F, work->z - 14.0F);
    screen_band_draw(0.0F, 40.0F, work->z - 8.0F, 565.0F, 42.0F);
    screen_quad_colors(0x78002e67, 0x78117bff, 0x78002e67, 0x78117bff);
#if REGION <= REGION_JAPAN
    screen_box_draw(104.0F, 88.0F, work->z - 6.0F, 444.0F, 304.0F);
    for (i = 0; i < OPTION_ITEMS; i++) {
        option_items[i].draw(work);
    }
#else
    screen_box_draw(box_x, box_y, work->z - 6.0F, box_w, box_h);
    for (i = 0; (Uint32)i < work->count; i++) {
        work->items[i].draw(work);
    }
#endif
}

static void options_init(struct task *task, struct screen_links *links)
{
    struct options *work = task->extra;

    work->back = links->back;
    work->next = links->next;
    work->z = 55000.0F;
    work->mode = SCREEN_HIDDEN;
    work->cursor = OPTION_ITEM_SOUND_TEST;
    options_reset(work);
}

static void options_step(struct task *task)
{
    struct options *work = task->extra;

    if (ADVERTISE_WORK()->screen == SCREEN_OPTIONS &&
        work->mode == SCREEN_HIDDEN) {
        options_open(work);
        work->fade = 0.0F;
        work->mode = SCREEN_OPENING;
    }
    if (ADVERTISE_WORK()->last_screen == SCREEN_OPTIONS &&
        work->mode == SCREEN_SHOWN) {
        work->fade = 0.0F;
        work->mode = SCREEN_CLOSING;
    }
    options_animate(work);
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
        work->tint = 0xffffffff;
        ADVERTISE_WORK()->shown = SCREEN_OPTIONS;
        options_run(work);
        break;
    case SCREEN_CLOSING:
        work->tint = color_fade_out(work->fade);
        work->fade += 0.1F;
        if (work->fade >= 1.0F) {
            textures_switch(SCREEN_OPTIONS);
            ADVERTISE_WORK()->closed = 1;
            work->mode = SCREEN_HIDDEN;
        }
        break;
    }
}

static void options_draw(struct task *task)
{
    struct options *work = task->extra;

    if (work->tint) {
        screen_blend_alpha();
        screen_quad_tint(work->tint);
        options_draw_frame(work);
        options_draw_items(work);
        back_draw(work->z - 4.0F);
    }
}

struct task *options_create(struct screen_links *links)
{
    struct task *task;
    struct options *work;

#if REGION <= REGION_JAPAN
    /* @hack spelling: the task assigned in the test. SHC then tests it in R0
     * (TST R0,R0 at 0x8c907588), and copies it to R14 after. assigned first,
     * it is copied to R14 and tested there, and 2 of 32 words differ */
#else
    /* @hack spelling: the task assigned in the test. SHC then tests it in R0,
     * and copies it to R14 after */
#endif
    if ((options_task = task = task_create(0, 3, options_step))) {
        work = heap_calloc(1, sizeof(struct options));
        task->extra = work;
        options_init(task, links);
        task->step = options_step;
        task->draw = options_draw;
    }
    return task;
}

void options_destroy(void)
{
    if (options_task) {
        task_destroy(options_task);
    }
}
