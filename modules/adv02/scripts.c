/* the Mystic Ruins' people, by act, and the field's script table, whose rows
 * pick what the people say */
#include <sg_xpt.h>

#include "adv02/people.h"
#include "adv02/scripts.h"
#include "event/script.h"
#if REGION > REGION_JAPAN
#include "system/language.h"
#endif

#if REGION <= REGION_JAPAN
#define TEXT_1_LENGTH 34
#define TEXT_2_LENGTH 50
#define TEXT_3_LENGTH 40
#define TEXT_4_LENGTH 38
#define TEXT_5_LENGTH 38
#define TEXT_6_LENGTH 40
#define TEXT_7_LENGTH 30
#define TEXT_8_LENGTH 31
#define TEXT_9_LENGTH 55
#define TEXT_10_LENGTH 39
#define TEXT_11_LENGTH 47
#define TEXT_12_LENGTH 45
#define TEXT_13_LENGTH 63
#define TEXT_14_LENGTH 33
#define TEXT_15_LENGTH 47
#define TEXT_16_LENGTH 51
#define TEXT_17_LENGTH 57
#define TEXT_18_LENGTH 71
#define TEXT_19_LENGTH 35
#define TEXT_20_LENGTH 55
#define TEXT_21_LENGTH 51
#define TEXT_22_LENGTH 49
#else
#define TEXT_1_LENGTH 35
#define TEXT_2_LENGTH 51
#define TEXT_3_LENGTH 41
#define TEXT_4_LENGTH 39
#define TEXT_5_LENGTH 39
#define TEXT_6_LENGTH 41
#define TEXT_7_LENGTH 29
#define TEXT_8_LENGTH 30
#define TEXT_9_LENGTH 54
#define TEXT_10_LENGTH 38
#define TEXT_11_LENGTH 46
#define TEXT_12_LENGTH 44
#define TEXT_13_LENGTH 62
#define TEXT_14_LENGTH 33
#define TEXT_15_LENGTH 50
#define TEXT_16_LENGTH 50
#define TEXT_17_LENGTH 56
#define TEXT_18_LENGTH 70
#define TEXT_19_LENGTH 35
#define TEXT_20_LENGTH 54
#define TEXT_21_LENGTH 50
#define TEXT_22_LENGTH 48
#define TEXT_23_LENGTH 46
#define TEXT_24_LENGTH 65
#define TEXT_25_LENGTH 38
#define TEXT_26_LENGTH 46
#define TEXT_27_LENGTH 40
#define TEXT_28_LENGTH 23
#define TEXT_29_LENGTH 43
#define TEXT_30_LENGTH 46
#define TEXT_31_LENGTH 37
#define TEXT_32_LENGTH 24
#define TEXT_33_LENGTH 49
#define TEXT_34_LENGTH 46
#define TEXT_35_LENGTH 50
#define TEXT_36_LENGTH 38
#define TEXT_37_LENGTH 21
#define TEXT_38_LENGTH 42
#define TEXT_39_LENGTH 51
#define TEXT_40_LENGTH 31
#define TEXT_41_LENGTH 54
#define TEXT_42_LENGTH 31
#define TEXT_43_LENGTH 47
#define TEXT_44_LENGTH 31
#define TEXT_45_LENGTH 39
#define TEXT_46_LENGTH 43
#define TEXT_47_LENGTH 61
#define TEXT_48_LENGTH 62
#define TEXT_49_LENGTH 60
#define TEXT_50_LENGTH 55
#define TEXT_51_LENGTH 60
#define TEXT_52_LENGTH 29
#define TEXT_53_LENGTH 46
#define TEXT_54_LENGTH 51
#define TEXT_55_LENGTH 18
#define TEXT_56_LENGTH 54
#define TEXT_57_LENGTH 58
#define TEXT_58_LENGTH 28
#define TEXT_59_LENGTH 25
#define TEXT_60_LENGTH 54
#define TEXT_61_LENGTH 66
#define TEXT_62_LENGTH 61
#define TEXT_63_LENGTH 32
#define TEXT_64_LENGTH 23
#define TEXT_65_LENGTH 46
#define TEXT_66_LENGTH 50
#define TEXT_67_LENGTH 32
#define TEXT_68_LENGTH 65
#define TEXT_69_LENGTH 38
#define TEXT_70_LENGTH 57
#define TEXT_71_LENGTH 43
#define TEXT_72_LENGTH 48
#define TEXT_73_LENGTH 62
#define TEXT_74_LENGTH 69
#define TEXT_75_LENGTH 29
#define TEXT_76_LENGTH 21
#define TEXT_77_LENGTH 57
#define TEXT_78_LENGTH 71
#define TEXT_79_LENGTH 56
#define TEXT_80_LENGTH 33
#define TEXT_81_LENGTH 57
#define TEXT_82_LENGTH 46
#define TEXT_83_LENGTH 40
#define TEXT_84_LENGTH 38
#define TEXT_85_LENGTH 59
#define TEXT_86_LENGTH 41
#define TEXT_87_LENGTH 52
#define TEXT_88_LENGTH 53
#define TEXT_89_LENGTH 22
#define TEXT_90_LENGTH 49
#define TEXT_91_LENGTH 41
#define TEXT_92_LENGTH 33
#define TEXT_93_LENGTH 19
#define TEXT_94_LENGTH 40
#define TEXT_95_LENGTH 48
#define TEXT_96_LENGTH 45
#define TEXT_97_LENGTH 35
#define TEXT_98_LENGTH 24
#define TEXT_99_LENGTH 38
#define TEXT_100_LENGTH 48
#define TEXT_101_LENGTH 28
#define TEXT_102_LENGTH 41
#define TEXT_103_LENGTH 41
#define TEXT_104_LENGTH 38
#define TEXT_105_LENGTH 38
#define TEXT_106_LENGTH 47
#define TEXT_107_LENGTH 40
#define TEXT_108_LENGTH 62
#define TEXT_109_LENGTH 33
#define TEXT_110_LENGTH 60
#define TEXT_111_LENGTH 65
#if REGION <= REGION_EUROPE
#define TEXT_112_LENGTH 46
#define TEXT_113_LENGTH 40
#define TEXT_114_LENGTH 33
#define TEXT_115_LENGTH 58
#define TEXT_116_LENGTH 41
#define TEXT_117_LENGTH 56
#define TEXT_118_LENGTH 56
#define TEXT_119_LENGTH 20
#define TEXT_120_LENGTH 48
#define TEXT_121_LENGTH 53
#define TEXT_122_LENGTH 34
#define TEXT_123_LENGTH 23
#define TEXT_124_LENGTH 41
#define TEXT_125_LENGTH 52
#define TEXT_126_LENGTH 54
#define TEXT_127_LENGTH 54
#define TEXT_128_LENGTH 40
#define TEXT_129_LENGTH 19
#define TEXT_130_LENGTH 44
#define TEXT_131_LENGTH 37
#define TEXT_132_LENGTH 25
#define TEXT_133_LENGTH 59
#define TEXT_134_LENGTH 37
#define TEXT_135_LENGTH 50
#define TEXT_136_LENGTH 49
#define TEXT_137_LENGTH 32
#define TEXT_138_LENGTH 51
#define TEXT_139_LENGTH 27
#define TEXT_140_LENGTH 54
#define TEXT_141_LENGTH 54
#define TEXT_142_LENGTH 62
#define TEXT_143_LENGTH 64
#define TEXT_144_LENGTH 59
#define TEXT_145_LENGTH 34
#define TEXT_146_LENGTH 37
#define TEXT_147_LENGTH 58
#else
#define TEXT_112_LENGTH 40
#define TEXT_113_LENGTH 33
#define TEXT_114_LENGTH 58
#define TEXT_115_LENGTH 41
#define TEXT_116_LENGTH 56
#define TEXT_117_LENGTH 56
#define TEXT_118_LENGTH 20
#define TEXT_119_LENGTH 48
#define TEXT_120_LENGTH 53
#define TEXT_121_LENGTH 34
#define TEXT_122_LENGTH 23
#define TEXT_123_LENGTH 41
#define TEXT_124_LENGTH 52
#define TEXT_125_LENGTH 54
#define TEXT_126_LENGTH 54
#define TEXT_127_LENGTH 40
#define TEXT_128_LENGTH 19
#define TEXT_129_LENGTH 44
#define TEXT_130_LENGTH 37
#define TEXT_131_LENGTH 25
#define TEXT_132_LENGTH 59
#define TEXT_133_LENGTH 37
#define TEXT_134_LENGTH 50
#define TEXT_135_LENGTH 49
#define TEXT_136_LENGTH 32
#define TEXT_137_LENGTH 51
#define TEXT_138_LENGTH 27
#define TEXT_139_LENGTH 54
#define TEXT_140_LENGTH 54
#define TEXT_141_LENGTH 62
#define TEXT_142_LENGTH 64
#define TEXT_143_LENGTH 59
#define TEXT_144_LENGTH 34
#define TEXT_145_LENGTH 37
#define TEXT_146_LENGTH 58
#endif
#endif
#include "adv02/scripts/text.inc"
#include "adv02/scripts/values.inc"

