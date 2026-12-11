/* the Egg Carrier outside's script table, and the people each act places */
#include <sg_xpt.h>

#include "adv0100/scripts.h"
#include "event/script.h"
#include "player/player.h"
#include "progress/progress.h"
#if REGION > REGION_JAPAN
#include "system/language.h"
#endif

#if REGION <= REGION_JAPAN
#define TEXT_1_LENGTH 42
#define TEXT_2_LENGTH 35
#define TEXT_3_LENGTH 44
#define TEXT_4_LENGTH 51
#define TEXT_5_LENGTH 55
#define TEXT_6_LENGTH 57
#define TEXT_7_LENGTH 34
#define TEXT_8_LENGTH 20
#define TEXT_9_LENGTH 63
#define TEXT_10_LENGTH 47
#define TEXT_11_LENGTH 47
#define TEXT_12_LENGTH 63
#define TEXT_13_LENGTH 32
#define TEXT_14_LENGTH 8
#define TEXT_15_LENGTH 63
#define TEXT_16_LENGTH 40
#define TEXT_17_LENGTH 16
#define TEXT_18_LENGTH 36
#define TEXT_19_LENGTH 36
#define TEXT_20_LENGTH 12
#define TEXT_21_LENGTH 28
#define TEXT_22_LENGTH 43
#define TEXT_23_LENGTH 28
#include "adv0100/scripts/text.inc"
#else
#define TEXT_1_LENGTH 43
#define TEXT_2_LENGTH 36
#define TEXT_3_LENGTH 45
#define TEXT_4_LENGTH 52
#define TEXT_5_LENGTH 56
#define TEXT_6_LENGTH 58
#define TEXT_7_LENGTH 35
#define TEXT_8_LENGTH 21
#define TEXT_9_LENGTH 64
#define TEXT_10_LENGTH 48
#define TEXT_11_LENGTH 48
#define TEXT_12_LENGTH 64
#define TEXT_13_LENGTH 33
#define TEXT_14_LENGTH 9
#define TEXT_15_LENGTH 64
#define TEXT_16_LENGTH 42
#define TEXT_17_LENGTH 17
#define TEXT_18_LENGTH 37
#define TEXT_19_LENGTH 37
#define TEXT_20_LENGTH 13
#define TEXT_21_LENGTH 29
#define TEXT_22_LENGTH 44
#define TEXT_23_LENGTH 29
#define TEXT_24_LENGTH 14
#define TEXT_25_LENGTH 35
#define TEXT_26_LENGTH 32
#define TEXT_27_LENGTH 67
#define TEXT_28_LENGTH 60
#define TEXT_29_LENGTH 65
#define TEXT_30_LENGTH 39
#define TEXT_31_LENGTH 26
#define TEXT_32_LENGTH 64
#define TEXT_33_LENGTH 59
#define TEXT_34_LENGTH 49
#define TEXT_35_LENGTH 24
#define TEXT_36_LENGTH 52
#define TEXT_37_LENGTH 32
#define TEXT_38_LENGTH 9
#define TEXT_39_LENGTH 44
#define TEXT_40_LENGTH 44
#define TEXT_41_LENGTH 19
#define TEXT_42_LENGTH 53
#define TEXT_43_LENGTH 14
#define TEXT_44_LENGTH 31
#define TEXT_45_LENGTH 33
#define TEXT_46_LENGTH 15
#define TEXT_47_LENGTH 28
#define TEXT_48_LENGTH 47
#define TEXT_49_LENGTH 30
#define TEXT_50_LENGTH 47
#define TEXT_51_LENGTH 7
#define TEXT_52_LENGTH 34
#define TEXT_53_LENGTH 38
#define TEXT_54_LENGTH 64
#define TEXT_55_LENGTH 69
#define TEXT_56_LENGTH 69
#define TEXT_57_LENGTH 31
#define TEXT_58_LENGTH 33
#define TEXT_59_LENGTH 60
#define TEXT_60_LENGTH 55
#define TEXT_61_LENGTH 58
#define TEXT_62_LENGTH 18
#define TEXT_63_LENGTH 67
#define TEXT_64_LENGTH 68
#define TEXT_65_LENGTH 33
#define TEXT_66_LENGTH 8
#define TEXT_67_LENGTH 62
#define TEXT_68_LENGTH 47
#define TEXT_69_LENGTH 23
#define TEXT_70_LENGTH 57
#define TEXT_71_LENGTH 14
#define TEXT_72_LENGTH 34
#define TEXT_73_LENGTH 25
#define TEXT_74_LENGTH 29
#define TEXT_75_LENGTH 39
#define TEXT_76_LENGTH 31
#define TEXT_77_LENGTH 26
#define TEXT_78_LENGTH 25
#define TEXT_79_LENGTH 13
#define TEXT_80_LENGTH 38
#define TEXT_81_LENGTH 31
#define TEXT_82_LENGTH 62
#define TEXT_83_LENGTH 58
#define TEXT_84_LENGTH 60
#define TEXT_85_LENGTH 31
#define TEXT_86_LENGTH 32
#define TEXT_87_LENGTH 62
#define TEXT_88_LENGTH 47
#define TEXT_89_LENGTH 45
#define TEXT_90_LENGTH 25
#define TEXT_91_LENGTH 60
#define TEXT_92_LENGTH 34
#define TEXT_93_LENGTH 8
#define TEXT_94_LENGTH 26
#define TEXT_95_LENGTH 32
#define TEXT_96_LENGTH 19
#define TEXT_97_LENGTH 60
#define TEXT_98_LENGTH 13
#define TEXT_99_LENGTH 37
#define TEXT_100_LENGTH 36
#define TEXT_101_LENGTH 14
#define TEXT_102_LENGTH 28
#define TEXT_103_LENGTH 48
#define TEXT_104_LENGTH 26
#define TEXT_105_LENGTH 45
#define TEXT_106_LENGTH 14
#define TEXT_107_LENGTH 34
#define TEXT_108_LENGTH 36
#define TEXT_109_LENGTH 66
#define TEXT_110_LENGTH 66
#define TEXT_111_LENGTH 70
#define TEXT_112_LENGTH 46
#define TEXT_113_LENGTH 23
#define TEXT_114_LENGTH 66
#define TEXT_115_LENGTH 63
#define TEXT_116_LENGTH 51
#define TEXT_117_LENGTH 30
#define TEXT_118_LENGTH 51
#define TEXT_119_LENGTH 29
#define TEXT_120_LENGTH 42
#define TEXT_121_LENGTH 60
#define TEXT_122_LENGTH 15
#define TEXT_123_LENGTH 62
#define TEXT_124_LENGTH 9
#define TEXT_125_LENGTH 20
#define TEXT_126_LENGTH 45
#define TEXT_127_LENGTH 48
#define TEXT_128_LENGTH 17
#define TEXT_129_LENGTH 32
#define TEXT_130_LENGTH 46
#define TEXT_131_LENGTH 32
#define TEXT_132_LENGTH 54
#include "adv0100/scripts/text.inc"
#include "adv0100/scripts/values.inc"

/* each row's runs of pages in each text language, before the rest, as
 * US lays them out. a page's steps are the disc's, in values.inc */
