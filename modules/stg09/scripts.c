/* the stage's hint rows, which script_pick runs */
#include <sg_xpt.h>

#include "event/script.h"
#include "stg09/scripts.h"
#if REGION > REGION_JAPAN
#include "system/language.h"
#endif

#if REGION <= REGION_JAPAN
#define TEXT_1_LENGTH 21
#define TEXT_2_LENGTH 25
#define TEXT_3_LENGTH 23
#define TEXT_4_LENGTH 23
#define TEXT_5_LENGTH 11
#define TEXT_6_LENGTH 26
#define TEXT_7_LENGTH 13
#define TEXT_8_LENGTH 23
#define TEXT_9_LENGTH 13
#define TEXT_10_LENGTH 19
#define TEXT_11_LENGTH 31
#define TEXT_12_LENGTH 12
#define TEXT_13_LENGTH 12
#define TEXT_14_LENGTH 59
#define TEXT_15_LENGTH 55
#define TEXT_16_LENGTH 57
#define TEXT_17_LENGTH 33
#define TEXT_18_LENGTH 55
#define TEXT_19_LENGTH 63
#define TEXT_20_LENGTH 47
#define TEXT_21_LENGTH 55
#define TEXT_22_LENGTH 47
#define TEXT_23_LENGTH 67
#define TEXT_24_LENGTH 31
#define TEXT_25_LENGTH 57
#define TEXT_26_LENGTH 59
#define TEXT_27_LENGTH 57
#define TEXT_28_LENGTH 41
#define TEXT_29_LENGTH 67
#define TEXT_30_LENGTH 59
#else
#define TEXT_1_LENGTH 59
#define TEXT_2_LENGTH 55
#define TEXT_3_LENGTH 57
#define TEXT_4_LENGTH 33
#define TEXT_5_LENGTH 55
#define TEXT_6_LENGTH 63
#define TEXT_7_LENGTH 47
#define TEXT_8_LENGTH 55
#define TEXT_9_LENGTH 47
#define TEXT_10_LENGTH 67
#define TEXT_11_LENGTH 31
#define TEXT_12_LENGTH 57
#define TEXT_13_LENGTH 59
#define TEXT_14_LENGTH 57
#define TEXT_15_LENGTH 41
#define TEXT_16_LENGTH 67
#define TEXT_17_LENGTH 59
#define TEXT_18_LENGTH 19
#define TEXT_19_LENGTH 42
#define TEXT_20_LENGTH 42
#define TEXT_21_LENGTH 35
#define TEXT_22_LENGTH 64
#define TEXT_23_LENGTH 27
#define TEXT_24_LENGTH 46
#define TEXT_25_LENGTH 64
#define TEXT_26_LENGTH 46
#define TEXT_27_LENGTH 42
#define TEXT_28_LENGTH 38
#define TEXT_29_LENGTH 19
#define TEXT_30_LENGTH 42
#define TEXT_31_LENGTH 27
#define TEXT_32_LENGTH 58
#define TEXT_33_LENGTH 59
#define TEXT_34_LENGTH 49
#define TEXT_35_LENGTH 31
#define TEXT_36_LENGTH 45
#define TEXT_37_LENGTH 52
#define TEXT_38_LENGTH 19
#define TEXT_39_LENGTH 53
#define TEXT_40_LENGTH 53
#define TEXT_41_LENGTH 39
#define TEXT_42_LENGTH 68
#define TEXT_43_LENGTH 31
#define TEXT_44_LENGTH 57
#define TEXT_45_LENGTH 69
#define TEXT_46_LENGTH 58
#define TEXT_47_LENGTH 40
#define TEXT_48_LENGTH 33
#define TEXT_49_LENGTH 16
#define TEXT_50_LENGTH 29
#define TEXT_51_LENGTH 58
#define TEXT_52_LENGTH 45
#define TEXT_53_LENGTH 54
#define TEXT_54_LENGTH 66
#define TEXT_55_LENGTH 39
#define TEXT_56_LENGTH 34
#define TEXT_57_LENGTH 41
#define TEXT_58_LENGTH 50
#define TEXT_59_LENGTH 30
#define TEXT_60_LENGTH 48
#define TEXT_61_LENGTH 46
#define TEXT_62_LENGTH 40
#define TEXT_63_LENGTH 58
#define TEXT_64_LENGTH 23
#define TEXT_65_LENGTH 54
#define TEXT_66_LENGTH 54
#define TEXT_67_LENGTH 45
#define TEXT_68_LENGTH 45
#define TEXT_69_LENGTH 24
#define TEXT_70_LENGTH 23
#define TEXT_71_LENGTH 54
#define TEXT_72_LENGTH 45
#define TEXT_73_LENGTH 62
#define TEXT_74_LENGTH 50
#define TEXT_75_LENGTH 45
#define TEXT_76_LENGTH 42
#define TEXT_77_LENGTH 44
#define TEXT_78_LENGTH 25
#define TEXT_79_LENGTH 52
#define TEXT_80_LENGTH 49
#define TEXT_81_LENGTH 50
#define TEXT_82_LENGTH 65
#define TEXT_83_LENGTH 23
#define TEXT_84_LENGTH 55
#define TEXT_85_LENGTH 62
#define TEXT_86_LENGTH 59
#define TEXT_87_LENGTH 36
#define TEXT_88_LENGTH 24
#define TEXT_89_LENGTH 27
#define TEXT_90_LENGTH 62
#define TEXT_91_LENGTH 55
#define TEXT_92_LENGTH 46
#define TEXT_93_LENGTH 32
#define TEXT_94_LENGTH 57
#define TEXT_95_LENGTH 37
#define TEXT_96_LENGTH 46
#define TEXT_97_LENGTH 58
#define TEXT_98_LENGTH 50
#endif
#include "stg09/scripts/text.inc"
#include "stg09/scripts/values.inc"

