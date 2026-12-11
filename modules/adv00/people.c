/* Station Square people and the field's script table */
#include <ninja.h>
#include <sg_xpt.h>

#include "adv00/people.h"
#include "adv00/shadow.h"
#include "collision/collision.h"
#include "draw/draw.h"
#include "draw/model.h"
#include "draw/pose.h"
#include "event/play.h"
#include "event/script.h"
#include "object/common.h"
#include "player/big_kaeru_textures.h"
#include "player/big_models.h"
#include "player/player.h"
#include "player/talk.h"
#include "player/textures.h"
#include "progress/progress.h"
#include "stage/stage.h"
#include "system/frame.h"
#if REGION > REGION_JAPAN
#include "system/language.h"
#endif
#include "system/task.h"
#include "system/texture.h"
#include "system/util.h"

#if REGION <= REGION_JAPAN
#define TEXT_1_LENGTH 40
#define TEXT_2_LENGTH 22
#define TEXT_3_LENGTH 42
#define TEXT_4_LENGTH 53
#define TEXT_5_LENGTH 30
#define TEXT_6_LENGTH 54
#define TEXT_7_LENGTH 30
#define TEXT_8_LENGTH 30
#define TEXT_9_LENGTH 26
#define TEXT_10_LENGTH 73
#define TEXT_11_LENGTH 41
#define TEXT_12_LENGTH 32
#define TEXT_13_LENGTH 59
#define TEXT_14_LENGTH 24
#define TEXT_15_LENGTH 39
#define TEXT_16_LENGTH 39
#define TEXT_17_LENGTH 24
#define TEXT_18_LENGTH 22
#define TEXT_19_LENGTH 16
#define TEXT_20_LENGTH 59
#define TEXT_21_LENGTH 30
#define TEXT_22_LENGTH 16
#define TEXT_23_LENGTH 16
#define TEXT_24_LENGTH 22
#define TEXT_25_LENGTH 43
#define TEXT_26_LENGTH 20
#define TEXT_27_LENGTH 37
#define TEXT_28_LENGTH 28
#define TEXT_29_LENGTH 49
#define TEXT_30_LENGTH 49
#define TEXT_31_LENGTH 41
#define TEXT_32_LENGTH 43
#define TEXT_33_LENGTH 53
#define TEXT_34_LENGTH 38
#define TEXT_35_LENGTH 29
#define TEXT_36_LENGTH 45
#define TEXT_37_LENGTH 50
#define TEXT_38_LENGTH 63
#define TEXT_39_LENGTH 51
#define TEXT_40_LENGTH 43
#define TEXT_41_LENGTH 41
#define TEXT_42_LENGTH 53
#define TEXT_43_LENGTH 49
#define TEXT_44_LENGTH 61
#define TEXT_45_LENGTH 49
#define TEXT_46_LENGTH 61
#include "adv00/people/text.inc"
#else
#define TEXT_1_LENGTH 41
#define TEXT_2_LENGTH 23
#define TEXT_3_LENGTH 43
#define TEXT_4_LENGTH 54
#define TEXT_5_LENGTH 31
#define TEXT_6_LENGTH 55
#define TEXT_7_LENGTH 31
#define TEXT_8_LENGTH 31
#define TEXT_9_LENGTH 27
#define TEXT_10_LENGTH 74
#define TEXT_11_LENGTH 42
#define TEXT_12_LENGTH 33
#define TEXT_13_LENGTH 60
#define TEXT_14_LENGTH 25
#define TEXT_15_LENGTH 40
#define TEXT_16_LENGTH 40
#define TEXT_17_LENGTH 25
#define TEXT_18_LENGTH 23
#define TEXT_19_LENGTH 17
#define TEXT_20_LENGTH 60
#define TEXT_21_LENGTH 31
#define TEXT_22_LENGTH 17
#define TEXT_23_LENGTH 17
#define TEXT_24_LENGTH 23
#define TEXT_25_LENGTH 44
#define TEXT_26_LENGTH 21
#define TEXT_27_LENGTH 38
#define TEXT_28_LENGTH 29
#define TEXT_29_LENGTH 48
#define TEXT_30_LENGTH 48
#define TEXT_31_LENGTH 40
#define TEXT_32_LENGTH 42
#define TEXT_33_LENGTH 52
#define TEXT_34_LENGTH 38
#define TEXT_35_LENGTH 29
#define TEXT_36_LENGTH 44
#define TEXT_37_LENGTH 50
#define TEXT_38_LENGTH 62
#define TEXT_39_LENGTH 50
#define TEXT_40_LENGTH 42
#define TEXT_41_LENGTH 40
#define TEXT_42_LENGTH 50
#define TEXT_43_LENGTH 48
#define TEXT_44_LENGTH 60
#define TEXT_45_LENGTH 50
#define TEXT_46_LENGTH 62
#define TEXT_47_LENGTH 23
#define TEXT_48_LENGTH 10
#define TEXT_49_LENGTH 64
#define TEXT_50_LENGTH 61
#define TEXT_51_LENGTH 8
#define TEXT_52_LENGTH 38
#define TEXT_53_LENGTH 41
#define TEXT_54_LENGTH 25
#define TEXT_55_LENGTH 43
#define TEXT_56_LENGTH 26
#define TEXT_57_LENGTH 68
#define TEXT_58_LENGTH 36
#define TEXT_59_LENGTH 48
#define TEXT_60_LENGTH 23
#define TEXT_61_LENGTH 47
#define TEXT_62_LENGTH 49
#define TEXT_63_LENGTH 24
#define TEXT_64_LENGTH 21
#define TEXT_65_LENGTH 39
#define TEXT_66_LENGTH 35
#define TEXT_67_LENGTH 26
#define TEXT_68_LENGTH 13
#define TEXT_69_LENGTH 27
#define TEXT_70_LENGTH 31
#define TEXT_71_LENGTH 31
#define TEXT_72_LENGTH 33
#define TEXT_73_LENGTH 32
#define TEXT_74_LENGTH 25
#define TEXT_75_LENGTH 36
#define TEXT_76_LENGTH 50
#define TEXT_77_LENGTH 76
#define TEXT_78_LENGTH 45
#define TEXT_79_LENGTH 39
#define TEXT_80_LENGTH 39
#define TEXT_81_LENGTH 36
#define TEXT_82_LENGTH 55
#define TEXT_83_LENGTH 46
#define TEXT_84_LENGTH 60
#define TEXT_85_LENGTH 52
#define TEXT_86_LENGTH 46
#define TEXT_87_LENGTH 54
#define TEXT_88_LENGTH 60
#define TEXT_89_LENGTH 55
#define TEXT_90_LENGTH 52
#define TEXT_91_LENGTH 63
#define TEXT_92_LENGTH 18
#define TEXT_93_LENGTH 61
#define TEXT_94_LENGTH 53
#define TEXT_95_LENGTH 8
#define TEXT_96_LENGTH 40
#define TEXT_97_LENGTH 37
#define TEXT_98_LENGTH 26
#define TEXT_99_LENGTH 61
#define TEXT_100_LENGTH 40
#define TEXT_101_LENGTH 72
#define TEXT_102_LENGTH 46
#define TEXT_103_LENGTH 60
#define TEXT_104_LENGTH 57
#define TEXT_105_LENGTH 21
#define TEXT_106_LENGTH 64
#define TEXT_107_LENGTH 56
#define TEXT_108_LENGTH 55
#define TEXT_109_LENGTH 25
#define TEXT_110_LENGTH 24
#define TEXT_111_LENGTH 42
#define TEXT_112_LENGTH 42
#define TEXT_113_LENGTH 45
#define TEXT_114_LENGTH 27
#define TEXT_115_LENGTH 20
#define TEXT_116_LENGTH 27
#define TEXT_117_LENGTH 35
#define TEXT_118_LENGTH 35
#define TEXT_119_LENGTH 39
#define TEXT_120_LENGTH 30
#define TEXT_121_LENGTH 34
#define TEXT_122_LENGTH 56
#define TEXT_123_LENGTH 56
#define TEXT_124_LENGTH 49
#define TEXT_125_LENGTH 42
#define TEXT_126_LENGTH 38
#define TEXT_127_LENGTH 42
#define TEXT_128_LENGTH 59
#define TEXT_129_LENGTH 52
#define TEXT_130_LENGTH 63
#define TEXT_131_LENGTH 50
#define TEXT_132_LENGTH 49
#define TEXT_133_LENGTH 41
#define TEXT_134_LENGTH 58
#define TEXT_135_LENGTH 66
#define TEXT_136_LENGTH 75
#define TEXT_137_LENGTH 70
#define TEXT_138_LENGTH 71
#define TEXT_139_LENGTH 71
#define TEXT_140_LENGTH 65
#define TEXT_141_LENGTH 54
#define TEXT_142_LENGTH 23
#define TEXT_143_LENGTH 9
#define TEXT_144_LENGTH 64
#define TEXT_145_LENGTH 66
#define TEXT_146_LENGTH 11
#define TEXT_147_LENGTH 35
#define TEXT_148_LENGTH 37
#define TEXT_149_LENGTH 43
#define TEXT_150_LENGTH 29
#define TEXT_151_LENGTH 37
#define TEXT_152_LENGTH 27
#define TEXT_153_LENGTH 27
#define TEXT_154_LENGTH 57
#define TEXT_155_LENGTH 38
#define TEXT_156_LENGTH 57
#define TEXT_157_LENGTH 43
#define TEXT_158_LENGTH 24
#define TEXT_159_LENGTH 47
#define TEXT_160_LENGTH 23
#define TEXT_161_LENGTH 43
#define TEXT_162_LENGTH 54
#define TEXT_163_LENGTH 28
#define TEXT_164_LENGTH 27
#define TEXT_165_LENGTH 50
#define TEXT_166_LENGTH 37
#define TEXT_167_LENGTH 30
#define TEXT_168_LENGTH 18
#define TEXT_169_LENGTH 23
#define TEXT_170_LENGTH 36
#define TEXT_171_LENGTH 41
#define TEXT_172_LENGTH 37
#define TEXT_173_LENGTH 34
#define TEXT_174_LENGTH 25
#define TEXT_175_LENGTH 29
#define TEXT_176_LENGTH 46
#define TEXT_177_LENGTH 51
#define TEXT_178_LENGTH 34
#define TEXT_179_LENGTH 38
#define TEXT_180_LENGTH 27
#define TEXT_181_LENGTH 28
#define TEXT_182_LENGTH 57
#define TEXT_183_LENGTH 49
#define TEXT_184_LENGTH 64
#define TEXT_185_LENGTH 41
#define TEXT_186_LENGTH 49
#define TEXT_187_LENGTH 48
#define TEXT_188_LENGTH 65
#define TEXT_189_LENGTH 45
#define TEXT_190_LENGTH 53
#define TEXT_191_LENGTH 59
#define TEXT_192_LENGTH 20
#define TEXT_193_LENGTH 59
#define TEXT_194_LENGTH 60
#define TEXT_195_LENGTH 20
#define TEXT_196_LENGTH 43
#define TEXT_197_LENGTH 48
#define TEXT_198_LENGTH 28
#define TEXT_199_LENGTH 45
#define TEXT_200_LENGTH 29
#define TEXT_201_LENGTH 63
#define TEXT_202_LENGTH 55
#define TEXT_203_LENGTH 43
#define TEXT_204_LENGTH 62
#define TEXT_205_LENGTH 51
#define TEXT_206_LENGTH 22
#define TEXT_207_LENGTH 49
#define TEXT_208_LENGTH 55
#define TEXT_209_LENGTH 27
#define TEXT_210_LENGTH 26
#define TEXT_211_LENGTH 49
#define TEXT_212_LENGTH 53
#define TEXT_213_LENGTH 54
#define TEXT_214_LENGTH 33
#define TEXT_215_LENGTH 20
#define TEXT_216_LENGTH 21
#define TEXT_217_LENGTH 43
#define TEXT_218_LENGTH 42
#define TEXT_219_LENGTH 41
#define TEXT_220_LENGTH 44
#define TEXT_221_LENGTH 43
#define TEXT_222_LENGTH 24
#define TEXT_223_LENGTH 34
#define TEXT_224_LENGTH 54
#define TEXT_225_LENGTH 62
#define TEXT_226_LENGTH 48
#define TEXT_227_LENGTH 45
#define TEXT_228_LENGTH 33
#define TEXT_229_LENGTH 41
#define TEXT_230_LENGTH 59
#define TEXT_231_LENGTH 53
#define TEXT_232_LENGTH 43
#define TEXT_233_LENGTH 65
#define TEXT_234_LENGTH 42
#define TEXT_235_LENGTH 42
#define TEXT_236_LENGTH 48
#define TEXT_237_LENGTH 63
#define TEXT_238_LENGTH 61
#define TEXT_239_LENGTH 62
#define TEXT_240_LENGTH 42
#define TEXT_241_LENGTH 46
#define TEXT_242_LENGTH 56
#define TEXT_243_LENGTH 61
#define TEXT_244_LENGTH 58
#include "adv00/people/text.inc"
#include "adv00/people/values.inc"
#endif

extern NJS_ACTION sonic_stand_action;
extern NJS_ACTION tails_stand_action;
extern NJS_ACTION knuckles_stand_action;
extern NJS_ACTION amy_stand_action;
extern NJS_ACTION e102_stand_action;
extern NJS_ACTION eggman_stand_action;
/* the frog's action */
extern NJS_ACTION dat_8c58332c;
/* Sonic's and Tails' actions low to the ground */
extern NJS_ACTION dat_0cb2decc;
extern NJS_ACTION dat_0cb2e680;
/* the welds of Big's model */
extern struct weld dat_0cb2e6e8[];

/* the most people station_square_people_place places at once */
#define PEOPLE_MAX 3

/* the indexes of people_kinds. the low kinds show Sonic and Tails low to the
 * ground */
enum person_kind_index {
    PERSON_SONIC,
    PERSON_TAILS,
    PERSON_KNUCKLES,
    PERSON_AMY,
    PERSON_E102,
    PERSON_BIG,
    PERSON_FROG, /* the only kind drawn turned about z */
    PERSON_SONIC_LOW,
    PERSON_TAILS_LOW,
    PERSON_EGGMAN
};

