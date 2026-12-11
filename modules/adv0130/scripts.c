/* the Egg Carrier inside's script table, and the people each act places */
#include <sg_xpt.h>

#include "adv0130/scripts.h"
#include "event/script.h"
#include "player/player.h"
#if REGION > REGION_JAPAN
#include "system/language.h"
#endif

#if REGION <= REGION_JAPAN
#define TEXT_1_LENGTH 46
#define TEXT_2_LENGTH 18
#define TEXT_3_LENGTH 63
#define TEXT_4_LENGTH 22
#define TEXT_5_LENGTH 59
#define TEXT_6_LENGTH 16
#define TEXT_7_LENGTH 28
#define TEXT_8_LENGTH 59
#define TEXT_9_LENGTH 61
#define TEXT_10_LENGTH 47
#define TEXT_11_LENGTH 24
#define TEXT_12_LENGTH 47
#define TEXT_13_LENGTH 45
#define TEXT_14_LENGTH 24
#define TEXT_15_LENGTH 61
#define TEXT_16_LENGTH 21
#define TEXT_17_LENGTH 24
#define TEXT_18_LENGTH 20
#define TEXT_19_LENGTH 53
#define TEXT_20_LENGTH 26
#define TEXT_21_LENGTH 45
#define TEXT_22_LENGTH 41
#define TEXT_23_LENGTH 41
#define TEXT_24_LENGTH 24
#define TEXT_25_LENGTH 63
#define TEXT_26_LENGTH 63
#define TEXT_27_LENGTH 32
#define TEXT_28_LENGTH 53
#define TEXT_29_LENGTH 14
#define TEXT_30_LENGTH 24
#define TEXT_31_LENGTH 22
#define TEXT_32_LENGTH 24
#define TEXT_33_LENGTH 51
#define TEXT_34_LENGTH 59
#define TEXT_35_LENGTH 34
#define TEXT_36_LENGTH 30
#include "adv0130/scripts/text.inc"
#else
#define TEXT_1_LENGTH 47
#define TEXT_2_LENGTH 19
#define TEXT_3_LENGTH 64
#define TEXT_4_LENGTH 23
#define TEXT_5_LENGTH 60
#define TEXT_6_LENGTH 17
#define TEXT_7_LENGTH 29
#define TEXT_8_LENGTH 60
#define TEXT_9_LENGTH 62
#define TEXT_10_LENGTH 48
#define TEXT_11_LENGTH 25
#define TEXT_12_LENGTH 48
#define TEXT_13_LENGTH 46
#define TEXT_14_LENGTH 25
#define TEXT_15_LENGTH 62
#define TEXT_16_LENGTH 22
#define TEXT_17_LENGTH 25
#define TEXT_18_LENGTH 21
#define TEXT_19_LENGTH 54
#define TEXT_20_LENGTH 27
#define TEXT_21_LENGTH 46
#define TEXT_22_LENGTH 42
#define TEXT_23_LENGTH 42
#define TEXT_24_LENGTH 25
#define TEXT_25_LENGTH 64
#define TEXT_26_LENGTH 64
#define TEXT_27_LENGTH 33
#define TEXT_28_LENGTH 54
#define TEXT_29_LENGTH 15
#define TEXT_30_LENGTH 25
#define TEXT_31_LENGTH 23
#define TEXT_32_LENGTH 25
#define TEXT_33_LENGTH 52
#define TEXT_34_LENGTH 60
#define TEXT_35_LENGTH 35
#define TEXT_36_LENGTH 31
#define TEXT_37_LENGTH 22
#define TEXT_38_LENGTH 16
#define TEXT_39_LENGTH 38
#define TEXT_40_LENGTH 42
#define TEXT_41_LENGTH 22
#define TEXT_42_LENGTH 74
#define TEXT_43_LENGTH 32
#define TEXT_44_LENGTH 47
#define TEXT_45_LENGTH 69
#define TEXT_46_LENGTH 62
#define TEXT_47_LENGTH 39
#define TEXT_48_LENGTH 26
#define TEXT_49_LENGTH 37
#define TEXT_50_LENGTH 25
#define TEXT_51_LENGTH 41
#define TEXT_52_LENGTH 24
#define TEXT_53_LENGTH 42
#define TEXT_54_LENGTH 17
#define TEXT_55_LENGTH 18
#define TEXT_56_LENGTH 16
#define TEXT_57_LENGTH 56
#define TEXT_58_LENGTH 37
#define TEXT_59_LENGTH 53
#define TEXT_60_LENGTH 14
#define TEXT_61_LENGTH 55
#define TEXT_62_LENGTH 34
#define TEXT_63_LENGTH 36
#define TEXT_64_LENGTH 30
#define TEXT_65_LENGTH 19
#define TEXT_66_LENGTH 51
#define TEXT_67_LENGTH 26
#define TEXT_68_LENGTH 52
#define TEXT_69_LENGTH 32
#define TEXT_70_LENGTH 54
#define TEXT_71_LENGTH 14
#define TEXT_72_LENGTH 20
#define TEXT_73_LENGTH 25
#define TEXT_74_LENGTH 18
#define TEXT_75_LENGTH 40
#define TEXT_76_LENGTH 52
#define TEXT_77_LENGTH 24
#define TEXT_78_LENGTH 41
#define TEXT_79_LENGTH 22
#define TEXT_80_LENGTH 18
#define TEXT_81_LENGTH 43
#define TEXT_82_LENGTH 39
#define TEXT_83_LENGTH 24
#define TEXT_84_LENGTH 59
#define TEXT_85_LENGTH 32
#define TEXT_86_LENGTH 61
#define TEXT_87_LENGTH 68
#define TEXT_88_LENGTH 65
#define TEXT_89_LENGTH 37
#define TEXT_90_LENGTH 17
#define TEXT_91_LENGTH 37
#define TEXT_92_LENGTH 16
#define TEXT_93_LENGTH 43
#define TEXT_94_LENGTH 24
#define TEXT_95_LENGTH 47
#define TEXT_96_LENGTH 15
#define TEXT_97_LENGTH 17
#define TEXT_98_LENGTH 60
#define TEXT_99_LENGTH 44
#define TEXT_100_LENGTH 16
#define TEXT_101_LENGTH 63
#define TEXT_102_LENGTH 38
#define TEXT_103_LENGTH 33
#define TEXT_104_LENGTH 17
#define TEXT_105_LENGTH 62
#define TEXT_106_LENGTH 36
#define TEXT_107_LENGTH 56
#define TEXT_108_LENGTH 55
#define TEXT_109_LENGTH 69
#define TEXT_110_LENGTH 22
#define TEXT_111_LENGTH 25
#define TEXT_112_LENGTH 43
#define TEXT_113_LENGTH 52
#define TEXT_114_LENGTH 57
#define TEXT_115_LENGTH 19
#define TEXT_116_LENGTH 15
#define TEXT_117_LENGTH 38
#define TEXT_118_LENGTH 35
#define TEXT_119_LENGTH 21
#define TEXT_120_LENGTH 58
#define TEXT_121_LENGTH 38
#define TEXT_122_LENGTH 52
#define TEXT_123_LENGTH 65
#define TEXT_124_LENGTH 62
#define TEXT_125_LENGTH 39
#define TEXT_126_LENGTH 26
#define TEXT_127_LENGTH 35
#define TEXT_128_LENGTH 25
#define TEXT_129_LENGTH 40
#define TEXT_130_LENGTH 23
#define TEXT_131_LENGTH 53
#define TEXT_132_LENGTH 20
#define TEXT_133_LENGTH 23
#define TEXT_134_LENGTH 23
#define TEXT_135_LENGTH 50
#define TEXT_136_LENGTH 28
#define TEXT_137_LENGTH 19
#define TEXT_138_LENGTH 61
#define TEXT_139_LENGTH 40
#define TEXT_140_LENGTH 40
#define TEXT_141_LENGTH 22
#define TEXT_142_LENGTH 22
#define TEXT_143_LENGTH 57
#define TEXT_144_LENGTH 30
#define TEXT_145_LENGTH 60
#define TEXT_146_LENGTH 37
#define TEXT_147_LENGTH 53
#define TEXT_148_LENGTH 26
#define TEXT_149_LENGTH 23
#define TEXT_150_LENGTH 49
#define TEXT_151_LENGTH 52
#define TEXT_152_LENGTH 24
#define TEXT_153_LENGTH 31
#define TEXT_154_LENGTH 24
#define TEXT_155_LENGTH 20
#define TEXT_156_LENGTH 37
#define TEXT_157_LENGTH 34
#define TEXT_158_LENGTH 26
#define TEXT_159_LENGTH 56
#define TEXT_160_LENGTH 29
#define TEXT_161_LENGTH 47
#define TEXT_162_LENGTH 55
#define TEXT_163_LENGTH 56
#define TEXT_164_LENGTH 36
#define TEXT_165_LENGTH 26
#define TEXT_166_LENGTH 34
#define TEXT_167_LENGTH 26
#define TEXT_168_LENGTH 56
#define TEXT_169_LENGTH 41
#define TEXT_170_LENGTH 25
#define TEXT_171_LENGTH 21
#define TEXT_172_LENGTH 44
#define TEXT_173_LENGTH 42
#define TEXT_174_LENGTH 48
#define TEXT_175_LENGTH 40
#define TEXT_176_LENGTH 19
#define TEXT_177_LENGTH 54
#define TEXT_178_LENGTH 35
#define TEXT_179_LENGTH 41
#define TEXT_180_LENGTH 26
#define TEXT_181_LENGTH 27
#define TEXT_182_LENGTH 48
#define TEXT_183_LENGTH 19
#define TEXT_184_LENGTH 51
#define TEXT_185_LENGTH 29
#define TEXT_186_LENGTH 59
#define TEXT_187_LENGTH 26
#define TEXT_188_LENGTH 27
#define TEXT_189_LENGTH 37
#define TEXT_190_LENGTH 50
#define TEXT_191_LENGTH 24
#define TEXT_192_LENGTH 37
#include "adv0130/scripts/text.inc"
#include "adv0130/scripts/values.inc"
#endif