#if REGION <= REGION_JAPAN
/* up to casino_script_table, each row's script, if it has one, and then
 * its runs of pages. the build reads the scripts' words and the pages' steps
 * from the disc */
static const Sint16 casino_script_0[3] = {
#include "stg09/scripts/casino_script_0.inc"
};
static const struct script_page casino_runs_0[4] = {
    {TEXT_1, VALUE_1},
    {TEXT_2, VALUE_2},
    {TEXT_3, VALUE_3},
    {NULL, 0},
};
static const Sint16 casino_script_1[3] = {
#include "stg09/scripts/casino_script_1.inc"
};
static const Sint16 casino_script_2[3] = {
#include "stg09/scripts/casino_script_2.inc"
};
static const struct script_page casino_runs_2[2] = {
    {TEXT_4, VALUE_4},
    {NULL, 0},
};
static const Sint16 casino_script_3[5] = {
#include "stg09/scripts/casino_script_3.inc"
};
static const struct script_page casino_runs_3[3] = {
    {TEXT_5, VALUE_5},
    {TEXT_6, VALUE_6},
    {NULL, 0},
};
static const Sint16 casino_script_4[18] = {
#include "stg09/scripts/casino_script_4.inc"
};
static const struct script_page casino_runs_4[9] = {
    {TEXT_7, VALUE_7}, {TEXT_8, VALUE_8},   {NULL, 0},
    {TEXT_9, VALUE_9}, {NULL, 0},           {TEXT_10, VALUE_10},
    {NULL, 0},         {TEXT_11, VALUE_11}, {NULL, 0},
};
static const Sint16 casino_script_5[9] = {
#include "stg09/scripts/casino_script_5.inc"
};
static const struct script_page casino_runs_5[4] = {
    {TEXT_12, VALUE_12},
    {NULL, 0},
    {TEXT_13, VALUE_13},
    {NULL, 0},
};
static const Sint16 casino_script_6[10] = {
#include "stg09/scripts/casino_script_6.inc"
};
static const struct script_page casino_runs_6[4] = {
    {TEXT_12, VALUE_14},
    {NULL, 0},
    {TEXT_13, VALUE_15},
    {NULL, 0},
};
static const Sint16 casino_script_7[14] = {
#include "stg09/scripts/casino_script_7.inc"
};
static const struct script_page casino_runs_7[4] = {
    {TEXT_12, VALUE_16},
    {NULL, 0},
    {TEXT_13, VALUE_17},
    {NULL, 0},
};
static const Sint16 casino_script_8[3] = {
#include "stg09/scripts/casino_script_8.inc"
};
static const struct script_page casino_runs_8[2] = {
    {TEXT_14, VALUE_18},
    {NULL, 0},
};
static const Sint16 casino_script_9[3] = {
#include "stg09/scripts/casino_script_9.inc"
};
static const struct script_page casino_runs_9[2] = {
    {TEXT_15, VALUE_19},
    {NULL, 0},
};
static const Sint16 casino_script_10[3] = {
#include "stg09/scripts/casino_script_10.inc"
};
static const struct script_page casino_runs_10[2] = {
    {TEXT_16, VALUE_20},
    {NULL, 0},
};
static const struct script_page casino_runs_11[7] = {
    {TEXT_17, VALUE_21}, {TEXT_18, VALUE_22}, {TEXT_19, VALUE_23},
    {TEXT_20, VALUE_24}, {TEXT_21, VALUE_25}, {TEXT_22, VALUE_26},
    {NULL, 0},
};
static const struct script_page casino_runs_12[2] = {
    {TEXT_23, VALUE_27},
    {NULL, 0},
};
static const struct script_page casino_runs_13[7] = {
    {TEXT_24, VALUE_28}, {TEXT_18, VALUE_29}, {TEXT_25, VALUE_30},
    {TEXT_20, VALUE_31}, {TEXT_21, VALUE_32}, {TEXT_22, VALUE_33},
    {NULL, 0},
};
static const struct script_page casino_runs_14[2] = {
    {TEXT_26, VALUE_34},
    {NULL, 0},
};
static const struct script_page casino_runs_15[2] = {
    {TEXT_27, VALUE_35},
    {NULL, 0},
};
static const struct script_page casino_runs_16[3] = {
    {TEXT_28, VALUE_36},
    {TEXT_29, VALUE_37},
    {NULL, 0},
};
static const struct script_page casino_runs_17[2] = {
    {TEXT_30, VALUE_38},
    {NULL, 0},
};
#else
/* each row's runs of pages in each text language, then each row's
 * script, which the five languages share, then the five tables, as US
 * lays them out. a script's words are the disc's, in its .inc file, and
 * a page's steps are the disc's too, in values.inc */
