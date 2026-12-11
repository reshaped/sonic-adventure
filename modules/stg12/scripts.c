/* the stage's hint rows, which script_pick runs */
#include <sg_xpt.h>

#include "event/script.h"
#include "stg12/scripts.h"
#if REGION > REGION_JAPAN
#include "system/language.h"
#endif

#if REGION <= REGION_JAPAN
#define TEXT_1_LENGTH 21
#define TEXT_2_LENGTH 25
#define TEXT_3_LENGTH 23
#define TEXT_4_LENGTH 16
#define TEXT_5_LENGTH 11
#define TEXT_6_LENGTH 26
#define TEXT_7_LENGTH 13
#define TEXT_8_LENGTH 23
#define TEXT_9_LENGTH 13
#define TEXT_10_LENGTH 19
#define TEXT_11_LENGTH 31
#define TEXT_12_LENGTH 12
#define TEXT_13_LENGTH 12
#define TEXT_14_LENGTH 52
#define TEXT_15_LENGTH 44
#define TEXT_16_LENGTH 52
#define TEXT_17_LENGTH 64
#define TEXT_18_LENGTH 33
#define TEXT_19_LENGTH 46
#define TEXT_20_LENGTH 33
#define TEXT_21_LENGTH 13
#define TEXT_22_LENGTH 68
#define TEXT_23_LENGTH 58
#define TEXT_24_LENGTH 15
#define TEXT_25_LENGTH 37
#define TEXT_26_LENGTH 19
#define TEXT_27_LENGTH 54
#define TEXT_28_LENGTH 21
#define TEXT_29_LENGTH 27
#define TEXT_30_LENGTH 23
#define TEXT_31_LENGTH 29
#define TEXT_32_LENGTH 19
#define TEXT_33_LENGTH 56
#else
#define TEXT_1_LENGTH 52
#define TEXT_2_LENGTH 44
#define TEXT_3_LENGTH 52
#define TEXT_4_LENGTH 64
#define TEXT_5_LENGTH 33
#define TEXT_6_LENGTH 46
#define TEXT_7_LENGTH 33
#define TEXT_8_LENGTH 13
#define TEXT_9_LENGTH 68
#define TEXT_10_LENGTH 58
#define TEXT_11_LENGTH 15
#define TEXT_12_LENGTH 37
#define TEXT_13_LENGTH 19
#define TEXT_14_LENGTH 54
#define TEXT_15_LENGTH 21
#define TEXT_16_LENGTH 27
#define TEXT_17_LENGTH 23
#define TEXT_18_LENGTH 29
#define TEXT_19_LENGTH 19
#define TEXT_20_LENGTH 56
#define TEXT_21_LENGTH 43
#define TEXT_22_LENGTH 42
#define TEXT_23_LENGTH 59
#define TEXT_24_LENGTH 22
#define TEXT_25_LENGTH 47
#define TEXT_26_LENGTH 26
#define TEXT_27_LENGTH 44
#define TEXT_28_LENGTH 39
#define TEXT_29_LENGTH 10
#define TEXT_30_LENGTH 33
#define TEXT_31_LENGTH 28
#define TEXT_32_LENGTH 63
#define TEXT_33_LENGTH 16
#define TEXT_34_LENGTH 58
#define TEXT_35_LENGTH 13
#define TEXT_36_LENGTH 50
#define TEXT_37_LENGTH 21
#define TEXT_38_LENGTH 27
#define TEXT_39_LENGTH 23
#define TEXT_40_LENGTH 28
#define TEXT_41_LENGTH 21
#define TEXT_42_LENGTH 57
#define TEXT_43_LENGTH 26
#define TEXT_44_LENGTH 46
#define TEXT_45_LENGTH 55
#define TEXT_46_LENGTH 55
#define TEXT_47_LENGTH 17
#define TEXT_48_LENGTH 50
#define TEXT_49_LENGTH 28
#define TEXT_50_LENGTH 58
#define TEXT_51_LENGTH 47
#define TEXT_52_LENGTH 12
#define TEXT_53_LENGTH 29
#define TEXT_54_LENGTH 20
#define TEXT_55_LENGTH 58
#define TEXT_56_LENGTH 19
#define TEXT_57_LENGTH 66
#define TEXT_58_LENGTH 18
#define TEXT_59_LENGTH 63
#define TEXT_60_LENGTH 21
#define TEXT_61_LENGTH 23
#define TEXT_62_LENGTH 28
#define TEXT_63_LENGTH 18
#define TEXT_64_LENGTH 59
#define TEXT_65_LENGTH 37
#define TEXT_66_LENGTH 40
#define TEXT_67_LENGTH 43
#define TEXT_68_LENGTH 55
#define TEXT_69_LENGTH 23
#define TEXT_70_LENGTH 53
#define TEXT_71_LENGTH 30
#define TEXT_72_LENGTH 47
#define TEXT_73_LENGTH 40
#define TEXT_74_LENGTH 12
#define TEXT_75_LENGTH 36
#define TEXT_76_LENGTH 33
#define TEXT_77_LENGTH 56
#define TEXT_78_LENGTH 15
#define TEXT_79_LENGTH 51
#define TEXT_80_LENGTH 19
#define TEXT_81_LENGTH 60
#define TEXT_82_LENGTH 26
#define TEXT_83_LENGTH 24
#define TEXT_84_LENGTH 63
#define TEXT_85_LENGTH 41
#define TEXT_86_LENGTH 51
#define TEXT_87_LENGTH 45
#define TEXT_88_LENGTH 29
#define TEXT_89_LENGTH 21
#define TEXT_90_LENGTH 57
#define TEXT_91_LENGTH 29
#define TEXT_92_LENGTH 52
#define TEXT_93_LENGTH 38
#define TEXT_94_LENGTH 8
#define TEXT_95_LENGTH 28
#define TEXT_96_LENGTH 44
#define TEXT_97_LENGTH 62
#define TEXT_98_LENGTH 29
#define TEXT_99_LENGTH 66
#define TEXT_100_LENGTH 12
#define TEXT_101_LENGTH 71
#define TEXT_102_LENGTH 32
#define TEXT_103_LENGTH 16
#define TEXT_104_LENGTH 44
#define TEXT_105_LENGTH 35
#endif
#include "stg12/scripts/text.inc"
#include "stg12/scripts/values.inc"