/* a person's talk reaches TALK_REACH past its shape's radius, and talk_add
 * adds player 0's radius to that */
#define TALK_REACH 20.0F

/* the matrices welds_pose takes: both welded nodes' matrices, then their
 * inverses */
#define WELD_MATRICES 4

/* the radius draw_in_view tests a person's position by */
#define VIEW_RADIUS 15.0F

/* a kind of person: how it looks, its shape, and where player 0 looks during
 * a talk */
struct person_kind {
    /* the character whose textures texture_load_character loads: Big's for
     * the frog, whose texlist loads with his */
    int character;
    NJS_TEXLIST *texlist;
    NJS_ACTION *action;
    Float lift; /* how far above pos the model is drawn */
    Float eye; /* how far above pos player 0 looks during a talk */
    struct collision_shape shape;
    struct weld *welds; /* an array ended by a weld with a null base, or NULL */
    Uint32 last_node; /* the last node welds_pose poses, counted from 0 */
};

/* where an act places a person. the person is placed only when its row's
 * script passes, and it speaks the pages the script picks */
struct person_spot {
    NJS_POINT3 pos;
    Sint16 ang_y;
    Sint8 row; /* in station_square_script_table */
    Sint8 kind; /* a person_kind_index */
};

struct person_list {
    const struct person_spot *spots;
    int count;
};

/* a person's task work, which the task holds in place of a task_work. each
 * member the two share lies at the same offset in both */
struct person_work {
    Sint8 mode;
    Sint8 submode;
    Uint8 id;
    /* 1 while the person's message shows, as message_set_shown sets it */
    Uint8 shown;
    Sint16 flags;
    Sint16 kind; /* a person_kind_index */
    Float frame; /* the action's frame */
    /* TRUE once player 0 starts talking to the person. person_step clears it
     * as it starts the person's message */
    Bool talking;
    /* WELD_MATRICES matrices for welds_pose, for a kind with welds */
    NJS_MATRIX *weld_matrices;
    int slot; /* the person's index in people[] */
    Angle ang_y;
    Angle ang_z; /* the frog's turn about z, left 0 from the cleared work */
    NJS_POINT3 pos;
    Uint8 unk_2c[4];
    struct script_pages *pick; /* what the person's row last picked */
    int row; /* in station_square_script_table */
    struct collision_work *collision;
    struct event_work *event;
};

#define PERSON(task) ((struct person_work *)(task)->work)

/* a person kind's shape: a capsule or a sphere, centered y above the person.
 * the person's angles don't turn it. it pushes players and objects, and
 * players can't push it. a player it pushes back doesn't start to push
 * against it */
/* clang-format off */
#define PERSON_SHAPE(shape_kind, y, radius, size_y)                            \
    {(shape_kind) | SHAPE_NO_PUSH | SHAPE_UNTURNED, 0,                         \
     PUSH_PLAYERS | PUSH_OBJECTS | PUSH_FIRM(PUSH_PLAYERS),                    \
     {0.0F, (y), 0.0F}, (radius), (size_y), 0.0F, {0}, 0, NULL}
/* clang-format on */

static void person_init(struct task *task);
static void person_start(struct task *task);
static void person_animate(struct task *task);
static void person_listen(struct task *task);
static void person_step(struct task *task);
static void person_draw(struct task *task);
static void person_destroy(struct task *task);
static void welds_save(struct weld *weld);
static void welds_pose(NJS_ACTION *action, struct weld *weld,
                       NJS_MATRIX *matrices, Uint32 last_node, Float frame);
static void welds_restore(struct weld *weld);

/* the kinds, by person_kind_index */
static const struct person_kind people_kinds[10] = {
    {CHARACTER_SONIC, &sonic_texlist, &sonic_stand_action, 5.4F, 7.0F,
     PERSON_SHAPE(SHAPE_CAPSULE, 5.0F, 4.0F, 3.0F), NULL, 0},
    {CHARACTER_TAILS, &tails_texlist, &tails_stand_action, 4.5F, 6.0F,
     PERSON_SHAPE(SHAPE_CAPSULE, 4.5F, 3.0F, 3.0F), NULL, 0},
    {CHARACTER_KNUCKLES, &knuckles_texlist, &knuckles_stand_action, 5.7F, 9.0F,
     PERSON_SHAPE(SHAPE_CAPSULE, 5.7F, 4.0F, 3.7F), NULL, 0},
    {CHARACTER_AMY, &amy_texlist, &amy_stand_action, 5.0F, 7.0F,
     PERSON_SHAPE(SHAPE_CAPSULE, 5.0F, 3.0F, 3.5F), NULL, 0},
    {CHARACTER_E102, &e102_texlist, &e102_stand_action, 14.0F, 20.0F,
     PERSON_SHAPE(SHAPE_CAPSULE, 10.5F, 8.0F, 6.5F), NULL, 0},
    {CHARACTER_BIG, &big_texlist, &big_stand_action, 8.0F, 15.0F,
     PERSON_SHAPE(SHAPE_CAPSULE, 8.5F, 9.0F, 4.0F), dat_0cb2e6e8, 73},
    {CHARACTER_BIG, &big_kaeru_texlist, &dat_8c58332c, 1.6F, 1.6F,
     PERSON_SHAPE(SHAPE_SPHERE, 3.0F, 3.0F, 0.0F), NULL, 0},
    {CHARACTER_SONIC, &sonic_texlist, &dat_0cb2decc, 5.4F, 2.5F,
     PERSON_SHAPE(SHAPE_SPHERE, 2.5F, 4.0F, 0.0F), NULL, 0},
    {CHARACTER_TAILS, &tails_texlist, &dat_0cb2e680, 4.5F, 2.5F,
     PERSON_SHAPE(SHAPE_SPHERE, 2.5F, 3.0F, 0.0F), NULL, 0},
    {CHARACTER_EGGMAN, &eggman_texlist, &eggman_stand_action, 8.6F, 7.0F,
     PERSON_SHAPE(SHAPE_CAPSULE, 7.5F, 5.0F, 5.0F), NULL, 0},
};

/* clang-format off */
#if REGION > REGION_JAPAN
/* each row's runs of pages in each text language, before the rest, as
 * US lays them out. a page's steps are the disc's, in values.inc */