#if REGION > REGION_JAPAN
/* each row's runs of pages in each text language, before the rest, as
 * US lays them out. a page's steps are the disc's, in values.inc */
static const struct script_page mystic_ruins_japanese_runs_1[4] = {
    {TEXT_1, VALUE_1},
    {NULL, 0},
    {TEXT_1, VALUE_2},
    {NULL, 0},
};
static const struct script_page mystic_ruins_japanese_runs_4[2] = {
    {TEXT_2, VALUE_3},
    {NULL, 0},
};
static const struct script_page mystic_ruins_japanese_runs_5[2] = {
    {TEXT_3, VALUE_4},
    {NULL, 0},
};
static const struct script_page mystic_ruins_japanese_runs_6[2] = {
    {TEXT_4, VALUE_5},
    {NULL, 0},
};
static const struct script_page mystic_ruins_japanese_runs_7[2] = {
    {TEXT_5, VALUE_6},
    {NULL, 0},
};
static const struct script_page mystic_ruins_japanese_runs_9[2] = {
    {TEXT_6, VALUE_7},
    {NULL, 0},
};
static const struct script_page mystic_ruins_japanese_runs_15[2] = {
    {TEXT_7, VALUE_8},
    {NULL, 0},
};
static const struct script_page mystic_ruins_japanese_runs_16[2] = {
    {TEXT_8, VALUE_9},
    {NULL, 0},
};
static const struct script_page mystic_ruins_japanese_runs_17[2] = {
    {TEXT_9, VALUE_10},
    {NULL, 0},
};
static const struct script_page mystic_ruins_japanese_runs_18[50] = {
    {TEXT_10, VALUE_11}, {NULL, 0}, {TEXT_11, VALUE_12}, {NULL, 0},
    {TEXT_12, VALUE_13}, {NULL, 0}, {TEXT_11, VALUE_14}, {NULL, 0},
    {TEXT_13, VALUE_15}, {NULL, 0}, {TEXT_14, VALUE_16}, {NULL, 0},
    {TEXT_9, VALUE_17},  {NULL, 0}, {TEXT_15, VALUE_18}, {NULL, 0},
    {TEXT_16, VALUE_19}, {NULL, 0}, {TEXT_11, VALUE_20}, {NULL, 0},
    {TEXT_12, VALUE_21}, {NULL, 0}, {TEXT_17, VALUE_22}, {NULL, 0},
    {TEXT_18, VALUE_23}, {NULL, 0}, {TEXT_11, VALUE_24}, {NULL, 0},
    {TEXT_19, VALUE_25}, {NULL, 0}, {TEXT_20, VALUE_26}, {NULL, 0},
    {TEXT_9, VALUE_27},  {NULL, 0}, {TEXT_15, VALUE_28}, {NULL, 0},
    {TEXT_21, VALUE_29}, {NULL, 0}, {TEXT_22, VALUE_30}, {NULL, 0},
    {TEXT_12, VALUE_31}, {NULL, 0}, {TEXT_11, VALUE_32}, {NULL, 0},
    {TEXT_16, VALUE_33}, {NULL, 0}, {TEXT_14, VALUE_34}, {NULL, 0},
    {TEXT_22, VALUE_35}, {NULL, 0},
};
static const struct script_page mystic_ruins_japanese_runs_19[2] = {
    {TEXT_14, VALUE_36},
    {NULL, 0},
};
static const struct script_page mystic_ruins_english_runs_1[4] = {
    {TEXT_23, VALUE_37},
    {NULL, 0},
    {TEXT_23, VALUE_38},
    {NULL, 0},
};
static const struct script_page mystic_ruins_english_runs_4[2] = {
    {TEXT_24, VALUE_39},
    {NULL, 0},
};
static const struct script_page mystic_ruins_english_runs_5[2] = {
    {TEXT_25, VALUE_40},
    {NULL, 0},
};
static const struct script_page mystic_ruins_english_runs_6[2] = {
    {TEXT_26, VALUE_41},
    {NULL, 0},
};
static const struct script_page mystic_ruins_english_runs_7[2] = {
    {TEXT_27, VALUE_42},
    {NULL, 0},
};
static const struct script_page mystic_ruins_english_runs_9[2] = {
    {TEXT_28, VALUE_43},
    {NULL, 0},
};
static const struct script_page mystic_ruins_english_runs_15[2] = {
    {TEXT_29, VALUE_44},
    {NULL, 0},
};
static const struct script_page mystic_ruins_english_runs_16[2] = {
    {TEXT_30, VALUE_45},
    {NULL, 0},
};
static const struct script_page mystic_ruins_english_runs_17[3] = {
    {TEXT_31, VALUE_46},
    {TEXT_32, VALUE_47},
    {NULL, 0},
};
static const struct script_page mystic_ruins_english_runs_18[57] = {
    {TEXT_33, VALUE_48}, {NULL, 0},           {TEXT_34, VALUE_49},
    {NULL, 0},           {TEXT_35, VALUE_50}, {NULL, 0},
    {TEXT_34, VALUE_51}, {NULL, 0},           {TEXT_36, VALUE_52},
    {TEXT_37, VALUE_53}, {NULL, 0},           {TEXT_38, VALUE_54},
    {NULL, 0},           {TEXT_31, VALUE_55}, {TEXT_32, VALUE_56},
    {NULL, 0},           {TEXT_39, VALUE_57}, {NULL, 0},
    {TEXT_40, VALUE_58}, {TEXT_41, VALUE_59}, {NULL, 0},
    {TEXT_34, VALUE_60}, {NULL, 0},           {TEXT_35, VALUE_61},
    {NULL, 0},           {TEXT_42, VALUE_62}, {TEXT_43, VALUE_63},
    {NULL, 0},           {TEXT_44, VALUE_64}, {TEXT_45, VALUE_65},
    {NULL, 0},           {TEXT_34, VALUE_66}, {NULL, 0},
    {TEXT_46, VALUE_67}, {NULL, 0},           {TEXT_47, VALUE_68},
    {NULL, 0},           {TEXT_31, VALUE_69}, {TEXT_32, VALUE_70},
    {NULL, 0},           {TEXT_39, VALUE_71}, {NULL, 0},
    {TEXT_48, VALUE_72}, {NULL, 0},           {TEXT_49, VALUE_73},
    {NULL, 0},           {TEXT_35, VALUE_74}, {NULL, 0},
    {TEXT_34, VALUE_75}, {NULL, 0},           {TEXT_40, VALUE_76},
    {TEXT_41, VALUE_77}, {NULL, 0},           {TEXT_38, VALUE_78},
    {NULL, 0},           {TEXT_49, VALUE_79}, {NULL, 0},
};
static const struct script_page mystic_ruins_english_runs_19[2] = {
    {TEXT_38, VALUE_80},
    {NULL, 0},
};
static const struct script_page mystic_ruins_french_runs_1[4] = {
    {TEXT_50, VALUE_81},
    {NULL, 0},
    {TEXT_50, VALUE_82},
    {NULL, 0},
};
static const struct script_page mystic_ruins_french_runs_4[2] = {
    {TEXT_51, VALUE_83},
    {NULL, 0},
};
static const struct script_page mystic_ruins_french_runs_5[2] = {
    {TEXT_52, VALUE_84},
    {NULL, 0},
};
static const struct script_page mystic_ruins_french_runs_6[2] = {
    {TEXT_53, VALUE_85},
    {NULL, 0},
};
static const struct script_page mystic_ruins_french_runs_7[2] = {
    {TEXT_54, VALUE_86},
    {NULL, 0},
};
static const struct script_page mystic_ruins_french_runs_9[2] = {
    {TEXT_55, VALUE_87},
    {NULL, 0},
};
static const struct script_page mystic_ruins_french_runs_15[2] = {
    {TEXT_56, VALUE_88},
    {NULL, 0},
};
static const struct script_page mystic_ruins_french_runs_16[2] = {
    {TEXT_57, VALUE_89},
    {NULL, 0},
};
static const struct script_page mystic_ruins_french_runs_17[3] = {
    {TEXT_58, VALUE_90},
    {TEXT_59, VALUE_91},
    {NULL, 0},
};
static const struct script_page mystic_ruins_french_runs_18[57] = {
    {TEXT_60, VALUE_92},
    {NULL, 0},
    {TEXT_61, VALUE_93},
    {NULL, 0},
    {TEXT_62, VALUE_94},
    {NULL, 0},
    {TEXT_61, VALUE_95},
    {NULL, 0},
    {TEXT_63, VALUE_96},
    {TEXT_64, VALUE_97},
    {NULL, 0},
    {TEXT_65, VALUE_98},
    {NULL, 0},
    {TEXT_58, VALUE_99},
    {TEXT_59, VALUE_100},
    {NULL, 0},
    {TEXT_66, VALUE_101},
    {NULL, 0},
    {TEXT_67, VALUE_102},
    {TEXT_68, VALUE_103},
    {NULL, 0},
    {TEXT_61, VALUE_104},
    {NULL, 0},
    {TEXT_62, VALUE_105},
    {NULL, 0},
    {TEXT_69, VALUE_106},
    {TEXT_70, VALUE_107},
    {NULL, 0},
    {TEXT_71, VALUE_108},
    {TEXT_72, VALUE_109},
    {NULL, 0},
    {TEXT_61, VALUE_110},
    {NULL, 0},
    {TEXT_73, VALUE_111},
    {NULL, 0},
    {TEXT_74, VALUE_112},
    {NULL, 0},
    {TEXT_75, VALUE_113},
    {TEXT_76, VALUE_114},
    {NULL, 0},
    {TEXT_66, VALUE_115},
    {NULL, 0},
    {TEXT_77, VALUE_116},
    {NULL, 0},
    {TEXT_78, VALUE_117},
    {NULL, 0},
    {TEXT_62, VALUE_118},
    {NULL, 0},
    {TEXT_79, VALUE_119},
    {NULL, 0},
    {TEXT_80, VALUE_120},
    {TEXT_81, VALUE_121},
    {NULL, 0},
    {TEXT_65, VALUE_122},
    {NULL, 0},
    {TEXT_78, VALUE_123},
    {NULL, 0},
};
static const struct script_page mystic_ruins_french_runs_19[2] = {
    {TEXT_82, VALUE_124},
    {NULL, 0},
};
static const struct script_page mystic_ruins_spanish_runs_1[4] = {
    {TEXT_83, VALUE_125},
    {NULL, 0},
    {TEXT_84, VALUE_126},
    {NULL, 0},
};
static const struct script_page mystic_ruins_spanish_runs_4[2] = {
    {TEXT_85, VALUE_127},
    {NULL, 0},
};
static const struct script_page mystic_ruins_spanish_runs_5[2] = {
    {TEXT_86, VALUE_128},
    {NULL, 0},
};
static const struct script_page mystic_ruins_spanish_runs_6[2] = {
    {TEXT_87, VALUE_129},
    {NULL, 0},
};
static const struct script_page mystic_ruins_spanish_runs_7[2] = {
    {TEXT_88, VALUE_130},
    {NULL, 0},
};
static const struct script_page mystic_ruins_spanish_runs_9[2] = {
    {TEXT_89, VALUE_131},
    {NULL, 0},
};
static const struct script_page mystic_ruins_spanish_runs_15[2] = {
    {TEXT_90, VALUE_132},
    {NULL, 0},
};
static const struct script_page mystic_ruins_spanish_runs_16[2] = {
    {TEXT_91, VALUE_133},
    {NULL, 0},
};
static const struct script_page mystic_ruins_spanish_runs_17[3] = {
    {TEXT_92, VALUE_134},
    {TEXT_93, VALUE_135},
    {NULL, 0},
};
#if REGION <= REGION_EUROPE
static const struct script_page mystic_ruins_spanish_runs_18[58] = {
    {TEXT_94, VALUE_136},
    {NULL, 0},
    {TEXT_95, VALUE_137},
    {NULL, 0},
    {TEXT_96, VALUE_138},
    {NULL, 0},
    {TEXT_95, VALUE_139},
    {NULL, 0},
    {TEXT_97, VALUE_140},
    {TEXT_98, VALUE_141},
    {NULL, 0},
    {TEXT_99, VALUE_142},
    {NULL, 0},
    {TEXT_92, VALUE_143},
    {TEXT_93, VALUE_144},
    {NULL, 0},
    {TEXT_100, VALUE_145},
    {NULL, 0},
    {TEXT_101, VALUE_146},
    {TEXT_102, VALUE_147},
    {NULL, 0},
    {TEXT_95, VALUE_148},
    {NULL, 0},
    {TEXT_96, VALUE_149},
    {NULL, 0},
    {TEXT_103, VALUE_150},
    {TEXT_104, VALUE_151},
    {NULL, 0},
    {TEXT_105, VALUE_152},
    {TEXT_106, VALUE_153},
    {NULL, 0},
    {TEXT_95, VALUE_154},
    {NULL, 0},
    {TEXT_107, VALUE_155},
    {NULL, 0},
    {TEXT_108, VALUE_156},
    {NULL, 0},
    {TEXT_109, VALUE_157},
    {TEXT_93, VALUE_158},
    {NULL, 0},
    {TEXT_100, VALUE_159},
    {NULL, 0},
    {TEXT_110, VALUE_160},
    {NULL, 0},
    {TEXT_111, VALUE_161},
    {NULL, 0},
    {TEXT_96, VALUE_162},
    {NULL, 0},
    {TEXT_95, VALUE_163},
    {TEXT_112, VALUE_164},
    {NULL, 0},
    {TEXT_101, VALUE_165},
    {TEXT_113, VALUE_166},
    {NULL, 0},
    {TEXT_99, VALUE_167},
    {NULL, 0},
    {TEXT_111, VALUE_168},
    {NULL, 0},
};
static const struct script_page mystic_ruins_spanish_runs_19[2] = {
    {TEXT_99, VALUE_169},
    {NULL, 0},
};
static const struct script_page mystic_ruins_german_runs_1[4] = {
    {TEXT_114, VALUE_170},
    {NULL, 0},
    {TEXT_114, VALUE_171},
    {NULL, 0},
};
static const struct script_page mystic_ruins_german_runs_4[2] = {
    {TEXT_115, VALUE_172},
    {NULL, 0},
};
static const struct script_page mystic_ruins_german_runs_5[2] = {
    {TEXT_116, VALUE_173},
    {NULL, 0},
};
static const struct script_page mystic_ruins_german_runs_6[2] = {
    {TEXT_117, VALUE_174},
    {NULL, 0},
};
static const struct script_page mystic_ruins_german_runs_7[2] = {
    {TEXT_118, VALUE_175},
    {NULL, 0},
};
static const struct script_page mystic_ruins_german_runs_9[2] = {
    {TEXT_119, VALUE_176},
    {NULL, 0},
};
static const struct script_page mystic_ruins_german_runs_15[2] = {
    {TEXT_120, VALUE_177},
    {NULL, 0},
};
static const struct script_page mystic_ruins_german_runs_16[2] = {
    {TEXT_121, VALUE_178},
    {NULL, 0},
};
static const struct script_page mystic_ruins_german_runs_17[3] = {
    {TEXT_122, VALUE_179},
    {TEXT_123, VALUE_180},
    {NULL, 0},
};
static const struct script_page mystic_ruins_german_runs_18[57] = {
    {TEXT_124, VALUE_181},
    {NULL, 0},
    {TEXT_125, VALUE_182},
    {NULL, 0},
    {TEXT_126, VALUE_183},
    {NULL, 0},
    {TEXT_127, VALUE_184},
    {NULL, 0},
    {TEXT_128, VALUE_185},
    {TEXT_129, VALUE_186},
    {NULL, 0},
    {TEXT_130, VALUE_187},
    {NULL, 0},
    {TEXT_131, VALUE_188},
    {TEXT_132, VALUE_189},
    {NULL, 0},
    {TEXT_133, VALUE_190},
    {NULL, 0},
    {TEXT_134, VALUE_191},
    {TEXT_135, VALUE_192},
    {NULL, 0},
    {TEXT_127, VALUE_193},
    {NULL, 0},
    {TEXT_136, VALUE_194},
    {NULL, 0},
    {TEXT_137, VALUE_195},
    {TEXT_138, VALUE_196},
    {NULL, 0},
    {TEXT_139, VALUE_197},
    {TEXT_140, VALUE_198},
    {NULL, 0},
    {TEXT_127, VALUE_199},
    {NULL, 0},
    {TEXT_141, VALUE_200},
    {NULL, 0},
    {TEXT_142, VALUE_201},
    {NULL, 0},
    {TEXT_131, VALUE_202},
    {TEXT_132, VALUE_203},
    {NULL, 0},
    {TEXT_133, VALUE_204},
    {NULL, 0},
    {TEXT_143, VALUE_205},
    {NULL, 0},
    {TEXT_144, VALUE_206},
    {NULL, 0},
    {TEXT_136, VALUE_207},
    {NULL, 0},
    {TEXT_127, VALUE_208},
    {NULL, 0},
    {TEXT_145, VALUE_209},
    {TEXT_146, VALUE_210},
    {NULL, 0},
    {TEXT_130, VALUE_211},
    {NULL, 0},
    {TEXT_147, VALUE_212},
    {NULL, 0},
};
static const struct script_page mystic_ruins_german_runs_19[2] = {
    {TEXT_130, VALUE_213},
    {NULL, 0},
};
#else
static const struct script_page mystic_ruins_spanish_runs_18[57] = {
    {TEXT_94, VALUE_136},
    {NULL, 0},
    {TEXT_95, VALUE_137},
    {NULL, 0},
    {TEXT_96, VALUE_138},
    {NULL, 0},
    {TEXT_95, VALUE_139},
    {NULL, 0},
    {TEXT_97, VALUE_140},
    {TEXT_98, VALUE_141},
    {NULL, 0},
    {TEXT_99, VALUE_142},
    {NULL, 0},
    {TEXT_92, VALUE_143},
    {TEXT_93, VALUE_144},
    {NULL, 0},
    {TEXT_100, VALUE_145},
    {NULL, 0},
    {TEXT_101, VALUE_146},
    {TEXT_102, VALUE_147},
    {NULL, 0},
    {TEXT_95, VALUE_148},
    {NULL, 0},
    {TEXT_96, VALUE_149},
    {NULL, 0},
    {TEXT_103, VALUE_150},
    {TEXT_104, VALUE_151},
    {NULL, 0},
    {TEXT_105, VALUE_152},
    {TEXT_106, VALUE_153},
    {NULL, 0},
    {TEXT_95, VALUE_154},
    {NULL, 0},
    {TEXT_107, VALUE_155},
    {NULL, 0},
    {TEXT_108, VALUE_156},
    {NULL, 0},
    {TEXT_109, VALUE_157},
    {TEXT_93, VALUE_158},
    {NULL, 0},
    {TEXT_100, VALUE_159},
    {NULL, 0},
    {TEXT_110, VALUE_160},
    {NULL, 0},
    {TEXT_111, VALUE_161},
    {NULL, 0},
    {TEXT_96, VALUE_162},
    {NULL, 0},
    {TEXT_95, VALUE_163},
    {NULL, 0},
    {TEXT_101, VALUE_164},
    {TEXT_112, VALUE_165},
    {NULL, 0},
    {TEXT_99, VALUE_166},
    {NULL, 0},
    {TEXT_111, VALUE_167},
    {NULL, 0},
};
static const struct script_page mystic_ruins_spanish_runs_19[2] = {
    {TEXT_99, VALUE_168},
    {NULL, 0},
};
static const struct script_page mystic_ruins_german_runs_1[4] = {
    {TEXT_113, VALUE_169},
    {NULL, 0},
    {TEXT_113, VALUE_170},
    {NULL, 0},
};
static const struct script_page mystic_ruins_german_runs_4[2] = {
    {TEXT_114, VALUE_171},
    {NULL, 0},
};
static const struct script_page mystic_ruins_german_runs_5[2] = {
    {TEXT_115, VALUE_172},
    {NULL, 0},
};
static const struct script_page mystic_ruins_german_runs_6[2] = {
    {TEXT_116, VALUE_173},
    {NULL, 0},
};
static const struct script_page mystic_ruins_german_runs_7[2] = {
    {TEXT_117, VALUE_174},
    {NULL, 0},
};
static const struct script_page mystic_ruins_german_runs_9[2] = {
    {TEXT_118, VALUE_175},
    {NULL, 0},
};
static const struct script_page mystic_ruins_german_runs_15[2] = {
    {TEXT_119, VALUE_176},
    {NULL, 0},
};
static const struct script_page mystic_ruins_german_runs_16[2] = {
    {TEXT_120, VALUE_177},
    {NULL, 0},
};
static const struct script_page mystic_ruins_german_runs_17[3] = {
    {TEXT_121, VALUE_178},
    {TEXT_122, VALUE_179},
    {NULL, 0},
};
static const struct script_page mystic_ruins_german_runs_18[57] = {
    {TEXT_123, VALUE_180},
    {NULL, 0},
    {TEXT_124, VALUE_181},
    {NULL, 0},
    {TEXT_125, VALUE_182},
    {NULL, 0},
    {TEXT_126, VALUE_183},
    {NULL, 0},
    {TEXT_127, VALUE_184},
    {TEXT_128, VALUE_185},
    {NULL, 0},
    {TEXT_129, VALUE_186},
    {NULL, 0},
    {TEXT_130, VALUE_187},
    {TEXT_131, VALUE_188},
    {NULL, 0},
    {TEXT_132, VALUE_189},
    {NULL, 0},
    {TEXT_133, VALUE_190},
    {TEXT_134, VALUE_191},
    {NULL, 0},
    {TEXT_126, VALUE_192},
    {NULL, 0},
    {TEXT_135, VALUE_193},
    {NULL, 0},
    {TEXT_136, VALUE_194},
    {TEXT_137, VALUE_195},
    {NULL, 0},
    {TEXT_138, VALUE_196},
    {TEXT_139, VALUE_197},
    {NULL, 0},
    {TEXT_126, VALUE_198},
    {NULL, 0},
    {TEXT_140, VALUE_199},
    {NULL, 0},
    {TEXT_141, VALUE_200},
    {NULL, 0},
    {TEXT_130, VALUE_201},
    {TEXT_131, VALUE_202},
    {NULL, 0},
    {TEXT_132, VALUE_203},
    {NULL, 0},
    {TEXT_142, VALUE_204},
    {NULL, 0},
    {TEXT_143, VALUE_205},
    {NULL, 0},
    {TEXT_135, VALUE_206},
    {NULL, 0},
    {TEXT_126, VALUE_207},
    {NULL, 0},
    {TEXT_144, VALUE_208},
    {TEXT_145, VALUE_209},
    {NULL, 0},
    {TEXT_129, VALUE_210},
    {NULL, 0},
    {TEXT_146, VALUE_211},
    {NULL, 0},
};
static const struct script_page mystic_ruins_german_runs_19[2] = {
    {TEXT_129, VALUE_212},
    {NULL, 0},
};
#endif