#if REGION <= REGION_JAPAN
/* from here to shelter_script_table, the arrays are each row's script, if
 * any, and then its runs. a run is the pages one branch of the script
 * picks, ended by a null text. the scripts' words and the pages' steps are
 * the disc's */
static const struct script_page shelter_runs_0[4] = {
    {TEXT_1, VALUE_1},
    {TEXT_2, VALUE_2},
    {TEXT_3, VALUE_3},
    {NULL, 0},
};
static const Sint16 shelter_script_1[3] = {
#include "stg12/scripts/shelter_script_1.inc"
};
static const Sint16 shelter_script_2[3] = {
#include "stg12/scripts/shelter_script_2.inc"
};
static const struct script_page shelter_runs_1[2] = {
    {TEXT_4, VALUE_4},
    {NULL, 0},
};
static const Sint16 shelter_script_3[5] = {
#include "stg12/scripts/shelter_script_3.inc"
};
static const struct script_page shelter_runs_3[3] = {
    {TEXT_5, VALUE_5},
    {TEXT_6, VALUE_6},
    {NULL, 0},
};
static const Sint16 shelter_script_4[18] = {
#include "stg12/scripts/shelter_script_4.inc"
};
static const struct script_page shelter_runs_4[9] = {
    {TEXT_7, VALUE_7}, {TEXT_8, VALUE_8},   {NULL, 0},
    {TEXT_9, VALUE_9}, {NULL, 0},           {TEXT_10, VALUE_10},
    {NULL, 0},         {TEXT_11, VALUE_11}, {NULL, 0},
};
static const Sint16 shelter_script_5[9] = {
#include "stg12/scripts/shelter_script_5.inc"
};
static const struct script_page shelter_runs_5[4] = {
    {TEXT_12, VALUE_12},
    {NULL, 0},
    {TEXT_13, VALUE_13},
    {NULL, 0},
};
static const Sint16 shelter_script_6[10] = {
#include "stg12/scripts/shelter_script_6.inc"
};
static const struct script_page shelter_runs_6[4] = {
    {TEXT_12, VALUE_14},
    {NULL, 0},
    {TEXT_13, VALUE_15},
    {NULL, 0},
};
static const Sint16 shelter_script_7[14] = {
#include "stg12/scripts/shelter_script_7.inc"
};
static const struct script_page shelter_runs_7[4] = {
    {TEXT_12, VALUE_16},
    {NULL, 0},
    {TEXT_13, VALUE_17},
    {NULL, 0},
};
static const Sint16 shelter_script_8[3] = {
#include "stg12/scripts/shelter_script_8.inc"
};
static const struct script_page shelter_runs_8[2] = {
    {TEXT_14, VALUE_18},
    {NULL, 0},
};
static const Sint16 shelter_script_9[3] = {
#include "stg12/scripts/shelter_script_9.inc"
};
static const struct script_page shelter_runs_9[2] = {
    {TEXT_15, VALUE_19},
    {NULL, 0},
};
static const Sint16 shelter_script_10[3] = {
#include "stg12/scripts/shelter_script_10.inc"
};
static const struct script_page shelter_runs_10[2] = {
    {TEXT_16, VALUE_20},
    {NULL, 0},
};
static const Sint16 shelter_script_11[3] = {
#include "stg12/scripts/shelter_script_11.inc"
};
static const struct script_page shelter_runs_11[2] = {
    {TEXT_17, VALUE_21},
    {NULL, 0},
};
static const Sint16 shelter_script_12[3] = {
#include "stg12/scripts/shelter_script_12.inc"
};
static const struct script_page shelter_runs_12[2] = {
    {TEXT_18, VALUE_22},
    {NULL, 0},
};
static const Sint16 shelter_script_13[3] = {
#include "stg12/scripts/shelter_script_13.inc"
};
static const struct script_page shelter_runs_13[2] = {
    {TEXT_19, VALUE_23},
    {NULL, 0},
};
static const Sint16 shelter_script_14[3] = {
#include "stg12/scripts/shelter_script_14.inc"
};
static const struct script_page shelter_runs_14[2] = {
    {TEXT_20, VALUE_24},
    {NULL, 0},
};
static const struct script_page shelter_runs_15[3] = {
    {TEXT_21, VALUE_25},
    {TEXT_22, VALUE_26},
    {NULL, 0},
};
static const struct script_page shelter_runs_16[3] = {
    {TEXT_21, VALUE_27},
    {TEXT_23, VALUE_28},
    {NULL, 0},
};
static const struct script_page shelter_runs_17[3] = {
    {TEXT_24, VALUE_29},
    {TEXT_25, VALUE_30},
    {NULL, 0},
};
static const struct script_page shelter_runs_18[3] = {
    {TEXT_26, VALUE_31},
    {TEXT_27, VALUE_32},
    {NULL, 0},
};
static const struct script_page shelter_runs_19[4] = {
    {TEXT_28, VALUE_33},
    {TEXT_29, VALUE_34},
    {TEXT_30, VALUE_35},
    {NULL, 0},
};
static const Sint16 shelter_script_20[3] = {
#include "stg12/scripts/shelter_script_20.inc"
};
static const struct script_page shelter_runs_20[2] = {
    {TEXT_31, VALUE_36},
    {NULL, 0},
};
static const struct script_page shelter_runs_21[3] = {
    {TEXT_32, VALUE_37},
    {TEXT_33, VALUE_38},
    {NULL, 0},
};
#else
/* each row's runs of pages in each text language, then each row's
 * script, which the five languages share, then the five tables, as US
 * lays them out. a script's words are the disc's, in its .inc file, and
 * a page's steps are the disc's too, in values.inc */