#if REGION <= REGION_JAPAN
/* E-102, who stands facing -x and speaks to Amy */
static const struct person_spot inside_people_act3[1] = {
    {{-123.0F, 0.0F, 31.0F}, 0, -16384, 0, 0, 0},
};

/* clang-format off */
static const Sint16 inside_script_0[] = {
    SCRIPT_CHARACTERS, 1 << CHARACTER_AMY,
    SCRIPT_EVENTS, SCRIPT_ON | 101,
    SCRIPT_FLAGS, 343,
    SCRIPT_VOICE, 1447,
    SCRIPT_END,
};
static const struct script_page inside_runs_0[] = {
    {TEXT_1, 260},
    {NULL, 0},
};

const struct person_list egg_carrier_inside_people_lists[6] = {
    {NULL, 0}, {NULL, 0}, {NULL, 0}, {inside_people_act3, 1}, {NULL, 0}, {NULL, 0},
};

/* rows 2 to 18 of egg_carrier_inside_script_table are the hints of Tikal and
 * of the hint boxes */
static const Sint16 inside_script_2[] = {
    SCRIPT_CHARACTERS, 1 << CHARACTER_E102,
    SCRIPT_EVENTS, SCRIPT_ON | 320,
    SCRIPT_EVENTS, 193,
    SCRIPT_VOICE, 411,
    SCRIPT_END,
};
static const struct script_page inside_runs_2[] = {
    {TEXT_2, 60},
    {TEXT_3, 120},
    {NULL, 0},
};
static const Sint16 inside_script_3[] = {
    SCRIPT_CHARACTERS, 1 << CHARACTER_E102,
    SCRIPT_EVENTS, SCRIPT_ON | 321,
    SCRIPT_FLAGS, 394,
    SCRIPT_VOICE, 412,
    SCRIPT_END,
};
static const struct script_page inside_runs_3[] = {
    {TEXT_4, 60},
    {TEXT_5, 120},
    {NULL, 0},
};
static const Sint16 inside_script_4[] = {
    SCRIPT_CHARACTERS, 1 << CHARACTER_AMY,
    SCRIPT_EVENTS, SCRIPT_ON | 305,
    SCRIPT_EVENTS, 102,
    SCRIPT_VOICE, 477,
    SCRIPT_END,
};
static const struct script_page inside_runs_4[] = {
    {TEXT_6, 60},
    {TEXT_7, 60},
    {TEXT_8, 120},
    {NULL, 0},
};
static const Sint16 inside_script_5[] = {
    SCRIPT_CHARACTERS, 1 << CHARACTER_AMY,
    SCRIPT_FLAGS, SCRIPT_ON | 331,
    SCRIPT_FLAGS, 343,
    SCRIPT_VOICE, 554,
    SCRIPT_END,
};
static const struct script_page inside_runs_5[] = {
    {TEXT_9, 120},
    {NULL, 0},
};
static const Sint16 inside_script_6[] = {
    SCRIPT_CHARACTERS, 1 << CHARACTER_E102,
    SCRIPT_EVENTS, SCRIPT_ON | 321,
    SCRIPT_FLAGS, 414,
    SCRIPT_VOICE, 555,
    SCRIPT_END,
};
static const struct script_page inside_runs_6[] = {
    {TEXT_10, 120},
    {TEXT_11, 60},
    {NULL, 0},
};
static const Sint16 inside_script_7[] = {
    SCRIPT_CHARACTERS, 1 << CHARACTER_BIG,
    SCRIPT_EVENTS, SCRIPT_ON | 216,
    SCRIPT_EVENTS, 218,
    SCRIPT_VOICE, 556,
    SCRIPT_END,
};
static const struct script_page inside_runs_7[] = {
    {TEXT_12, 120},
    {TEXT_11, 60},
    {NULL, 0},
};
static const Sint16 inside_script_8[] = {
    SCRIPT_CHARACTERS, 1 << CHARACTER_BIG,
    SCRIPT_EVENTS, SCRIPT_ON | 218,
    SCRIPT_EVENTS, 223,
    SCRIPT_VOICE, 557,
    SCRIPT_END,
};
static const struct script_page inside_runs_8[] = {
    {TEXT_13, 120},
    {NULL, 0},
};
#else
/* each row's runs of pages in each text language, before the rest, as
 * US lays them out. a page's steps are the disc's, in values.inc */