static const struct script_page egg_carrier_japanese_runs_7[2] = {
    {TEXT_1, VALUE_1},
    {NULL, 0},
};
static const struct script_page egg_carrier_japanese_runs_8[2] = {
    {TEXT_2, VALUE_2},
    {NULL, 0},
};
static const struct script_page egg_carrier_japanese_runs_9[2] = {
    {TEXT_3, VALUE_3},
    {NULL, 0},
};
static const struct script_page egg_carrier_japanese_runs_13[2] = {
    {TEXT_4, VALUE_4},
    {NULL, 0},
};
static const struct script_page egg_carrier_japanese_runs_14[2] = {
    {TEXT_5, VALUE_5},
    {NULL, 0},
};
static const struct script_page egg_carrier_japanese_runs_15[2] = {
    {TEXT_6, VALUE_6},
    {NULL, 0},
};
static const struct script_page egg_carrier_japanese_runs_16[4] = {
    {TEXT_7, VALUE_7},
    {NULL, 0},
    {TEXT_7, VALUE_8},
    {NULL, 0},
};
static const struct script_page egg_carrier_japanese_runs_17[2] = {
    {TEXT_8, VALUE_9},
    {NULL, 0},
};
static const struct script_page egg_carrier_japanese_runs_18[2] = {
    {TEXT_9, VALUE_10},
    {NULL, 0},
};
static const struct script_page egg_carrier_japanese_runs_19[2] = {
    {TEXT_10, VALUE_11},
    {NULL, 0},
};
static const struct script_page egg_carrier_japanese_runs_20[2] = {
    {TEXT_11, VALUE_12},
    {NULL, 0},
};
static const struct script_page egg_carrier_japanese_runs_21[14] = {
    {TEXT_12, VALUE_13}, {NULL, 0}, {TEXT_12, VALUE_14}, {NULL, 0},
    {TEXT_12, VALUE_15}, {NULL, 0}, {TEXT_12, VALUE_16}, {NULL, 0},
    {TEXT_12, VALUE_17}, {NULL, 0}, {TEXT_12, VALUE_18}, {NULL, 0},
    {TEXT_13, VALUE_19}, {NULL, 0},
};
static const struct script_page egg_carrier_japanese_runs_22[7] = {
    {TEXT_14, VALUE_20}, {TEXT_15, VALUE_21}, {TEXT_16, VALUE_22}, {NULL, 0},
    {TEXT_14, VALUE_23}, {TEXT_17, VALUE_24}, {NULL, 0},
};
static const struct script_page egg_carrier_japanese_runs_23[6] = {
    {TEXT_18, VALUE_25}, {NULL, 0},           {TEXT_18, VALUE_26},
    {NULL, 0},           {TEXT_19, VALUE_27}, {NULL, 0},
};
static const struct script_page egg_carrier_japanese_runs_24[21] = {
    {TEXT_20, VALUE_28}, {TEXT_21, VALUE_29}, {NULL, 0},
    {TEXT_20, VALUE_30}, {TEXT_21, VALUE_31}, {NULL, 0},
    {TEXT_20, VALUE_32}, {TEXT_21, VALUE_33}, {NULL, 0},
    {TEXT_20, VALUE_34}, {TEXT_21, VALUE_35}, {NULL, 0},
    {TEXT_20, VALUE_36}, {TEXT_21, VALUE_37}, {NULL, 0},
    {TEXT_20, VALUE_38}, {TEXT_21, VALUE_39}, {NULL, 0},
    {TEXT_20, VALUE_40}, {TEXT_22, VALUE_41}, {NULL, 0},
};
static const struct script_page egg_carrier_japanese_runs_25[21] = {
    {TEXT_20, VALUE_42}, {TEXT_23, VALUE_43}, {NULL, 0},
    {TEXT_20, VALUE_44}, {TEXT_23, VALUE_45}, {NULL, 0},
    {TEXT_20, VALUE_46}, {TEXT_23, VALUE_47}, {NULL, 0},
    {TEXT_20, VALUE_48}, {TEXT_23, VALUE_49}, {NULL, 0},
    {TEXT_20, VALUE_50}, {TEXT_23, VALUE_51}, {NULL, 0},
    {TEXT_20, VALUE_52}, {TEXT_23, VALUE_53}, {NULL, 0},
    {TEXT_20, VALUE_54}, {TEXT_22, VALUE_55}, {NULL, 0},
};
static const struct script_page egg_carrier_english_runs_7[2] = {
    {TEXT_24, VALUE_56},
    {NULL, 0},
};
static const struct script_page egg_carrier_english_runs_8[2] = {
    {TEXT_25, VALUE_57},
    {NULL, 0},
};
static const struct script_page egg_carrier_english_runs_9[2] = {
    {TEXT_26, VALUE_58},
    {NULL, 0},
};
static const struct script_page egg_carrier_english_runs_13[2] = {
    {TEXT_27, VALUE_59},
    {NULL, 0},
};
static const struct script_page egg_carrier_english_runs_14[2] = {
    {TEXT_28, VALUE_60},
    {NULL, 0},
};
static const struct script_page egg_carrier_english_runs_15[2] = {
    {TEXT_29, VALUE_61},
    {NULL, 0},
};
static const struct script_page egg_carrier_english_runs_16[4] = {
    {TEXT_30, VALUE_62},
    {NULL, 0},
    {TEXT_30, VALUE_63},
    {NULL, 0},
};
static const struct script_page egg_carrier_english_runs_17[2] = {
    {TEXT_31, VALUE_64},
    {NULL, 0},
};
static const struct script_page egg_carrier_english_runs_18[2] = {
    {TEXT_32, VALUE_65},
    {NULL, 0},
};
static const struct script_page egg_carrier_english_runs_19[2] = {
    {TEXT_33, VALUE_66},
    {NULL, 0},
};
static const struct script_page egg_carrier_english_runs_20[3] = {
    {TEXT_34, VALUE_67},
    {TEXT_35, VALUE_68},
    {NULL, 0},
};
static const struct script_page egg_carrier_english_runs_21[14] = {
    {TEXT_36, VALUE_69}, {NULL, 0}, {TEXT_36, VALUE_70}, {NULL, 0},
    {TEXT_36, VALUE_71}, {NULL, 0}, {TEXT_36, VALUE_72}, {NULL, 0},
    {TEXT_36, VALUE_73}, {NULL, 0}, {TEXT_36, VALUE_74}, {NULL, 0},
    {TEXT_37, VALUE_75}, {NULL, 0},
};
static const struct script_page egg_carrier_english_runs_22[9] = {
    {TEXT_38, VALUE_76}, {TEXT_39, VALUE_77}, {TEXT_40, VALUE_78},
    {TEXT_41, VALUE_79}, {TEXT_42, VALUE_80}, {NULL, 0},
    {TEXT_38, VALUE_81}, {TEXT_43, VALUE_82}, {NULL, 0},
};
static const struct script_page egg_carrier_english_runs_23[6] = {
    {TEXT_44, VALUE_83}, {NULL, 0},           {TEXT_44, VALUE_84},
    {NULL, 0},           {TEXT_45, VALUE_85}, {NULL, 0},
};
static const struct script_page egg_carrier_english_runs_24[21] = {
    {TEXT_46, VALUE_86}, {TEXT_47, VALUE_87}, {NULL, 0},
    {TEXT_46, VALUE_88}, {TEXT_47, VALUE_89}, {NULL, 0},
    {TEXT_46, VALUE_90}, {TEXT_47, VALUE_91}, {NULL, 0},
    {TEXT_46, VALUE_92}, {TEXT_47, VALUE_93}, {NULL, 0},
    {TEXT_46, VALUE_94}, {TEXT_47, VALUE_95}, {NULL, 0},
    {TEXT_46, VALUE_96}, {TEXT_47, VALUE_97}, {NULL, 0},
    {TEXT_46, VALUE_98}, {TEXT_48, VALUE_99}, {NULL, 0},
};
static const struct script_page egg_carrier_english_runs_25[21] = {
    {TEXT_46, VALUE_100}, {TEXT_49, VALUE_101}, {NULL, 0},
    {TEXT_46, VALUE_102}, {TEXT_49, VALUE_103}, {NULL, 0},
    {TEXT_46, VALUE_104}, {TEXT_49, VALUE_105}, {NULL, 0},
    {TEXT_46, VALUE_106}, {TEXT_49, VALUE_107}, {NULL, 0},
    {TEXT_46, VALUE_108}, {TEXT_49, VALUE_109}, {NULL, 0},
    {TEXT_46, VALUE_110}, {TEXT_49, VALUE_111}, {NULL, 0},
    {TEXT_46, VALUE_112}, {TEXT_50, VALUE_113}, {NULL, 0},
};
static const struct script_page egg_carrier_french_runs_7[2] = {
    {TEXT_51, VALUE_114},
    {NULL, 0},
};
static const struct script_page egg_carrier_french_runs_8[2] = {
    {TEXT_52, VALUE_115},
    {NULL, 0},
};
static const struct script_page egg_carrier_french_runs_9[2] = {
    {TEXT_53, VALUE_116},
    {NULL, 0},
};
static const struct script_page egg_carrier_french_runs_13[2] = {
    {TEXT_54, VALUE_117},
    {NULL, 0},
};
static const struct script_page egg_carrier_french_runs_14[2] = {
    {TEXT_55, VALUE_118},
    {NULL, 0},
};
static const struct script_page egg_carrier_french_runs_15[2] = {
    {TEXT_56, VALUE_119},
    {NULL, 0},
};
static const struct script_page egg_carrier_french_runs_16[4] = {
    {TEXT_57, VALUE_120},
    {NULL, 0},
    {TEXT_57, VALUE_121},
    {NULL, 0},
};
static const struct script_page egg_carrier_french_runs_17[2] = {
    {TEXT_58, VALUE_122},
    {NULL, 0},
};
static const struct script_page egg_carrier_french_runs_18[2] = {
    {TEXT_59, VALUE_123},
    {NULL, 0},
};
static const struct script_page egg_carrier_french_runs_19[2] = {
    {TEXT_60, VALUE_124},
    {NULL, 0},
};
static const struct script_page egg_carrier_french_runs_20[3] = {
    {TEXT_61, VALUE_125},
    {TEXT_62, VALUE_126},
    {NULL, 0},
};
static const struct script_page egg_carrier_french_runs_21[14] = {
    {TEXT_63, VALUE_127}, {NULL, 0}, {TEXT_64, VALUE_128}, {NULL, 0},
    {TEXT_64, VALUE_129}, {NULL, 0}, {TEXT_64, VALUE_130}, {NULL, 0},
    {TEXT_64, VALUE_131}, {NULL, 0}, {TEXT_64, VALUE_132}, {NULL, 0},
    {TEXT_65, VALUE_133}, {NULL, 0},
};
static const struct script_page egg_carrier_french_runs_22[9] = {
    {TEXT_66, VALUE_134}, {TEXT_67, VALUE_135}, {TEXT_68, VALUE_136},
    {TEXT_69, VALUE_137}, {TEXT_70, VALUE_138}, {NULL, 0},
    {TEXT_66, VALUE_139}, {TEXT_71, VALUE_140}, {NULL, 0},
};
static const struct script_page egg_carrier_french_runs_23[6] = {
    {TEXT_72, VALUE_141}, {NULL, 0}, {TEXT_72, VALUE_142}, {NULL, 0},
    {TEXT_72, VALUE_143}, {NULL, 0},
};
static const struct script_page egg_carrier_french_runs_24[21] = {
    {TEXT_73, VALUE_144}, {TEXT_74, VALUE_145}, {NULL, 0},
    {TEXT_73, VALUE_146}, {TEXT_74, VALUE_147}, {NULL, 0},
    {TEXT_73, VALUE_148}, {TEXT_74, VALUE_149}, {NULL, 0},
    {TEXT_73, VALUE_150}, {TEXT_74, VALUE_151}, {NULL, 0},
    {TEXT_73, VALUE_152}, {TEXT_74, VALUE_153}, {NULL, 0},
    {TEXT_73, VALUE_154}, {TEXT_74, VALUE_155}, {NULL, 0},
    {TEXT_73, VALUE_156}, {TEXT_75, VALUE_157}, {NULL, 0},
};
static const struct script_page egg_carrier_french_runs_25[21] = {
    {TEXT_73, VALUE_158}, {TEXT_76, VALUE_159}, {NULL, 0},
    {TEXT_77, VALUE_160}, {TEXT_76, VALUE_161}, {NULL, 0},
    {TEXT_73, VALUE_162}, {TEXT_76, VALUE_163}, {NULL, 0},
    {TEXT_73, VALUE_164}, {TEXT_76, VALUE_165}, {NULL, 0},
    {TEXT_73, VALUE_166}, {TEXT_76, VALUE_167}, {NULL, 0},
    {TEXT_73, VALUE_168}, {TEXT_76, VALUE_169}, {NULL, 0},
    {TEXT_73, VALUE_170}, {TEXT_78, VALUE_171}, {NULL, 0},
};
static const struct script_page egg_carrier_spanish_runs_7[2] = {
    {TEXT_79, VALUE_172},
    {NULL, 0},
};
static const struct script_page egg_carrier_spanish_runs_8[2] = {
    {TEXT_80, VALUE_173},
    {NULL, 0},
};
static const struct script_page egg_carrier_spanish_runs_9[2] = {
    {TEXT_81, VALUE_174},
    {NULL, 0},
};
static const struct script_page egg_carrier_spanish_runs_13[2] = {
    {TEXT_82, VALUE_175},
    {NULL, 0},
};
static const struct script_page egg_carrier_spanish_runs_14[2] = {
    {TEXT_83, VALUE_176},
    {NULL, 0},
};
static const struct script_page egg_carrier_spanish_runs_15[2] = {
    {TEXT_84, VALUE_177},
    {NULL, 0},
};
static const struct script_page egg_carrier_spanish_runs_16[4] = {
    {TEXT_85, VALUE_178},
    {NULL, 0},
    {TEXT_85, VALUE_179},
    {NULL, 0},
};
static const struct script_page egg_carrier_spanish_runs_17[2] = {
    {TEXT_86, VALUE_180},
    {NULL, 0},
};
static const struct script_page egg_carrier_spanish_runs_18[2] = {
    {TEXT_87, VALUE_181},
    {NULL, 0},
};
static const struct script_page egg_carrier_spanish_runs_19[2] = {
    {TEXT_88, VALUE_182},
    {NULL, 0},
};
static const struct script_page egg_carrier_spanish_runs_20[3] = {
    {TEXT_89, VALUE_183},
    {TEXT_90, VALUE_184},
    {NULL, 0},
};
static const struct script_page egg_carrier_spanish_runs_21[14] = {
    {TEXT_91, VALUE_185}, {NULL, 0}, {TEXT_91, VALUE_186}, {NULL, 0},
    {TEXT_91, VALUE_187}, {NULL, 0}, {TEXT_91, VALUE_188}, {NULL, 0},
    {TEXT_91, VALUE_189}, {NULL, 0}, {TEXT_91, VALUE_190}, {NULL, 0},
    {TEXT_92, VALUE_191}, {NULL, 0},
};
static const struct script_page egg_carrier_spanish_runs_22[9] = {
    {TEXT_93, VALUE_192}, {TEXT_94, VALUE_193}, {TEXT_95, VALUE_194},
    {TEXT_96, VALUE_195}, {TEXT_97, VALUE_196}, {NULL, 0},
    {TEXT_93, VALUE_197}, {TEXT_98, VALUE_198}, {NULL, 0},
};
static const struct script_page egg_carrier_spanish_runs_23[6] = {
    {TEXT_99, VALUE_199},  {NULL, 0}, {TEXT_99, VALUE_200}, {NULL, 0},
    {TEXT_100, VALUE_201}, {NULL, 0},
};
static const struct script_page egg_carrier_spanish_runs_24[21] = {
    {TEXT_101, VALUE_202}, {TEXT_102, VALUE_203}, {NULL, 0},
    {TEXT_101, VALUE_204}, {TEXT_102, VALUE_205}, {NULL, 0},
    {TEXT_101, VALUE_206}, {TEXT_102, VALUE_207}, {NULL, 0},
    {TEXT_101, VALUE_208}, {TEXT_102, VALUE_209}, {NULL, 0},
    {TEXT_101, VALUE_210}, {TEXT_102, VALUE_211}, {NULL, 0},
    {TEXT_101, VALUE_212}, {TEXT_102, VALUE_213}, {NULL, 0},
    {TEXT_101, VALUE_214}, {TEXT_103, VALUE_215}, {NULL, 0},
};
static const struct script_page egg_carrier_spanish_runs_25[21] = {
    {TEXT_101, VALUE_216}, {TEXT_104, VALUE_217}, {NULL, 0},
    {TEXT_101, VALUE_218}, {TEXT_104, VALUE_219}, {NULL, 0},
    {TEXT_101, VALUE_220}, {TEXT_104, VALUE_221}, {NULL, 0},
    {TEXT_101, VALUE_222}, {TEXT_104, VALUE_223}, {NULL, 0},
    {TEXT_101, VALUE_224}, {TEXT_104, VALUE_225}, {NULL, 0},
    {TEXT_101, VALUE_226}, {TEXT_104, VALUE_227}, {NULL, 0},
    {TEXT_101, VALUE_228}, {TEXT_105, VALUE_229}, {NULL, 0},
};
static const struct script_page egg_carrier_german_runs_7[2] = {
    {TEXT_106, VALUE_230},
    {NULL, 0},
};
static const struct script_page egg_carrier_german_runs_8[2] = {
    {TEXT_107, VALUE_231},
    {NULL, 0},
};
static const struct script_page egg_carrier_german_runs_9[2] = {
    {TEXT_108, VALUE_232},
    {NULL, 0},
};
static const struct script_page egg_carrier_german_runs_13[2] = {
    {TEXT_109, VALUE_233},
    {NULL, 0},
};
static const struct script_page egg_carrier_german_runs_14[2] = {
    {TEXT_110, VALUE_234},
    {NULL, 0},
};
static const struct script_page egg_carrier_german_runs_15[2] = {
    {TEXT_111, VALUE_235},
    {NULL, 0},
};
static const struct script_page egg_carrier_german_runs_16[4] = {
    {TEXT_112, VALUE_236},
    {NULL, 0},
    {TEXT_112, VALUE_237},
    {NULL, 0},
};
static const struct script_page egg_carrier_german_runs_17[2] = {
    {TEXT_113, VALUE_238},
    {NULL, 0},
};
static const struct script_page egg_carrier_german_runs_18[2] = {
    {TEXT_114, VALUE_239},
    {NULL, 0},
};
static const struct script_page egg_carrier_german_runs_19[2] = {
    {TEXT_115, VALUE_240},
    {NULL, 0},
};
static const struct script_page egg_carrier_german_runs_20[3] = {
    {TEXT_116, VALUE_241},
    {TEXT_117, VALUE_242},
    {NULL, 0},
};
static const struct script_page egg_carrier_german_runs_21[14] = {
    {TEXT_118, VALUE_243}, {NULL, 0}, {TEXT_118, VALUE_244}, {NULL, 0},
    {TEXT_118, VALUE_245}, {NULL, 0}, {TEXT_118, VALUE_246}, {NULL, 0},
    {TEXT_118, VALUE_247}, {NULL, 0}, {TEXT_118, VALUE_248}, {NULL, 0},
    {TEXT_119, VALUE_249}, {NULL, 0},
};
static const struct script_page egg_carrier_german_runs_22[9] = {
    {TEXT_38, VALUE_250},  {TEXT_120, VALUE_251}, {TEXT_121, VALUE_252},
    {TEXT_122, VALUE_253}, {TEXT_123, VALUE_254}, {NULL, 0},
    {TEXT_124, VALUE_255}, {TEXT_125, VALUE_256}, {NULL, 0},
};
static const struct script_page egg_carrier_german_runs_23[6] = {
    {TEXT_126, VALUE_257}, {NULL, 0}, {TEXT_126, VALUE_258}, {NULL, 0},
    {TEXT_127, VALUE_259}, {NULL, 0},
};
static const struct script_page egg_carrier_german_runs_24[21] = {
    {TEXT_128, VALUE_260}, {TEXT_129, VALUE_261}, {NULL, 0},
    {TEXT_128, VALUE_262}, {TEXT_129, VALUE_263}, {NULL, 0},
    {TEXT_128, VALUE_264}, {TEXT_129, VALUE_265}, {NULL, 0},
    {TEXT_128, VALUE_266}, {TEXT_129, VALUE_267}, {NULL, 0},
    {TEXT_128, VALUE_268}, {TEXT_129, VALUE_269}, {NULL, 0},
    {TEXT_128, VALUE_270}, {TEXT_129, VALUE_271}, {NULL, 0},
    {TEXT_128, VALUE_272}, {TEXT_130, VALUE_273}, {NULL, 0},
};
static const struct script_page egg_carrier_german_runs_25[21] = {
    {TEXT_128, VALUE_274}, {TEXT_131, VALUE_275}, {NULL, 0},
    {TEXT_128, VALUE_276}, {TEXT_131, VALUE_277}, {NULL, 0},
    {TEXT_128, VALUE_278}, {TEXT_131, VALUE_279}, {NULL, 0},
    {TEXT_128, VALUE_280}, {TEXT_131, VALUE_281}, {NULL, 0},
    {TEXT_128, VALUE_282}, {TEXT_131, VALUE_283}, {NULL, 0},
    {TEXT_128, VALUE_284}, {TEXT_131, VALUE_285}, {NULL, 0},
    {TEXT_128, VALUE_286}, {TEXT_132, VALUE_287}, {NULL, 0},
};
#endif

