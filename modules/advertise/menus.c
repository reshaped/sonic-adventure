/* the menus the menu screens show, by enum advertise_menu, and the calls
 * that show them */
#include <sg_xpt.h>

#include "advertise/file_select.h"
#include "advertise/menus.h"
#include "advertise/mini_game_select.h"
#include "advertise/mode_select.h"
#if REGION <= REGION_JAPAN
#include "advertise/textures.h"
#include "advertise/trial_stage_select.h"
#else
#include "advertise/options.h"
#include "advertise/textures.h"
#include "advertise/trial_stage_select.h"
#include "advertise/tv_setting.h"
#endif
#include "hud/menu.h"

#if REGION > REGION_JAPAN
#include "advertise/menus/values.inc"

#endif
static const struct menu_item file_items[] = {
    {-155.0F, 0.0F, DLG_DECIDE},
    {0.0F, 0.0F, DLG_CANCEL},
    {155.0F, 0.0F, DLG_ERASE},
};
static const struct menu_item file_erase_items[] = {
    {-84.0F, 9.0F, DLG_DECIDE},
    {84.0F, 9.0F, DLG_CANCEL},
};
static const struct menu_item mode_items[] = {
    {4.0F, -60.0F, TITLE_ADVENTURE},
    {4.0F, -20.0F, TITLE_TRIAL},
    {4.0F, 20.0F, TITLE_OPTIONS},
    {4.0F, 60.0F, TITLE_INTERNET},
};
#if REGION <= REGION_JAPAN
static const struct menu_item trial_items[] = {
    {4.0F, -30.0F, TITLE_ACTION},
    {4.0F, 30.0F, TITLE_MINI_GAME},
};
#else
/* action stages, mini games and the emblems */
static const struct menu_item trial_items[3] = {
#include "advertise/menus/trial_items.inc"
};
#endif
static const struct menu_item go_items[] = {
    {90.0F, 0.0F, DLG_DECIDE},
    {212.0F, 0.0F, DLG_CANCEL},
};
static const struct menu_item story_items[] = {
    {-155.0F, 0.0F, DLG_START},
    {0.0F, 0.0F, DLG_TUTORIAL},
    {155.0F, 0.0F, DLG_CANCEL},
};
static const struct menu_item story_cleared_items[] = {
    {-198.0F, 0.0F, DLG_START},
    {-66.0F, 0.0F, DLG_TUTORIAL},
    {66.0F, 0.0F, DLG_ENDING},
    {198.0F, 0.0F, DLG_CANCEL},
};
static const struct menu_item last_story_items[] = {
    {-155.0F, 0.0F, DLG_START},
    {155.0F, 0.0F, DLG_CANCEL},
};
static const struct menu_item last_story_cleared_items[] = {
    {-155.0F, 0.0F, DLG_START},
    {0.0F, 0.0F, DLG_ENDING},
    {155.0F, 0.0F, DLG_CANCEL},
};
static const struct menu_item speakers_items[] = {
    {-114.0F, 0.0F, OPTION_STEREO},
    {114.0F, 0.0F, OPTION_MONO},
};
static const struct menu_item messages_items[] = {
    {-114.0F, 0.0F, OPTION_VOICE_TEXT},
    {114.0F, 0.0F, OPTION_VOICE},
};
#if REGION > REGION_JAPAN
/* the voice languages, the text languages with the choice of no text, and
 * the TV settings */
static const struct menu_item voice_language_items[2] = {
#include "advertise/menus/voice_language_items.inc"
};
static const struct menu_item text_language_items[6] = {
#include "advertise/menus/text_language_items.inc"
};
static const struct menu_item tv_setting_items[3] = {
#include "advertise/menus/tv_setting_items.inc"
};
#endif
static const struct menu_item sound_test_items[] = {
    {0.0F, -140.0F, SNDTEST_CHARACTER}, {0.0F, -104.0F, SNDTEST_ACTION},
    {0.0F, -68.0F, SNDTEST_ADVENTURE},  {0.0F, -32.0F, SNDTEST_EVENT},
    {0.0F, 4.0F, SNDTEST_OTHER},        {0.0F, 40.0F, SNDTEST_JINGLE},
    {0.0F, 76.0F, SNDTEST_EFFECTS},     {0.0F, 136.0F, SNDTEST_BACK},
};
static const struct menu_item drive_items[] = {
    {-155.0F, 0.0F, DLG_START},
    {155.0F, 0.0F, DLG_CANCEL},
};