static const struct script_page station_square_japanese_runs_0[6] = {
    {TEXT_1, VALUE_1},
    {NULL, 0},
    {TEXT_1, VALUE_2},
    {NULL, 0},
    {TEXT_1, VALUE_3},
    {NULL, 0},
};
static const struct script_page station_square_japanese_runs_2[2] = {
    {TEXT_2, VALUE_4},
    {NULL, 0},
};
static const struct script_page station_square_japanese_runs_3[2] = {
    {TEXT_3, VALUE_5},
    {NULL, 0},
};
static const struct script_page station_square_japanese_runs_4[2] = {
    {TEXT_4, VALUE_6},
    {NULL, 0},
};
static const struct script_page station_square_japanese_runs_6[2] = {
    {TEXT_1, VALUE_7},
    {NULL, 0},
};
static const struct script_page station_square_japanese_runs_8[2] = {
    {TEXT_5, VALUE_8},
    {NULL, 0},
};
static const struct script_page station_square_japanese_runs_9[2] = {
    {TEXT_5, VALUE_9},
    {NULL, 0},
};
static const struct script_page station_square_japanese_runs_10[2] = {
    {TEXT_6, VALUE_10},
    {NULL, 0},
};
static const struct script_page station_square_japanese_runs_12[32] = {
    {TEXT_7, VALUE_11},
    {NULL, 0},
    {TEXT_8, VALUE_12},
    {TEXT_9, VALUE_13},
    {NULL, 0},
    {TEXT_7, VALUE_14},
    {NULL, 0},
    {TEXT_10, VALUE_15},
    {NULL, 0},
    {TEXT_11, VALUE_16},
    {NULL, 0},
    {TEXT_7, VALUE_17},
    {NULL, 0},
    {TEXT_10, VALUE_18},
    {NULL, 0},
    {TEXT_11, VALUE_19},
    {NULL, 0},
    {TEXT_12, VALUE_20},
    {NULL, 0},
    {TEXT_8, VALUE_21},
    {TEXT_9, VALUE_22},
    {NULL, 0},
    {TEXT_7, VALUE_23},
    {NULL, 0},
    {TEXT_11, VALUE_24},
    {NULL, 0},
    {TEXT_7, VALUE_25},
    {NULL, 0},
    {TEXT_10, VALUE_26},
    {NULL, 0},
    {TEXT_11, VALUE_27},
    {NULL, 0},
};
static const struct script_page station_square_japanese_runs_13[24] = {
    {TEXT_13, VALUE_28},
    {NULL, 0},
    {TEXT_14, VALUE_29},
    {NULL, 0},
    {TEXT_15, VALUE_30},
    {NULL, 0},
    {TEXT_13, VALUE_31},
    {NULL, 0},
    {TEXT_14, VALUE_32},
    {NULL, 0},
    {TEXT_15, VALUE_33},
    {NULL, 0},
    {TEXT_13, VALUE_34},
    {NULL, 0},
    {TEXT_14, VALUE_35},
    {NULL, 0},
    {TEXT_15, VALUE_36},
    {NULL, 0},
    {TEXT_13, VALUE_37},
    {NULL, 0},
    {TEXT_16, VALUE_38},
    {NULL, 0},
    {TEXT_16, VALUE_39},
    {NULL, 0},
};
static const struct script_page station_square_japanese_runs_14[21] = {
    {TEXT_17, VALUE_40},
    {NULL, 0},
    {TEXT_18, VALUE_41},
    {TEXT_19, VALUE_42},
    {NULL, 0},
    {TEXT_17, VALUE_43},
    {NULL, 0},
    {TEXT_18, VALUE_44},
    {TEXT_19, VALUE_45},
    {NULL, 0},
    {TEXT_17, VALUE_46},
    {NULL, 0},
    {TEXT_18, VALUE_47},
    {TEXT_19, VALUE_48},
    {NULL, 0},
    {TEXT_20, VALUE_49},
    {NULL, 0},
    {TEXT_20, VALUE_50},
    {NULL, 0},
    {TEXT_20, VALUE_51},
    {NULL, 0},
};
static const struct script_page station_square_japanese_runs_15[12] = {
    {TEXT_21, VALUE_52},
    {NULL, 0},
    {TEXT_22, VALUE_53},
    {NULL, 0},
    {TEXT_22, VALUE_54},
    {NULL, 0},
    {TEXT_22, VALUE_55},
    {NULL, 0},
    {TEXT_21, VALUE_56},
    {NULL, 0},
    {TEXT_23, VALUE_57},
    {NULL, 0},
};
static const struct script_page station_square_japanese_runs_16[16] = {
    {TEXT_24, VALUE_58},
    {NULL, 0},
    {TEXT_25, VALUE_59},
    {NULL, 0},
    {TEXT_26, VALUE_60},
    {NULL, 0},
    {TEXT_27, VALUE_61},
    {NULL, 0},
    {TEXT_27, VALUE_62},
    {NULL, 0},
    {TEXT_27, VALUE_63},
    {NULL, 0},
    {TEXT_27, VALUE_64},
    {NULL, 0},
    {TEXT_27, VALUE_65},
    {NULL, 0},
};
static const struct script_page station_square_japanese_runs_17[2] = {
    {TEXT_28, VALUE_66},
    {NULL, 0},
};
static const struct script_page station_square_japanese_runs_18[62] = {
    {TEXT_29, VALUE_67},
    {NULL, 0},
    {TEXT_30, VALUE_68},
    {NULL, 0},
    {TEXT_31, VALUE_69},
    {NULL, 0},
    {TEXT_32, VALUE_70},
    {NULL, 0},
    {TEXT_33, VALUE_71},
    {NULL, 0},
    {TEXT_30, VALUE_72},
    {NULL, 0},
    {TEXT_34, VALUE_73},
    {NULL, 0},
    {TEXT_35, VALUE_74},
    {NULL, 0},
    {TEXT_36, VALUE_75},
    {NULL, 0},
    {TEXT_37, VALUE_76},
    {NULL, 0},
    {TEXT_30, VALUE_77},
    {NULL, 0},
    {TEXT_30, VALUE_78},
    {NULL, 0},
    {TEXT_32, VALUE_79},
    {NULL, 0},
    {TEXT_33, VALUE_80},
    {NULL, 0},
    {TEXT_30, VALUE_81},
    {NULL, 0},
    {TEXT_38, VALUE_82},
    {NULL, 0},
    {TEXT_39, VALUE_83},
    {NULL, 0},
    {TEXT_40, VALUE_84},
    {NULL, 0},
    {TEXT_35, VALUE_85},
    {NULL, 0},
    {TEXT_30, VALUE_86},
    {NULL, 0},
    {TEXT_41, VALUE_87},
    {NULL, 0},
    {TEXT_42, VALUE_88},
    {NULL, 0},
    {TEXT_30, VALUE_89},
    {NULL, 0},
    {TEXT_43, VALUE_90},
    {NULL, 0},
    {TEXT_31, VALUE_91},
    {NULL, 0},
    {TEXT_33, VALUE_92},
    {NULL, 0},
    {TEXT_30, VALUE_93},
    {NULL, 0},
    {TEXT_44, VALUE_94},
    {NULL, 0},
    {TEXT_44, VALUE_95},
    {NULL, 0},
    {TEXT_30, VALUE_96},
    {NULL, 0},
    {TEXT_43, VALUE_97},
    {NULL, 0},
};
static const struct script_page station_square_japanese_runs_19[3] = {
    {TEXT_45, VALUE_98},
    {TEXT_46, VALUE_99},
    {NULL, 0},
};
static const struct script_page station_square_english_runs_0[6] = {
    {TEXT_47, VALUE_100},
    {NULL, 0},
    {TEXT_47, VALUE_101},
    {NULL, 0},
    {TEXT_47, VALUE_102},
    {NULL, 0},
};
static const struct script_page station_square_english_runs_2[2] = {
    {TEXT_48, VALUE_103},
    {NULL, 0},
};
static const struct script_page station_square_english_runs_3[2] = {
    {TEXT_49, VALUE_104},
    {NULL, 0},
};
static const struct script_page station_square_english_runs_4[2] = {
    {TEXT_50, VALUE_105},
    {NULL, 0},
};
static const struct script_page station_square_english_runs_6[2] = {
    {TEXT_47, VALUE_106},
    {NULL, 0},
};
static const struct script_page station_square_english_runs_8[3] = {
    {TEXT_51, VALUE_107},
    {TEXT_52, VALUE_108},
    {NULL, 0},
};
static const struct script_page station_square_english_runs_9[3] = {
    {TEXT_51, VALUE_109},
    {TEXT_52, VALUE_110},
    {NULL, 0},
};
static const struct script_page station_square_english_runs_10[2] = {
    {TEXT_53, VALUE_111},
    {NULL, 0},
};
static const struct script_page station_square_english_runs_12[32] = {
    {TEXT_54, VALUE_112},
    {NULL, 0},
    {TEXT_55, VALUE_113},
    {TEXT_56, VALUE_114},
    {NULL, 0},
    {TEXT_54, VALUE_115},
    {NULL, 0},
    {TEXT_57, VALUE_116},
    {NULL, 0},
    {TEXT_58, VALUE_117},
    {NULL, 0},
    {TEXT_54, VALUE_118},
    {NULL, 0},
    {TEXT_57, VALUE_119},
    {NULL, 0},
    {TEXT_58, VALUE_120},
    {NULL, 0},
    {TEXT_54, VALUE_121},
    {NULL, 0},
    {TEXT_55, VALUE_122},
    {TEXT_56, VALUE_123},
    {NULL, 0},
    {TEXT_54, VALUE_124},
    {NULL, 0},
    {TEXT_58, VALUE_125},
    {NULL, 0},
    {TEXT_54, VALUE_126},
    {NULL, 0},
    {TEXT_57, VALUE_127},
    {NULL, 0},
    {TEXT_58, VALUE_128},
    {NULL, 0},
};
static const struct script_page station_square_english_runs_13[24] = {
    {TEXT_59, VALUE_129},
    {NULL, 0},
    {TEXT_60, VALUE_130},
    {NULL, 0},
    {TEXT_61, VALUE_131},
    {NULL, 0},
    {TEXT_59, VALUE_132},
    {NULL, 0},
    {TEXT_60, VALUE_133},
    {NULL, 0},
    {TEXT_61, VALUE_134},
    {NULL, 0},
    {TEXT_59, VALUE_135},
    {NULL, 0},
    {TEXT_60, VALUE_136},
    {NULL, 0},
    {TEXT_61, VALUE_137},
    {NULL, 0},
    {TEXT_59, VALUE_138},
    {NULL, 0},
    {TEXT_62, VALUE_139},
    {NULL, 0},
    {TEXT_62, VALUE_140},
    {NULL, 0},
};
static const struct script_page station_square_english_runs_14[21] = {
    {TEXT_63, VALUE_141},
    {NULL, 0},
    {TEXT_64, VALUE_142},
    {TEXT_65, VALUE_143},
    {NULL, 0},
    {TEXT_63, VALUE_144},
    {NULL, 0},
    {TEXT_64, VALUE_145},
    {TEXT_65, VALUE_146},
    {NULL, 0},
    {TEXT_63, VALUE_147},
    {NULL, 0},
    {TEXT_64, VALUE_148},
    {TEXT_65, VALUE_149},
    {NULL, 0},
    {TEXT_66, VALUE_150},
    {NULL, 0},
    {TEXT_66, VALUE_151},
    {NULL, 0},
    {TEXT_66, VALUE_152},
    {NULL, 0},
};
static const struct script_page station_square_english_runs_15[12] = {
    {TEXT_67, VALUE_153},
    {NULL, 0},
    {TEXT_68, VALUE_154},
    {NULL, 0},
    {TEXT_68, VALUE_155},
    {NULL, 0},
    {TEXT_68, VALUE_156},
    {NULL, 0},
    {TEXT_67, VALUE_157},
    {NULL, 0},
    {TEXT_69, VALUE_158},
    {NULL, 0},
};
static const struct script_page station_square_english_runs_16[16] = {
    {TEXT_70, VALUE_159},
    {NULL, 0},
    {TEXT_71, VALUE_160},
    {NULL, 0},
    {TEXT_72, VALUE_161},
    {NULL, 0},
    {TEXT_73, VALUE_162},
    {NULL, 0},
    {TEXT_73, VALUE_163},
    {NULL, 0},
    {TEXT_73, VALUE_164},
    {NULL, 0},
    {TEXT_73, VALUE_165},
    {NULL, 0},
    {TEXT_73, VALUE_166},
    {NULL, 0},
};
static const struct script_page station_square_english_runs_17[2] = {
    {TEXT_74, VALUE_167},
    {NULL, 0},
};
static const struct script_page station_square_english_runs_18[62] = {
    {TEXT_75, VALUE_168},
    {NULL, 0},
    {TEXT_76, VALUE_169},
    {NULL, 0},
    {TEXT_77, VALUE_170},
    {NULL, 0},
    {TEXT_78, VALUE_171},
    {NULL, 0},
    {TEXT_79, VALUE_172},
    {NULL, 0},
    {TEXT_76, VALUE_173},
    {NULL, 0},
    {TEXT_80, VALUE_174},
    {NULL, 0},
    {TEXT_81, VALUE_175},
    {NULL, 0},
    {TEXT_82, VALUE_176},
    {NULL, 0},
    {TEXT_83, VALUE_177},
    {NULL, 0},
    {TEXT_76, VALUE_178},
    {NULL, 0},
    {TEXT_76, VALUE_179},
    {NULL, 0},
    {TEXT_78, VALUE_180},
    {NULL, 0},
    {TEXT_79, VALUE_181},
    {NULL, 0},
    {TEXT_76, VALUE_182},
    {NULL, 0},
    {TEXT_84, VALUE_183},
    {NULL, 0},
    {TEXT_85, VALUE_184},
    {NULL, 0},
    {TEXT_78, VALUE_185},
    {NULL, 0},
    {TEXT_81, VALUE_186},
    {NULL, 0},
    {TEXT_76, VALUE_187},
    {NULL, 0},
    {TEXT_86, VALUE_188},
    {NULL, 0},
    {TEXT_87, VALUE_189},
    {NULL, 0},
    {TEXT_76, VALUE_190},
    {NULL, 0},
    {TEXT_88, VALUE_191},
    {NULL, 0},
    {TEXT_77, VALUE_192},
    {NULL, 0},
    {TEXT_79, VALUE_193},
    {NULL, 0},
    {TEXT_76, VALUE_194},
    {NULL, 0},
    {TEXT_89, VALUE_195},
    {NULL, 0},
    {TEXT_89, VALUE_196},
    {NULL, 0},
    {TEXT_76, VALUE_197},
    {NULL, 0},
    {TEXT_88, VALUE_198},
    {NULL, 0},
};
static const struct script_page station_square_english_runs_19[3] = {
    {TEXT_90, VALUE_199},
    {TEXT_91, VALUE_200},
    {NULL, 0},
};
static const struct script_page station_square_french_runs_0[6] = {
    {TEXT_92, VALUE_201},
    {NULL, 0},
    {TEXT_92, VALUE_202},
    {NULL, 0},
    {TEXT_92, VALUE_203},
    {NULL, 0},
};
static const struct script_page station_square_french_runs_2[2] = {
    {TEXT_48, VALUE_204},
    {NULL, 0},
};
static const struct script_page station_square_french_runs_3[2] = {
    {TEXT_93, VALUE_205},
    {NULL, 0},
};
static const struct script_page station_square_french_runs_4[2] = {
    {TEXT_94, VALUE_206},
    {NULL, 0},
};
static const struct script_page station_square_french_runs_6[2] = {
    {TEXT_92, VALUE_207},
    {NULL, 0},
};
static const struct script_page station_square_french_runs_8[3] = {
    {TEXT_95, VALUE_208},
    {TEXT_96, VALUE_209},
    {NULL, 0},
};
static const struct script_page station_square_french_runs_9[3] = {
    {TEXT_95, VALUE_210},
    {TEXT_96, VALUE_211},
    {NULL, 0},
};
static const struct script_page station_square_french_runs_10[2] = {
    {TEXT_97, VALUE_212},
    {NULL, 0},
};
static const struct script_page station_square_french_runs_12[32] = {
    {TEXT_98, VALUE_213},
    {NULL, 0},
    {TEXT_99, VALUE_214},
    {TEXT_100, VALUE_215},
    {NULL, 0},
    {TEXT_98, VALUE_216},
    {NULL, 0},
    {TEXT_101, VALUE_217},
    {NULL, 0},
    {TEXT_102, VALUE_218},
    {NULL, 0},
    {TEXT_98, VALUE_219},
    {NULL, 0},
    {TEXT_101, VALUE_220},
    {NULL, 0},
    {TEXT_102, VALUE_221},
    {NULL, 0},
    {TEXT_98, VALUE_222},
    {NULL, 0},
    {TEXT_103, VALUE_223},
    {TEXT_100, VALUE_224},
    {NULL, 0},
    {TEXT_98, VALUE_225},
    {NULL, 0},
    {TEXT_102, VALUE_226},
    {NULL, 0},
    {TEXT_98, VALUE_227},
    {NULL, 0},
    {TEXT_101, VALUE_228},
    {NULL, 0},
    {TEXT_102, VALUE_229},
    {NULL, 0},
};
static const struct script_page station_square_french_runs_13[24] = {
    {TEXT_104, VALUE_230},
    {NULL, 0},
    {TEXT_105, VALUE_231},
    {NULL, 0},
    {TEXT_106, VALUE_232},
    {NULL, 0},
    {TEXT_107, VALUE_233},
    {NULL, 0},
    {TEXT_105, VALUE_234},
    {NULL, 0},
    {TEXT_106, VALUE_235},
    {NULL, 0},
    {TEXT_107, VALUE_236},
    {NULL, 0},
    {TEXT_105, VALUE_237},
    {NULL, 0},
    {TEXT_106, VALUE_238},
    {NULL, 0},
    {TEXT_107, VALUE_239},
    {NULL, 0},
    {TEXT_108, VALUE_240},
    {NULL, 0},
    {TEXT_108, VALUE_241},
    {NULL, 0},
};
static const struct script_page station_square_french_runs_14[21] = {
    {TEXT_109, VALUE_242},
    {NULL, 0},
    {TEXT_110, VALUE_243},
    {TEXT_111, VALUE_244},
    {NULL, 0},
    {TEXT_109, VALUE_245},
    {NULL, 0},
    {TEXT_110, VALUE_246},
    {TEXT_112, VALUE_247},
    {NULL, 0},
    {TEXT_109, VALUE_248},
    {NULL, 0},
    {TEXT_110, VALUE_249},
    {TEXT_111, VALUE_250},
    {NULL, 0},
    {TEXT_113, VALUE_251},
    {NULL, 0},
    {TEXT_113, VALUE_252},
    {NULL, 0},
    {TEXT_113, VALUE_253},
    {NULL, 0},
};
static const struct script_page station_square_french_runs_15[12] = {
    {TEXT_114, VALUE_254},
    {NULL, 0},
    {TEXT_115, VALUE_255},
    {NULL, 0},
    {TEXT_115, VALUE_256},
    {NULL, 0},
    {TEXT_115, VALUE_257},
    {NULL, 0},
    {TEXT_114, VALUE_258},
    {NULL, 0},
    {TEXT_116, VALUE_259},
    {NULL, 0},
};
static const struct script_page station_square_french_runs_16[16] = {
    {TEXT_117, VALUE_260},
    {NULL, 0},
    {TEXT_118, VALUE_261},
    {NULL, 0},
    {TEXT_119, VALUE_262},
    {NULL, 0},
    {TEXT_118, VALUE_263},
    {NULL, 0},
    {TEXT_118, VALUE_264},
    {NULL, 0},
    {TEXT_118, VALUE_265},
    {NULL, 0},
    {TEXT_118, VALUE_266},
    {NULL, 0},
    {TEXT_118, VALUE_267},
    {NULL, 0},
};
static const struct script_page station_square_french_runs_17[2] = {
    {TEXT_120, VALUE_268},
    {NULL, 0},
};
static const struct script_page station_square_french_runs_18[62] = {
    {TEXT_121, VALUE_269},
    {NULL, 0},
    {TEXT_122, VALUE_270},
    {NULL, 0},
    {TEXT_123, VALUE_271},
    {NULL, 0},
    {TEXT_124, VALUE_272},
    {NULL, 0},
    {TEXT_125, VALUE_273},
    {NULL, 0},
    {TEXT_122, VALUE_274},
    {NULL, 0},
    {TEXT_126, VALUE_275},
    {NULL, 0},
    {TEXT_127, VALUE_276},
    {NULL, 0},
    {TEXT_128, VALUE_277},
    {NULL, 0},
    {TEXT_129, VALUE_278},
    {NULL, 0},
    {TEXT_122, VALUE_279},
    {NULL, 0},
    {TEXT_122, VALUE_280},
    {NULL, 0},
    {TEXT_124, VALUE_281},
    {NULL, 0},
    {TEXT_125, VALUE_282},
    {NULL, 0},
    {TEXT_122, VALUE_283},
    {NULL, 0},
    {TEXT_130, VALUE_284},
    {NULL, 0},
    {TEXT_131, VALUE_285},
    {NULL, 0},
    {TEXT_132, VALUE_286},
    {NULL, 0},
    {TEXT_133, VALUE_287},
    {NULL, 0},
    {TEXT_122, VALUE_288},
    {NULL, 0},
    {TEXT_134, VALUE_289},
    {NULL, 0},
    {TEXT_135, VALUE_290},
    {NULL, 0},
    {TEXT_122, VALUE_291},
    {NULL, 0},
    {TEXT_136, VALUE_292},
    {NULL, 0},
    {TEXT_137, VALUE_293},
    {NULL, 0},
    {TEXT_125, VALUE_294},
    {NULL, 0},
    {TEXT_122, VALUE_295},
    {NULL, 0},
    {TEXT_138, VALUE_296},
    {NULL, 0},
    {TEXT_138, VALUE_297},
    {NULL, 0},
    {TEXT_122, VALUE_298},
    {NULL, 0},
    {TEXT_139, VALUE_299},
    {NULL, 0},
};
static const struct script_page station_square_french_runs_19[3] = {
    {TEXT_140, VALUE_300},
    {TEXT_141, VALUE_301},
    {NULL, 0},
};
static const struct script_page station_square_spanish_runs_0[6] = {
    {TEXT_142, VALUE_302},
    {NULL, 0},
    {TEXT_142, VALUE_303},
    {NULL, 0},
    {TEXT_142, VALUE_304},
    {NULL, 0},
};
static const struct script_page station_square_spanish_runs_2[2] = {
    {TEXT_143, VALUE_305},
    {NULL, 0},
};
static const struct script_page station_square_spanish_runs_3[2] = {
    {TEXT_144, VALUE_306},
    {NULL, 0},
};
static const struct script_page station_square_spanish_runs_4[2] = {
    {TEXT_145, VALUE_307},
    {NULL, 0},
};
static const struct script_page station_square_spanish_runs_6[2] = {
    {TEXT_142, VALUE_308},
    {NULL, 0},
};
static const struct script_page station_square_spanish_runs_8[3] = {
    {TEXT_146, VALUE_309},
    {TEXT_147, VALUE_310},
    {NULL, 0},
};
static const struct script_page station_square_spanish_runs_9[3] = {
    {TEXT_146, VALUE_311},
    {TEXT_148, VALUE_312},
    {NULL, 0},
};
static const struct script_page station_square_spanish_runs_10[2] = {
    {TEXT_149, VALUE_313},
    {NULL, 0},
};
static const struct script_page station_square_spanish_runs_12[33] = {
    {TEXT_150, VALUE_314},
    {NULL, 0},
    {TEXT_151, VALUE_315},
    {TEXT_152, VALUE_316},
    {NULL, 0},
    {TEXT_153, VALUE_317},
    {NULL, 0},
    {TEXT_154, VALUE_318},
    {NULL, 0},
    {TEXT_155, VALUE_319},
    {NULL, 0},
    {TEXT_150, VALUE_320},
    {NULL, 0},
    {TEXT_154, VALUE_321},
    {NULL, 0},
    {TEXT_155, VALUE_322},
    {NULL, 0},
    {TEXT_150, VALUE_323},
    {NULL, 0},
    {TEXT_151, VALUE_324},
    {TEXT_152, VALUE_325},
    {NULL, 0},
    {TEXT_150, VALUE_326},
    {NULL, 0},
    {TEXT_155, VALUE_327},
    {NULL, 0},
    {TEXT_150, VALUE_328},
    {NULL, 0},
    {TEXT_156, VALUE_329},
    {NULL, 0},
    {NULL, 0},
    {TEXT_155, VALUE_330},
    {NULL, 0},
};
static const struct script_page station_square_spanish_runs_13[24] = {
    {TEXT_157, VALUE_331},
    {NULL, 0},
    {TEXT_158, VALUE_332},
    {NULL, 0},
    {TEXT_159, VALUE_333},
    {NULL, 0},
    {TEXT_157, VALUE_334},
    {NULL, 0},
    {TEXT_160, VALUE_335},
    {NULL, 0},
    {TEXT_159, VALUE_336},
    {NULL, 0},
    {TEXT_161, VALUE_337},
    {NULL, 0},
    {TEXT_158, VALUE_338},
    {NULL, 0},
    {TEXT_159, VALUE_339},
    {NULL, 0},
    {TEXT_161, VALUE_340},
    {NULL, 0},
    {TEXT_162, VALUE_341},
    {NULL, 0},
    {TEXT_162, VALUE_342},
    {NULL, 0},
};
static const struct script_page station_square_spanish_runs_14[21] = {
    {TEXT_163, VALUE_343},
    {NULL, 0},
    {TEXT_164, VALUE_344},
    {TEXT_165, VALUE_345},
    {NULL, 0},
    {TEXT_163, VALUE_346},
    {NULL, 0},
    {TEXT_164, VALUE_347},
    {TEXT_165, VALUE_348},
    {NULL, 0},
    {TEXT_163, VALUE_349},
    {NULL, 0},
    {TEXT_164, VALUE_350},
    {TEXT_165, VALUE_351},
    {NULL, 0},
    {TEXT_166, VALUE_352},
    {NULL, 0},
    {TEXT_166, VALUE_353},
    {NULL, 0},
    {TEXT_166, VALUE_354},
    {NULL, 0},
};
static const struct script_page station_square_spanish_runs_15[12] = {
    {TEXT_167, VALUE_355},
    {NULL, 0},
    {TEXT_168, VALUE_356},
    {NULL, 0},
    {TEXT_168, VALUE_357},
    {NULL, 0},
    {TEXT_168, VALUE_358},
    {NULL, 0},
    {TEXT_167, VALUE_359},
    {NULL, 0},
    {TEXT_169, VALUE_360},
    {NULL, 0},
};
static const struct script_page station_square_spanish_runs_16[16] = {
    {TEXT_170, VALUE_361},
    {NULL, 0},
    {TEXT_171, VALUE_362},
    {NULL, 0},
    {TEXT_172, VALUE_363},
    {NULL, 0},
    {TEXT_173, VALUE_364},
    {NULL, 0},
    {TEXT_173, VALUE_365},
    {NULL, 0},
    {TEXT_173, VALUE_366},
    {NULL, 0},
    {TEXT_173, VALUE_367},
    {NULL, 0},
    {TEXT_173, VALUE_368},
    {NULL, 0},
};
static const struct script_page station_square_spanish_runs_17[2] = {
    {TEXT_174, VALUE_369},
    {NULL, 0},
};
static const struct script_page station_square_spanish_runs_18[62] = {
    {TEXT_175, VALUE_370},
    {NULL, 0},
    {TEXT_176, VALUE_371},
    {NULL, 0},
    {TEXT_177, VALUE_372},
    {NULL, 0},
    {TEXT_178, VALUE_373},
    {NULL, 0},
    {TEXT_179, VALUE_374},
    {NULL, 0},
    {TEXT_176, VALUE_375},
    {NULL, 0},
    {TEXT_180, VALUE_376},
    {NULL, 0},
    {TEXT_181, VALUE_377},
    {NULL, 0},
    {TEXT_182, VALUE_378},
    {NULL, 0},
    {TEXT_183, VALUE_379},
    {NULL, 0},
    {TEXT_176, VALUE_380},
    {NULL, 0},
    {TEXT_176, VALUE_381},
    {NULL, 0},
    {TEXT_178, VALUE_382},
    {NULL, 0},
    {TEXT_179, VALUE_383},
    {NULL, 0},
    {TEXT_176, VALUE_384},
    {NULL, 0},
    {TEXT_184, VALUE_385},
    {NULL, 0},
    {TEXT_185, VALUE_386},
    {NULL, 0},
    {TEXT_178, VALUE_387},
    {NULL, 0},
    {TEXT_181, VALUE_388},
    {NULL, 0},
    {TEXT_176, VALUE_389},
    {NULL, 0},
    {TEXT_186, VALUE_390},
    {NULL, 0},
    {TEXT_187, VALUE_391},
    {NULL, 0},
    {TEXT_176, VALUE_392},
    {NULL, 0},
    {TEXT_188, VALUE_393},
    {NULL, 0},
    {TEXT_177, VALUE_394},
    {NULL, 0},
    {TEXT_179, VALUE_395},
    {NULL, 0},
    {TEXT_176, VALUE_396},
    {NULL, 0},
    {TEXT_189, VALUE_397},
    {NULL, 0},
    {TEXT_189, VALUE_398},
    {NULL, 0},
    {TEXT_176, VALUE_399},
    {NULL, 0},
    {TEXT_188, VALUE_400},
    {NULL, 0},
};
static const struct script_page station_square_spanish_runs_19[3] = {
    {TEXT_190, VALUE_401},
    {TEXT_191, VALUE_402},
    {NULL, 0},
};
static const struct script_page station_square_german_runs_0[6] = {
    {TEXT_192, VALUE_403},
    {NULL, 0},
    {TEXT_192, VALUE_404},
    {NULL, 0},
    {TEXT_192, VALUE_405},
    {NULL, 0},
};
static const struct script_page station_square_german_runs_2[2] = {
    {TEXT_48, VALUE_406},
    {NULL, 0},
};
static const struct script_page station_square_german_runs_3[2] = {
    {TEXT_193, VALUE_407},
    {NULL, 0},
};
static const struct script_page station_square_german_runs_4[2] = {
    {TEXT_194, VALUE_408},
    {NULL, 0},
};
static const struct script_page station_square_german_runs_6[2] = {
    {TEXT_195, VALUE_409},
    {NULL, 0},
};
static const struct script_page station_square_german_runs_8[3] = {
    {TEXT_51, VALUE_410},
    {TEXT_196, VALUE_411},
    {NULL, 0},
};
static const struct script_page station_square_german_runs_9[3] = {
    {TEXT_51, VALUE_412},
    {TEXT_196, VALUE_413},
    {NULL, 0},
};
static const struct script_page station_square_german_runs_10[2] = {
    {TEXT_197, VALUE_414},
    {NULL, 0},
};
static const struct script_page station_square_german_runs_12[32] = {
    {TEXT_198, VALUE_415},
    {NULL, 0},
    {TEXT_199, VALUE_416},
    {TEXT_200, VALUE_417},
    {NULL, 0},
    {TEXT_198, VALUE_418},
    {NULL, 0},
    {TEXT_201, VALUE_419},
    {NULL, 0},
    {TEXT_202, VALUE_420},
    {NULL, 0},
    {TEXT_198, VALUE_421},
    {NULL, 0},
    {TEXT_201, VALUE_422},
    {NULL, 0},
    {TEXT_202, VALUE_423},
    {NULL, 0},
    {TEXT_198, VALUE_424},
    {NULL, 0},
    {TEXT_203, VALUE_425},
    {TEXT_200, VALUE_426},
    {NULL, 0},
    {TEXT_198, VALUE_427},
    {NULL, 0},
    {TEXT_202, VALUE_428},
    {NULL, 0},
    {TEXT_198, VALUE_429},
    {NULL, 0},
    {TEXT_204, VALUE_430},
    {NULL, 0},
    {TEXT_202, VALUE_431},
    {NULL, 0},
};
static const struct script_page station_square_german_runs_13[24] = {
    {TEXT_205, VALUE_432},
    {NULL, 0},
    {TEXT_206, VALUE_433},
    {NULL, 0},
    {TEXT_207, VALUE_434},
    {NULL, 0},
    {TEXT_205, VALUE_435},
    {NULL, 0},
    {TEXT_206, VALUE_436},
    {NULL, 0},
    {TEXT_207, VALUE_437},
    {NULL, 0},
    {TEXT_205, VALUE_438},
    {NULL, 0},
    {TEXT_206, VALUE_439},
    {NULL, 0},
    {TEXT_207, VALUE_440},
    {NULL, 0},
    {TEXT_205, VALUE_441},
    {NULL, 0},
    {TEXT_208, VALUE_442},
    {NULL, 0},
    {TEXT_208, VALUE_443},
    {NULL, 0},
};
static const struct script_page station_square_german_runs_14[21] = {
    {TEXT_209, VALUE_444},
    {NULL, 0},
    {TEXT_210, VALUE_445},
    {TEXT_211, VALUE_446},
    {NULL, 0},
    {TEXT_209, VALUE_447},
    {NULL, 0},
    {TEXT_210, VALUE_448},
    {TEXT_212, VALUE_449},
    {NULL, 0},
    {TEXT_209, VALUE_450},
    {NULL, 0},
    {TEXT_210, VALUE_451},
    {TEXT_211, VALUE_452},
    {NULL, 0},
    {TEXT_213, VALUE_453},
    {NULL, 0},
    {TEXT_213, VALUE_454},
    {NULL, 0},
    {TEXT_213, VALUE_455},
    {NULL, 0},
};
static const struct script_page station_square_german_runs_15[12] = {
    {TEXT_214, VALUE_456},
    {NULL, 0},
    {TEXT_215, VALUE_457},
    {NULL, 0},
    {TEXT_215, VALUE_458},
    {NULL, 0},
    {TEXT_215, VALUE_459},
    {NULL, 0},
    {TEXT_214, VALUE_460},
    {NULL, 0},
    {TEXT_216, VALUE_461},
    {NULL, 0},
};
static const struct script_page station_square_german_runs_16[16] = {
    {TEXT_217, VALUE_462},
    {NULL, 0},
    {TEXT_218, VALUE_463},
    {NULL, 0},
    {TEXT_219, VALUE_464},
    {NULL, 0},
    {TEXT_220, VALUE_465},
    {NULL, 0},
    {TEXT_221, VALUE_466},
    {NULL, 0},
    {TEXT_220, VALUE_467},
    {NULL, 0},
    {TEXT_220, VALUE_468},
    {NULL, 0},
    {TEXT_220, VALUE_469},
    {NULL, 0},
};
static const struct script_page station_square_german_runs_17[2] = {
    {TEXT_222, VALUE_470},
    {NULL, 0},
};
static const struct script_page station_square_german_runs_18[62] = {
    {TEXT_223, VALUE_471},
    {NULL, 0},
    {TEXT_224, VALUE_472},
    {NULL, 0},
    {TEXT_225, VALUE_473},
    {NULL, 0},
    {TEXT_226, VALUE_474},
    {NULL, 0},
    {TEXT_227, VALUE_475},
    {NULL, 0},
    {TEXT_224, VALUE_476},
    {NULL, 0},
    {TEXT_228, VALUE_477},
    {NULL, 0},
    {TEXT_229, VALUE_478},
    {NULL, 0},
    {TEXT_230, VALUE_479},
    {NULL, 0},
    {TEXT_231, VALUE_480},
    {NULL, 0},
    {TEXT_224, VALUE_481},
    {NULL, 0},
    {TEXT_224, VALUE_482},
    {NULL, 0},
    {TEXT_226, VALUE_483},
    {NULL, 0},
    {TEXT_232, VALUE_484},
    {NULL, 0},
    {TEXT_224, VALUE_485},
    {NULL, 0},
    {TEXT_233, VALUE_486},
    {NULL, 0},
    {TEXT_234, VALUE_487},
    {NULL, 0},
    {TEXT_226, VALUE_488},
    {NULL, 0},
    {TEXT_235, VALUE_489},
    {NULL, 0},
    {TEXT_224, VALUE_490},
    {NULL, 0},
    {TEXT_236, VALUE_491},
    {NULL, 0},
    {TEXT_237, VALUE_492},
    {NULL, 0},
    {TEXT_224, VALUE_493},
    {NULL, 0},
    {TEXT_238, VALUE_494},
    {NULL, 0},
    {TEXT_239, VALUE_495},
    {NULL, 0},
    {TEXT_240, VALUE_496},
    {NULL, 0},
    {TEXT_224, VALUE_497},
    {NULL, 0},
    {TEXT_241, VALUE_498},
    {NULL, 0},
    {TEXT_241, VALUE_499},
    {NULL, 0},
    {TEXT_224, VALUE_500},
    {NULL, 0},
    {TEXT_242, VALUE_501},
    {NULL, 0},
};
static const struct script_page station_square_german_runs_19[3] = {
    {TEXT_243, VALUE_502},
    {TEXT_244, VALUE_503},
    {NULL, 0},
};