static const struct script_page egg_carrier_inside_japanese_runs_0[2] = {
    {TEXT_1, VALUE_1},
    {NULL, 0},
};
static const struct script_page egg_carrier_inside_japanese_runs_2[3] = {
    {TEXT_2, VALUE_2},
    {TEXT_3, VALUE_3},
    {NULL, 0},
};
static const struct script_page egg_carrier_inside_japanese_runs_3[3] = {
    {TEXT_4, VALUE_4},
    {TEXT_5, VALUE_5},
    {NULL, 0},
};
static const struct script_page egg_carrier_inside_japanese_runs_4[4] = {
    {TEXT_6, VALUE_6},
    {TEXT_7, VALUE_7},
    {TEXT_8, VALUE_8},
    {NULL, 0},
};
static const struct script_page egg_carrier_inside_japanese_runs_5[2] = {
    {TEXT_9, VALUE_9},
    {NULL, 0},
};
static const struct script_page egg_carrier_inside_japanese_runs_6[3] = {
    {TEXT_10, VALUE_10},
    {TEXT_11, VALUE_11},
    {NULL, 0},
};
static const struct script_page egg_carrier_inside_japanese_runs_7[3] = {
    {TEXT_12, VALUE_12},
    {TEXT_11, VALUE_13},
    {NULL, 0},
};
static const struct script_page egg_carrier_inside_japanese_runs_8[2] = {
    {TEXT_13, VALUE_14},
    {NULL, 0},
};
static const struct script_page egg_carrier_inside_japanese_runs_9[5] = {
    {TEXT_14, VALUE_15},
    {TEXT_15, VALUE_16},
    {NULL, 0},
    {TEXT_16, VALUE_17},
    {NULL, 0},
};
static const struct script_page egg_carrier_inside_japanese_runs_10[10] = {
    {TEXT_17, VALUE_18},
    {NULL, 0},
    {TEXT_18, VALUE_19},
    {TEXT_19, VALUE_20},
    {NULL, 0},
    {TEXT_18, VALUE_21},
    {TEXT_19, VALUE_22},
    {NULL, 0},
    {TEXT_20, VALUE_23},
    {NULL, 0},
};
static const struct script_page egg_carrier_inside_japanese_runs_11[2] = {
    {TEXT_21, VALUE_24},
    {NULL, 0},
};
static const struct script_page egg_carrier_inside_japanese_runs_12[8] = {
    {TEXT_22, VALUE_25},
    {NULL, 0},
    {TEXT_22, VALUE_26},
    {NULL, 0},
    {TEXT_22, VALUE_27},
    {NULL, 0},
    {TEXT_23, VALUE_28},
    {NULL, 0},
};
static const struct script_page egg_carrier_inside_japanese_runs_13[4] = {
    {TEXT_24, VALUE_29},
    {NULL, 0},
    {TEXT_16, VALUE_30},
    {NULL, 0},
};
static const struct script_page egg_carrier_inside_japanese_runs_14[2] = {
    {TEXT_25, VALUE_31},
    {NULL, 0},
};
static const struct script_page egg_carrier_inside_japanese_runs_15[14] = {
    {TEXT_26, VALUE_32},
    {NULL, 0},
    {TEXT_26, VALUE_33},
    {NULL, 0},
    {TEXT_26, VALUE_34},
    {NULL, 0},
    {TEXT_26, VALUE_35},
    {NULL, 0},
    {TEXT_26, VALUE_36},
    {NULL, 0},
    {TEXT_26, VALUE_37},
    {NULL, 0},
    {TEXT_27, VALUE_38},
    {NULL, 0},
};
static const struct script_page egg_carrier_inside_japanese_runs_16[2] = {
    {TEXT_28, VALUE_39},
    {NULL, 0},
};
static const struct script_page egg_carrier_inside_japanese_runs_17[21] = {
    {TEXT_29, VALUE_40},
    {TEXT_30, VALUE_41},
    {NULL, 0},
    {TEXT_29, VALUE_42},
    {TEXT_30, VALUE_43},
    {NULL, 0},
    {TEXT_29, VALUE_44},
    {TEXT_30, VALUE_45},
    {NULL, 0},
    {TEXT_29, VALUE_46},
    {TEXT_30, VALUE_47},
    {NULL, 0},
    {TEXT_29, VALUE_48},
    {TEXT_30, VALUE_49},
    {NULL, 0},
    {TEXT_29, VALUE_50},
    {TEXT_30, VALUE_51},
    {NULL, 0},
    {TEXT_29, VALUE_52},
    {TEXT_31, VALUE_53},
    {NULL, 0},
};
static const struct script_page egg_carrier_inside_japanese_runs_18[8] = {
    {TEXT_32, VALUE_54},
    {TEXT_33, VALUE_55},
    {TEXT_34, VALUE_56},
    {TEXT_35, VALUE_57},
    {NULL, 0},
    {TEXT_32, VALUE_58},
    {TEXT_36, VALUE_59},
    {NULL, 0},
};
static const struct script_page egg_carrier_inside_english_runs_0[2] = {
    {TEXT_37, VALUE_60},
    {NULL, 0},
};
static const struct script_page egg_carrier_inside_english_runs_2[4] = {
    {TEXT_38, VALUE_61},
    {TEXT_39, VALUE_62},
    {TEXT_40, VALUE_63},
    {NULL, 0},
};
static const struct script_page egg_carrier_inside_english_runs_3[3] = {
    {TEXT_41, VALUE_64},
    {TEXT_42, VALUE_65},
    {NULL, 0},
};
static const struct script_page egg_carrier_inside_english_runs_4[4] = {
    {TEXT_43, VALUE_66},
    {TEXT_44, VALUE_67},
    {TEXT_45, VALUE_68},
    {NULL, 0},
};
static const struct script_page egg_carrier_inside_english_runs_5[2] = {
    {TEXT_46, VALUE_69},
    {NULL, 0},
};
static const struct script_page egg_carrier_inside_english_runs_6[3] = {
    {TEXT_47, VALUE_70},
    {TEXT_48, VALUE_71},
    {NULL, 0},
};
static const struct script_page egg_carrier_inside_english_runs_7[3] = {
    {TEXT_49, VALUE_72},
    {TEXT_50, VALUE_73},
    {NULL, 0},
};
static const struct script_page egg_carrier_inside_english_runs_8[2] = {
    {TEXT_51, VALUE_74},
    {NULL, 0},
};
static const struct script_page egg_carrier_inside_english_runs_9[5] = {
    {TEXT_52, VALUE_75},
    {TEXT_53, VALUE_76},
    {NULL, 0},
    {TEXT_54, VALUE_77},
    {NULL, 0},
};
static const struct script_page egg_carrier_inside_english_runs_10[12] = {
    {TEXT_55, VALUE_78},
    {NULL, 0},
    {TEXT_56, VALUE_79},
    {TEXT_57, VALUE_80},
    {TEXT_58, VALUE_81},
    {NULL, 0},
    {TEXT_56, VALUE_82},
    {TEXT_59, VALUE_83},
    {TEXT_58, VALUE_84},
    {NULL, 0},
    {TEXT_60, VALUE_85},
    {NULL, 0},
};
static const struct script_page egg_carrier_inside_english_runs_11[2] = {
    {TEXT_61, VALUE_86},
    {NULL, 0},
};
static const struct script_page egg_carrier_inside_english_runs_12[8] = {
    {TEXT_62, VALUE_87},
    {NULL, 0},
    {TEXT_62, VALUE_88},
    {NULL, 0},
    {TEXT_62, VALUE_89},
    {NULL, 0},
    {TEXT_63, VALUE_90},
    {NULL, 0},
};
static const struct script_page egg_carrier_inside_english_runs_13[4] = {
    {TEXT_64, VALUE_91},
    {NULL, 0},
    {TEXT_65, VALUE_92},
    {NULL, 0},
};
static const struct script_page egg_carrier_inside_english_runs_14[3] = {
    {TEXT_66, VALUE_93},
    {TEXT_67, VALUE_94},
    {NULL, 0},
};
static const struct script_page egg_carrier_inside_english_runs_15[14] = {
    {TEXT_68, VALUE_95},
    {NULL, 0},
    {TEXT_68, VALUE_96},
    {NULL, 0},
    {TEXT_68, VALUE_97},
    {NULL, 0},
    {TEXT_68, VALUE_98},
    {NULL, 0},
    {TEXT_68, VALUE_99},
    {NULL, 0},
    {TEXT_68, VALUE_100},
    {NULL, 0},
    {TEXT_69, VALUE_101},
    {NULL, 0},
};
static const struct script_page egg_carrier_inside_english_runs_16[2] = {
    {TEXT_70, VALUE_102},
    {NULL, 0},
};
static const struct script_page egg_carrier_inside_english_runs_17[21] = {
    {TEXT_71, VALUE_103},
    {TEXT_72, VALUE_104},
    {NULL, 0},
    {TEXT_71, VALUE_105},
    {TEXT_72, VALUE_106},
    {NULL, 0},
    {TEXT_71, VALUE_107},
    {TEXT_72, VALUE_108},
    {NULL, 0},
    {TEXT_71, VALUE_109},
    {TEXT_72, VALUE_110},
    {NULL, 0},
    {TEXT_71, VALUE_111},
    {TEXT_72, VALUE_112},
    {NULL, 0},
    {TEXT_71, VALUE_113},
    {TEXT_72, VALUE_114},
    {NULL, 0},
    {TEXT_71, VALUE_115},
    {TEXT_73, VALUE_116},
    {NULL, 0},
};
static const struct script_page egg_carrier_inside_english_runs_18[8] = {
    {TEXT_74, VALUE_117},
    {TEXT_75, VALUE_118},
    {TEXT_76, VALUE_119},
    {TEXT_77, VALUE_120},
    {NULL, 0},
    {TEXT_74, VALUE_121},
    {TEXT_78, VALUE_122},
    {NULL, 0},
};
static const struct script_page egg_carrier_inside_french_runs_0[2] = {
    {TEXT_79, VALUE_123},
    {NULL, 0},
};
static const struct script_page egg_carrier_inside_french_runs_2[4] = {
    {TEXT_80, VALUE_124},
    {TEXT_81, VALUE_125},
    {TEXT_82, VALUE_126},
    {NULL, 0},
};
static const struct script_page egg_carrier_inside_french_runs_3[3] = {
    {TEXT_83, VALUE_127},
    {TEXT_84, VALUE_128},
    {NULL, 0},
};
static const struct script_page egg_carrier_inside_french_runs_4[4] = {
    {TEXT_85, VALUE_129},
    {TEXT_86, VALUE_130},
    {TEXT_87, VALUE_131},
    {NULL, 0},
};
static const struct script_page egg_carrier_inside_french_runs_5[2] = {
    {TEXT_88, VALUE_132},
    {NULL, 0},
};
static const struct script_page egg_carrier_inside_french_runs_6[3] = {
    {TEXT_89, VALUE_133},
    {TEXT_90, VALUE_134},
    {NULL, 0},
};
static const struct script_page egg_carrier_inside_french_runs_7[3] = {
    {TEXT_91, VALUE_135},
    {TEXT_92, VALUE_136},
    {NULL, 0},
};
static const struct script_page egg_carrier_inside_french_runs_8[2] = {
    {TEXT_93, VALUE_137},
    {NULL, 0},
};
static const struct script_page egg_carrier_inside_french_runs_9[5] = {
    {TEXT_94, VALUE_138},
    {TEXT_95, VALUE_139},
    {NULL, 0},
    {TEXT_96, VALUE_140},
    {NULL, 0},
};
static const struct script_page egg_carrier_inside_french_runs_10[12] = {
    {TEXT_97, VALUE_141},
    {NULL, 0},
    {TEXT_56, VALUE_142},
    {TEXT_98, VALUE_143},
    {TEXT_99, VALUE_144},
    {NULL, 0},
    {TEXT_56, VALUE_145},
    {TEXT_98, VALUE_146},
    {TEXT_99, VALUE_147},
    {NULL, 0},
    {TEXT_100, VALUE_148},
    {NULL, 0},
};
static const struct script_page egg_carrier_inside_french_runs_11[2] = {
    {TEXT_101, VALUE_149},
    {NULL, 0},
};
static const struct script_page egg_carrier_inside_french_runs_12[8] = {
    {TEXT_102, VALUE_150},
    {NULL, 0},
    {TEXT_102, VALUE_151},
    {NULL, 0},
    {TEXT_102, VALUE_152},
    {NULL, 0},
    {TEXT_102, VALUE_153},
    {NULL, 0},
};
static const struct script_page egg_carrier_inside_french_runs_13[4] = {
    {TEXT_103, VALUE_154},
    {NULL, 0},
    {TEXT_104, VALUE_155},
    {NULL, 0},
};
static const struct script_page egg_carrier_inside_french_runs_14[3] = {
    {TEXT_105, VALUE_156},
    {TEXT_106, VALUE_157},
    {NULL, 0},
};
static const struct script_page egg_carrier_inside_french_runs_15[14] = {
    {TEXT_107, VALUE_158},
    {NULL, 0},
    {TEXT_107, VALUE_159},
    {NULL, 0},
    {TEXT_107, VALUE_160},
    {NULL, 0},
    {TEXT_107, VALUE_161},
    {NULL, 0},
    {TEXT_107, VALUE_162},
    {NULL, 0},
    {TEXT_107, VALUE_163},
    {NULL, 0},
    {TEXT_108, VALUE_164},
    {NULL, 0},
};
static const struct script_page egg_carrier_inside_french_runs_16[2] = {
    {TEXT_109, VALUE_165},
    {NULL, 0},
};
static const struct script_page egg_carrier_inside_french_runs_17[21] = {
    {TEXT_71, VALUE_166},
    {TEXT_110, VALUE_167},
    {NULL, 0},
    {TEXT_71, VALUE_168},
    {TEXT_110, VALUE_169},
    {NULL, 0},
    {TEXT_71, VALUE_170},
    {TEXT_110, VALUE_171},
    {NULL, 0},
    {TEXT_71, VALUE_172},
    {TEXT_110, VALUE_173},
    {NULL, 0},
    {TEXT_71, VALUE_174},
    {TEXT_110, VALUE_175},
    {NULL, 0},
    {TEXT_71, VALUE_176},
    {TEXT_110, VALUE_177},
    {NULL, 0},
    {TEXT_71, VALUE_178},
    {TEXT_111, VALUE_179},
    {NULL, 0},
};
static const struct script_page egg_carrier_inside_french_runs_18[8] = {
    {TEXT_74, VALUE_180},
    {TEXT_112, VALUE_181},
    {TEXT_113, VALUE_182},
    {TEXT_77, VALUE_183},
    {NULL, 0},
    {TEXT_74, VALUE_184},
    {TEXT_114, VALUE_185},
    {NULL, 0},
};
static const struct script_page egg_carrier_inside_spanish_runs_0[2] = {
    {TEXT_115, VALUE_186},
    {NULL, 0},
};
static const struct script_page egg_carrier_inside_spanish_runs_2[4] = {
    {TEXT_116, VALUE_187},
    {TEXT_117, VALUE_188},
    {TEXT_118, VALUE_189},
    {NULL, 0},
};
static const struct script_page egg_carrier_inside_spanish_runs_3[3] = {
    {TEXT_119, VALUE_190},
    {TEXT_120, VALUE_191},
    {NULL, 0},
};
static const struct script_page egg_carrier_inside_spanish_runs_4[4] = {
    {TEXT_121, VALUE_192},
    {TEXT_122, VALUE_193},
    {TEXT_123, VALUE_194},
    {NULL, 0},
};
static const struct script_page egg_carrier_inside_spanish_runs_5[2] = {
    {TEXT_124, VALUE_195},
    {NULL, 0},
};
static const struct script_page egg_carrier_inside_spanish_runs_6[3] = {
    {TEXT_125, VALUE_196},
    {TEXT_126, VALUE_197},
    {NULL, 0},
};
static const struct script_page egg_carrier_inside_spanish_runs_7[3] = {
    {TEXT_127, VALUE_198},
    {TEXT_128, VALUE_199},
    {NULL, 0},
};
static const struct script_page egg_carrier_inside_spanish_runs_8[2] = {
    {TEXT_129, VALUE_200},
    {NULL, 0},
};
static const struct script_page egg_carrier_inside_spanish_runs_9[5] = {
    {TEXT_130, VALUE_201},
    {TEXT_131, VALUE_202},
    {NULL, 0},
    {TEXT_132, VALUE_203},
    {NULL, 0},
};
static const struct script_page egg_carrier_inside_spanish_runs_10[12] = {
    {TEXT_133, VALUE_204},
    {NULL, 0},
    {TEXT_134, VALUE_205},
    {TEXT_135, VALUE_206},
    {TEXT_136, VALUE_207},
    {NULL, 0},
    {TEXT_134, VALUE_208},
    {TEXT_135, VALUE_209},
    {TEXT_136, VALUE_210},
    {NULL, 0},
    {TEXT_137, VALUE_211},
    {NULL, 0},
};
static const struct script_page egg_carrier_inside_spanish_runs_11[2] = {
    {TEXT_138, VALUE_212},
    {NULL, 0},
};
static const struct script_page egg_carrier_inside_spanish_runs_12[8] = {
    {TEXT_139, VALUE_213},
    {NULL, 0},
    {TEXT_139, VALUE_214},
    {NULL, 0},
    {TEXT_139, VALUE_215},
    {NULL, 0},
    {TEXT_140, VALUE_216},
    {NULL, 0},
};
static const struct script_page egg_carrier_inside_spanish_runs_13[4] = {
    {TEXT_141, VALUE_217},
    {NULL, 0},
    {TEXT_142, VALUE_218},
    {NULL, 0},
};
static const struct script_page egg_carrier_inside_spanish_runs_14[3] = {
    {TEXT_143, VALUE_219},
    {TEXT_144, VALUE_220},
    {NULL, 0},
};
static const struct script_page egg_carrier_inside_spanish_runs_15[14] = {
    {TEXT_145, VALUE_221},
    {NULL, 0},
    {TEXT_145, VALUE_222},
    {NULL, 0},
    {TEXT_145, VALUE_223},
    {NULL, 0},
    {TEXT_145, VALUE_224},
    {NULL, 0},
    {TEXT_145, VALUE_225},
    {NULL, 0},
    {TEXT_145, VALUE_226},
    {NULL, 0},
    {TEXT_146, VALUE_227},
    {NULL, 0},
};
static const struct script_page egg_carrier_inside_spanish_runs_16[2] = {
    {TEXT_147, VALUE_228},
    {NULL, 0},
};
static const struct script_page egg_carrier_inside_spanish_runs_17[21] = {
    {TEXT_71, VALUE_229},
    {TEXT_148, VALUE_230},
    {NULL, 0},
    {TEXT_71, VALUE_231},
    {TEXT_148, VALUE_232},
    {NULL, 0},
    {TEXT_71, VALUE_233},
    {TEXT_148, VALUE_234},
    {NULL, 0},
    {TEXT_71, VALUE_235},
    {TEXT_148, VALUE_236},
    {NULL, 0},
    {TEXT_71, VALUE_237},
    {TEXT_148, VALUE_238},
    {NULL, 0},
    {TEXT_71, VALUE_239},
    {TEXT_148, VALUE_240},
    {NULL, 0},
    {TEXT_71, VALUE_241},
    {TEXT_149, VALUE_242},
    {NULL, 0},
};
static const struct script_page egg_carrier_inside_spanish_runs_18[8] = {
    {TEXT_74, VALUE_243},
    {TEXT_150, VALUE_244},
    {TEXT_151, VALUE_245},
    {TEXT_152, VALUE_246},
    {NULL, 0},
    {TEXT_74, VALUE_247},
    {TEXT_153, VALUE_248},
    {NULL, 0},
};
static const struct script_page egg_carrier_inside_german_runs_0[2] = {
    {TEXT_154, VALUE_249},
    {NULL, 0},
};
static const struct script_page egg_carrier_inside_german_runs_2[4] = {
    {TEXT_155, VALUE_250},
    {TEXT_156, VALUE_251},
    {TEXT_157, VALUE_252},
    {NULL, 0},
};
static const struct script_page egg_carrier_inside_german_runs_3[3] = {
    {TEXT_158, VALUE_253},
    {TEXT_159, VALUE_254},
    {NULL, 0},
};
static const struct script_page egg_carrier_inside_german_runs_4[4] = {
    {TEXT_160, VALUE_255},
    {TEXT_161, VALUE_256},
    {TEXT_162, VALUE_257},
    {NULL, 0},
};
static const struct script_page egg_carrier_inside_german_runs_5[2] = {
    {TEXT_163, VALUE_258},
    {NULL, 0},
};
static const struct script_page egg_carrier_inside_german_runs_6[3] = {
    {TEXT_164, VALUE_259},
    {TEXT_165, VALUE_260},
    {NULL, 0},
};
static const struct script_page egg_carrier_inside_german_runs_7[3] = {
    {TEXT_166, VALUE_261},
    {TEXT_167, VALUE_262},
    {NULL, 0},
};
static const struct script_page egg_carrier_inside_german_runs_8[2] = {
    {TEXT_168, VALUE_263},
    {NULL, 0},
};
static const struct script_page egg_carrier_inside_german_runs_9[5] = {
    {TEXT_52, VALUE_264},
    {TEXT_169, VALUE_265},
    {NULL, 0},
    {TEXT_170, VALUE_266},
    {NULL, 0},
};
static const struct script_page egg_carrier_inside_german_runs_10[12] = {
    {TEXT_171, VALUE_267},
    {NULL, 0},
    {TEXT_56, VALUE_268},
    {TEXT_172, VALUE_269},
    {TEXT_173, VALUE_270},
    {NULL, 0},
    {TEXT_56, VALUE_271},
    {TEXT_174, VALUE_272},
    {TEXT_175, VALUE_273},
    {NULL, 0},
    {TEXT_176, VALUE_274},
    {NULL, 0},
};
static const struct script_page egg_carrier_inside_german_runs_11[2] = {
    {TEXT_177, VALUE_275},
    {NULL, 0},
};
static const struct script_page egg_carrier_inside_german_runs_12[8] = {
    {TEXT_178, VALUE_276},
    {NULL, 0},
    {TEXT_178, VALUE_277},
    {NULL, 0},
    {TEXT_178, VALUE_278},
    {NULL, 0},
    {TEXT_179, VALUE_279},
    {NULL, 0},
};
static const struct script_page egg_carrier_inside_german_runs_13[4] = {
    {TEXT_180, VALUE_280},
    {NULL, 0},
    {TEXT_181, VALUE_281},
    {NULL, 0},
};
static const struct script_page egg_carrier_inside_german_runs_14[3] = {
    {TEXT_182, VALUE_282},
    {TEXT_183, VALUE_283},
    {NULL, 0},
};
static const struct script_page egg_carrier_inside_german_runs_15[14] = {
    {TEXT_184, VALUE_284},
    {NULL, 0},
    {TEXT_184, VALUE_285},
    {NULL, 0},
    {TEXT_184, VALUE_286},
    {NULL, 0},
    {TEXT_184, VALUE_287},
    {NULL, 0},
    {TEXT_184, VALUE_288},
    {NULL, 0},
    {TEXT_184, VALUE_289},
    {NULL, 0},
    {TEXT_185, VALUE_290},
    {NULL, 0},
};
static const struct script_page egg_carrier_inside_german_runs_16[2] = {
    {TEXT_186, VALUE_291},
    {NULL, 0},
};
static const struct script_page egg_carrier_inside_german_runs_17[21] = {
    {TEXT_71, VALUE_292},
    {TEXT_187, VALUE_293},
    {NULL, 0},
    {TEXT_71, VALUE_294},
    {TEXT_187, VALUE_295},
    {NULL, 0},
    {TEXT_71, VALUE_296},
    {TEXT_187, VALUE_297},
    {NULL, 0},
    {TEXT_71, VALUE_298},
    {TEXT_187, VALUE_299},
    {NULL, 0},
    {TEXT_71, VALUE_300},
    {TEXT_187, VALUE_301},
    {NULL, 0},
    {TEXT_71, VALUE_302},
    {TEXT_187, VALUE_303},
    {NULL, 0},
    {TEXT_71, VALUE_304},
    {TEXT_188, VALUE_305},
    {NULL, 0},
};
static const struct script_page egg_carrier_inside_german_runs_18[8] = {
    {TEXT_74, VALUE_306},
    {TEXT_189, VALUE_307},
    {TEXT_190, VALUE_308},
    {TEXT_191, VALUE_309},
    {NULL, 0},
    {TEXT_74, VALUE_310},
    {TEXT_192, VALUE_311},
    {NULL, 0},
};