static const struct script_page shelter_japanese_runs_8[2] = {
    {TEXT_1, VALUE_1},
    {NULL, 0},
};
static const struct script_page shelter_japanese_runs_9[2] = {
    {TEXT_2, VALUE_2},
    {NULL, 0},
};
static const struct script_page shelter_japanese_runs_10[2] = {
    {TEXT_3, VALUE_3},
    {NULL, 0},
};
static const struct script_page shelter_japanese_runs_11[2] = {
    {TEXT_4, VALUE_4},
    {NULL, 0},
};
static const struct script_page shelter_japanese_runs_12[2] = {
    {TEXT_5, VALUE_5},
    {NULL, 0},
};
static const struct script_page shelter_japanese_runs_13[2] = {
    {TEXT_6, VALUE_6},
    {NULL, 0},
};
static const struct script_page shelter_japanese_runs_14[2] = {
    {TEXT_7, VALUE_7},
    {NULL, 0},
};
static const struct script_page shelter_japanese_runs_15[3] = {
    {TEXT_8, VALUE_8},
    {TEXT_9, VALUE_9},
    {NULL, 0},
};
static const struct script_page shelter_japanese_runs_16[3] = {
    {TEXT_8, VALUE_10},
    {TEXT_10, VALUE_11},
    {NULL, 0},
};
static const struct script_page shelter_japanese_runs_17[3] = {
    {TEXT_11, VALUE_12},
    {TEXT_12, VALUE_13},
    {NULL, 0},
};
static const struct script_page shelter_japanese_runs_18[3] = {
    {TEXT_13, VALUE_14},
    {TEXT_14, VALUE_15},
    {NULL, 0},
};
static const struct script_page shelter_japanese_runs_19[4] = {
    {TEXT_15, VALUE_16},
    {TEXT_16, VALUE_17},
    {TEXT_17, VALUE_18},
    {NULL, 0},
};
static const struct script_page shelter_japanese_runs_20[2] = {
    {TEXT_18, VALUE_19},
    {NULL, 0},
};
static const struct script_page shelter_japanese_runs_21[3] = {
    {TEXT_19, VALUE_20},
    {TEXT_20, VALUE_21},
    {NULL, 0},
};
static const struct script_page shelter_english_runs_8[2] = {
    {TEXT_21, VALUE_22},
    {NULL, 0},
};
static const struct script_page shelter_english_runs_9[2] = {
    {TEXT_22, VALUE_23},
    {NULL, 0},
};
static const struct script_page shelter_english_runs_10[2] = {
    {TEXT_23, VALUE_24},
    {NULL, 0},
};
static const struct script_page shelter_english_runs_11[3] = {
    {TEXT_24, VALUE_25},
    {TEXT_25, VALUE_26},
    {NULL, 0},
};
static const struct script_page shelter_english_runs_12[2] = {
    {TEXT_26, VALUE_27},
    {NULL, 0},
};
static const struct script_page shelter_english_runs_13[2] = {
    {TEXT_27, VALUE_28},
    {NULL, 0},
};
static const struct script_page shelter_english_runs_14[2] = {
    {TEXT_28, VALUE_29},
    {NULL, 0},
};
static const struct script_page shelter_english_runs_15[4] = {
    {TEXT_29, VALUE_30},
    {TEXT_30, VALUE_31},
    {TEXT_31, VALUE_32},
    {NULL, 0},
};
static const struct script_page shelter_english_runs_16[3] = {
    {TEXT_29, VALUE_33},
    {TEXT_32, VALUE_34},
    {NULL, 0},
};
static const struct script_page shelter_english_runs_17[3] = {
    {TEXT_33, VALUE_35},
    {TEXT_34, VALUE_36},
    {NULL, 0},
};
static const struct script_page shelter_english_runs_18[3] = {
    {TEXT_35, VALUE_37},
    {TEXT_36, VALUE_38},
    {NULL, 0},
};
static const struct script_page shelter_english_runs_19[4] = {
    {TEXT_37, VALUE_39},
    {TEXT_38, VALUE_40},
    {TEXT_39, VALUE_41},
    {NULL, 0},
};
static const struct script_page shelter_english_runs_20[2] = {
    {TEXT_40, VALUE_42},
    {NULL, 0},
};
static const struct script_page shelter_english_runs_21[4] = {
    {TEXT_41, VALUE_43},
    {TEXT_42, VALUE_44},
    {TEXT_43, VALUE_45},
    {NULL, 0},
};
static const struct script_page shelter_french_runs_8[2] = {
    {TEXT_44, VALUE_46},
    {NULL, 0},
};
static const struct script_page shelter_french_runs_9[2] = {
    {TEXT_45, VALUE_47},
    {NULL, 0},
};
static const struct script_page shelter_french_runs_10[2] = {
    {TEXT_46, VALUE_48},
    {NULL, 0},
};
static const struct script_page shelter_french_runs_11[3] = {
    {TEXT_47, VALUE_49},
    {TEXT_48, VALUE_50},
    {NULL, 0},
};
static const struct script_page shelter_french_runs_12[2] = {
    {TEXT_49, VALUE_51},
    {NULL, 0},
};
static const struct script_page shelter_french_runs_13[2] = {
    {TEXT_50, VALUE_52},
    {NULL, 0},
};
static const struct script_page shelter_french_runs_14[2] = {
    {TEXT_51, VALUE_53},
    {NULL, 0},
};
static const struct script_page shelter_french_runs_15[4] = {
    {TEXT_52, VALUE_54},
    {TEXT_53, VALUE_55},
    {TEXT_54, VALUE_56},
    {NULL, 0},
};
static const struct script_page shelter_french_runs_16[3] = {
    {TEXT_29, VALUE_57},
    {TEXT_55, VALUE_58},
    {NULL, 0},
};
static const struct script_page shelter_french_runs_17[3] = {
    {TEXT_56, VALUE_59},
    {TEXT_57, VALUE_60},
    {NULL, 0},
};
static const struct script_page shelter_french_runs_18[3] = {
    {TEXT_58, VALUE_61},
    {TEXT_59, VALUE_62},
    {NULL, 0},
};
static const struct script_page shelter_french_runs_19[4] = {
    {TEXT_60, VALUE_63},
    {TEXT_38, VALUE_64},
    {TEXT_61, VALUE_65},
    {NULL, 0},
};
static const struct script_page shelter_french_runs_20[2] = {
    {TEXT_62, VALUE_66},
    {NULL, 0},
};
static const struct script_page shelter_french_runs_21[4] = {
    {TEXT_63, VALUE_67},
    {TEXT_64, VALUE_68},
    {TEXT_65, VALUE_69},
    {NULL, 0},
};
static const struct script_page shelter_spanish_runs_8[2] = {
    {TEXT_66, VALUE_70},
    {NULL, 0},
};
static const struct script_page shelter_spanish_runs_9[2] = {
    {TEXT_67, VALUE_71},
    {NULL, 0},
};
static const struct script_page shelter_spanish_runs_10[2] = {
    {TEXT_68, VALUE_72},
    {NULL, 0},
};
static const struct script_page shelter_spanish_runs_11[3] = {
    {TEXT_69, VALUE_73},
    {TEXT_70, VALUE_74},
    {NULL, 0},
};
static const struct script_page shelter_spanish_runs_12[2] = {
    {TEXT_71, VALUE_75},
    {NULL, 0},
};
static const struct script_page shelter_spanish_runs_13[2] = {
    {TEXT_72, VALUE_76},
    {NULL, 0},
};
static const struct script_page shelter_spanish_runs_14[2] = {
    {TEXT_73, VALUE_77},
    {NULL, 0},
};
static const struct script_page shelter_spanish_runs_15[4] = {
    {TEXT_74, VALUE_78},
    {TEXT_75, VALUE_79},
    {TEXT_76, VALUE_80},
    {NULL, 0},
};
static const struct script_page shelter_spanish_runs_16[3] = {
    {TEXT_74, VALUE_81},
    {TEXT_77, VALUE_82},
    {NULL, 0},
};
static const struct script_page shelter_spanish_runs_17[3] = {
    {TEXT_78, VALUE_83},
    {TEXT_79, VALUE_84},
    {NULL, 0},
};
static const struct script_page shelter_spanish_runs_18[3] = {
    {TEXT_80, VALUE_85},
    {TEXT_81, VALUE_86},
    {NULL, 0},
};
static const struct script_page shelter_spanish_runs_19[4] = {
    {TEXT_60, VALUE_87},
    {TEXT_38, VALUE_88},
    {TEXT_61, VALUE_89},
    {NULL, 0},
};
static const struct script_page shelter_spanish_runs_20[2] = {
    {TEXT_82, VALUE_90},
    {NULL, 0},
};
static const struct script_page shelter_spanish_runs_21[4] = {
    {TEXT_83, VALUE_91},
    {TEXT_84, VALUE_92},
    {TEXT_85, VALUE_93},
    {NULL, 0},
};
static const struct script_page shelter_german_runs_8[2] = {
    {TEXT_86, VALUE_94},
    {NULL, 0},
};
static const struct script_page shelter_german_runs_9[2] = {
    {TEXT_87, VALUE_95},
    {NULL, 0},
};
static const struct script_page shelter_german_runs_10[2] = {
    {TEXT_88, VALUE_96},
    {NULL, 0},
};
static const struct script_page shelter_german_runs_11[3] = {
    {TEXT_89, VALUE_97},
    {TEXT_90, VALUE_98},
    {NULL, 0},
};
static const struct script_page shelter_german_runs_12[2] = {
    {TEXT_91, VALUE_99},
    {NULL, 0},
};
static const struct script_page shelter_german_runs_13[2] = {
    {TEXT_92, VALUE_100},
    {NULL, 0},
};
static const struct script_page shelter_german_runs_14[2] = {
    {TEXT_93, VALUE_101},
    {NULL, 0},
};
static const struct script_page shelter_german_runs_15[4] = {
    {TEXT_94, VALUE_102},
    {TEXT_95, VALUE_103},
    {TEXT_96, VALUE_104},
    {NULL, 0},
};
static const struct script_page shelter_german_runs_16[3] = {
    {TEXT_94, VALUE_105},
    {TEXT_97, VALUE_106},
    {NULL, 0},
};
static const struct script_page shelter_german_runs_17[3] = {
    {TEXT_98, VALUE_107},
    {TEXT_99, VALUE_108},
    {NULL, 0},
};
static const struct script_page shelter_german_runs_18[3] = {
    {TEXT_100, VALUE_109},
    {TEXT_101, VALUE_110},
    {NULL, 0},
};
static const struct script_page shelter_german_runs_19[4] = {
    {TEXT_60, VALUE_111},
    {TEXT_38, VALUE_112},
    {TEXT_61, VALUE_113},
    {NULL, 0},
};
static const struct script_page shelter_german_runs_20[2] = {
    {TEXT_102, VALUE_114},
    {NULL, 0},
};
static const struct script_page shelter_german_runs_21[4] = {
    {TEXT_103, VALUE_115},
    {TEXT_104, VALUE_116},
    {TEXT_105, VALUE_117},
    {NULL, 0},
};
static const Sint16 shelter_script_1[3] = {
#include "stg12/scripts/shelter_script_1.inc"
};
static const Sint16 shelter_script_2[3] = {
#include "stg12/scripts/shelter_script_2.inc"
};
static const Sint16 shelter_script_3[5] = {
#include "stg12/scripts/shelter_script_3.inc"
};
static const Sint16 shelter_script_4[18] = {
#include "stg12/scripts/shelter_script_4.inc"
};
static const Sint16 shelter_script_5[9] = {
#include "stg12/scripts/shelter_script_5.inc"
};
static const Sint16 shelter_script_6[10] = {
#include "stg12/scripts/shelter_script_6.inc"
};
static const Sint16 shelter_script_7[14] = {
#include "stg12/scripts/shelter_script_7.inc"
};
static const Sint16 shelter_script_8[3] = {
#include "stg12/scripts/shelter_script_8.inc"
};
static const Sint16 shelter_script_9[3] = {
#include "stg12/scripts/shelter_script_9.inc"
};
static const Sint16 shelter_script_10[3] = {
#include "stg12/scripts/shelter_script_10.inc"
};
static const Sint16 shelter_script_11[3] = {
#include "stg12/scripts/shelter_script_11.inc"
};
static const Sint16 shelter_script_12[3] = {
#include "stg12/scripts/shelter_script_12.inc"
};
static const Sint16 shelter_script_13[3] = {
#include "stg12/scripts/shelter_script_13.inc"
};
static const Sint16 shelter_script_14[3] = {
#include "stg12/scripts/shelter_script_14.inc"
};
static const Sint16 shelter_script_20[3] = {
#include "stg12/scripts/shelter_script_20.inc"
};
#endif