#endif
/* the station act's people */
static const struct person_spot people_act3[6] = {
    {{-22.23643F, 0.0F, 1828.311F}, -17053, 0, PERSON_BIG},
    {{329.4F, 0.0F, 1617.0F}, 14848, 1, PERSON_SONIC},
    {{-41.47962F, 0.01037F, 1669.0005F}, 26288, 2, PERSON_SONIC},
    {{-41.51701F, 0.0043F, 1689.9186F}, -21554, 3, PERSON_TAILS},
    {{165.60532F, 0.0F, 1238.7776F}, -32768, 4, PERSON_AMY},
    {{36.79F, 1.7F, 1665.08F}, -24775, 5, PERSON_FROG},
};

/* row 0: Big */
#if REGION <= REGION_JAPAN
static const Sint16 people_script_0[] = {
    SCRIPT_CHARACTERS, 1 << CHARACTER_SONIC,
    SCRIPT_EVENTS, SCRIPT_ON | 9,
    SCRIPT_EVENTS, 13,
    SCRIPT_VOICE, 899,
    SCRIPT_FLAG, SCRIPT_ON | FLAG_PLAYABLE_BIG,
    SCRIPT_BRANCH,
    SCRIPT_CHARACTERS, 1 << CHARACTER_TAILS,
    SCRIPT_EVENTS, SCRIPT_ON | 53,
    SCRIPT_EVENTS, 59,
    SCRIPT_VOICE, 899,
    SCRIPT_FLAG, SCRIPT_ON | FLAG_PLAYABLE_BIG,
    SCRIPT_BRANCH,
    SCRIPT_CHARACTERS, 1 << CHARACTER_KNUCKLES,
    SCRIPT_FLAGS, SCRIPT_ON | FLAG_KNUCKLES_CLEAR_CHAOS2,
    SCRIPT_FLAGS, FLAG_KNUCKLES_CLEAR_RUIN,
    SCRIPT_VOICE, 899,
    SCRIPT_FLAG, SCRIPT_ON | FLAG_PLAYABLE_BIG,
    SCRIPT_END,
};
#else
static const Sint16 people_script_0[33] = {
#include "adv00/people/people_script_0.inc"
};
#endif