/* act 0's people, whose rows are 0 to 4 */
static const struct person_spot outside_people_act0[5] = {
    {{115.0F, 744.0F, -480.0F}, 0, -18263, 0, 0, PERSON_BIG},
    {{20.0F, 780.0F, -421.0F}, 0, -24576, 0, 1, PERSON_EGGMOBILE},
    {{-44.9F, 745.6F, -231.87F}, 718, 29278, 281, 2, PERSON_SONIC},
    {{0.0F, 780.0F, -386.0F}, 0, 16384, 0, 3, PERSON_EGGMOBILE},
    {{5.3F, 745.0F, -500.7F}, 0, 26624, 0, 4, PERSON_CHAOS4},
};

/* a person is placed when its row's script passes. the script passes when
 * the character played is one it names, and its events and flags are as it
 * asks. a row with null runs picks no pages, so its person shows no lines */
/* clang-format off */
static const Sint16 outside_script_0[] = {
    SCRIPT_CHARACTERS, 1 << CHARACTER_SONIC,
    SCRIPT_EVENTS, SCRIPT_ON | 263,
    SCRIPT_EVENTS, 28,
    SCRIPT_END,
};
static const Sint16 outside_script_1[] = {
    SCRIPT_CHARACTERS, 1 << CHARACTER_SONIC,
    SCRIPT_EVENTS, SCRIPT_ON | 263,
    SCRIPT_EVENTS, 28,
    SCRIPT_END,
};
static const Sint16 outside_script_2[] = {
    SCRIPT_CHARACTERS, 1 << CHARACTER_KNUCKLES,
    SCRIPT_EVENTS, SCRIPT_ON | 154,
    SCRIPT_EVENTS, 153,
    SCRIPT_END,
};
static const Sint16 outside_script_3[] = {
    SCRIPT_CHARACTERS, 1 << CHARACTER_KNUCKLES,
    SCRIPT_EVENTS, SCRIPT_ON | 154,
    SCRIPT_EVENTS, 153,
    SCRIPT_END,
};
static const Sint16 outside_script_4[] = {
    SCRIPT_CHARACTERS, 1 << CHARACTER_BIG,
    SCRIPT_EVENTS, SCRIPT_ON | 221,
    SCRIPT_EVENTS, 222,
    SCRIPT_END,
};
/* clang-format on */