#if REGION <= REGION_JAPAN
/* 1ST_READ.BIN's stage_scripts names it for the stage */
const struct script_row shelter_script_table[SHELTER_SCRIPT_ROWS] = {
    {NULL, (void *)shelter_runs_0},
    {(Sint16 *)shelter_script_1, (void *)shelter_runs_1},
    {(Sint16 *)shelter_script_2, (void *)shelter_runs_1},
    {(Sint16 *)shelter_script_3, (void *)shelter_runs_3},
    {(Sint16 *)shelter_script_4, (void *)shelter_runs_4},
    {(Sint16 *)shelter_script_5, (void *)shelter_runs_5},
    {(Sint16 *)shelter_script_6, (void *)shelter_runs_6},
    {(Sint16 *)shelter_script_7, (void *)shelter_runs_7},
    {(Sint16 *)shelter_script_8, (void *)shelter_runs_8},
    {(Sint16 *)shelter_script_9, (void *)shelter_runs_9},
    {(Sint16 *)shelter_script_10, (void *)shelter_runs_10},
    {(Sint16 *)shelter_script_11, (void *)shelter_runs_11},
    {(Sint16 *)shelter_script_12, (void *)shelter_runs_12},
    {(Sint16 *)shelter_script_13, (void *)shelter_runs_13},
    {(Sint16 *)shelter_script_14, (void *)shelter_runs_14},
    {NULL, (void *)shelter_runs_15},
    {NULL, (void *)shelter_runs_16},
    {NULL, (void *)shelter_runs_17},
    {NULL, (void *)shelter_runs_18},
    {NULL, (void *)shelter_runs_19},
    {(Sint16 *)shelter_script_20, (void *)shelter_runs_20},
    {NULL, (void *)shelter_runs_21},
};
#else
/* 1ST_READ.BIN's stage_scripts names each language's table for the stage */
const struct script_row
    shelter_script_table[TEXT_LANGUAGES][SHELTER_SCRIPT_ROWS] = {
        {
            {NULL, NULL},
            {(Sint16 *)shelter_script_1, NULL},
            {(Sint16 *)shelter_script_2, NULL},
            {(Sint16 *)shelter_script_3, NULL},
            {(Sint16 *)shelter_script_4, NULL},
            {(Sint16 *)shelter_script_5, NULL},
            {(Sint16 *)shelter_script_6, NULL},
            {(Sint16 *)shelter_script_7, NULL},
            {(Sint16 *)shelter_script_8, (void *)shelter_japanese_runs_8},
            {(Sint16 *)shelter_script_9, (void *)shelter_japanese_runs_9},
            {(Sint16 *)shelter_script_10, (void *)shelter_japanese_runs_10},
            {(Sint16 *)shelter_script_11, (void *)shelter_japanese_runs_11},
            {(Sint16 *)shelter_script_12, (void *)shelter_japanese_runs_12},
            {(Sint16 *)shelter_script_13, (void *)shelter_japanese_runs_13},
            {(Sint16 *)shelter_script_14, (void *)shelter_japanese_runs_14},
            {NULL, (void *)shelter_japanese_runs_15},
            {NULL, (void *)shelter_japanese_runs_16},
            {NULL, (void *)shelter_japanese_runs_17},
            {NULL, (void *)shelter_japanese_runs_18},
            {NULL, (void *)shelter_japanese_runs_19},
            {(Sint16 *)shelter_script_20, (void *)shelter_japanese_runs_20},
            {NULL, (void *)shelter_japanese_runs_21},
        },
        {
            {NULL, NULL},
            {(Sint16 *)shelter_script_1, NULL},
            {(Sint16 *)shelter_script_2, NULL},
            {(Sint16 *)shelter_script_3, NULL},
            {(Sint16 *)shelter_script_4, NULL},
            {(Sint16 *)shelter_script_5, NULL},
            {(Sint16 *)shelter_script_6, NULL},
            {(Sint16 *)shelter_script_7, NULL},
            {(Sint16 *)shelter_script_8, (void *)shelter_english_runs_8},
            {(Sint16 *)shelter_script_9, (void *)shelter_english_runs_9},
            {(Sint16 *)shelter_script_10, (void *)shelter_english_runs_10},
            {(Sint16 *)shelter_script_11, (void *)shelter_english_runs_11},
            {(Sint16 *)shelter_script_12, (void *)shelter_english_runs_12},
            {(Sint16 *)shelter_script_13, (void *)shelter_english_runs_13},
            {(Sint16 *)shelter_script_14, (void *)shelter_english_runs_14},
            {NULL, (void *)shelter_english_runs_15},
            {NULL, (void *)shelter_english_runs_16},
            {NULL, (void *)shelter_english_runs_17},
            {NULL, (void *)shelter_english_runs_18},
            {NULL, (void *)shelter_english_runs_19},
            {(Sint16 *)shelter_script_20, (void *)shelter_english_runs_20},
            {NULL, (void *)shelter_english_runs_21},
        },
        {
            {NULL, NULL},
            {(Sint16 *)shelter_script_1, NULL},
            {(Sint16 *)shelter_script_2, NULL},
            {(Sint16 *)shelter_script_3, NULL},
            {(Sint16 *)shelter_script_4, NULL},
            {(Sint16 *)shelter_script_5, NULL},
            {(Sint16 *)shelter_script_6, NULL},
            {(Sint16 *)shelter_script_7, NULL},
            {(Sint16 *)shelter_script_8, (void *)shelter_french_runs_8},
            {(Sint16 *)shelter_script_9, (void *)shelter_french_runs_9},
            {(Sint16 *)shelter_script_10, (void *)shelter_french_runs_10},
            {(Sint16 *)shelter_script_11, (void *)shelter_french_runs_11},
            {(Sint16 *)shelter_script_12, (void *)shelter_french_runs_12},
            {(Sint16 *)shelter_script_13, (void *)shelter_french_runs_13},
            {(Sint16 *)shelter_script_14, (void *)shelter_french_runs_14},
            {NULL, (void *)shelter_french_runs_15},
            {NULL, (void *)shelter_french_runs_16},
            {NULL, (void *)shelter_french_runs_17},
            {NULL, (void *)shelter_french_runs_18},
            {NULL, (void *)shelter_french_runs_19},
            {(Sint16 *)shelter_script_20, (void *)shelter_french_runs_20},
            {NULL, (void *)shelter_french_runs_21},
        },
        {
            {NULL, NULL},
            {(Sint16 *)shelter_script_1, NULL},
            {(Sint16 *)shelter_script_2, NULL},
            {(Sint16 *)shelter_script_3, NULL},
            {(Sint16 *)shelter_script_4, NULL},
            {(Sint16 *)shelter_script_5, NULL},
            {(Sint16 *)shelter_script_6, NULL},
            {(Sint16 *)shelter_script_7, NULL},
            {(Sint16 *)shelter_script_8, (void *)shelter_spanish_runs_8},
            {(Sint16 *)shelter_script_9, (void *)shelter_spanish_runs_9},
            {(Sint16 *)shelter_script_10, (void *)shelter_spanish_runs_10},
            {(Sint16 *)shelter_script_11, (void *)shelter_spanish_runs_11},
            {(Sint16 *)shelter_script_12, (void *)shelter_spanish_runs_12},
            {(Sint16 *)shelter_script_13, (void *)shelter_spanish_runs_13},
            {(Sint16 *)shelter_script_14, (void *)shelter_spanish_runs_14},
            {NULL, (void *)shelter_spanish_runs_15},
            {NULL, (void *)shelter_spanish_runs_16},
            {NULL, (void *)shelter_spanish_runs_17},
            {NULL, (void *)shelter_spanish_runs_18},
            {NULL, (void *)shelter_spanish_runs_19},
            {(Sint16 *)shelter_script_20, (void *)shelter_spanish_runs_20},
            {NULL, (void *)shelter_spanish_runs_21},
        },
        {
            {NULL, NULL},
            {(Sint16 *)shelter_script_1, NULL},
            {(Sint16 *)shelter_script_2, NULL},
            {(Sint16 *)shelter_script_3, NULL},
            {(Sint16 *)shelter_script_4, NULL},
            {(Sint16 *)shelter_script_5, NULL},
            {(Sint16 *)shelter_script_6, NULL},
            {(Sint16 *)shelter_script_7, NULL},
            {(Sint16 *)shelter_script_8, (void *)shelter_german_runs_8},
            {(Sint16 *)shelter_script_9, (void *)shelter_german_runs_9},
            {(Sint16 *)shelter_script_10, (void *)shelter_german_runs_10},
            {(Sint16 *)shelter_script_11, (void *)shelter_german_runs_11},
            {(Sint16 *)shelter_script_12, (void *)shelter_german_runs_12},
            {(Sint16 *)shelter_script_13, (void *)shelter_german_runs_13},
            {(Sint16 *)shelter_script_14, (void *)shelter_german_runs_14},
            {NULL, (void *)shelter_german_runs_15},
            {NULL, (void *)shelter_german_runs_16},
            {NULL, (void *)shelter_german_runs_17},
            {NULL, (void *)shelter_german_runs_18},
            {NULL, (void *)shelter_german_runs_19},
            {(Sint16 *)shelter_script_20, (void *)shelter_german_runs_20},
            {NULL, (void *)shelter_german_runs_21},
        },
};
#endif