#if REGION <= REGION_JAPAN
static const struct script_page people_pages_0[] = {
    {TEXT_1, 300},
    {NULL, 0},
    {TEXT_1, 300},
    {NULL, 0},
    {TEXT_1, 300},
    {NULL, 0},
};
#endif

/* row 1: Sonic, who says nothing: the row has no pages */
static const Sint16 people_script_1[] = {
    SCRIPT_CHARACTERS, 1 << CHARACTER_AMY,
    SCRIPT_EVENTS, SCRIPT_ON | 98,
    SCRIPT_EVENTS, 99,
    SCRIPT_END,
};

/* rows 2 to 4: Sonic, Tails and Amy */
#if REGION <= REGION_JAPAN
static const Sint16 people_script_2[] = {
    SCRIPT_CHARACTERS, 1 << CHARACTER_BIG,
    SCRIPT_FLAGS, FLAG_BIG_CLEAR_TWINKLE_PARK,
    SCRIPT_VOICE, 901,
    SCRIPT_END,
};
#else
static const Sint16 people_script_2[7] = {
#include "adv00/people/people_script_2.inc"
};
#endif

#if REGION <= REGION_JAPAN
static const struct script_page people_pages_2[] = {
    {TEXT_2, 150},
    {NULL, 0},
};
#endif

#if REGION <= REGION_JAPAN
static const Sint16 people_script_3[] = {
    SCRIPT_CHARACTERS, 1 << CHARACTER_BIG,
    SCRIPT_FLAGS, FLAG_BIG_CLEAR_TWINKLE_PARK,
    SCRIPT_VOICE, 902,
    SCRIPT_END,
};
#else
static const Sint16 people_script_3[7] = {
#include "adv00/people/people_script_3.inc"
};
#endif

#if REGION <= REGION_JAPAN
static const struct script_page people_pages_3[] = {
    {TEXT_3, 180},
    {NULL, 0},
};
#endif

#if REGION <= REGION_JAPAN
static const Sint16 people_script_4[] = {
    SCRIPT_CHARACTERS, 1 << CHARACTER_BIG,
    SCRIPT_FLAGS, SCRIPT_ON | FLAG_BIG_CLEAR_TWINKLE_PARK,
    SCRIPT_FLAGS, FLAG_BIG_CLEAR_ICECAP,
    SCRIPT_VOICE, 906,
    SCRIPT_END,
};
#else
static const Sint16 people_script_4[9] = {
#include "adv00/people/people_script_4.inc"
};
#endif

#if REGION <= REGION_JAPAN
static const struct script_page people_pages_4[] = {
    {TEXT_4, 450},
    {NULL, 0},
};
#endif

/* row 5: the frog, which says nothing: the row has no pages */
static const Sint16 people_script_5[] = {
    SCRIPT_CHARACTERS, 1 << CHARACTER_BIG,
    SCRIPT_EVENTS, SCRIPT_ON | 211,
    SCRIPT_EVENTS, 227,
    SCRIPT_END,
};

/* the hotel act's people */
static const struct person_spot people_act4[2] = {
    {{-348.3946F, 0.0F, 1715.8912F}, -2544, 6, PERSON_BIG},
    {{-368.3F, 0.0F, 1666.12F}, -15724, 7, PERSON_EGGMAN},
};

/* row 6: Big */
#if REGION <= REGION_JAPAN
static const Sint16 people_script_6[] = {
    SCRIPT_CHARACTERS, 1 << CHARACTER_SONIC,
    SCRIPT_EVENTS, SCRIPT_ON | 21,
    SCRIPT_FLAGS, FLAG_SONIC_CLEAR_MOUNTAIN,
    SCRIPT_VOICE, 899,
    SCRIPT_END,
};
#else
static const Sint16 people_script_6[9] = {
#include "adv00/people/people_script_6.inc"
};
#endif

#if REGION <= REGION_JAPAN
static const struct script_page people_pages_6[] = {
    {TEXT_1, 300},
    {NULL, 0},
};
#endif

/* row 7: Eggman, who says nothing: the row has no pages */
static const Sint16 people_script_7[] = {
    SCRIPT_CHARACTERS, 1 << CHARACTER_KNUCKLES,
    SCRIPT_FLAGS, SCRIPT_ON | FLAG_KNUCKLES_CLEAR_CASINO,
    SCRIPT_EVENTS, 160,
    SCRIPT_END,
};

/* the casino act's people */
static const struct person_spot people_act1[3] = {
    {{-535.4F, -2.0F, 946.5F}, -1498, 8, PERSON_SONIC_LOW},
    {{-526.0F, -2.0F, 941.0F}, -3584, 9, PERSON_TAILS_LOW},
    {{-56.53389F, 65.99999F, 1342.7798F}, -3072, 10, PERSON_SONIC},
};

/* rows 8 and 9: Sonic and Tails, low to the ground */
#if REGION <= REGION_JAPAN
static const Sint16 people_script_8[] = {
    SCRIPT_CHARACTERS, 1 << CHARACTER_KNUCKLES,
    SCRIPT_FLAGS, SCRIPT_ON | FLAG_KNUCKLES_CLEAR_CASINO,
    SCRIPT_FLAGS, FLAG_KNUCKLES_CLEAR_CHAOS2,
    SCRIPT_VOICE, 900,
    SCRIPT_END,
};
#else
static const Sint16 people_script_8[9] = {
#include "adv00/people/people_script_8.inc"
};
#endif

#if REGION <= REGION_JAPAN
static const struct script_page people_pages_8[] = {
    {TEXT_5, 180},
    {NULL, 0},
};
#endif

#if REGION <= REGION_JAPAN
static const Sint16 people_script_9[] = {
    SCRIPT_CHARACTERS, 1 << CHARACTER_KNUCKLES,
    SCRIPT_FLAGS, SCRIPT_ON | FLAG_KNUCKLES_CLEAR_CASINO,
    SCRIPT_FLAGS, FLAG_KNUCKLES_CLEAR_CHAOS2,
    SCRIPT_VOICE, 900,
    SCRIPT_END,
};
#else
static const Sint16 people_script_9[9] = {
#include "adv00/people/people_script_9.inc"
};
#endif

#if REGION <= REGION_JAPAN
static const struct script_page people_pages_9[] = {
    {TEXT_5, 180},
    {NULL, 0},
};
#endif

/* row 10: Sonic */
#if REGION <= REGION_JAPAN
static const Sint16 people_script_10[] = {
    SCRIPT_CHARACTERS, 1 << CHARACTER_BIG,
    SCRIPT_FLAGS, SCRIPT_ON | FLAG_BIG_CLEAR_ICECAP,
    SCRIPT_FLAGS, FLAG_BIG_CLEAR_BEACH,
    SCRIPT_VOICE, 903,
    SCRIPT_END,
};
#else
static const Sint16 people_script_10[9] = {
#include "adv00/people/people_script_10.inc"
};
#endif

#if REGION <= REGION_JAPAN
static const struct script_page people_pages_10[] = {
    {TEXT_6, 220},
    {NULL, 0},
};
#endif

/* the office act's people */
static const struct person_spot people_act0[1] = {
    {{-535.4F, -2.0F, 946.5F}, -1498, 11, PERSON_FROG},
};

/* row 11: the frog, which says nothing: the row has no pages */
static const Sint16 people_script_11[] = {
    SCRIPT_CHARACTERS, 1 << CHARACTER_BIG,
    SCRIPT_EVENTS, SCRIPT_ON | 211,
    SCRIPT_EVENTS, 227,
    SCRIPT_END,
};

/* each act's people, by act. the sewers and Twinkle Park have none */
static const struct person_list people_lists[6] = {
    {people_act0, 1},
    {people_act1, 3},
    {NULL, 0},
    {people_act3, 6},
    {people_act4, 2},
    {NULL, 0},
};

/* rows 12 to 19 are the hint boxes'. row 12: the box at the Twinkle Park
 * gate */
static const Sint16 hint_script_12[] = {
    SCRIPT_CHARACTERS, 1 << CHARACTER_SONIC,
    SCRIPT_FLAGS, SCRIPT_ON | FLAG_SONIC_CLEAR_TWINKLE_PARK,
    SCRIPT_BRANCH,
    SCRIPT_CHARACTERS, 1 << CHARACTER_SONIC,
    SCRIPT_BRANCH,
    SCRIPT_CHARACTERS, 1 << CHARACTER_TAILS,
    SCRIPT_FLAGS, SCRIPT_ON | FLAG_TAILS_SS_ENTRANCE_CIRCUIT,
    SCRIPT_BRANCH,
    SCRIPT_CHARACTERS, 1 << CHARACTER_TAILS,
    SCRIPT_FLAGS, SCRIPT_ON | FLAG_TAILS_SS_CART_PASSPORT,
    SCRIPT_BRANCH,
    SCRIPT_CHARACTERS, 1 << CHARACTER_TAILS,
    SCRIPT_BRANCH,
    SCRIPT_CHARACTERS, 1 << CHARACTER_KNUCKLES,
    SCRIPT_FLAGS, SCRIPT_ON | FLAG_KNUCKLES_SS_ENTRANCE_CIRCUIT,
    SCRIPT_BRANCH,
    SCRIPT_CHARACTERS, 1 << CHARACTER_KNUCKLES,
    SCRIPT_FLAGS, SCRIPT_ON | FLAG_KNUCKLES_SS_CART_PASSPORT,
    SCRIPT_BRANCH,
    SCRIPT_CHARACTERS, 1 << CHARACTER_KNUCKLES,
    SCRIPT_BRANCH,
    SCRIPT_CHARACTERS, 1 << CHARACTER_AMY,
    SCRIPT_FLAGS, SCRIPT_ON | FLAG_AMY_CLEAR_TWINKLE_PARK,
    SCRIPT_BRANCH,
    SCRIPT_CHARACTERS, 1 << CHARACTER_AMY,
    SCRIPT_BRANCH,
    SCRIPT_CHARACTERS, 1 << CHARACTER_BIG,
    SCRIPT_FLAGS, SCRIPT_ON | FLAG_BIG_CLEAR_TWINKLE_PARK,
    SCRIPT_BRANCH,
    SCRIPT_CHARACTERS, 1 << CHARACTER_BIG,
    SCRIPT_BRANCH,
    SCRIPT_CHARACTERS, 1 << CHARACTER_E102,
    SCRIPT_FLAGS, SCRIPT_ON | FLAG_E102_SS_ENTRANCE_CIRCUIT,
    SCRIPT_BRANCH,
    SCRIPT_CHARACTERS, 1 << CHARACTER_E102,
    SCRIPT_FLAGS, SCRIPT_ON | FLAG_E102_SS_CART_PASSPORT,
    SCRIPT_BRANCH,
    SCRIPT_CHARACTERS, 1 << CHARACTER_E102,
    SCRIPT_END,
};