/* act 2's people, whose rows are 5 to 11 */
static const struct person_spot outside_people_act2[7] = {
    {{-15.0F, 1525.687F, 3245.5F}, 0, 20448, 0, 5, PERSON_AMY},
    {{22.8F, 1535.69F, 3231.6F}, 0, 2304, 0, 6, PERSON_EGGMOBILE},
    {{-3.67F, 1525.69F, 3231.6F}, 0, -32768, 0, 7, PERSON_AMY},
    {{-43.18F, 1525.69F, 3348.78F}, 0, 12288, 0, 8, PERSON_TAILS},
    {{-3.18F, 1525.69F, 3390.0F}, 0, -32768, 0, 9, PERSON_E102},
    {{-8.0F, 1525.0F, 3284.0F}, 0, -32768, 0, 10, PERSON_AMY},
    {{20.0F, 1535.0F, 3234.0F}, 0, 0, 0, 11, PERSON_EGGMOBILE},
};

/* clang-format off */
static const Sint16 outside_script_5[] = {
    SCRIPT_CHARACTERS, 1 << CHARACTER_SONIC,
    SCRIPT_FLAGS, SCRIPT_ON | FLAG_SONIC_CLEAR_SKY_DECK,
    SCRIPT_EVENTS, 27,
    SCRIPT_END,
};
static const Sint16 outside_script_6[] = {
    SCRIPT_CHARACTERS, 1 << CHARACTER_SONIC,
    SCRIPT_FLAGS, SCRIPT_ON | FLAG_SONIC_CLEAR_SKY_DECK,
    SCRIPT_EVENTS, 27,
    SCRIPT_END,
};
#if REGION <= REGION_JAPAN
static const Sint16 outside_script_7[] = {
    SCRIPT_CHARACTERS, 1 << CHARACTER_SONIC,
    SCRIPT_EVENTS, SCRIPT_ON | 27,
    SCRIPT_EVENTS, 263,
    SCRIPT_VOICE, 1103,
    SCRIPT_END,
};
static const struct script_page outside_runs_7[] = {
    {TEXT_1, 210},
    {NULL, 0},
};
static const Sint16 outside_script_8[] = {
    SCRIPT_CHARACTERS, 1 << CHARACTER_SONIC,
    SCRIPT_EVENTS, SCRIPT_ON | 27,
    SCRIPT_EVENTS, 263,
    SCRIPT_VOICE, 1102,
    SCRIPT_END,
};
static const struct script_page outside_runs_8[] = {
    {TEXT_2, 180},
    {NULL, 0},
};
static const Sint16 outside_script_9[] = {
    SCRIPT_CHARACTERS, 1 << CHARACTER_SONIC,
    SCRIPT_EVENTS, SCRIPT_ON | 27,
    SCRIPT_EVENTS, 263,
    SCRIPT_VOICE, 910,
    SCRIPT_END,
};
static const struct script_page outside_runs_9[] = {
    {TEXT_3, 240},
    {NULL, 0},
};
#else
static const Sint16 outside_script_7[9] = {
#include "adv0100/scripts/outside_script_7.inc"
};
static const Sint16 outside_script_8[9] = {
#include "adv0100/scripts/outside_script_8.inc"
};
static const Sint16 outside_script_9[9] = {
#include "adv0100/scripts/outside_script_9.inc"
};
#endif
static const Sint16 outside_script_10[] = {
    SCRIPT_CHARACTERS, 1 << CHARACTER_TAILS,
    SCRIPT_FLAGS, SCRIPT_ON | FLAG_TAILS_CLEAR_SKY_DECK,
    SCRIPT_EVENTS, 75,
    SCRIPT_END,
};
static const Sint16 outside_script_11[] = {
    SCRIPT_CHARACTERS, 1 << CHARACTER_TAILS,
    SCRIPT_FLAGS, SCRIPT_ON | FLAG_TAILS_CLEAR_SKY_DECK,
    SCRIPT_EVENTS, 75,
    SCRIPT_END,
};
/* clang-format on */