#if REGION <= REGION_JAPAN
#define DIALOG_FRAME 0x97008740
#define TITLE_FRAME 0x7812b4ff

static const struct menu advertise_menus[] = {
    {MENU_ROW, NULL, &ava_dlg_texlist, file_items, &menu_default_sounds,
     DIALOG_FRAME, DIALOG_FRAME, 320.0F, 365.0F, 20.0F, 568.0F, 80.0F, 1.625F,
     0.8F, 3, 1},
    {MENU_ROW, file_erase_menu_draw, &ava_dlg_texlist, file_erase_items,
     &menu_default_sounds, DIALOG_FRAME, DIALOG_FRAME, 244.0F, 143.0F, 20.0F,
     336.0F, 136.0F, 1.625F, 0.8F, 2, 1},
    {MENU_COLUMN, mode_menu_draw, &ava_title_texlist, mode_items,
     &menu_default_sounds, TITLE_FRAME, TITLE_FRAME, 316.0F, 236.0F, 20.0F,
     232.0F, 200.0F, 0.719F, 0.5F, 4, 4},
    {MENU_COLUMN, trial_menu_draw, &ava_title_texlist, trial_items,
     &menu_default_sounds, TITLE_FRAME, TITLE_FRAME, 316.0F, 236.0F, 20.0F,
     232.0F, 160.0F, 0.719F, 0.5F, 2, 2},
    {MENU_ROW, trial_stage_menu_draw, &ava_dlg_texlist, go_items,
     &menu_default_sounds, DIALOG_FRAME, DIALOG_FRAME, 302.0F, 204.5F, 20.0F,
     568.0F, 88.0F, 1.625F, 0.8F, 2, 1},
    {MENU_ROW, mini_game_menu_draw, &ava_dlg_texlist, go_items,
     &menu_default_sounds, DIALOG_FRAME, DIALOG_FRAME, 302.0F, 204.5F, 20.0F,
     568.0F, 88.0F, 1.625F, 0.8F, 2, 1},
    {MENU_ROW, NULL, &ava_dlg_texlist, story_items, &menu_default_sounds,
     DIALOG_FRAME, DIALOG_FRAME, 302.0F, 182.0F, 20.0F, 568.0F, 80.0F, 1.625F,
     0.8F, 3, 2},
    {MENU_ROW, NULL, &ava_dlg_texlist, story_cleared_items,
     &menu_default_sounds, DIALOG_FRAME, DIALOG_FRAME, 302.0F, 182.0F, 20.0F,
     568.0F, 80.0F, 1.625F, 0.8F, 4, 3},
    {MENU_ROW, NULL, &ava_dlg_texlist, last_story_items, &menu_default_sounds,
     DIALOG_FRAME, DIALOG_FRAME, 302.0F, 182.0F, 20.0F, 568.0F, 80.0F, 1.625F,
     0.8F, 2, 1},
    {MENU_ROW, NULL, &ava_dlg_texlist, last_story_cleared_items,
     &menu_default_sounds, DIALOG_FRAME, DIALOG_FRAME, 302.0F, 182.0F, 20.0F,
     568.0F, 80.0F, 1.625F, 0.8F, 3, 2},
    {MENU_ROW, NULL, &ava_option_texlist, speakers_items, &menu_default_sounds,
     DIALOG_FRAME, DIALOG_FRAME, 320.0F, 365.0F, 20.0F, 568.0F, 80.0F, 1.625F,
     0.8F, 2, 2},
    {MENU_ROW, NULL, &ava_option_texlist, messages_items, &menu_default_sounds,
     DIALOG_FRAME, DIALOG_FRAME, 320.0F, 365.0F, 20.0F, 568.0F, 80.0F, 2.438F,
     0.8F, 2, 2},
    {MENU_COLUMN, NULL, &ava_sndtest_texlist, sound_test_items,
     &menu_default_sounds, 0x7800297c, 0x781864ff, 320.0F, 264.0F, 20.0F,
     352.0F, 336.0F, 0.813F, 0.375F, 8, 7},
    {MENU_ROW, NULL, &ava_dlg_texlist, drive_items, &menu_default_sounds,
     DIALOG_FRAME, DIALOG_FRAME, 320.0F, 360.0F, 20.0F, 568.0F, 80.0F, 1.625F,
     0.8F, 2, 1},
};
#else
/* the menus, by enum advertise_menu */
#define ADVERTISE_MENUS (DRIVE_MENU + 1)
static const struct menu advertise_menus[ADVERTISE_MENUS] = {
    {VALUE_1, NULL, &ava_dlg_texlist, file_items, &menu_default_sounds, VALUE_2,
     VALUE_3, VALUE_4, VALUE_5, VALUE_6, VALUE_7, VALUE_8, VALUE_9, VALUE_10,
     VALUE_11, VALUE_12},
    {VALUE_13, file_erase_menu_draw, &ava_dlg_texlist, file_erase_items,
     &menu_default_sounds, VALUE_14, VALUE_15, VALUE_16, VALUE_17, VALUE_18,
     VALUE_19, VALUE_20, VALUE_21, VALUE_22, VALUE_23, VALUE_24},
    {VALUE_25, mode_menu_draw, &ava_title_texlist, mode_items,
     &menu_default_sounds, VALUE_26, VALUE_27, VALUE_28, VALUE_29, VALUE_30,
     VALUE_31, VALUE_32, VALUE_33, VALUE_34, VALUE_35, VALUE_36},
    {VALUE_37, trial_menu_draw, &ava_title_texlist, trial_items,
     &menu_default_sounds, VALUE_38, VALUE_39, VALUE_40, VALUE_41, VALUE_42,
     VALUE_43, VALUE_44, VALUE_45, VALUE_46, VALUE_47, VALUE_48},
    {VALUE_49, trial_stage_menu_draw, &ava_dlg_texlist, go_items,
     &menu_default_sounds, VALUE_50, VALUE_51, VALUE_52, VALUE_53, VALUE_54,
     VALUE_55, VALUE_56, VALUE_57, VALUE_58, VALUE_59, VALUE_60},
    {VALUE_61, mini_game_menu_draw, &ava_dlg_texlist, go_items,
     &menu_default_sounds, VALUE_62, VALUE_63, VALUE_64, VALUE_65, VALUE_66,
     VALUE_67, VALUE_68, VALUE_69, VALUE_70, VALUE_71, VALUE_72},
    {VALUE_73, NULL, &ava_dlg_texlist, story_items, &menu_default_sounds,
     VALUE_74, VALUE_75, VALUE_76, VALUE_77, VALUE_78, VALUE_79, VALUE_80,
     VALUE_81, VALUE_82, VALUE_83, VALUE_84},
    {VALUE_85, NULL, &ava_dlg_texlist, story_cleared_items,
     &menu_default_sounds, VALUE_86, VALUE_87, VALUE_88, VALUE_89, VALUE_90,
     VALUE_91, VALUE_92, VALUE_93, VALUE_94, VALUE_95, VALUE_96},
    {VALUE_97, NULL, &ava_dlg_texlist, last_story_items, &menu_default_sounds,
     VALUE_98, VALUE_99, VALUE_100, VALUE_101, VALUE_102, VALUE_103, VALUE_104,
     VALUE_105, VALUE_106, VALUE_107, VALUE_108},
    {VALUE_109, NULL, &ava_dlg_texlist, last_story_cleared_items,
     &menu_default_sounds, VALUE_110, VALUE_111, VALUE_112, VALUE_113,
     VALUE_114, VALUE_115, VALUE_116, VALUE_117, VALUE_118, VALUE_119,
     VALUE_120},
    {VALUE_121, NULL, &ava_option_texlist, speakers_items, &menu_default_sounds,
     VALUE_122, VALUE_123, VALUE_124, VALUE_125, VALUE_126, VALUE_127,
     VALUE_128, VALUE_129, VALUE_130, VALUE_131, VALUE_132},
    {VALUE_133, NULL, &ava_option_texlist, messages_items, &menu_default_sounds,
     VALUE_134, VALUE_135, VALUE_136, VALUE_137, VALUE_138, VALUE_139,
     VALUE_140, VALUE_141, VALUE_142, VALUE_143, VALUE_144},
    {VALUE_145, options_voice_menu_draw, &ava_option_texlist,
     voice_language_items, &menu_default_sounds, VALUE_146, VALUE_147,
     VALUE_148, VALUE_149, VALUE_150, VALUE_151, VALUE_152, VALUE_153,
     VALUE_154, VALUE_155, VALUE_156},
    {VALUE_157, options_text_menu_draw, &ava_option_texlist,
     text_language_items, &menu_default_sounds, VALUE_158, VALUE_159, VALUE_160,
     VALUE_161, VALUE_162, VALUE_163, VALUE_164, VALUE_165, VALUE_166,
     VALUE_167, VALUE_168},
    {VALUE_169, tv_setting_draw_note, &tvsetting_texlist, tv_setting_items,
     &menu_default_sounds, VALUE_170, VALUE_171, VALUE_172, VALUE_173,
     VALUE_174, VALUE_175, VALUE_176, VALUE_177, VALUE_178, VALUE_179,
     VALUE_180},
    {VALUE_181, NULL, &ava_sndtest_texlist, sound_test_items,
     &menu_default_sounds, VALUE_182, VALUE_183, VALUE_184, VALUE_185,
     VALUE_186, VALUE_187, VALUE_188, VALUE_189, VALUE_190, VALUE_191,
     VALUE_192},
    {VALUE_193, NULL, &ava_dlg_texlist, drive_items, &menu_default_sounds,
     VALUE_194, VALUE_195, VALUE_196, VALUE_197, VALUE_198, VALUE_199,
     VALUE_200, VALUE_201, VALUE_202, VALUE_203, VALUE_204},
};
#endif