#if REGION <= REGION_JAPAN
static const struct script_page hint_pages_12[] = {
    {TEXT_7, 0},
    {NULL, 0},
    {TEXT_8, 0},
    {TEXT_9, 0},
    {NULL, 0},
    {TEXT_7, 0},
    {NULL, 0},
    {TEXT_10, 0},
    {NULL, 0},
    {TEXT_11, 0},
    {NULL, 0},
    {TEXT_7, 0},
    {NULL, 0},
    {TEXT_10, 0},
    {NULL, 0},
    {TEXT_11, 0},
    {NULL, 0},
    {TEXT_12, 0},
    {NULL, 0},
    {TEXT_8, 0},
    {TEXT_9, 0},
    {NULL, 0},
    {TEXT_7, 0},
    {NULL, 0},
    {TEXT_11, 0},
    {NULL, 0},
    {TEXT_7, 0},
    {NULL, 0},
    {TEXT_10, 0},
    {NULL, 0},
    {TEXT_11, 0},
    {NULL, 0},
};
#endif

/* row 13: the box at the casino area's gate */
#if REGION <= REGION_JAPAN
static const Sint16 hint_script_13[] = {
    SCRIPT_CHARACTERS, 1 << CHARACTER_SONIC,
    SCRIPT_FLAGS, SCRIPT_ON | 9,
    SCRIPT_BRANCH,
    SCRIPT_CHARACTERS, 1 << CHARACTER_SONIC,
    SCRIPT_FLAGS, SCRIPT_ON | FLAG_SONIC_SS_EXIT_SEWER,
    SCRIPT_BRANCH,
    SCRIPT_CHARACTERS, 1 << CHARACTER_SONIC,
    SCRIPT_BRANCH,
    SCRIPT_CHARACTERS, 1 << CHARACTER_TAILS,
    SCRIPT_FLAGS, SCRIPT_ON | 53,
    SCRIPT_BRANCH,
    SCRIPT_CHARACTERS, 1 << CHARACTER_TAILS,
    SCRIPT_FLAGS, SCRIPT_ON | FLAG_TAILS_CLEAR_WINDY,
    SCRIPT_BRANCH,
    SCRIPT_CHARACTERS, 1 << CHARACTER_TAILS,
    SCRIPT_BRANCH,
    SCRIPT_CHARACTERS, 1 << CHARACTER_KNUCKLES,
    SCRIPT_FLAGS, SCRIPT_ON | FLAG_KNUCKLES_MR_WEST_ROCK,
    SCRIPT_BRANCH,
    SCRIPT_CHARACTERS, 1 << CHARACTER_KNUCKLES,
    SCRIPT_FLAGS, SCRIPT_ON | FLAG_TAILS_CLEAR_HIGHWAY,
    SCRIPT_BRANCH,
    SCRIPT_CHARACTERS, 1 << CHARACTER_KNUCKLES,
    SCRIPT_BRANCH,
    SCRIPT_CHARACTERS, 1 << CHARACTER_AMY,
    SCRIPT_BRANCH,
    SCRIPT_CHARACTERS, 1 << CHARACTER_BIG,
    SCRIPT_BRANCH,
    SCRIPT_CHARACTERS, 1 << CHARACTER_E102,
    SCRIPT_END,
};
#else
static const Sint16 hint_script_13[48] = {
#include "adv00/people/hint_script_13.inc"
};
#endif

#if REGION <= REGION_JAPAN
static const struct script_page hint_pages_13[] = {
    {TEXT_13, 0},
    {NULL, 0},
    {TEXT_14, 0},
    {NULL, 0},
    {TEXT_15, 0},
    {NULL, 0},
    {TEXT_13, 0},
    {NULL, 0},
    {TEXT_14, 0},
    {NULL, 0},
    {TEXT_15, 0},
    {NULL, 0},
    {TEXT_13, 0},
    {NULL, 0},
    {TEXT_14, 0},
    {NULL, 0},
    {TEXT_15, 0},
    {NULL, 0},
    {TEXT_13, 0},
    {NULL, 0},
    {TEXT_16, 0},
    {NULL, 0},
    {TEXT_16, 0},
    {NULL, 0},
};
#endif

/* row 14: the box at the Casinopolis doors */
static const Sint16 hint_script_14[] = {
    SCRIPT_CHARACTERS, 1 << CHARACTER_SONIC,
    SCRIPT_FLAGS, SCRIPT_ON | FLAG_SONIC_SS_ENTRANCE_CASINO,
    SCRIPT_BRANCH,
    SCRIPT_CHARACTERS, 1 << CHARACTER_SONIC,
    SCRIPT_BRANCH,
    SCRIPT_CHARACTERS, 1 << CHARACTER_TAILS,
    SCRIPT_FLAGS, SCRIPT_ON | FLAG_TAILS_SS_ENTRANCE_CASINO,
    SCRIPT_BRANCH,
    SCRIPT_CHARACTERS, 1 << CHARACTER_TAILS,
    SCRIPT_BRANCH,
    SCRIPT_CHARACTERS, 1 << CHARACTER_KNUCKLES,
    SCRIPT_FLAGS, SCRIPT_ON | FLAG_KNUCKLES_SS_ENTRANCE_CASINO,
    SCRIPT_BRANCH,
    SCRIPT_CHARACTERS, 1 << CHARACTER_KNUCKLES,
    SCRIPT_BRANCH,
    SCRIPT_CHARACTERS, 1 << CHARACTER_AMY,
    SCRIPT_BRANCH,
    SCRIPT_CHARACTERS, 1 << CHARACTER_BIG,
    SCRIPT_BRANCH,
    SCRIPT_CHARACTERS, 1 << CHARACTER_E102,
    SCRIPT_END,
};

#if REGION <= REGION_JAPAN
static const struct script_page hint_pages_14[] = {
    {TEXT_17, 0},
    {NULL, 0},
    {TEXT_18, 0},
    {TEXT_19, 0},
    {NULL, 0},
    {TEXT_17, 0},
    {NULL, 0},
    {TEXT_18, 0},
    {TEXT_19, 0},
    {NULL, 0},
    {TEXT_17, 0},
    {NULL, 0},
    {TEXT_18, 0},
    {TEXT_19, 0},
    {NULL, 0},
    {TEXT_20, 0},
    {NULL, 0},
    {TEXT_20, 0},
    {NULL, 0},
    {TEXT_20, 0},
    {NULL, 0},
};
#endif

/* row 15: the box at the gate to the beach */
static const Sint16 hint_script_15[] = {
    SCRIPT_CHARACTERS, 1 << CHARACTER_SONIC,
    SCRIPT_BRANCH,
    SCRIPT_CHARACTERS, 1 << CHARACTER_TAILS,
    SCRIPT_BRANCH,
    SCRIPT_CHARACTERS, 1 << CHARACTER_KNUCKLES,
    SCRIPT_BRANCH,
    SCRIPT_CHARACTERS, 1 << CHARACTER_AMY,
    SCRIPT_BRANCH,
    SCRIPT_CHARACTERS, 1 << CHARACTER_BIG,
    SCRIPT_BRANCH,
    SCRIPT_CHARACTERS, 1 << CHARACTER_E102,
    SCRIPT_END,
};

#if REGION <= REGION_JAPAN
static const struct script_page hint_pages_15[] = {
    {TEXT_21, 0},
    {NULL, 0},
    {TEXT_22, 0},
    {NULL, 0},
    {TEXT_22, 0},
    {NULL, 0},
    {TEXT_22, 0},
    {NULL, 0},
    {TEXT_21, 0},
    {NULL, 0},
    {TEXT_23, 0},
    {NULL, 0},
};
#endif

/* row 16: the box at the staff passage's card reader */
static const Sint16 hint_script_16[] = {
    SCRIPT_CHARACTERS, 1 << CHARACTER_SONIC,
    SCRIPT_FLAGS, SCRIPT_ON | FLAG_SONIC_SS_ENTRANCE_HIGHWAY,
    SCRIPT_BRANCH,
    SCRIPT_CHARACTERS, 1 << CHARACTER_SONIC,
    SCRIPT_BRANCH,
    SCRIPT_CHARACTERS, 1 << CHARACTER_TAILS,
    SCRIPT_FLAGS, SCRIPT_ON | FLAG_TAILS_SS_ENTRANCE_HIGHWAY,
    SCRIPT_BRANCH,
    SCRIPT_CHARACTERS, 1 << CHARACTER_TAILS,
    SCRIPT_BRANCH,
    SCRIPT_CHARACTERS, 1 << CHARACTER_KNUCKLES,
    SCRIPT_BRANCH,
    SCRIPT_CHARACTERS, 1 << CHARACTER_AMY,
    SCRIPT_BRANCH,
    SCRIPT_CHARACTERS, 1 << CHARACTER_BIG,
    SCRIPT_BRANCH,
    SCRIPT_CHARACTERS, 1 << CHARACTER_E102,
    SCRIPT_END,
};

#if REGION <= REGION_JAPAN
static const struct script_page hint_pages_16[] = {
    {TEXT_24, 0},
    {NULL, 0},
    {TEXT_25, 0},
    {NULL, 0},
    {TEXT_26, 0},
    {NULL, 0},
    {TEXT_27, 0},
    {NULL, 0},
    {TEXT_27, 0},
    {NULL, 0},
    {TEXT_27, 0},
    {NULL, 0},
    {TEXT_27, 0},
    {NULL, 0},
    {TEXT_27, 0},
    {NULL, 0},
};
#endif

/* row 17: the box at the Chao Garden elevator. the row has no script, so it
 * shows every character the same page */
#if REGION <= REGION_JAPAN
static const struct script_page hint_pages_17[] = {
    {TEXT_28, 0},
    {NULL, 0},
};
#endif