const struct person_list egg_carrier_people_lists[7] = {
    {outside_people_act0, 5},
    {NULL, 0},
    {outside_people_act2, 7},
    {NULL, 0},
    {NULL, 0},
    {NULL, 0},
    {NULL, 0},
};

/* rows 13 to 25, for Tikal's hints and the hint boxes. rows 13 to 20 play a
 * voice with their pages */
/* clang-format off */
#if REGION <= REGION_JAPAN
static const Sint16 outside_script_13[] = {
    SCRIPT_CHARACTERS, 1 << CHARACTER_SONIC,
    SCRIPT_EVENTS, SCRIPT_ON | 27,
    SCRIPT_EVENTS, 263,
    SCRIPT_VOICE, 546,
    SCRIPT_END,
};
static const struct script_page outside_runs_13[] = {
    {TEXT_4, 120},
    {NULL, 0},
};
static const Sint16 outside_script_14[] = {
    SCRIPT_CHARACTERS, 1 << CHARACTER_SONIC,
    SCRIPT_EVENTS, SCRIPT_ON | 27,
    SCRIPT_EVENTS, 263,
    SCRIPT_VOICE, 547,
    SCRIPT_END,
};
static const struct script_page outside_runs_14[] = {
    {TEXT_5, 120},
    {NULL, 0},
};
static const Sint16 outside_script_15[] = {
    SCRIPT_CHARACTERS, 1 << CHARACTER_KNUCKLES,
    SCRIPT_EVENTS, SCRIPT_ON | 289,
    SCRIPT_EVENTS, 149,
    SCRIPT_VOICE, 548,
    SCRIPT_END,
};
static const struct script_page outside_runs_15[] = {
    {TEXT_6, 120},
    {NULL, 0},
};
static const Sint16 outside_script_16[] = {
    SCRIPT_CHARACTERS, 1 << CHARACTER_SONIC,
    SCRIPT_EVENTS, SCRIPT_ON | 258,
    SCRIPT_EVENTS, 259,
    SCRIPT_VOICE, 550,
    SCRIPT_BRANCH,
    SCRIPT_CHARACTERS, 1 << CHARACTER_TAILS,
    SCRIPT_EVENTS, SCRIPT_ON | 274,
    SCRIPT_EVENTS, 275,
    SCRIPT_VOICE, 550,
    SCRIPT_END,
};
static const struct script_page outside_runs_16[] = {
    {TEXT_7, 60},
    {NULL, 0},
    {TEXT_7, 60},
    {NULL, 0},
};
static const Sint16 outside_script_17[] = {
    SCRIPT_CHARACTERS, 1 << CHARACTER_SONIC,
    SCRIPT_EVENTS, SCRIPT_ON | 27,
    SCRIPT_EVENTS, 263,
    SCRIPT_VOICE, 551,
    SCRIPT_END,
};
static const struct script_page outside_runs_17[] = {
    {TEXT_8, 60},
    {NULL, 0},
};
static const Sint16 outside_script_18[] = {
    SCRIPT_CHARACTERS, 1 << CHARACTER_KNUCKLES,
    SCRIPT_EVENTS, SCRIPT_ON | 289,
    SCRIPT_EVENTS, 149,
    SCRIPT_VOICE, 552,
    SCRIPT_END,
};
static const struct script_page outside_runs_18[] = {
    {TEXT_9, 120},
    {NULL, 0},
};
static const Sint16 outside_script_19[] = {
    SCRIPT_CHARACTERS, 1 << CHARACTER_KNUCKLES,
    SCRIPT_EVENTS, SCRIPT_ON | 152,
    SCRIPT_EVENTS, 153,
    SCRIPT_VOICE, 553,
    SCRIPT_END,
};
static const struct script_page outside_runs_19[] = {
    {TEXT_10, 120},
    {NULL, 0},
};
static const Sint16 outside_script_20[] = {
    SCRIPT_CHARACTERS, 1 << CHARACTER_SONIC,
    SCRIPT_EVENTS, SCRIPT_ON | 263,
    SCRIPT_EVENTS, 28,
    SCRIPT_VOICE, 558,
    SCRIPT_END,
};
static const struct script_page outside_runs_20[] = {
    {TEXT_11, 120},
    {NULL, 0},
};
#else
static const Sint16 outside_script_13[9] = {
#include "adv0100/scripts/outside_script_13.inc"
};
static const Sint16 outside_script_14[9] = {
#include "adv0100/scripts/outside_script_14.inc"
};
static const Sint16 outside_script_15[9] = {
#include "adv0100/scripts/outside_script_15.inc"
};
static const Sint16 outside_script_16[18] = {
#include "adv0100/scripts/outside_script_16.inc"
};
static const Sint16 outside_script_17[9] = {
#include "adv0100/scripts/outside_script_17.inc"
};
static const Sint16 outside_script_18[9] = {
#include "adv0100/scripts/outside_script_18.inc"
};
static const Sint16 outside_script_19[9] = {
#include "adv0100/scripts/outside_script_19.inc"
};
static const Sint16 outside_script_20[9] = {
#include "adv0100/scripts/outside_script_20.inc"
};
#endif
/* each character's branch tests that character's EC_MONORAIL flag, but
 * Tails' branch tests the next flag, FLAG_TAILS_EC_EGG_LIFT */