/* E-102, who stands facing -x and speaks to Amy */
static const struct person_spot inside_people_act3[1] = {
    {{-123.0F, 0.0F, 31.0F}, 0, -16384, 0, 0, 0},
};

/* clang-format off */
static const Sint16 inside_script_0[9] = {
#include "adv0130/scripts/inside_script_0.inc"
};

const struct person_list egg_carrier_inside_people_lists[6] = {
    {NULL, 0}, {NULL, 0}, {NULL, 0}, {inside_people_act3, 1}, {NULL, 0}, {NULL, 0},
};

/* rows 2 to 18 of egg_carrier_inside_script_table are the hints of Tikal and
 * of the hint boxes */
static const Sint16 inside_script_2[9] = {
#include "adv0130/scripts/inside_script_2.inc"
};
static const Sint16 inside_script_3[9] = {
#include "adv0130/scripts/inside_script_3.inc"
};
static const Sint16 inside_script_4[9] = {
#include "adv0130/scripts/inside_script_4.inc"
};
static const Sint16 inside_script_5[9] = {
#include "adv0130/scripts/inside_script_5.inc"
};
static const Sint16 inside_script_6[9] = {
#include "adv0130/scripts/inside_script_6.inc"
};
static const Sint16 inside_script_7[9] = {
#include "adv0130/scripts/inside_script_7.inc"
};
static const Sint16 inside_script_8[9] = {
#include "adv0130/scripts/inside_script_8.inc"
};
#endif
static const Sint16 inside_script_9[] = {
    SCRIPT_CHARACTERS, 1 << CHARACTER_E102,
    SCRIPT_BRANCH,
    SCRIPT_END,
};
#if REGION <= REGION_JAPAN
static const struct script_page inside_runs_9[] = {
    {TEXT_14, 0},
    {TEXT_15, 0},
    {NULL, 0},
    {TEXT_16, 0},
    {NULL, 0},
};
#endif
static const Sint16 inside_script_10[] = {
    SCRIPT_CHARACTERS, 1 << CHARACTER_E102,
    SCRIPT_BRANCH,
    SCRIPT_CHARACTERS, 1 << CHARACTER_AMY,
    SCRIPT_BRANCH,
    SCRIPT_CHARACTERS, 1 << CHARACTER_BIG,
    SCRIPT_BRANCH,
    SCRIPT_END,
};
#if REGION <= REGION_JAPAN
static const struct script_page inside_runs_10[] = {
    {TEXT_17, 0},
    {NULL, 0},
    {TEXT_18, 0},
    {TEXT_19, 0},
    {NULL, 0},
    {TEXT_18, 0},
    {TEXT_19, 0},
    {NULL, 0},
    {TEXT_20, 0},
    {NULL, 0},
};
static const struct script_page inside_runs_11[] = {
    {TEXT_21, 0},
    {NULL, 0},
};
#endif
static const Sint16 inside_script_12[] = {
    SCRIPT_CHARACTERS, 1 << CHARACTER_E102,
    SCRIPT_EVENTS, SCRIPT_ON | 321,
    SCRIPT_BRANCH,
    SCRIPT_CHARACTERS, 1 << CHARACTER_AMY,
    SCRIPT_BRANCH,
    SCRIPT_CHARACTERS, 1 << CHARACTER_BIG,
    SCRIPT_BRANCH,
    SCRIPT_END,
};
#if REGION <= REGION_JAPAN
static const struct script_page inside_runs_12[] = {
    {TEXT_22, 0},
    {NULL, 0},
    {TEXT_22, 0},
    {NULL, 0},
    {TEXT_22, 0},
    {NULL, 0},
    {TEXT_23, 0},
    {NULL, 0},
};
#endif
static const Sint16 inside_script_13[] = {
    SCRIPT_CHARACTERS, 1 << CHARACTER_E102,
    SCRIPT_EVENTS, SCRIPT_ON | 320,
    SCRIPT_BRANCH,
    SCRIPT_END,
};
#if REGION <= REGION_JAPAN
static const struct script_page inside_runs_13[] = {
    {TEXT_24, 0},
    {NULL, 0},
    {TEXT_16, 0},
    {NULL, 0},
};
static const struct script_page inside_runs_14[] = {
    {TEXT_25, 0},
    {NULL, 0},
};
#endif
static const Sint16 inside_script_15[] = {
    SCRIPT_CHARACTERS, 1 << CHARACTER_SONIC,
    SCRIPT_FLAGS, SCRIPT_ON | 143,
    SCRIPT_BRANCH,
    SCRIPT_CHARACTERS, 1 << CHARACTER_TAILS,
    SCRIPT_FLAGS, SCRIPT_ON | 207,
    SCRIPT_BRANCH,
    SCRIPT_CHARACTERS, 1 << CHARACTER_KNUCKLES,
    SCRIPT_FLAGS, SCRIPT_ON | 266,
    SCRIPT_BRANCH,
    SCRIPT_CHARACTERS, 1 << CHARACTER_AMY,
    SCRIPT_FLAGS, SCRIPT_ON | 328,
    SCRIPT_BRANCH,
    SCRIPT_CHARACTERS, 1 << CHARACTER_BIG,
    SCRIPT_FLAGS, SCRIPT_ON | 455,
    SCRIPT_BRANCH,
    SCRIPT_CHARACTERS, 1 << CHARACTER_E102,
    SCRIPT_FLAGS, SCRIPT_ON | 390,
    SCRIPT_BRANCH,
    SCRIPT_END,
};
#if REGION <= REGION_JAPAN
static const struct script_page inside_runs_15[] = {
    {TEXT_26, 0},
    {NULL, 0},
    {TEXT_26, 0},
    {NULL, 0},
    {TEXT_26, 0},
    {NULL, 0},
    {TEXT_26, 0},
    {NULL, 0},
    {TEXT_26, 0},
    {NULL, 0},
    {TEXT_26, 0},
    {NULL, 0},
    {TEXT_27, 0},
    {NULL, 0},
};
static const Sint16 inside_script_16[] = {
    SCRIPT_CHARACTERS, 1 << CHARACTER_AMY,
    SCRIPT_EVENTS, SCRIPT_ON | 101,
    SCRIPT_FLAGS, 331,
    SCRIPT_VOICE, 549,
    SCRIPT_END,
};
static const struct script_page inside_runs_16[] = {
    {TEXT_28, 120},
    {NULL, 0},
};
#else
static const Sint16 inside_script_16[9] = {
#include "adv0130/scripts/inside_script_16.inc"
};
#endif
static const Sint16 inside_script_17[] = {
    SCRIPT_CHARACTERS, 1 << CHARACTER_SONIC,
    SCRIPT_EVENTS, SCRIPT_ON | 30,
    SCRIPT_BRANCH,
    SCRIPT_CHARACTERS, 1 << CHARACTER_TAILS,
    SCRIPT_EVENTS, SCRIPT_ON | 83,
    SCRIPT_BRANCH,
    SCRIPT_CHARACTERS, 1 << CHARACTER_KNUCKLES,
    SCRIPT_EVENTS, SCRIPT_ON | 156,
    SCRIPT_BRANCH,
    SCRIPT_CHARACTERS, 1 << CHARACTER_AMY,
    SCRIPT_EVENTS, SCRIPT_ON | 107,
    SCRIPT_BRANCH,
    SCRIPT_CHARACTERS, 1 << CHARACTER_BIG,
    SCRIPT_EVENTS, SCRIPT_ON | 225,
    SCRIPT_BRANCH,
    SCRIPT_CHARACTERS, 1 << CHARACTER_E102,
    SCRIPT_EVENTS, SCRIPT_ON | 196,
    SCRIPT_BRANCH,
    SCRIPT_END,
};
#if REGION <= REGION_JAPAN
static const struct script_page inside_runs_17[] = {
    {TEXT_29, 0},
    {TEXT_30, 0},
    {NULL, 0},
    {TEXT_29, 0},
    {TEXT_30, 0},
    {NULL, 0},
    {TEXT_29, 0},
    {TEXT_30, 0},
    {NULL, 0},
    {TEXT_29, 0},
    {TEXT_30, 0},
    {NULL, 0},
    {TEXT_29, 0},
    {TEXT_30, 0},
    {NULL, 0},
    {TEXT_29, 0},
    {TEXT_30, 0},
    {NULL, 0},
    {TEXT_29, 0},
    {TEXT_31, 0},
    {NULL, 0},
};
#endif
static const Sint16 inside_script_18[] = {
    SCRIPT_CHARACTERS, 1 << CHARACTER_AMY,
    SCRIPT_BRANCH,
    SCRIPT_END,
};
#if REGION <= REGION_JAPAN
static const struct script_page inside_runs_18[] = {
    {TEXT_32, 0},
    {TEXT_33, 0},
    {TEXT_34, 0},
    {TEXT_35, 0},
    {NULL, 0},
    {TEXT_32, 0},
    {TEXT_36, 0},
    {NULL, 0},
};
#endif
/* clang-format on */