/* row 18: a box with each character's voiced hints for its story so far */
#if REGION <= REGION_JAPAN
static const Sint16 hint_script_18[] = {
    SCRIPT_CHARACTERS, 1 << CHARACTER_SONIC,
    SCRIPT_FLAGS, SCRIPT_ON | FLAG_SONIC_CLEAR_BEACH,
    SCRIPT_FLAGS, FLAG_SONIC_CLEAR_EGGMOBILE1,
    SCRIPT_VOICE, 423,
    SCRIPT_BRANCH,
    SCRIPT_CHARACTERS, 1 << CHARACTER_SONIC,
    SCRIPT_FLAGS, SCRIPT_ON | FLAG_SONIC_CLEAR_EGGMOBILE1,
    SCRIPT_FLAGS, FLAG_SONIC_CLEAR_WINDY,
    SCRIPT_VOICE, 756,
    SCRIPT_BRANCH,
    SCRIPT_CHARACTERS, 1 << CHARACTER_SONIC,
    SCRIPT_FLAGS, SCRIPT_ON | FLAG_SONIC_CLEAR_WINDY,
    SCRIPT_FLAGS, FLAG_SONIC_LIGHT_SHOES,
    SCRIPT_VOICE, 414,
    SCRIPT_BRANCH,
    SCRIPT_CHARACTERS, 1 << CHARACTER_SONIC,
    SCRIPT_FLAGS, SCRIPT_ON | FLAG_SONIC_LIGHT_SHOES,
    SCRIPT_FLAGS, FLAG_SONIC_CLEAR_CASINO,
    SCRIPT_VOICE, 415,
    SCRIPT_BRANCH,
    SCRIPT_CHARACTERS, 1 << CHARACTER_SONIC,
    SCRIPT_FLAGS, SCRIPT_ON | FLAG_SONIC_CLEAR_CASINO,
    SCRIPT_FLAGS, FLAG_SONIC_MR_ENTRANCE_ICECAP,
    SCRIPT_VOICE, 416,
    SCRIPT_BRANCH,
    SCRIPT_CHARACTERS, 1 << CHARACTER_SONIC,
    SCRIPT_FLAGS, SCRIPT_ON | FLAG_SONIC_MR_ENTRANCE_ICECAP,
    SCRIPT_FLAGS, FLAG_SONIC_CLEAR_SHOOTING1,
    SCRIPT_VOICE, 756,
    SCRIPT_BRANCH,
    SCRIPT_CHARACTERS, 1 << CHARACTER_SONIC,
    SCRIPT_FLAGS, SCRIPT_ON | FLAG_SONIC_CLEAR_SHOOTING1,
    SCRIPT_EVENTS, 18,
    SCRIPT_VOICE, 808,
    SCRIPT_BRANCH,
    SCRIPT_CHARACTERS, 1 << CHARACTER_SONIC,
    SCRIPT_EVENTS, SCRIPT_ON | 18,
    SCRIPT_FLAGS, FLAG_SONIC_CLEAR_HIGHWAY,
    SCRIPT_VOICE, 803,
    SCRIPT_BRANCH,
    SCRIPT_CHARACTERS, 1 << CHARACTER_SONIC,
    SCRIPT_FLAGS, SCRIPT_ON | FLAG_SONIC_CLEAR_HIGHWAY,
    SCRIPT_EVENTS, 21,
    SCRIPT_VOICE, 805,
    SCRIPT_BRANCH,
    SCRIPT_CHARACTERS, 1 << CHARACTER_SONIC,
    SCRIPT_EVENTS, SCRIPT_ON | 21,
    SCRIPT_FLAGS, FLAG_SONIC_CLEAR_MOUNTAIN,
    SCRIPT_VOICE, 419,
    SCRIPT_BRANCH,
    SCRIPT_CHARACTERS, 1 << CHARACTER_SONIC,
    SCRIPT_FLAGS, SCRIPT_ON | FLAG_SONIC_CLEAR_CHAOS6,
    SCRIPT_FLAGS, FLAG_SONIC_CLEAR_FINAL_EGG,
    SCRIPT_VOICE, 756,
    SCRIPT_BRANCH,
    SCRIPT_CHARACTERS, 1 << CHARACTER_TAILS,
    SCRIPT_EVENTS, SCRIPT_ON | 50,
    SCRIPT_FLAGS, FLAG_TAILS_CLEAR_WINDY,
    SCRIPT_VOICE, 756,
    SCRIPT_BRANCH,
    SCRIPT_CHARACTERS, 1 << CHARACTER_TAILS,
    SCRIPT_FLAGS, SCRIPT_ON | FLAG_TAILS_CLEAR_WINDY,
    SCRIPT_FLAGS, FLAG_TAILS_CLEAR_CASINO,
    SCRIPT_VOICE, 415,
    SCRIPT_BRANCH,
    SCRIPT_CHARACTERS, 1 << CHARACTER_TAILS,
    SCRIPT_FLAGS, SCRIPT_ON | FLAG_TAILS_CLEAR_CASINO,
    SCRIPT_FLAGS, FLAG_TAILS_MR_ENTRANCE_ICECAP,
    SCRIPT_VOICE, 416,
    SCRIPT_BRANCH,
    SCRIPT_CHARACTERS, 1 << CHARACTER_TAILS,
    SCRIPT_FLAGS, SCRIPT_ON | FLAG_TAILS_MR_ENTRANCE_ICECAP,
    SCRIPT_FLAGS, FLAG_TAILS_CLEAR_SHOOTING2,
    SCRIPT_VOICE, 756,
    SCRIPT_BRANCH,
    SCRIPT_CHARACTERS, 1 << CHARACTER_TAILS,
    SCRIPT_EVENTS, SCRIPT_ON | 77,
    SCRIPT_FLAGS, FLAG_TAILS_CLEAR_EGGMOBILE2,
    SCRIPT_VOICE, 420,
    SCRIPT_BRANCH,
    SCRIPT_CHARACTERS, 1 << CHARACTER_KNUCKLES,
    SCRIPT_EVENTS, SCRIPT_ON | 130,
    SCRIPT_FLAGS, FLAG_KNUCKLES_CLEAR_HIGHWAY,
    SCRIPT_VOICE, 421,
    SCRIPT_BRANCH,
    SCRIPT_CHARACTERS, 1 << CHARACTER_KNUCKLES,
    SCRIPT_FLAGS, SCRIPT_ON | FLAG_KNUCKLES_CLEAR_HIGHWAY,
    SCRIPT_FLAGS, FLAG_KNUCKLES_CLEAR_CASINO,
    SCRIPT_VOICE, 415,
    SCRIPT_BRANCH,
    SCRIPT_CHARACTERS, 1 << CHARACTER_KNUCKLES,
    SCRIPT_FLAGS, SCRIPT_ON | FLAG_KNUCKLES_CLEAR_CASINO,
    SCRIPT_FLAGS, FLAG_KNUCKLES_CLEAR_CHAOS2,
    SCRIPT_VOICE, 803,
    SCRIPT_BRANCH,
    SCRIPT_CHARACTERS, 1 << CHARACTER_KNUCKLES,
    SCRIPT_FLAGS, SCRIPT_ON | FLAG_KNUCKLES_CLEAR_CHAOS2,
    SCRIPT_EVENTS, 146,
    SCRIPT_VOICE, 756,
    SCRIPT_BRANCH,
    SCRIPT_CHARACTERS, 1 << CHARACTER_AMY,
    SCRIPT_EVENTS, SCRIPT_ON | 97,
    SCRIPT_EVENTS, 98,
    SCRIPT_VOICE, 807,
    SCRIPT_BRANCH,
    SCRIPT_CHARACTERS, 1 << CHARACTER_AMY,
    SCRIPT_EVENTS, SCRIPT_ON | 98,
    SCRIPT_FLAGS, FLAG_AMY_CLEAR_TWINKLE_PARK,
    SCRIPT_VOICE, 417,
    SCRIPT_BRANCH,
    SCRIPT_CHARACTERS, 1 << CHARACTER_AMY,
    SCRIPT_EVENTS, SCRIPT_ON | 109,
    SCRIPT_FLAGS, FLAG_AMY_CLEAR_FINAL_EGG,
    SCRIPT_VOICE, 756,
    SCRIPT_BRANCH,
    SCRIPT_CHARACTERS, 1 << CHARACTER_AMY,
    SCRIPT_FLAGS, SCRIPT_ON | FLAG_AMY_CLEAR_FINAL_EGG,
    SCRIPT_FLAGS, FLAG_AMY_CLEAR_EGGMANROBO,
    SCRIPT_VOICE, 757,
    SCRIPT_BRANCH,
    SCRIPT_CHARACTERS, 1 << CHARACTER_BIG,
    SCRIPT_EVENTS, SCRIPT_ON | 208,
    SCRIPT_FLAGS, FLAG_BIG_CLEAR_TWINKLE_PARK,
    SCRIPT_VOICE, 414,
    SCRIPT_BRANCH,
    SCRIPT_CHARACTERS, 1 << CHARACTER_BIG,
    SCRIPT_FLAGS, SCRIPT_ON | FLAG_BIG_CLEAR_TWINKLE_PARK,
    SCRIPT_FLAGS, FLAG_BIG_MR_ENTRANCE_ICECAP,
    SCRIPT_VOICE, 416,
    SCRIPT_BRANCH,
    SCRIPT_CHARACTERS, 1 << CHARACTER_BIG,
    SCRIPT_FLAGS, SCRIPT_ON | FLAG_BIG_CLEAR_ICECAP,
    SCRIPT_EVENTS, 211,
    SCRIPT_VOICE, 756,
    SCRIPT_BRANCH,
    SCRIPT_CHARACTERS, 1 << CHARACTER_BIG,
    SCRIPT_EVENTS, SCRIPT_ON | 211,
    SCRIPT_FLAGS, FLAG_BIG_CLEAR_BEACH,
    SCRIPT_VOICE, 759,
    SCRIPT_BRANCH,
    SCRIPT_CHARACTERS, 1 << CHARACTER_E102,
    SCRIPT_EVENTS, SCRIPT_ON | 183,
    SCRIPT_EVENTS, 184,
    SCRIPT_VOICE, 759,
    SCRIPT_BRANCH,
    SCRIPT_CHARACTERS, 1 << CHARACTER_E102,
    SCRIPT_EVENTS, SCRIPT_ON | 195,
    SCRIPT_EVENTS, 197,
    SCRIPT_VOICE, 756,
    SCRIPT_BRANCH,
    SCRIPT_CHARACTERS, 1 << CHARACTER_E102,
    SCRIPT_EVENTS, SCRIPT_ON | 197,
    SCRIPT_FLAGS, FLAG_E102_CLEAR_E101_R,
    SCRIPT_VOICE, 757,
    SCRIPT_END,
};
#else
static const Sint16 hint_script_18[279] = {
#include "adv00/people/hint_script_18.inc"
};
#endif

#if REGION <= REGION_JAPAN
static const struct script_page hint_pages_18[] = {
    {TEXT_29, 180},
    {NULL, 0},
    {TEXT_30, 180},
    {NULL, 0},
    {TEXT_31, 180},
    {NULL, 0},
    {TEXT_32, 180},
    {NULL, 0},
    {TEXT_33, 200},
    {NULL, 0},
    {TEXT_30, 180},
    {NULL, 0},
    {TEXT_34, 180},
    {NULL, 0},
    {TEXT_35, 180},
    {NULL, 0},
    {TEXT_36, 180},
    {NULL, 0},
    {TEXT_37, 180},
    {NULL, 0},
    {TEXT_30, 180},
    {NULL, 0},
    {TEXT_30, 180},
    {NULL, 0},
    {TEXT_32, 180},
    {NULL, 0},
    {TEXT_33, 180},
    {NULL, 0},
    {TEXT_30, 180},
    {NULL, 0},
    {TEXT_38, 180},
    {NULL, 0},
    {TEXT_39, 180},
    {NULL, 0},
    {TEXT_40, 180},
    {NULL, 0},
    {TEXT_35, 180},
    {NULL, 0},
    {TEXT_30, 180},
    {NULL, 0},
    {TEXT_41, 180},
    {NULL, 0},
    {TEXT_42, 180},
    {NULL, 0},
    {TEXT_30, 180},
    {NULL, 0},
    {TEXT_43, 180},
    {NULL, 0},
    {TEXT_31, 180},
    {NULL, 0},
    {TEXT_33, 180},
    {NULL, 0},
    {TEXT_30, 180},
    {NULL, 0},
    {TEXT_44, 200},
    {NULL, 0},
    {TEXT_44, 200},
    {NULL, 0},
    {TEXT_30, 180},
    {NULL, 0},
    {TEXT_43, 180},
    {NULL, 0},
};
#endif

/* row 19: a box with Sonic's tips on the light dash */
#if REGION <= REGION_JAPAN
static const Sint16 hint_script_19[] = {
    SCRIPT_CHARACTERS, 1 << CHARACTER_SONIC,
    SCRIPT_FLAGS, SCRIPT_ON | FLAG_SONIC_LIGHT_SHOES,
    SCRIPT_FLAGS, FLAG_SONIC_CLEAR_CASINO,
    SCRIPT_VOICE, 511,
    SCRIPT_END,
};
#else
static const Sint16 hint_script_19[9] = {
#include "adv00/people/hint_script_19.inc"
};
#endif

#if REGION <= REGION_JAPAN
static const struct script_page hint_pages_19[] = {
    {TEXT_45, 180},
    {TEXT_46, 180},
    {NULL, 0},
};
#endif

#if REGION <= REGION_JAPAN
const struct script_row station_square_script_table[20] = {
    {(Sint16 *)people_script_0, (void *)people_pages_0},
    {(Sint16 *)people_script_1, NULL},
    {(Sint16 *)people_script_2, (void *)people_pages_2},
    {(Sint16 *)people_script_3, (void *)people_pages_3},
    {(Sint16 *)people_script_4, (void *)people_pages_4},
    {(Sint16 *)people_script_5, NULL},
    {(Sint16 *)people_script_6, (void *)people_pages_6},
    {(Sint16 *)people_script_7, NULL},
    {(Sint16 *)people_script_8, (void *)people_pages_8},
    {(Sint16 *)people_script_9, (void *)people_pages_9},
    {(Sint16 *)people_script_10, (void *)people_pages_10},
    {(Sint16 *)people_script_11, NULL},
    {(Sint16 *)hint_script_12, (void *)hint_pages_12},
    {(Sint16 *)hint_script_13, (void *)hint_pages_13},
    {(Sint16 *)hint_script_14, (void *)hint_pages_14},
    {(Sint16 *)hint_script_15, (void *)hint_pages_15},
    {(Sint16 *)hint_script_16, (void *)hint_pages_16},
    {NULL, (void *)hint_pages_17},
    {(Sint16 *)hint_script_18, (void *)hint_pages_18},
    {(Sint16 *)hint_script_19, (void *)hint_pages_19},
};
#else
const struct script_row station_square_script_table[TEXT_LANGUAGES][STATION_SQUARE_SCRIPT_ROWS] = {
    {
        {(Sint16 *)people_script_0, (void *)station_square_japanese_runs_0},
        {(Sint16 *)people_script_1, NULL},
        {(Sint16 *)people_script_2, (void *)station_square_japanese_runs_2},
        {(Sint16 *)people_script_3, (void *)station_square_japanese_runs_3},
        {(Sint16 *)people_script_4, (void *)station_square_japanese_runs_4},
        {(Sint16 *)people_script_5, NULL},
        {(Sint16 *)people_script_6, (void *)station_square_japanese_runs_6},
        {(Sint16 *)people_script_7, NULL},
        {(Sint16 *)people_script_8, (void *)station_square_japanese_runs_8},
        {(Sint16 *)people_script_9, (void *)station_square_japanese_runs_9},
        {(Sint16 *)people_script_10, (void *)station_square_japanese_runs_10},
        {(Sint16 *)people_script_11, NULL},
        {(Sint16 *)hint_script_12, (void *)station_square_japanese_runs_12},
        {(Sint16 *)hint_script_13, (void *)station_square_japanese_runs_13},
        {(Sint16 *)hint_script_14, (void *)station_square_japanese_runs_14},
        {(Sint16 *)hint_script_15, (void *)station_square_japanese_runs_15},
        {(Sint16 *)hint_script_16, (void *)station_square_japanese_runs_16},
        {NULL, (void *)station_square_japanese_runs_17},
        {(Sint16 *)hint_script_18, (void *)station_square_japanese_runs_18},
        {(Sint16 *)hint_script_19, (void *)station_square_japanese_runs_19},
    },
    {
        {(Sint16 *)people_script_0, (void *)station_square_english_runs_0},
        {(Sint16 *)people_script_1, NULL},
        {(Sint16 *)people_script_2, (void *)station_square_english_runs_2},
        {(Sint16 *)people_script_3, (void *)station_square_english_runs_3},
        {(Sint16 *)people_script_4, (void *)station_square_english_runs_4},
        {(Sint16 *)people_script_5, NULL},
        {(Sint16 *)people_script_6, (void *)station_square_english_runs_6},
        {(Sint16 *)people_script_7, NULL},
        {(Sint16 *)people_script_8, (void *)station_square_english_runs_8},
        {(Sint16 *)people_script_9, (void *)station_square_english_runs_9},
        {(Sint16 *)people_script_10, (void *)station_square_english_runs_10},
        {(Sint16 *)people_script_11, NULL},
        {(Sint16 *)hint_script_12, (void *)station_square_english_runs_12},
        {(Sint16 *)hint_script_13, (void *)station_square_english_runs_13},
        {(Sint16 *)hint_script_14, (void *)station_square_english_runs_14},
        {(Sint16 *)hint_script_15, (void *)station_square_english_runs_15},
        {(Sint16 *)hint_script_16, (void *)station_square_english_runs_16},
        {NULL, (void *)station_square_english_runs_17},
        {(Sint16 *)hint_script_18, (void *)station_square_english_runs_18},
        {(Sint16 *)hint_script_19, (void *)station_square_english_runs_19},
    },
    {
        {(Sint16 *)people_script_0, (void *)station_square_french_runs_0},
        {(Sint16 *)people_script_1, NULL},
        {(Sint16 *)people_script_2, (void *)station_square_french_runs_2},
        {(Sint16 *)people_script_3, (void *)station_square_french_runs_3},
        {(Sint16 *)people_script_4, (void *)station_square_french_runs_4},
        {(Sint16 *)people_script_5, NULL},
        {(Sint16 *)people_script_6, (void *)station_square_french_runs_6},
        {(Sint16 *)people_script_7, NULL},
        {(Sint16 *)people_script_8, (void *)station_square_french_runs_8},
        {(Sint16 *)people_script_9, (void *)station_square_french_runs_9},
        {(Sint16 *)people_script_10, (void *)station_square_french_runs_10},
        {(Sint16 *)people_script_11, NULL},
        {(Sint16 *)hint_script_12, (void *)station_square_french_runs_12},
        {(Sint16 *)hint_script_13, (void *)station_square_french_runs_13},
        {(Sint16 *)hint_script_14, (void *)station_square_french_runs_14},
        {(Sint16 *)hint_script_15, (void *)station_square_french_runs_15},
        {(Sint16 *)hint_script_16, (void *)station_square_french_runs_16},
        {NULL, (void *)station_square_french_runs_17},
        {(Sint16 *)hint_script_18, (void *)station_square_french_runs_18},
        {(Sint16 *)hint_script_19, (void *)station_square_french_runs_19},
    },
    {
        {(Sint16 *)people_script_0, (void *)station_square_spanish_runs_0},
        {(Sint16 *)people_script_1, NULL},
        {(Sint16 *)people_script_2, (void *)station_square_spanish_runs_2},
        {(Sint16 *)people_script_3, (void *)station_square_spanish_runs_3},
        {(Sint16 *)people_script_4, (void *)station_square_spanish_runs_4},
        {(Sint16 *)people_script_5, NULL},
        {(Sint16 *)people_script_6, (void *)station_square_spanish_runs_6},
        {(Sint16 *)people_script_7, NULL},
        {(Sint16 *)people_script_8, (void *)station_square_spanish_runs_8},
        {(Sint16 *)people_script_9, (void *)station_square_spanish_runs_9},
        {(Sint16 *)people_script_10, (void *)station_square_spanish_runs_10},
        {(Sint16 *)people_script_11, NULL},
        {(Sint16 *)hint_script_12, (void *)station_square_spanish_runs_12},
        {(Sint16 *)hint_script_13, (void *)station_square_spanish_runs_13},
        {(Sint16 *)hint_script_14, (void *)station_square_spanish_runs_14},
        {(Sint16 *)hint_script_15, (void *)station_square_spanish_runs_15},
        {(Sint16 *)hint_script_16, (void *)station_square_spanish_runs_16},
        {NULL, (void *)station_square_spanish_runs_17},
        {(Sint16 *)hint_script_18, (void *)station_square_spanish_runs_18},
        {(Sint16 *)hint_script_19, (void *)station_square_spanish_runs_19},
    },
    {
        {(Sint16 *)people_script_0, (void *)station_square_german_runs_0},
        {(Sint16 *)people_script_1, NULL},
        {(Sint16 *)people_script_2, (void *)station_square_german_runs_2},
        {(Sint16 *)people_script_3, (void *)station_square_german_runs_3},
        {(Sint16 *)people_script_4, (void *)station_square_german_runs_4},
        {(Sint16 *)people_script_5, NULL},
        {(Sint16 *)people_script_6, (void *)station_square_german_runs_6},
        {(Sint16 *)people_script_7, NULL},
        {(Sint16 *)people_script_8, (void *)station_square_german_runs_8},
        {(Sint16 *)people_script_9, (void *)station_square_german_runs_9},
        {(Sint16 *)people_script_10, (void *)station_square_german_runs_10},
        {(Sint16 *)people_script_11, NULL},
        {(Sint16 *)hint_script_12, (void *)station_square_german_runs_12},
        {(Sint16 *)hint_script_13, (void *)station_square_german_runs_13},
        {(Sint16 *)hint_script_14, (void *)station_square_german_runs_14},
        {(Sint16 *)hint_script_15, (void *)station_square_german_runs_15},
        {(Sint16 *)hint_script_16, (void *)station_square_german_runs_16},
        {NULL, (void *)station_square_german_runs_17},
        {(Sint16 *)hint_script_18, (void *)station_square_german_runs_18},
        {(Sint16 *)hint_script_19, (void *)station_square_german_runs_19},
    },
};
#endif
/* clang-format on */