static const Sint16 outside_script_21[] = {
    SCRIPT_CHARACTERS, 1 << CHARACTER_SONIC,
    SCRIPT_FLAGS, SCRIPT_ON | FLAG_SONIC_EC_MONORAIL,
    SCRIPT_BRANCH,
    SCRIPT_CHARACTERS, 1 << CHARACTER_TAILS,
    SCRIPT_FLAGS, SCRIPT_ON | FLAG_TAILS_EC_EGG_LIFT,
    SCRIPT_BRANCH,
    SCRIPT_CHARACTERS, 1 << CHARACTER_KNUCKLES,
    SCRIPT_FLAGS, SCRIPT_ON | FLAG_KNUCKLES_EC_MONORAIL,
    SCRIPT_BRANCH,
    SCRIPT_CHARACTERS, 1 << CHARACTER_AMY,
    SCRIPT_FLAGS, SCRIPT_ON | FLAG_AMY_EC_MONORAIL,
    SCRIPT_BRANCH,
    SCRIPT_CHARACTERS, 1 << CHARACTER_BIG,
    SCRIPT_FLAGS, SCRIPT_ON | FLAG_BIG_EC_MONORAIL,
    SCRIPT_BRANCH,
    SCRIPT_CHARACTERS, 1 << CHARACTER_E102,
    SCRIPT_FLAGS, SCRIPT_ON | FLAG_E102_EC_MONORAIL,
    SCRIPT_BRANCH,
    SCRIPT_END,
};
#if REGION <= REGION_JAPAN
static const struct script_page outside_runs_21[] = {
    {TEXT_12, 0},
    {NULL, 0},
    {TEXT_12, 0},
    {NULL, 0},
    {TEXT_12, 0},
    {NULL, 0},
    {TEXT_12, 0},
    {NULL, 0},
    {TEXT_12, 0},
    {NULL, 0},
    {TEXT_12, 0},
    {NULL, 0},
    {TEXT_13, 0},
    {NULL, 0},
};
#endif
static const Sint16 outside_script_22[] = {
    SCRIPT_CHARACTERS, 1 << CHARACTER_SONIC,
    SCRIPT_BRANCH,
    SCRIPT_END,
};
#if REGION <= REGION_JAPAN
static const struct script_page outside_runs_22[] = {
    {TEXT_14, 0},
    {TEXT_15, 0},
    {TEXT_16, 0},
    {NULL, 0},
    {TEXT_14, 0},
    {TEXT_17, 0},
    {NULL, 0},
};
#endif
static const Sint16 outside_script_23[] = {
    SCRIPT_CHARACTERS, 1 << CHARACTER_SONIC,
    SCRIPT_BRANCH,
    SCRIPT_CHARACTERS, 1 << CHARACTER_TAILS,
    SCRIPT_BRANCH,
    SCRIPT_END,
};
#if REGION <= REGION_JAPAN
static const struct script_page outside_runs_23[] = {
    {TEXT_18, 0},
    {NULL, 0},
    {TEXT_18, 0},
    {NULL, 0},
    {TEXT_19, 0},
    {NULL, 0},
};
#endif
/* each character's branch tests that character's BOAT flag, but Tails'
 * branch tests FLAG_TAILS_MBOSS_E102, two past FLAG_TAILS_BOAT */
static const Sint16 outside_script_24[] = {
    SCRIPT_CHARACTERS, 1 << CHARACTER_SONIC,
    SCRIPT_FLAGS, SCRIPT_ON | FLAG_SONIC_BOAT,
    SCRIPT_BRANCH,
    SCRIPT_CHARACTERS, 1 << CHARACTER_TAILS,
    SCRIPT_FLAGS, SCRIPT_ON | FLAG_TAILS_MBOSS_E102,
    SCRIPT_BRANCH,
    SCRIPT_CHARACTERS, 1 << CHARACTER_KNUCKLES,
    SCRIPT_FLAGS, SCRIPT_ON | FLAG_KNUCKLES_BOAT,
    SCRIPT_BRANCH,
    SCRIPT_CHARACTERS, 1 << CHARACTER_AMY,
    SCRIPT_FLAGS, SCRIPT_ON | FLAG_AMY_BOAT,
    SCRIPT_BRANCH,
    SCRIPT_CHARACTERS, 1 << CHARACTER_BIG,
    SCRIPT_FLAGS, SCRIPT_ON | FLAG_BIG_BOAT,
    SCRIPT_BRANCH,
    SCRIPT_CHARACTERS, 1 << CHARACTER_E102,
    SCRIPT_FLAGS, SCRIPT_ON | FLAG_E102_BOAT,
    SCRIPT_BRANCH,
    SCRIPT_END,
};
#if REGION <= REGION_JAPAN
static const struct script_page outside_runs_24[] = {
    {TEXT_20, 0},
    {TEXT_21, 0},
    {NULL, 0},
    {TEXT_20, 0},
    {TEXT_21, 0},
    {NULL, 0},
    {TEXT_20, 0},
    {TEXT_21, 0},
    {NULL, 0},
    {TEXT_20, 0},
    {TEXT_21, 0},
    {NULL, 0},
    {TEXT_20, 0},
    {TEXT_21, 0},
    {NULL, 0},
    {TEXT_20, 0},
    {TEXT_21, 0},
    {NULL, 0},
    {TEXT_20, 0},
    {TEXT_22, 0},
    {NULL, 0},
};
/* each character's branch tests that character's RAFT flag, but Tails'
 * branch tests FLAG_TAILS_MBOSS_KNUCKLES, two past FLAG_TAILS_RAFT */