static const struct script_page casino_japanese_runs_8[2] = {
    {TEXT_1, VALUE_1},
    {NULL, 0},
};
static const struct script_page casino_japanese_runs_9[2] = {
    {TEXT_2, VALUE_2},
    {NULL, 0},
};
static const struct script_page casino_japanese_runs_10[2] = {
    {TEXT_3, VALUE_3},
    {NULL, 0},
};
static const struct script_page casino_japanese_runs_11[7] = {
    {TEXT_4, VALUE_4}, {TEXT_5, VALUE_5}, {TEXT_6, VALUE_6}, {TEXT_7, VALUE_7},
    {TEXT_8, VALUE_8}, {TEXT_9, VALUE_9}, {NULL, 0},
};
static const struct script_page casino_japanese_runs_12[2] = {
    {TEXT_10, VALUE_10},
    {NULL, 0},
};
static const struct script_page casino_japanese_runs_13[7] = {
    {TEXT_11, VALUE_11}, {TEXT_5, VALUE_12}, {TEXT_12, VALUE_13},
    {TEXT_7, VALUE_14},  {TEXT_8, VALUE_15}, {TEXT_9, VALUE_16},
    {NULL, 0},
};
static const struct script_page casino_japanese_runs_14[2] = {
    {TEXT_13, VALUE_17},
    {NULL, 0},
};
static const struct script_page casino_japanese_runs_15[2] = {
    {TEXT_14, VALUE_18},
    {NULL, 0},
};
static const struct script_page casino_japanese_runs_16[3] = {
    {TEXT_15, VALUE_19},
    {TEXT_16, VALUE_20},
    {NULL, 0},
};
static const struct script_page casino_japanese_runs_17[2] = {
    {TEXT_17, VALUE_21},
    {NULL, 0},
};
static const struct script_page casino_english_runs_8[3] = {
    {TEXT_18, VALUE_22},
    {TEXT_19, VALUE_23},
    {NULL, 0},
};
static const struct script_page casino_english_runs_9[3] = {
    {TEXT_20, VALUE_24},
    {TEXT_21, VALUE_25},
    {NULL, 0},
};
static const struct script_page casino_english_runs_10[2] = {
    {TEXT_22, VALUE_26},
    {NULL, 0},
};
static const struct script_page casino_english_runs_11[7] = {
    {TEXT_23, VALUE_27}, {TEXT_24, VALUE_28}, {TEXT_25, VALUE_29},
    {TEXT_26, VALUE_30}, {TEXT_27, VALUE_31}, {TEXT_28, VALUE_32},
    {NULL, 0},
};
static const struct script_page casino_english_runs_12[3] = {
    {TEXT_29, VALUE_33},
    {TEXT_30, VALUE_34},
    {NULL, 0},
};
static const struct script_page casino_english_runs_13[7] = {
    {TEXT_31, VALUE_35}, {TEXT_24, VALUE_36}, {TEXT_32, VALUE_37},
    {TEXT_26, VALUE_38}, {TEXT_27, VALUE_39}, {TEXT_28, VALUE_40},
    {NULL, 0},
};
static const struct script_page casino_english_runs_14[2] = {
    {TEXT_33, VALUE_41},
    {NULL, 0},
};
static const struct script_page casino_english_runs_15[2] = {
    {TEXT_34, VALUE_42},
    {NULL, 0},
};
static const struct script_page casino_english_runs_16[3] = {
    {TEXT_35, VALUE_43},
    {TEXT_36, VALUE_44},
    {NULL, 0},
};
static const struct script_page casino_english_runs_17[2] = {
    {TEXT_37, VALUE_45},
    {NULL, 0},
};
static const struct script_page casino_french_runs_8[3] = {
    {TEXT_38, VALUE_46},
    {TEXT_39, VALUE_47},
    {NULL, 0},
};
static const struct script_page casino_french_runs_9[3] = {
    {TEXT_40, VALUE_48},
    {TEXT_41, VALUE_49},
    {NULL, 0},
};
static const struct script_page casino_french_runs_10[2] = {
    {TEXT_42, VALUE_50},
    {NULL, 0},
};
static const struct script_page casino_french_runs_11[7] = {
    {TEXT_43, VALUE_51}, {TEXT_44, VALUE_52}, {TEXT_45, VALUE_53},
    {TEXT_46, VALUE_54}, {TEXT_47, VALUE_55}, {TEXT_48, VALUE_56},
    {NULL, 0},
};
static const struct script_page casino_french_runs_12[3] = {
    {TEXT_49, VALUE_57},
    {TEXT_39, VALUE_58},
    {NULL, 0},
};
static const struct script_page casino_french_runs_13[7] = {
    {TEXT_50, VALUE_59}, {TEXT_51, VALUE_60}, {TEXT_52, VALUE_61},
    {TEXT_53, VALUE_62}, {TEXT_47, VALUE_63}, {TEXT_48, VALUE_64},
    {NULL, 0},
};
static const struct script_page casino_french_runs_14[2] = {
    {TEXT_54, VALUE_65},
    {NULL, 0},
};
static const struct script_page casino_french_runs_15[2] = {
    {TEXT_55, VALUE_66},
    {NULL, 0},
};
static const struct script_page casino_french_runs_16[3] = {
    {TEXT_56, VALUE_67},
    {TEXT_57, VALUE_68},
    {NULL, 0},
};
static const struct script_page casino_french_runs_17[2] = {
    {TEXT_58, VALUE_69},
    {NULL, 0},
};
static const struct script_page casino_spanish_runs_8[3] = {
    {TEXT_59, VALUE_70},
    {TEXT_60, VALUE_71},
    {NULL, 0},
};
static const struct script_page casino_spanish_runs_9[3] = {
    {TEXT_61, VALUE_72},
    {TEXT_62, VALUE_73},
    {NULL, 0},
};
static const struct script_page casino_spanish_runs_10[2] = {
    {TEXT_63, VALUE_74},
    {NULL, 0},
};
static const struct script_page casino_spanish_runs_11[7] = {
    {TEXT_64, VALUE_75}, {TEXT_65, VALUE_76}, {TEXT_66, VALUE_77},
    {TEXT_67, VALUE_78}, {TEXT_68, VALUE_79}, {TEXT_69, VALUE_80},
    {NULL, 0},
};
static const struct script_page casino_spanish_runs_12[3] = {
    {TEXT_59, VALUE_81},
    {TEXT_60, VALUE_82},
    {NULL, 0},
};
static const struct script_page casino_spanish_runs_13[7] = {
    {TEXT_70, VALUE_83}, {TEXT_71, VALUE_84}, {TEXT_72, VALUE_85},
    {TEXT_67, VALUE_86}, {TEXT_68, VALUE_87}, {TEXT_69, VALUE_88},
    {NULL, 0},
};
static const struct script_page casino_spanish_runs_14[2] = {
    {TEXT_73, VALUE_89},
    {NULL, 0},
};
static const struct script_page casino_spanish_runs_15[2] = {
    {TEXT_74, VALUE_90},
    {NULL, 0},
};
static const struct script_page casino_spanish_runs_16[3] = {
    {TEXT_75, VALUE_91},
    {TEXT_76, VALUE_92},
    {NULL, 0},
};
static const struct script_page casino_spanish_runs_17[2] = {
    {TEXT_77, VALUE_93},
    {NULL, 0},
};
static const struct script_page casino_german_runs_8[3] = {
    {TEXT_78, VALUE_94},
    {TEXT_79, VALUE_95},
    {NULL, 0},
};
static const struct script_page casino_german_runs_9[3] = {
    {TEXT_80, VALUE_96},
    {TEXT_81, VALUE_97},
    {NULL, 0},
};
static const struct script_page casino_german_runs_10[2] = {
    {TEXT_82, VALUE_98},
    {NULL, 0},
};
static const struct script_page casino_german_runs_11[7] = {
    {TEXT_83, VALUE_99},
    {TEXT_84, VALUE_100},
    {TEXT_85, VALUE_101},
    {TEXT_86, VALUE_102},
    {TEXT_87, VALUE_103},
    {TEXT_88, VALUE_104},
    {NULL, 0},
};
static const struct script_page casino_german_runs_12[3] = {
    {TEXT_89, VALUE_105},
    {TEXT_79, VALUE_106},
    {NULL, 0},
};
static const struct script_page casino_german_runs_13[7] = {
    {TEXT_83, VALUE_107},
    {TEXT_90, VALUE_108},
    {TEXT_91, VALUE_109},
    {TEXT_86, VALUE_110},
    {TEXT_92, VALUE_111},
    {TEXT_93, VALUE_112},
    {NULL, 0},
};
static const struct script_page casino_german_runs_14[2] = {
    {TEXT_94, VALUE_113},
    {NULL, 0},
};
static const struct script_page casino_german_runs_15[2] = {
    {TEXT_95, VALUE_114},
    {NULL, 0},
};
static const struct script_page casino_german_runs_16[3] = {
    {TEXT_96, VALUE_115},
    {TEXT_97, VALUE_116},
    {NULL, 0},
};
static const struct script_page casino_german_runs_17[2] = {
    {TEXT_98, VALUE_117},
    {NULL, 0},
};
static const Sint16 casino_script_0[3] = {
#include "stg09/scripts/casino_script_0.inc"
};
static const Sint16 casino_script_1[3] = {
#include "stg09/scripts/casino_script_1.inc"
};
static const Sint16 casino_script_2[3] = {
#include "stg09/scripts/casino_script_2.inc"
};
static const Sint16 casino_script_3[5] = {
#include "stg09/scripts/casino_script_3.inc"
};
static const Sint16 casino_script_4[18] = {
#include "stg09/scripts/casino_script_4.inc"
};
static const Sint16 casino_script_5[9] = {
#include "stg09/scripts/casino_script_5.inc"
};
static const Sint16 casino_script_6[10] = {
#include "stg09/scripts/casino_script_6.inc"
};
static const Sint16 casino_script_7[14] = {
#include "stg09/scripts/casino_script_7.inc"
};
static const Sint16 casino_script_8[3] = {
#include "stg09/scripts/casino_script_8.inc"
};
static const Sint16 casino_script_9[3] = {
#include "stg09/scripts/casino_script_9.inc"
};
static const Sint16 casino_script_10[3] = {
#include "stg09/scripts/casino_script_10.inc"
};
#endif