void advertise_menu_popup_default(int menu)
{
    menu_popup_default(&advertise_menus[menu]);
}

/* @hack type: advertise_menu_popup defined old-style. options_run then
 * passes its cursors as ints (MOV R0,R5 at 0x8c906972), and the function
 * narrows the cursor to a Sint8 (MOV.B R0,@(4,R15) at 0x8c903e3c). with a
 * prototype, options_run also keeps each cursor in its frame, runs longer,
 * the functions after it move, and 215 of its 321 words differ */
/* clang-format off */
/* NOLINTNEXTLINE(clang-diagnostic-deprecated-non-prototype) */
void advertise_menu_popup(menu, cursor, disabled)
    int menu;
    Sint8 cursor;
    Sint8 *disabled;
/* clang-format on */
{
    menu_popup(&advertise_menus[menu], cursor, disabled);
}

#if REGION > REGION_JAPAN
void advertise_menu_popup_locked(int menu, Sint8 cursor, Sint8 *disabled,
                                 Sint8 locked)
{
    menu_popup_locked(&advertise_menus[menu], cursor, disabled, locked);
}

void advertise_menu_show_locked(int menu, Sint8 cursor, Sint8 *disabled,
                                Sint8 locked)
{
    menu_show_locked(&advertise_menus[menu], cursor, disabled, locked);
}

#endif
void advertise_menu_show(int menu, Sint8 cursor, Sint8 *disabled)
{
    menu_show(&advertise_menus[menu], cursor, disabled);
}