static const Sint16 outside_script_25[] = {
    SCRIPT_CHARACTERS, 1 << CHARACTER_SONIC,
    SCRIPT_FLAGS, SCRIPT_ON | FLAG_SONIC_RAFT,
    SCRIPT_BRANCH,
    SCRIPT_CHARACTERS, 1 << CHARACTER_TAILS,
    SCRIPT_FLAGS, SCRIPT_ON | FLAG_TAILS_MBOSS_KNUCKLES,
    SCRIPT_BRANCH,
    SCRIPT_CHARACTERS, 1 << CHARACTER_KNUCKLES,
    SCRIPT_FLAGS, SCRIPT_ON | FLAG_KNUCKLES_RAFT,
    SCRIPT_BRANCH,
    SCRIPT_CHARACTERS, 1 << CHARACTER_AMY,
    SCRIPT_FLAGS, SCRIPT_ON | FLAG_AMY_RAFT,
    SCRIPT_BRANCH,
    SCRIPT_CHARACTERS, 1 << CHARACTER_BIG,
    SCRIPT_FLAGS, SCRIPT_ON | FLAG_BIG_RAFT,
    SCRIPT_BRANCH,
    SCRIPT_CHARACTERS, 1 << CHARACTER_E102,
    SCRIPT_FLAGS, SCRIPT_ON | FLAG_E102_RAFT,
    SCRIPT_BRANCH,
    SCRIPT_END,
};
static const struct script_page outside_runs_25[] = {
    {TEXT_20, 0},
    {TEXT_23, 0},
    {NULL, 0},
    {TEXT_20, 0},
    {TEXT_23, 0},
    {NULL, 0},
    {TEXT_20, 0},
    {TEXT_23, 0},
    {NULL, 0},
    {TEXT_20, 0},
    {TEXT_23, 0},
    {NULL, 0},
    {TEXT_20, 0},
    {TEXT_23, 0},
    {NULL, 0},
    {TEXT_20, 0},
    {TEXT_23, 0},
    {NULL, 0},
    {TEXT_20, 0},
    {TEXT_22, 0},
    {NULL, 0},
};
#else
/* each character's branch tests that character's RAFT flag, but Tails'
 * branch tests FLAG_TAILS_MBOSS_KNUCKLES, two past FLAG_TAILS_RAFT */
static const Sint16 outside_script_25[31] = {
#include "adv0100/scripts/outside_script_25.inc"
};
#endif
/* clang-format on */

/* the people's rows 0 to 11, then the hints' rows 13 to 25. row 12's null
 * script passes at once, and its null runs pick no pages */