#if REGION <= REGION_JAPAN
/* 1ST_READ.BIN's stage_scripts names it for the stage */
const struct script_row casino_script_table[CASINO_SCRIPT_ROWS] = {
    {(Sint16 *)casino_script_0, (void *)casino_runs_0},
    {(Sint16 *)casino_script_1, NULL},
    {(Sint16 *)casino_script_2, (void *)casino_runs_2},
    {(Sint16 *)casino_script_3, (void *)casino_runs_3},
    {(Sint16 *)casino_script_4, (void *)casino_runs_4},
    {(Sint16 *)casino_script_5, (void *)casino_runs_5},
    {(Sint16 *)casino_script_6, (void *)casino_runs_6},
    {(Sint16 *)casino_script_7, (void *)casino_runs_7},
    {(Sint16 *)casino_script_8, (void *)casino_runs_8},
    {(Sint16 *)casino_script_9, (void *)casino_runs_9},
    {(Sint16 *)casino_script_10, (void *)casino_runs_10},
    {NULL, (void *)casino_runs_11},
    {NULL, (void *)casino_runs_12},
    {NULL, (void *)casino_runs_13},
    {NULL, (void *)casino_runs_14},
    {NULL, (void *)casino_runs_15},
    {NULL, (void *)casino_runs_16},
    {NULL, (void *)casino_runs_17},
};
#else
/* 1ST_READ.BIN's stage_scripts names each language's table for the stage */
const struct script_row
    casino_script_table[TEXT_LANGUAGES][CASINO_SCRIPT_ROWS] = {
        {
            {(Sint16 *)casino_script_0, NULL},
            {(Sint16 *)casino_script_1, NULL},
            {(Sint16 *)casino_script_2, NULL},
            {(Sint16 *)casino_script_3, NULL},
            {(Sint16 *)casino_script_4, NULL},
            {(Sint16 *)casino_script_5, NULL},
            {(Sint16 *)casino_script_6, NULL},
            {(Sint16 *)casino_script_7, NULL},
            {(Sint16 *)casino_script_8, (void *)casino_japanese_runs_8},
            {(Sint16 *)casino_script_9, (void *)casino_japanese_runs_9},
            {(Sint16 *)casino_script_10, (void *)casino_japanese_runs_10},
            {NULL, (void *)casino_japanese_runs_11},
            {NULL, (void *)casino_japanese_runs_12},
            {NULL, (void *)casino_japanese_runs_13},
            {NULL, (void *)casino_japanese_runs_14},
            {NULL, (void *)casino_japanese_runs_15},
            {NULL, (void *)casino_japanese_runs_16},
            {NULL, (void *)casino_japanese_runs_17},
        },
        {
            {(Sint16 *)casino_script_0, NULL},
            {(Sint16 *)casino_script_1, NULL},
            {(Sint16 *)casino_script_2, NULL},
            {(Sint16 *)casino_script_3, NULL},
            {(Sint16 *)casino_script_4, NULL},
            {(Sint16 *)casino_script_5, NULL},
            {(Sint16 *)casino_script_6, NULL},
            {(Sint16 *)casino_script_7, NULL},
            {(Sint16 *)casino_script_8, (void *)casino_english_runs_8},
            {(Sint16 *)casino_script_9, (void *)casino_english_runs_9},
            {(Sint16 *)casino_script_10, (void *)casino_english_runs_10},
            {NULL, (void *)casino_english_runs_11},
            {NULL, (void *)casino_english_runs_12},
            {NULL, (void *)casino_english_runs_13},
            {NULL, (void *)casino_english_runs_14},
            {NULL, (void *)casino_english_runs_15},
            {NULL, (void *)casino_english_runs_16},
            {NULL, (void *)casino_english_runs_17},
        },
        {
            {(Sint16 *)casino_script_0, NULL},
            {(Sint16 *)casino_script_1, NULL},
            {(Sint16 *)casino_script_2, NULL},
            {(Sint16 *)casino_script_3, NULL},
            {(Sint16 *)casino_script_4, NULL},
            {(Sint16 *)casino_script_5, NULL},
            {(Sint16 *)casino_script_6, NULL},
            {(Sint16 *)casino_script_7, NULL},
            {(Sint16 *)casino_script_8, (void *)casino_french_runs_8},
            {(Sint16 *)casino_script_9, (void *)casino_french_runs_9},
            {(Sint16 *)casino_script_10, (void *)casino_french_runs_10},
            {NULL, (void *)casino_french_runs_11},
            {NULL, (void *)casino_french_runs_12},
            {NULL, (void *)casino_french_runs_13},
            {NULL, (void *)casino_french_runs_14},
            {NULL, (void *)casino_french_runs_15},
            {NULL, (void *)casino_french_runs_16},
            {NULL, (void *)casino_french_runs_17},
        },
        {
            {(Sint16 *)casino_script_0, NULL},
            {(Sint16 *)casino_script_1, NULL},
            {(Sint16 *)casino_script_2, NULL},
            {(Sint16 *)casino_script_3, NULL},
            {(Sint16 *)casino_script_4, NULL},
            {(Sint16 *)casino_script_5, NULL},
            {(Sint16 *)casino_script_6, NULL},
            {(Sint16 *)casino_script_7, NULL},
            {(Sint16 *)casino_script_8, (void *)casino_spanish_runs_8},
            {(Sint16 *)casino_script_9, (void *)casino_spanish_runs_9},
            {(Sint16 *)casino_script_10, (void *)casino_spanish_runs_10},
            {NULL, (void *)casino_spanish_runs_11},
            {NULL, (void *)casino_spanish_runs_12},
            {NULL, (void *)casino_spanish_runs_13},
            {NULL, (void *)casino_spanish_runs_14},
            {NULL, (void *)casino_spanish_runs_15},
            {NULL, (void *)casino_spanish_runs_16},
            {NULL, (void *)casino_spanish_runs_17},
        },
        {
            {(Sint16 *)casino_script_0, NULL},
            {(Sint16 *)casino_script_1, NULL},
            {(Sint16 *)casino_script_2, NULL},
            {(Sint16 *)casino_script_3, NULL},
            {(Sint16 *)casino_script_4, NULL},
            {(Sint16 *)casino_script_5, NULL},
            {(Sint16 *)casino_script_6, NULL},
            {(Sint16 *)casino_script_7, NULL},
            {(Sint16 *)casino_script_8, (void *)casino_german_runs_8},
            {(Sint16 *)casino_script_9, (void *)casino_german_runs_9},
            {(Sint16 *)casino_script_10, (void *)casino_german_runs_10},
            {NULL, (void *)casino_german_runs_11},
            {NULL, (void *)casino_german_runs_12},
            {NULL, (void *)casino_german_runs_13},
            {NULL, (void *)casino_german_runs_14},
            {NULL, (void *)casino_german_runs_15},
            {NULL, (void *)casino_german_runs_16},
            {NULL, (void *)casino_german_runs_17},
        },
};
#endif