/* the people placed, people_count of them, in the order of placement */
static int people_count = 0;
static struct task *people[PEOPLE_MAX];

void station_square_people_place(void)
{
    const struct person_list *list;
    const struct person_spot *spot;
    struct script_pages *pick;
    struct task *task;
    struct person_work *work;
    int left;
    int row;

    people_count = 0;
    list = &people_lists[(Uint8)stage_get_stage_act()];
    spot = list->spots;
    left = list->count;
    if (spot == NULL) {
        return;
    }
    pick = heap_alloc(sizeof(struct script_pages));
    do {
        if (pick != NULL) {
            /* NOLINTNEXTLINE(bugprone-signed-char-misuse) */
            row = spot->row;
            if (script_pick(row, pick)) {
                task = task_create(TASK_WORK, 3, person_init);
                work = PERSON(task);
                work->pick = pick;
                pick = heap_alloc(sizeof(struct script_pages));
                work->row = row;
                work->pos = spot->pos;
                work->ang_y = spot->ang_y;
                /* NOLINTNEXTLINE(bugprone-signed-char-misuse) */
                work->kind = spot->kind;
                work->slot = people_count;
                people[people_count] = task;
                people_count++;
            }
        }
        spot++;
    } while (--left != 0 && people_count < PEOPLE_MAX);
    heap_free(pick);
}

/* destroy the people in reverse order of placement */
void station_square_people_remove(void)
{
    while (people_count != 0) {
        people_count--;
        if (people[people_count] != NULL) {
            task_destroy(people[people_count]);
            people[people_count] = NULL;
        }
    }
}

/* start the person, and give it its step, draw and destructor. the
 * WORK_SAME_PLACE tests always pass */
static void person_init(struct task *task)
{
    /* @hack redundant: pos tested a second time (ADD #32,R2 at 0x0c9119a0 and
     * 0x0c9119d0); tested once, 24 of 51 words differ */
    /* NOLINTBEGIN(misc-redundant-expression) */
    if (WORK_SAME_PLACE(struct person_work, pos) &&
        WORK_SAME_PLACE(struct person_work, id) &&
        WORK_SAME_PLACE(struct person_work, collision) &&
        WORK_SAME_PLACE(struct person_work, event) &&
        WORK_SAME_PLACE(struct person_work, pos) &&
        WORK_SAME_PLACE(struct person_work, flags)) {
        person_start(task);
        task->step = person_step;
        task->draw = person_draw;
        task->destructor = person_destroy;
    }
    /* NOLINTEND(misc-redundant-expression) */
}

/* load the kind's textures, add the person's talk and start its collision.
 * a kind with welds saves their vertices and takes the matrices that pose
 * them from the heap */
static void person_start(struct task *task)
{
    struct person_work *work = PERSON(task);
    const struct person_kind *kind = &people_kinds[work->kind];

    texture_load_character(kind->character);
    talk_add(task, &work->pos, &work->ang_y, &work->talking,
             kind->shape.radius + TALK_REACH, TALK_LEVEL);
    work->frame = 0.0F;
    collision_init(task, &kind->shape, COLLISION_OBJECT, 1, 1);
    if (kind->welds != NULL) {
        welds_save(kind->welds);
        work->weld_matrices = heap_alloc(WELD_MATRICES * sizeof(NJS_MATRIX));
    }
}

/* advance the action a frame, back to 0 once it passes the last, and draw
 * the person. on a frame's first step, a kind with welds then poses them at
 * the new frame */
static void person_animate(struct task *task)
{
    struct person_work *work = PERSON(task);
    const struct person_kind *kind = &people_kinds[work->kind];

    /* @hack spelling: the frame's wrap as one conditional expression, which
     * loads kind->welds into R3 after the draw (MOV.L @(R0,R13),R3 at
     * 0x0c911b30). as an if, R2 takes it and 2 of 63 words differ */
    ((work->frame = work->frame + 1.0F) > kind->action->motion->nbFrame - 1.0F)
        ? (void)(work->frame = 0.0F)
        : (void)0;
    person_draw(task);
    if (kind->welds != NULL && !frame_step) {
        welds_pose(kind->action, kind->welds, work->weld_matrices,
                   kind->last_node, work->frame);
    }
}

/* animate the person. once its message has ended, end the talk, clear player
 * 0's look and go back to person_step */
static void person_listen(struct task *task)
{
    struct person_work *work = PERSON(task);

    if (!work->shown) {
        talk_end();
        player_clear_look(0);
        task->step = person_step;
    }
    person_animate(task);
}

/* while no event has control, register the person's collision and animate
 * it. once player 0 starts talking to it, run its row again and show the
 * pick. when the heap has no room or the script fails, show the last pick
 * instead. player 0 then looks at the person's eye height until
 * person_listen ends the talk */
static void person_step(struct task *task)
{
    struct person_work *work = PERSON(task);
    const struct person_kind *kind = &people_kinds[work->kind];
    struct script_pages *pick;
    NJS_POINT3 eye;

    if (event_in_control()) {
        return;
    }
    collision_register((struct task_work *)work);
    if (work->talking) {
        pick = heap_alloc(sizeof(struct script_pages));
        if (pick != NULL && script_pick(work->row, pick)) {
            heap_free(work->pick);
            work->pick = pick;
        } else {
            heap_free(pick);
        }
        message_set_shown(&work->shown);
        script_show(work->pick);
        eye.x = work->pos.x;
        eye.y = work->pos.y + kind->eye;
        eye.z = work->pos.z;
        player_set_look_point(0, &eye);
        work->talking = FALSE;
        task->step = person_listen;
    }
    person_animate(task);
}

/* on a frame's first step, while no event has control and the sphere of
 * VIEW_RADIUS about the person is in view, draw the person and its shadow */
static void person_draw(struct task *task)
{
    struct person_work *work = PERSON(task);
    const struct person_kind *kind;
    Float lift;
    NJS_TEXLIST *texlist;
    NJS_ACTION *action;
    Angle ang;

    if (!frame_step &&
        draw_in_view(work->pos.x, work->pos.y, work->pos.z, VIEW_RADIUS) &&
        !event_in_control()) {
        njPushMatrix(NULL);
        kind = &people_kinds[work->kind];
        lift = kind->lift;
        texlist = kind->texlist;
        action = kind->action;
        njTranslateV(NULL, &work->pos);
        shadow_draw_person(kind->shape.radius);
        njTranslate(NULL, 0.0F, lift, 0.0F);
        TURN_VIA(njRotateY, work->ang_y, ang);
        if (work->kind == PERSON_FROG) {
            TURN_VIA(njRotateZ, work->ang_z, ang);
        }
        draw_set_palette(DRAW_PLAYER_PALETTE);
        njSetTexture(texlist);
        draw_action(action, work->frame);
        draw_set_palette(0);
        njPopMatrix(1);
    }
}

/* restore the welds' vertices, and give back their matrices, the kind's
 * textures, the pick and the talk */
static void person_destroy(struct task *task)
{
    struct person_work *work = PERSON(task);
    const struct person_kind *kind = &people_kinds[work->kind];

    if (kind->welds != NULL) {
        welds_restore(kind->welds);
        heap_free(work->weld_matrices);
    }
    texture_release_character(kind->character);
    heap_free(work->pick);
    talk_remove(task);
}

/* save each weld's shared vertices, a's point and normal then b's, and find
 * its two nodes in the model. the heap must have room */
static void welds_save(struct weld *weld)
{
    NJS_POINT3 *saved;
    NJS_MODEL *model_a;
    NJS_MODEL *model_b;
    int i;

    for (; weld->base != NULL; weld++) {
        weld->vertices = heap_alloc(weld->count * (4 * sizeof(NJS_POINT3)));
        model_a = weld->object_a->model;
        model_b = weld->object_b->model;
        saved = weld->vertices;
        for (i = 0; i < weld->count; i++) {
            *saved++ = model_a->points[weld->indices[i * 2]];
            *saved++ = model_a->normals[weld->indices[i * 2]];
            *saved++ = model_b->points[weld->indices[(i * 2) + 1]];
            *saved++ = model_b->normals[weld->indices[(i * 2) + 1]];
        }
        weld->node_a = tree_node_index(weld->base, weld->object_a);
        weld->node_b = tree_node_index(weld->base, weld->object_b);
    }
}

/* pose the action at frame as far as last_node. in each weld of the action's
 * model, a's shared vertices go back to the copy welds_save made. b's move
 * onto them, through a's matrix and b's inverse */
static void welds_pose(NJS_ACTION *action, struct weld *weld,
                       NJS_MATRIX *matrices, Uint32 last_node, Float frame)
{
    NJS_MATRIX *matrix_a = matrices++;
    NJS_MATRIX *matrix_b = matrices++;
    NJS_MATRIX *inverse_a = matrices++;
    NJS_MATRIX *inverse_b = matrices;
    NJS_POINT3 *points_a;
    NJS_VECTOR *normals_a;
    NJS_POINT3 *points_b;
    NJS_VECTOR *normals_b;
    int i;
    int index_a;
    int index_b;

    pose_action(&_unit_matrix_, action, frame, last_node, NULL);
    for (; weld->base != NULL; weld++) {
        if (weld->base == action->object) {
            pose_get_matrix(weld->node_a, matrix_a);
            pose_get_matrix(weld->node_b, matrix_b);
            njSetMatrix(inverse_a, matrix_a);
            njSetMatrix(inverse_b, matrix_b);
            njInvertMatrix(inverse_a);
            njInvertMatrix(inverse_b);
            njPushMatrix(inverse_b);
            njMultiMatrix(NULL, matrix_a);
            points_a = weld->object_a->model->points;
            normals_a = weld->object_a->model->normals;
            points_b = weld->object_b->model->points;
            normals_b = weld->object_b->model->normals;
            for (i = 0; i < weld->count; i++) {
                index_a = weld->indices[i * 2];
                index_b = weld->indices[(i * 2) + 1];
                points_a[index_a] = weld->vertices[i * 4];
                njCalcPoint(NULL, &points_a[index_a], &points_b[index_b]);
                normals_a[index_a] = weld->vertices[(i * 4) + 1];
                njCalcVector(NULL, &normals_a[index_a], &normals_b[index_b]);
            }
            njPopMatrix(1);
        }
    }
}

/* restore each weld's saved vertices, and free the copy */
static void welds_restore(struct weld *weld)
{
    NJS_POINT3 *saved;
    NJS_MODEL *model_a;
    NJS_MODEL *model_b;
    int i;

    for (; weld->base != NULL; weld++) {
        saved = weld->vertices;
        model_a = weld->object_a->model;
        model_b = weld->object_b->model;
        for (i = 0; i < weld->count; i++) {
            model_a->points[weld->indices[i * 2]] = *saved++;
            model_a->normals[weld->indices[i * 2]] = *saved++;
            model_b->points[weld->indices[(i * 2) + 1]] = *saved++;
            model_b->normals[weld->indices[(i * 2) + 1]] = *saved++;
        }
        heap_free(weld->vertices);
    }
}