#if REGION <= REGION_JAPAN
const struct script_row egg_carrier_script_table[EGG_CARRIER_SCRIPT_ROWS] = {
    {(Sint16 *)outside_script_0, NULL},
    {(Sint16 *)outside_script_1, NULL},
    {(Sint16 *)outside_script_2, NULL},
    {(Sint16 *)outside_script_3, NULL},
    {(Sint16 *)outside_script_4, NULL},
    {(Sint16 *)outside_script_5, NULL},
    {(Sint16 *)outside_script_6, NULL},
    {(Sint16 *)outside_script_7, (void *)outside_runs_7},
    {(Sint16 *)outside_script_8, (void *)outside_runs_8},
    {(Sint16 *)outside_script_9, (void *)outside_runs_9},
    {(Sint16 *)outside_script_10, NULL},
    {(Sint16 *)outside_script_11, NULL},
    {NULL, NULL},
    {(Sint16 *)outside_script_13, (void *)outside_runs_13},
    {(Sint16 *)outside_script_14, (void *)outside_runs_14},
    {(Sint16 *)outside_script_15, (void *)outside_runs_15},
    {(Sint16 *)outside_script_16, (void *)outside_runs_16},
    {(Sint16 *)outside_script_17, (void *)outside_runs_17},
    {(Sint16 *)outside_script_18, (void *)outside_runs_18},
    {(Sint16 *)outside_script_19, (void *)outside_runs_19},
    {(Sint16 *)outside_script_20, (void *)outside_runs_20},
    {(Sint16 *)outside_script_21, (void *)outside_runs_21},
    {(Sint16 *)outside_script_22, (void *)outside_runs_22},
    {(Sint16 *)outside_script_23, (void *)outside_runs_23},
    {(Sint16 *)outside_script_24, (void *)outside_runs_24},
    {(Sint16 *)outside_script_25, (void *)outside_runs_25},
};
#else
const struct script_row
    egg_carrier_script_table[TEXT_LANGUAGES][EGG_CARRIER_SCRIPT_ROWS] = {
        {
            {(Sint16 *)outside_script_0, NULL},
            {(Sint16 *)outside_script_1, NULL},
            {(Sint16 *)outside_script_2, NULL},
            {(Sint16 *)outside_script_3, NULL},
            {(Sint16 *)outside_script_4, NULL},
            {(Sint16 *)outside_script_5, NULL},
            {(Sint16 *)outside_script_6, NULL},
            {(Sint16 *)outside_script_7, (void *)egg_carrier_japanese_runs_7},
            {(Sint16 *)outside_script_8, (void *)egg_carrier_japanese_runs_8},
            {(Sint16 *)outside_script_9, (void *)egg_carrier_japanese_runs_9},
            {(Sint16 *)outside_script_10, NULL},
            {(Sint16 *)outside_script_11, NULL},
            {NULL, NULL},
            {(Sint16 *)outside_script_13, (void *)egg_carrier_japanese_runs_13},
            {(Sint16 *)outside_script_14, (void *)egg_carrier_japanese_runs_14},
            {(Sint16 *)outside_script_15, (void *)egg_carrier_japanese_runs_15},
            {(Sint16 *)outside_script_16, (void *)egg_carrier_japanese_runs_16},
            {(Sint16 *)outside_script_17, (void *)egg_carrier_japanese_runs_17},
            {(Sint16 *)outside_script_18, (void *)egg_carrier_japanese_runs_18},
            {(Sint16 *)outside_script_19, (void *)egg_carrier_japanese_runs_19},
            {(Sint16 *)outside_script_20, (void *)egg_carrier_japanese_runs_20},
            {(Sint16 *)outside_script_21, (void *)egg_carrier_japanese_runs_21},
            {(Sint16 *)outside_script_22, (void *)egg_carrier_japanese_runs_22},
            {(Sint16 *)outside_script_23, (void *)egg_carrier_japanese_runs_23},
            {(Sint16 *)outside_script_24, (void *)egg_carrier_japanese_runs_24},
            {(Sint16 *)outside_script_25, (void *)egg_carrier_japanese_runs_25},
        },
        {
            {(Sint16 *)outside_script_0, NULL},
            {(Sint16 *)outside_script_1, NULL},
            {(Sint16 *)outside_script_2, NULL},
            {(Sint16 *)outside_script_3, NULL},
            {(Sint16 *)outside_script_4, NULL},
            {(Sint16 *)outside_script_5, NULL},
            {(Sint16 *)outside_script_6, NULL},
            {(Sint16 *)outside_script_7, (void *)egg_carrier_english_runs_7},
            {(Sint16 *)outside_script_8, (void *)egg_carrier_english_runs_8},
            {(Sint16 *)outside_script_9, (void *)egg_carrier_english_runs_9},
            {(Sint16 *)outside_script_10, NULL},
            {(Sint16 *)outside_script_11, NULL},
            {NULL, NULL},
            {(Sint16 *)outside_script_13, (void *)egg_carrier_english_runs_13},
            {(Sint16 *)outside_script_14, (void *)egg_carrier_english_runs_14},
            {(Sint16 *)outside_script_15, (void *)egg_carrier_english_runs_15},
            {(Sint16 *)outside_script_16, (void *)egg_carrier_english_runs_16},
            {(Sint16 *)outside_script_17, (void *)egg_carrier_english_runs_17},
            {(Sint16 *)outside_script_18, (void *)egg_carrier_english_runs_18},
            {(Sint16 *)outside_script_19, (void *)egg_carrier_english_runs_19},
            {(Sint16 *)outside_script_20, (void *)egg_carrier_english_runs_20},
            {(Sint16 *)outside_script_21, (void *)egg_carrier_english_runs_21},
            {(Sint16 *)outside_script_22, (void *)egg_carrier_english_runs_22},
            {(Sint16 *)outside_script_23, (void *)egg_carrier_english_runs_23},
            {(Sint16 *)outside_script_24, (void *)egg_carrier_english_runs_24},
            {(Sint16 *)outside_script_25, (void *)egg_carrier_english_runs_25},
        },
        {
            {(Sint16 *)outside_script_0, NULL},
            {(Sint16 *)outside_script_1, NULL},
            {(Sint16 *)outside_script_2, NULL},
            {(Sint16 *)outside_script_3, NULL},
            {(Sint16 *)outside_script_4, NULL},
            {(Sint16 *)outside_script_5, NULL},
            {(Sint16 *)outside_script_6, NULL},
            {(Sint16 *)outside_script_7, (void *)egg_carrier_french_runs_7},
            {(Sint16 *)outside_script_8, (void *)egg_carrier_french_runs_8},
            {(Sint16 *)outside_script_9, (void *)egg_carrier_french_runs_9},
            {(Sint16 *)outside_script_10, NULL},
            {(Sint16 *)outside_script_11, NULL},
            {NULL, NULL},
            {(Sint16 *)outside_script_13, (void *)egg_carrier_french_runs_13},
            {(Sint16 *)outside_script_14, (void *)egg_carrier_french_runs_14},
            {(Sint16 *)outside_script_15, (void *)egg_carrier_french_runs_15},
            {(Sint16 *)outside_script_16, (void *)egg_carrier_french_runs_16},
            {(Sint16 *)outside_script_17, (void *)egg_carrier_french_runs_17},
            {(Sint16 *)outside_script_18, (void *)egg_carrier_french_runs_18},
            {(Sint16 *)outside_script_19, (void *)egg_carrier_french_runs_19},
            {(Sint16 *)outside_script_20, (void *)egg_carrier_french_runs_20},
            {(Sint16 *)outside_script_21, (void *)egg_carrier_french_runs_21},
            {(Sint16 *)outside_script_22, (void *)egg_carrier_french_runs_22},
            {(Sint16 *)outside_script_23, (void *)egg_carrier_french_runs_23},
            {(Sint16 *)outside_script_24, (void *)egg_carrier_french_runs_24},
            {(Sint16 *)outside_script_25, (void *)egg_carrier_french_runs_25},
        },
        {
            {(Sint16 *)outside_script_0, NULL},
            {(Sint16 *)outside_script_1, NULL},
            {(Sint16 *)outside_script_2, NULL},
            {(Sint16 *)outside_script_3, NULL},
            {(Sint16 *)outside_script_4, NULL},
            {(Sint16 *)outside_script_5, NULL},
            {(Sint16 *)outside_script_6, NULL},
            {(Sint16 *)outside_script_7, (void *)egg_carrier_spanish_runs_7},
            {(Sint16 *)outside_script_8, (void *)egg_carrier_spanish_runs_8},
            {(Sint16 *)outside_script_9, (void *)egg_carrier_spanish_runs_9},
            {(Sint16 *)outside_script_10, NULL},
            {(Sint16 *)outside_script_11, NULL},
            {NULL, NULL},
            {(Sint16 *)outside_script_13, (void *)egg_carrier_spanish_runs_13},
            {(Sint16 *)outside_script_14, (void *)egg_carrier_spanish_runs_14},
            {(Sint16 *)outside_script_15, (void *)egg_carrier_spanish_runs_15},
            {(Sint16 *)outside_script_16, (void *)egg_carrier_spanish_runs_16},
            {(Sint16 *)outside_script_17, (void *)egg_carrier_spanish_runs_17},
            {(Sint16 *)outside_script_18, (void *)egg_carrier_spanish_runs_18},
            {(Sint16 *)outside_script_19, (void *)egg_carrier_spanish_runs_19},
            {(Sint16 *)outside_script_20, (void *)egg_carrier_spanish_runs_20},
            {(Sint16 *)outside_script_21, (void *)egg_carrier_spanish_runs_21},
            {(Sint16 *)outside_script_22, (void *)egg_carrier_spanish_runs_22},
            {(Sint16 *)outside_script_23, (void *)egg_carrier_spanish_runs_23},
            {(Sint16 *)outside_script_24, (void *)egg_carrier_spanish_runs_24},
            {(Sint16 *)outside_script_25, (void *)egg_carrier_spanish_runs_25},
        },
        {
            {(Sint16 *)outside_script_0, NULL},
            {(Sint16 *)outside_script_1, NULL},
            {(Sint16 *)outside_script_2, NULL},
            {(Sint16 *)outside_script_3, NULL},
            {(Sint16 *)outside_script_4, NULL},
            {(Sint16 *)outside_script_5, NULL},
            {(Sint16 *)outside_script_6, NULL},
            {(Sint16 *)outside_script_7, (void *)egg_carrier_german_runs_7},
            {(Sint16 *)outside_script_8, (void *)egg_carrier_german_runs_8},
            {(Sint16 *)outside_script_9, (void *)egg_carrier_german_runs_9},
            {(Sint16 *)outside_script_10, NULL},
            {(Sint16 *)outside_script_11, NULL},
            {NULL, NULL},
            {(Sint16 *)outside_script_13, (void *)egg_carrier_german_runs_13},
            {(Sint16 *)outside_script_14, (void *)egg_carrier_german_runs_14},
            {(Sint16 *)outside_script_15, (void *)egg_carrier_german_runs_15},
            {(Sint16 *)outside_script_16, (void *)egg_carrier_german_runs_16},
            {(Sint16 *)outside_script_17, (void *)egg_carrier_german_runs_17},
            {(Sint16 *)outside_script_18, (void *)egg_carrier_german_runs_18},
            {(Sint16 *)outside_script_19, (void *)egg_carrier_german_runs_19},
            {(Sint16 *)outside_script_20, (void *)egg_carrier_german_runs_20},
            {(Sint16 *)outside_script_21, (void *)egg_carrier_german_runs_21},
            {(Sint16 *)outside_script_22, (void *)egg_carrier_german_runs_22},
            {(Sint16 *)outside_script_23, (void *)egg_carrier_german_runs_23},
            {(Sint16 *)outside_script_24, (void *)egg_carrier_german_runs_24},
            {(Sint16 *)outside_script_25, (void *)egg_carrier_german_runs_25},
        },
};
#endif