/* rows 1, 11 and 14 have no script, so each passes at once. row 1's runs is
 * null as well, so it picks no pages. rows 11 and 14 pick their one run */
#if REGION <= REGION_JAPAN
const struct script_row egg_carrier_inside_script_table[] = {
    {(Sint16 *)inside_script_0, (void *)inside_runs_0},
    {NULL, NULL},
    {(Sint16 *)inside_script_2, (void *)inside_runs_2},
    {(Sint16 *)inside_script_3, (void *)inside_runs_3},
    {(Sint16 *)inside_script_4, (void *)inside_runs_4},
    {(Sint16 *)inside_script_5, (void *)inside_runs_5},
    {(Sint16 *)inside_script_6, (void *)inside_runs_6},
    {(Sint16 *)inside_script_7, (void *)inside_runs_7},
    {(Sint16 *)inside_script_8, (void *)inside_runs_8},
    {(Sint16 *)inside_script_9, (void *)inside_runs_9},
    {(Sint16 *)inside_script_10, (void *)inside_runs_10},
    {NULL, (void *)inside_runs_11},
    {(Sint16 *)inside_script_12, (void *)inside_runs_12},
    {(Sint16 *)inside_script_13, (void *)inside_runs_13},
    {NULL, (void *)inside_runs_14},
    {(Sint16 *)inside_script_15, (void *)inside_runs_15},
    {(Sint16 *)inside_script_16, (void *)inside_runs_16},
    {(Sint16 *)inside_script_17, (void *)inside_runs_17},
    {(Sint16 *)inside_script_18, (void *)inside_runs_18},
};
#else
const struct script_row egg_carrier_inside_script_table
    [TEXT_LANGUAGES][EGG_CARRIER_INSIDE_SCRIPT_ROWS] = {
        {
            {(Sint16 *)inside_script_0,
             (void *)egg_carrier_inside_japanese_runs_0},
            {NULL, NULL},
            {(Sint16 *)inside_script_2,
             (void *)egg_carrier_inside_japanese_runs_2},
            {(Sint16 *)inside_script_3,
             (void *)egg_carrier_inside_japanese_runs_3},
            {(Sint16 *)inside_script_4,
             (void *)egg_carrier_inside_japanese_runs_4},
            {(Sint16 *)inside_script_5,
             (void *)egg_carrier_inside_japanese_runs_5},
            {(Sint16 *)inside_script_6,
             (void *)egg_carrier_inside_japanese_runs_6},
            {(Sint16 *)inside_script_7,
             (void *)egg_carrier_inside_japanese_runs_7},
            {(Sint16 *)inside_script_8,
             (void *)egg_carrier_inside_japanese_runs_8},
            {(Sint16 *)inside_script_9,
             (void *)egg_carrier_inside_japanese_runs_9},
            {(Sint16 *)inside_script_10,
             (void *)egg_carrier_inside_japanese_runs_10},
            {NULL, (void *)egg_carrier_inside_japanese_runs_11},
            {(Sint16 *)inside_script_12,
             (void *)egg_carrier_inside_japanese_runs_12},
            {(Sint16 *)inside_script_13,
             (void *)egg_carrier_inside_japanese_runs_13},
            {NULL, (void *)egg_carrier_inside_japanese_runs_14},
            {(Sint16 *)inside_script_15,
             (void *)egg_carrier_inside_japanese_runs_15},
            {(Sint16 *)inside_script_16,
             (void *)egg_carrier_inside_japanese_runs_16},
            {(Sint16 *)inside_script_17,
             (void *)egg_carrier_inside_japanese_runs_17},
            {(Sint16 *)inside_script_18,
             (void *)egg_carrier_inside_japanese_runs_18},
        },
        {
            {(Sint16 *)inside_script_0,
             (void *)egg_carrier_inside_english_runs_0},
            {NULL, NULL},
            {(Sint16 *)inside_script_2,
             (void *)egg_carrier_inside_english_runs_2},
            {(Sint16 *)inside_script_3,
             (void *)egg_carrier_inside_english_runs_3},
            {(Sint16 *)inside_script_4,
             (void *)egg_carrier_inside_english_runs_4},
            {(Sint16 *)inside_script_5,
             (void *)egg_carrier_inside_english_runs_5},
            {(Sint16 *)inside_script_6,
             (void *)egg_carrier_inside_english_runs_6},
            {(Sint16 *)inside_script_7,
             (void *)egg_carrier_inside_english_runs_7},
            {(Sint16 *)inside_script_8,
             (void *)egg_carrier_inside_english_runs_8},
            {(Sint16 *)inside_script_9,
             (void *)egg_carrier_inside_english_runs_9},
            {(Sint16 *)inside_script_10,
             (void *)egg_carrier_inside_english_runs_10},
            {NULL, (void *)egg_carrier_inside_english_runs_11},
            {(Sint16 *)inside_script_12,
             (void *)egg_carrier_inside_english_runs_12},
            {(Sint16 *)inside_script_13,
             (void *)egg_carrier_inside_english_runs_13},
            {NULL, (void *)egg_carrier_inside_english_runs_14},
            {(Sint16 *)inside_script_15,
             (void *)egg_carrier_inside_english_runs_15},
            {(Sint16 *)inside_script_16,
             (void *)egg_carrier_inside_english_runs_16},
            {(Sint16 *)inside_script_17,
             (void *)egg_carrier_inside_english_runs_17},
            {(Sint16 *)inside_script_18,
             (void *)egg_carrier_inside_english_runs_18},
        },
        {
            {(Sint16 *)inside_script_0,
             (void *)egg_carrier_inside_french_runs_0},
            {NULL, NULL},
            {(Sint16 *)inside_script_2,
             (void *)egg_carrier_inside_french_runs_2},
            {(Sint16 *)inside_script_3,
             (void *)egg_carrier_inside_french_runs_3},
            {(Sint16 *)inside_script_4,
             (void *)egg_carrier_inside_french_runs_4},
            {(Sint16 *)inside_script_5,
             (void *)egg_carrier_inside_french_runs_5},
            {(Sint16 *)inside_script_6,
             (void *)egg_carrier_inside_french_runs_6},
            {(Sint16 *)inside_script_7,
             (void *)egg_carrier_inside_french_runs_7},
            {(Sint16 *)inside_script_8,
             (void *)egg_carrier_inside_french_runs_8},
            {(Sint16 *)inside_script_9,
             (void *)egg_carrier_inside_french_runs_9},
            {(Sint16 *)inside_script_10,
             (void *)egg_carrier_inside_french_runs_10},
            {NULL, (void *)egg_carrier_inside_french_runs_11},
            {(Sint16 *)inside_script_12,
             (void *)egg_carrier_inside_french_runs_12},
            {(Sint16 *)inside_script_13,
             (void *)egg_carrier_inside_french_runs_13},
            {NULL, (void *)egg_carrier_inside_french_runs_14},
            {(Sint16 *)inside_script_15,
             (void *)egg_carrier_inside_french_runs_15},
            {(Sint16 *)inside_script_16,
             (void *)egg_carrier_inside_french_runs_16},
            {(Sint16 *)inside_script_17,
             (void *)egg_carrier_inside_french_runs_17},
            {(Sint16 *)inside_script_18,
             (void *)egg_carrier_inside_french_runs_18},
        },
        {
            {(Sint16 *)inside_script_0,
             (void *)egg_carrier_inside_spanish_runs_0},
            {NULL, NULL},
            {(Sint16 *)inside_script_2,
             (void *)egg_carrier_inside_spanish_runs_2},
            {(Sint16 *)inside_script_3,
             (void *)egg_carrier_inside_spanish_runs_3},
            {(Sint16 *)inside_script_4,
             (void *)egg_carrier_inside_spanish_runs_4},
            {(Sint16 *)inside_script_5,
             (void *)egg_carrier_inside_spanish_runs_5},
            {(Sint16 *)inside_script_6,
             (void *)egg_carrier_inside_spanish_runs_6},
            {(Sint16 *)inside_script_7,
             (void *)egg_carrier_inside_spanish_runs_7},
            {(Sint16 *)inside_script_8,
             (void *)egg_carrier_inside_spanish_runs_8},
            {(Sint16 *)inside_script_9,
             (void *)egg_carrier_inside_spanish_runs_9},
            {(Sint16 *)inside_script_10,
             (void *)egg_carrier_inside_spanish_runs_10},
            {NULL, (void *)egg_carrier_inside_spanish_runs_11},
            {(Sint16 *)inside_script_12,
             (void *)egg_carrier_inside_spanish_runs_12},
            {(Sint16 *)inside_script_13,
             (void *)egg_carrier_inside_spanish_runs_13},
            {NULL, (void *)egg_carrier_inside_spanish_runs_14},
            {(Sint16 *)inside_script_15,
             (void *)egg_carrier_inside_spanish_runs_15},
            {(Sint16 *)inside_script_16,
             (void *)egg_carrier_inside_spanish_runs_16},
            {(Sint16 *)inside_script_17,
             (void *)egg_carrier_inside_spanish_runs_17},
            {(Sint16 *)inside_script_18,
             (void *)egg_carrier_inside_spanish_runs_18},
        },
        {
            {(Sint16 *)inside_script_0,
             (void *)egg_carrier_inside_german_runs_0},
            {NULL, NULL},
            {(Sint16 *)inside_script_2,
             (void *)egg_carrier_inside_german_runs_2},
            {(Sint16 *)inside_script_3,
             (void *)egg_carrier_inside_german_runs_3},
            {(Sint16 *)inside_script_4,
             (void *)egg_carrier_inside_german_runs_4},
            {(Sint16 *)inside_script_5,
             (void *)egg_carrier_inside_german_runs_5},
            {(Sint16 *)inside_script_6,
             (void *)egg_carrier_inside_german_runs_6},
            {(Sint16 *)inside_script_7,
             (void *)egg_carrier_inside_german_runs_7},
            {(Sint16 *)inside_script_8,
             (void *)egg_carrier_inside_german_runs_8},
            {(Sint16 *)inside_script_9,
             (void *)egg_carrier_inside_german_runs_9},
            {(Sint16 *)inside_script_10,
             (void *)egg_carrier_inside_german_runs_10},
            {NULL, (void *)egg_carrier_inside_german_runs_11},
            {(Sint16 *)inside_script_12,
             (void *)egg_carrier_inside_german_runs_12},
            {(Sint16 *)inside_script_13,
             (void *)egg_carrier_inside_german_runs_13},
            {NULL, (void *)egg_carrier_inside_german_runs_14},
            {(Sint16 *)inside_script_15,
             (void *)egg_carrier_inside_german_runs_15},
            {(Sint16 *)inside_script_16,
             (void *)egg_carrier_inside_german_runs_16},
            {(Sint16 *)inside_script_17,
             (void *)egg_carrier_inside_german_runs_17},
            {(Sint16 *)inside_script_18,
             (void *)egg_carrier_inside_german_runs_18},
        },
};
#endif