#endif
/* each act's people, and each row's script with the runs of pages its
 * branches pick. the build generates the spots and the scripts from the disc.
 * it generates each page's text and steps too, as the macros TEXT_n and
 * VALUE_n */
static const struct person_spot mystic_ruins_people_act0[8] = {
#include "adv02/scripts/mystic_ruins_people_act0.inc"
};
static const Sint16 mystic_ruins_script_0[14] = {
#include "adv02/scripts/mystic_ruins_script_0.inc"
};
static const Sint16 mystic_ruins_script_1[18] = {
#include "adv02/scripts/mystic_ruins_script_1.inc"
};
#if REGION <= REGION_JAPAN
static const struct script_page mystic_ruins_runs_1[4] = {
    {TEXT_1, VALUE_1},
    {NULL, 0},
    {TEXT_1, VALUE_2},
    {NULL, 0},
};
#endif
static const Sint16 mystic_ruins_script_2[7] = {
#include "adv02/scripts/mystic_ruins_script_2.inc"
};
static const Sint16 mystic_ruins_script_3[7] = {
#include "adv02/scripts/mystic_ruins_script_3.inc"
};
static const Sint16 mystic_ruins_script_4[9] = {
#include "adv02/scripts/mystic_ruins_script_4.inc"
};
#if REGION <= REGION_JAPAN
static const struct script_page mystic_ruins_runs_4[2] = {
    {TEXT_2, VALUE_3},
    {NULL, 0},
};
#endif
static const Sint16 mystic_ruins_script_5[9] = {
#include "adv02/scripts/mystic_ruins_script_5.inc"
};
#if REGION <= REGION_JAPAN
static const struct script_page mystic_ruins_runs_5[2] = {
    {TEXT_3, VALUE_4},
    {NULL, 0},
};
#endif
static const Sint16 mystic_ruins_script_6[9] = {
#include "adv02/scripts/mystic_ruins_script_6.inc"
};
#if REGION <= REGION_JAPAN
static const struct script_page mystic_ruins_runs_6[2] = {
    {TEXT_4, VALUE_5},
    {NULL, 0},
};
#endif
static const Sint16 mystic_ruins_script_7[9] = {
#include "adv02/scripts/mystic_ruins_script_7.inc"
};
#if REGION <= REGION_JAPAN
static const struct script_page mystic_ruins_runs_7[2] = {
    {TEXT_5, VALUE_6},
    {NULL, 0},
};
#endif
static const struct person_spot mystic_ruins_people_act2[2] = {
#include "adv02/scripts/mystic_ruins_people_act2.inc"
};
static const Sint16 mystic_ruins_script_8[7] = {
#include "adv02/scripts/mystic_ruins_script_8.inc"
};
static const Sint16 mystic_ruins_script_9[9] = {
#include "adv02/scripts/mystic_ruins_script_9.inc"
};
#if REGION <= REGION_JAPAN
static const struct script_page mystic_ruins_runs_9[2] = {
    {TEXT_6, VALUE_7},
    {NULL, 0},
};
#endif
static const struct person_spot mystic_ruins_people_act1[2] = {
#include "adv02/scripts/mystic_ruins_people_act1.inc"
};
static const Sint16 mystic_ruins_script_10[5] = {
#include "adv02/scripts/mystic_ruins_script_10.inc"
};
static const Sint16 mystic_ruins_script_11[5] = {
#include "adv02/scripts/mystic_ruins_script_11.inc"
};
static const struct person_spot mystic_ruins_people_act3[3] = {
#include "adv02/scripts/mystic_ruins_people_act3.inc"
};
static const Sint16 mystic_ruins_script_12[7] = {
#include "adv02/scripts/mystic_ruins_script_12.inc"
};
static const Sint16 mystic_ruins_script_13[7] = {
#include "adv02/scripts/mystic_ruins_script_13.inc"
};
static const Sint16 mystic_ruins_script_14[7] = {
#include "adv02/scripts/mystic_ruins_script_14.inc"
};
const struct person_list mystic_ruins_people_lists[4] = {
#include "adv02/scripts/mystic_ruins_people_lists.inc"
};
static const Sint16 mystic_ruins_script_15[9] = {
#include "adv02/scripts/mystic_ruins_script_15.inc"
};
#if REGION <= REGION_JAPAN
static const struct script_page mystic_ruins_runs_15[2] = {
    {TEXT_7, VALUE_8},
    {NULL, 0},
};
#endif
static const Sint16 mystic_ruins_script_16[9] = {
#include "adv02/scripts/mystic_ruins_script_16.inc"
};
#if REGION <= REGION_JAPAN
static const struct script_page mystic_ruins_runs_16[2] = {
    {TEXT_8, VALUE_9},
    {NULL, 0},
};
#endif
static const Sint16 mystic_ruins_script_17[9] = {
#include "adv02/scripts/mystic_ruins_script_17.inc"
};
#if REGION <= REGION_JAPAN
static const struct script_page mystic_ruins_runs_17[2] = {
    {TEXT_9, VALUE_10},
    {NULL, 0},
};
#endif
static const Sint16 mystic_ruins_script_18[225] = {
#include "adv02/scripts/mystic_ruins_script_18.inc"
};
#if REGION <= REGION_JAPAN
static const struct script_page mystic_ruins_runs_18[50] = {
    {TEXT_10, VALUE_11}, {NULL, 0}, {TEXT_11, VALUE_12}, {NULL, 0},
    {TEXT_12, VALUE_13}, {NULL, 0}, {TEXT_11, VALUE_14}, {NULL, 0},
    {TEXT_13, VALUE_15}, {NULL, 0}, {TEXT_14, VALUE_16}, {NULL, 0},
    {TEXT_9, VALUE_17},  {NULL, 0}, {TEXT_15, VALUE_18}, {NULL, 0},
    {TEXT_16, VALUE_19}, {NULL, 0}, {TEXT_11, VALUE_20}, {NULL, 0},
    {TEXT_12, VALUE_21}, {NULL, 0}, {TEXT_17, VALUE_22}, {NULL, 0},
    {TEXT_18, VALUE_23}, {NULL, 0}, {TEXT_11, VALUE_24}, {NULL, 0},
    {TEXT_19, VALUE_25}, {NULL, 0}, {TEXT_20, VALUE_26}, {NULL, 0},
    {TEXT_9, VALUE_27},  {NULL, 0}, {TEXT_15, VALUE_28}, {NULL, 0},
    {TEXT_21, VALUE_29}, {NULL, 0}, {TEXT_22, VALUE_30}, {NULL, 0},
    {TEXT_12, VALUE_31}, {NULL, 0}, {TEXT_11, VALUE_32}, {NULL, 0},
    {TEXT_16, VALUE_33}, {NULL, 0}, {TEXT_14, VALUE_34}, {NULL, 0},
    {TEXT_22, VALUE_35}, {NULL, 0},
};
#endif
static const Sint16 mystic_ruins_script_19[9] = {
#include "adv02/scripts/mystic_ruins_script_19.inc"
};
#if REGION <= REGION_JAPAN
static const struct script_page mystic_ruins_runs_19[2] = {
    {TEXT_14, VALUE_36},
    {NULL, 0},
};
const struct script_row mystic_ruins_script_table[MYSTIC_RUINS_SCRIPT_ROWS] = {
    {(Sint16 *)mystic_ruins_script_0, NULL},
    {(Sint16 *)mystic_ruins_script_1, (void *)mystic_ruins_runs_1},
    {(Sint16 *)mystic_ruins_script_2, NULL},
    {(Sint16 *)mystic_ruins_script_3, NULL},
    {(Sint16 *)mystic_ruins_script_4, (void *)mystic_ruins_runs_4},
    {(Sint16 *)mystic_ruins_script_5, (void *)mystic_ruins_runs_5},
    {(Sint16 *)mystic_ruins_script_6, (void *)mystic_ruins_runs_6},
    {(Sint16 *)mystic_ruins_script_7, (void *)mystic_ruins_runs_7},
    {(Sint16 *)mystic_ruins_script_8, NULL},
    {(Sint16 *)mystic_ruins_script_9, (void *)mystic_ruins_runs_9},
    {(Sint16 *)mystic_ruins_script_10, NULL},
    {(Sint16 *)mystic_ruins_script_11, NULL},
    {(Sint16 *)mystic_ruins_script_12, NULL},
    {(Sint16 *)mystic_ruins_script_13, NULL},
    {(Sint16 *)mystic_ruins_script_14, NULL},
    {(Sint16 *)mystic_ruins_script_15, (void *)mystic_ruins_runs_15},
    {(Sint16 *)mystic_ruins_script_16, (void *)mystic_ruins_runs_16},
    {(Sint16 *)mystic_ruins_script_17, (void *)mystic_ruins_runs_17},
    {(Sint16 *)mystic_ruins_script_18, (void *)mystic_ruins_runs_18},
    {(Sint16 *)mystic_ruins_script_19, (void *)mystic_ruins_runs_19},
};
#else
const struct script_row
    mystic_ruins_script_table[TEXT_LANGUAGES][MYSTIC_RUINS_SCRIPT_ROWS] = {
        {
            {(Sint16 *)mystic_ruins_script_0, NULL},
            {(Sint16 *)mystic_ruins_script_1,
             (void *)mystic_ruins_japanese_runs_1},
            {(Sint16 *)mystic_ruins_script_2, NULL},
            {(Sint16 *)mystic_ruins_script_3, NULL},
            {(Sint16 *)mystic_ruins_script_4,
             (void *)mystic_ruins_japanese_runs_4},
            {(Sint16 *)mystic_ruins_script_5,
             (void *)mystic_ruins_japanese_runs_5},
            {(Sint16 *)mystic_ruins_script_6,
             (void *)mystic_ruins_japanese_runs_6},
            {(Sint16 *)mystic_ruins_script_7,
             (void *)mystic_ruins_japanese_runs_7},
            {(Sint16 *)mystic_ruins_script_8, NULL},
            {(Sint16 *)mystic_ruins_script_9,
             (void *)mystic_ruins_japanese_runs_9},
            {(Sint16 *)mystic_ruins_script_10, NULL},
            {(Sint16 *)mystic_ruins_script_11, NULL},
            {(Sint16 *)mystic_ruins_script_12, NULL},
            {(Sint16 *)mystic_ruins_script_13, NULL},
            {(Sint16 *)mystic_ruins_script_14, NULL},
            {(Sint16 *)mystic_ruins_script_15,
             (void *)mystic_ruins_japanese_runs_15},
            {(Sint16 *)mystic_ruins_script_16,
             (void *)mystic_ruins_japanese_runs_16},
            {(Sint16 *)mystic_ruins_script_17,
             (void *)mystic_ruins_japanese_runs_17},
            {(Sint16 *)mystic_ruins_script_18,
             (void *)mystic_ruins_japanese_runs_18},
            {(Sint16 *)mystic_ruins_script_19,
             (void *)mystic_ruins_japanese_runs_19},
        },
        {
            {(Sint16 *)mystic_ruins_script_0, NULL},
            {(Sint16 *)mystic_ruins_script_1,
             (void *)mystic_ruins_english_runs_1},
            {(Sint16 *)mystic_ruins_script_2, NULL},
            {(Sint16 *)mystic_ruins_script_3, NULL},
            {(Sint16 *)mystic_ruins_script_4,
             (void *)mystic_ruins_english_runs_4},
            {(Sint16 *)mystic_ruins_script_5,
             (void *)mystic_ruins_english_runs_5},
            {(Sint16 *)mystic_ruins_script_6,
             (void *)mystic_ruins_english_runs_6},
            {(Sint16 *)mystic_ruins_script_7,
             (void *)mystic_ruins_english_runs_7},
            {(Sint16 *)mystic_ruins_script_8, NULL},
            {(Sint16 *)mystic_ruins_script_9,
             (void *)mystic_ruins_english_runs_9},
            {(Sint16 *)mystic_ruins_script_10, NULL},
            {(Sint16 *)mystic_ruins_script_11, NULL},
            {(Sint16 *)mystic_ruins_script_12, NULL},
            {(Sint16 *)mystic_ruins_script_13, NULL},
            {(Sint16 *)mystic_ruins_script_14, NULL},
            {(Sint16 *)mystic_ruins_script_15,
             (void *)mystic_ruins_english_runs_15},
            {(Sint16 *)mystic_ruins_script_16,
             (void *)mystic_ruins_english_runs_16},
            {(Sint16 *)mystic_ruins_script_17,
             (void *)mystic_ruins_english_runs_17},
            {(Sint16 *)mystic_ruins_script_18,
             (void *)mystic_ruins_english_runs_18},
            {(Sint16 *)mystic_ruins_script_19,
             (void *)mystic_ruins_english_runs_19},
        },
        {
            {(Sint16 *)mystic_ruins_script_0, NULL},
            {(Sint16 *)mystic_ruins_script_1,
             (void *)mystic_ruins_french_runs_1},
            {(Sint16 *)mystic_ruins_script_2, NULL},
            {(Sint16 *)mystic_ruins_script_3, NULL},
            {(Sint16 *)mystic_ruins_script_4,
             (void *)mystic_ruins_french_runs_4},
            {(Sint16 *)mystic_ruins_script_5,
             (void *)mystic_ruins_french_runs_5},
            {(Sint16 *)mystic_ruins_script_6,
             (void *)mystic_ruins_french_runs_6},
            {(Sint16 *)mystic_ruins_script_7,
             (void *)mystic_ruins_french_runs_7},
            {(Sint16 *)mystic_ruins_script_8, NULL},
            {(Sint16 *)mystic_ruins_script_9,
             (void *)mystic_ruins_french_runs_9},
            {(Sint16 *)mystic_ruins_script_10, NULL},
            {(Sint16 *)mystic_ruins_script_11, NULL},
            {(Sint16 *)mystic_ruins_script_12, NULL},
            {(Sint16 *)mystic_ruins_script_13, NULL},
            {(Sint16 *)mystic_ruins_script_14, NULL},
            {(Sint16 *)mystic_ruins_script_15,
             (void *)mystic_ruins_french_runs_15},
            {(Sint16 *)mystic_ruins_script_16,
             (void *)mystic_ruins_french_runs_16},
            {(Sint16 *)mystic_ruins_script_17,
             (void *)mystic_ruins_french_runs_17},
            {(Sint16 *)mystic_ruins_script_18,
             (void *)mystic_ruins_french_runs_18},
            {(Sint16 *)mystic_ruins_script_19,
             (void *)mystic_ruins_french_runs_19},
        },
        {
            {(Sint16 *)mystic_ruins_script_0, NULL},
            {(Sint16 *)mystic_ruins_script_1,
             (void *)mystic_ruins_spanish_runs_1},
            {(Sint16 *)mystic_ruins_script_2, NULL},
            {(Sint16 *)mystic_ruins_script_3, NULL},
            {(Sint16 *)mystic_ruins_script_4,
             (void *)mystic_ruins_spanish_runs_4},
            {(Sint16 *)mystic_ruins_script_5,
             (void *)mystic_ruins_spanish_runs_5},
            {(Sint16 *)mystic_ruins_script_6,
             (void *)mystic_ruins_spanish_runs_6},
            {(Sint16 *)mystic_ruins_script_7,
             (void *)mystic_ruins_spanish_runs_7},
            {(Sint16 *)mystic_ruins_script_8, NULL},
            {(Sint16 *)mystic_ruins_script_9,
             (void *)mystic_ruins_spanish_runs_9},
            {(Sint16 *)mystic_ruins_script_10, NULL},
            {(Sint16 *)mystic_ruins_script_11, NULL},
            {(Sint16 *)mystic_ruins_script_12, NULL},
            {(Sint16 *)mystic_ruins_script_13, NULL},
            {(Sint16 *)mystic_ruins_script_14, NULL},
            {(Sint16 *)mystic_ruins_script_15,
             (void *)mystic_ruins_spanish_runs_15},
            {(Sint16 *)mystic_ruins_script_16,
             (void *)mystic_ruins_spanish_runs_16},
            {(Sint16 *)mystic_ruins_script_17,
             (void *)mystic_ruins_spanish_runs_17},
            {(Sint16 *)mystic_ruins_script_18,
             (void *)mystic_ruins_spanish_runs_18},
            {(Sint16 *)mystic_ruins_script_19,
             (void *)mystic_ruins_spanish_runs_19},
        },
        {
            {(Sint16 *)mystic_ruins_script_0, NULL},
            {(Sint16 *)mystic_ruins_script_1,
             (void *)mystic_ruins_german_runs_1},
            {(Sint16 *)mystic_ruins_script_2, NULL},
            {(Sint16 *)mystic_ruins_script_3, NULL},
            {(Sint16 *)mystic_ruins_script_4,
             (void *)mystic_ruins_german_runs_4},
            {(Sint16 *)mystic_ruins_script_5,
             (void *)mystic_ruins_german_runs_5},
            {(Sint16 *)mystic_ruins_script_6,
             (void *)mystic_ruins_german_runs_6},
            {(Sint16 *)mystic_ruins_script_7,
             (void *)mystic_ruins_german_runs_7},
            {(Sint16 *)mystic_ruins_script_8, NULL},
            {(Sint16 *)mystic_ruins_script_9,
             (void *)mystic_ruins_german_runs_9},
            {(Sint16 *)mystic_ruins_script_10, NULL},
            {(Sint16 *)mystic_ruins_script_11, NULL},
            {(Sint16 *)mystic_ruins_script_12, NULL},
            {(Sint16 *)mystic_ruins_script_13, NULL},
            {(Sint16 *)mystic_ruins_script_14, NULL},
            {(Sint16 *)mystic_ruins_script_15,
             (void *)mystic_ruins_german_runs_15},
            {(Sint16 *)mystic_ruins_script_16,
             (void *)mystic_ruins_german_runs_16},
            {(Sint16 *)mystic_ruins_script_17,
             (void *)mystic_ruins_german_runs_17},
            {(Sint16 *)mystic_ruins_script_18,
             (void *)mystic_ruins_german_runs_18},
            {(Sint16 *)mystic_ruins_script_19,
             (void *)mystic_ruins_german_runs_19},
        },
};
#endif
