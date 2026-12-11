/* Red Mountain's script table, whose rows script_pick runs for the stage's
 * hints. a row's script picks the pages its hint shows: the run of its first
 * branch whose tests pass */
#include <sg_xpt.h>

#include "event/script.h"
#include "stg05/scripts.h"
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
#define TEXT_14_LENGTH 51
#define TEXT_15_LENGTH 33
#define TEXT_16_LENGTH 65
#define TEXT_17_LENGTH 37
#define TEXT_18_LENGTH 31
#define TEXT_19_LENGTH 13
#define TEXT_20_LENGTH 61
#define TEXT_21_LENGTH 27
#define TEXT_22_LENGTH 27
#define TEXT_23_LENGTH 44
#define TEXT_24_LENGTH 31
#define TEXT_25_LENGTH 27
#define TEXT_26_LENGTH 65
#else
#define TEXT_1_LENGTH 51
#define TEXT_2_LENGTH 33
#define TEXT_3_LENGTH 65
#define TEXT_4_LENGTH 37
#define TEXT_5_LENGTH 31
#define TEXT_6_LENGTH 13
#define TEXT_7_LENGTH 61
#define TEXT_8_LENGTH 27
#define TEXT_9_LENGTH 27
#define TEXT_10_LENGTH 44
#define TEXT_11_LENGTH 31
#define TEXT_12_LENGTH 27
#define TEXT_13_LENGTH 65
#define TEXT_14_LENGTH 42
#define TEXT_15_LENGTH 22
#define TEXT_16_LENGTH 67
#define TEXT_17_LENGTH 52
#define TEXT_18_LENGTH 36
#define TEXT_19_LENGTH 16
#define TEXT_20_LENGTH 63
#define TEXT_21_LENGTH 28
#define TEXT_22_LENGTH 40
#define TEXT_23_LENGTH 50
#define TEXT_24_LENGTH 39
#define TEXT_25_LENGTH 20
#define TEXT_26_LENGTH 43
#define TEXT_27_LENGTH 42
#define TEXT_28_LENGTH 26
#define TEXT_29_LENGTH 60
#define TEXT_30_LENGTH 51
#define TEXT_31_LENGTH 40
#define TEXT_32_LENGTH 12
#define TEXT_33_LENGTH 57
#define TEXT_34_LENGTH 33
#define TEXT_35_LENGTH 52
#define TEXT_36_LENGTH 58
#define TEXT_37_LENGTH 34
#define TEXT_38_LENGTH 21
#define TEXT_39_LENGTH 55
#define TEXT_40_LENGTH 44
#define TEXT_41_LENGTH 24
#define TEXT_42_LENGTH 66
#define TEXT_43_LENGTH 41
#define TEXT_44_LENGTH 38
#define TEXT_45_LENGTH 18
#define TEXT_46_LENGTH 63
#define TEXT_47_LENGTH 32
#define TEXT_48_LENGTH 46
#define TEXT_49_LENGTH 69
#define TEXT_50_LENGTH 32
#define TEXT_51_LENGTH 22
#define TEXT_52_LENGTH 52
#define TEXT_53_LENGTH 47
#define TEXT_54_LENGTH 17
#define TEXT_55_LENGTH 56
#define TEXT_56_LENGTH 45
#define TEXT_57_LENGTH 35
#define TEXT_58_LENGTH 19
#define TEXT_59_LENGTH 58
#define TEXT_60_LENGTH 27
#define TEXT_61_LENGTH 59
#define TEXT_62_LENGTH 65
#define TEXT_63_LENGTH 48
#define TEXT_64_LENGTH 22
#define TEXT_65_LENGTH 45
#endif
#include "stg05/scripts/text.inc"
#include "stg05/scripts/values.inc"

#if REGION <= REGION_JAPAN
/* each row's script, if it has one, and then its runs. a run is the pages
 * one branch picks, ended by a page with a null text. the scripts' words
 * come from the disc, in their .inc files. so do the pages' texts and steps,
 * in text.inc and values.inc */
static const struct script_page mountain_runs_0[4] = {
    {TEXT_1, VALUE_1},
    {TEXT_2, VALUE_2},
    {TEXT_3, VALUE_3},
    {NULL, 0},
};
static const Sint16 mountain_script_1[3] = {
#include "stg05/scripts/mountain_script_1.inc"
};
static const Sint16 mountain_script_2[3] = {
#include "stg05/scripts/mountain_script_2.inc"
};
static const struct script_page mountain_runs_2[2] = {
    {TEXT_4, VALUE_4},
    {NULL, 0},
};
static const Sint16 mountain_script_3[5] = {
#include "stg05/scripts/mountain_script_3.inc"
};
static const struct script_page mountain_runs_3[3] = {
    {TEXT_5, VALUE_5},
    {TEXT_6, VALUE_6},
    {NULL, 0},
};
static const Sint16 mountain_script_4[18] = {
#include "stg05/scripts/mountain_script_4.inc"
};
static const struct script_page mountain_runs_4[9] = {
    {TEXT_7, VALUE_7}, {TEXT_8, VALUE_8},   {NULL, 0},
    {TEXT_9, VALUE_9}, {NULL, 0},           {TEXT_10, VALUE_10},
    {NULL, 0},         {TEXT_11, VALUE_11}, {NULL, 0},
};
static const Sint16 mountain_script_5[9] = {
#include "stg05/scripts/mountain_script_5.inc"
};
static const struct script_page mountain_runs_5[4] = {
    {TEXT_12, VALUE_12},
    {NULL, 0},
    {TEXT_13, VALUE_13},
    {NULL, 0},
};
static const Sint16 mountain_script_6[10] = {
#include "stg05/scripts/mountain_script_6.inc"
};
static const struct script_page mountain_runs_6[4] = {
    {TEXT_12, VALUE_14},
    {NULL, 0},
    {TEXT_13, VALUE_15},
    {NULL, 0},
};
static const Sint16 mountain_script_7[14] = {
#include "stg05/scripts/mountain_script_7.inc"
};
static const struct script_page mountain_runs_7[4] = {
    {TEXT_12, VALUE_16},
    {NULL, 0},
    {TEXT_13, VALUE_17},
    {NULL, 0},
};
static const Sint16 mountain_script_8[3] = {
#include "stg05/scripts/mountain_script_8.inc"
};
static const struct script_page mountain_runs_8[3] = {
    {TEXT_14, VALUE_18},
    {TEXT_15, VALUE_19},
    {NULL, 0},
};
static const Sint16 mountain_script_9[3] = {
#include "stg05/scripts/mountain_script_9.inc"
};
static const struct script_page mountain_runs_9[2] = {
    {TEXT_16, VALUE_20},
    {NULL, 0},
};
static const struct script_page mountain_runs_10[2] = {
    {TEXT_17, VALUE_21},
    {NULL, 0},
};
static const Sint16 mountain_script_11[3] = {
#include "stg05/scripts/mountain_script_11.inc"
};
static const struct script_page mountain_runs_11[3] = {
    {TEXT_18, VALUE_22},
    {TEXT_19, VALUE_23},
    {NULL, 0},
};
static const Sint16 mountain_script_12[3] = {
#include "stg05/scripts/mountain_script_12.inc"
};
static const struct script_page mountain_runs_12[2] = {
    {TEXT_20, VALUE_24},
    {NULL, 0},
};
static const Sint16 mountain_script_13[3] = {
#include "stg05/scripts/mountain_script_13.inc"
};
static const struct script_page mountain_runs_13[2] = {
    {TEXT_21, VALUE_25},
    {NULL, 0},
};
static const Sint16 mountain_script_14[3] = {
#include "stg05/scripts/mountain_script_14.inc"
};
static const struct script_page mountain_runs_14[2] = {
    {TEXT_22, VALUE_26},
    {NULL, 0},
};
static const struct script_page mountain_runs_15[2] = {
    {TEXT_23, VALUE_27},
    {NULL, 0},
};
static const Sint16 mountain_script_16[3] = {
#include "stg05/scripts/mountain_script_16.inc"
};
static const struct script_page mountain_runs_16[2] = {
    {TEXT_24, VALUE_28},
    {NULL, 0},
};
static const Sint16 mountain_script_17[3] = {
#include "stg05/scripts/mountain_script_17.inc"
};
static const struct script_page mountain_runs_17[2] = {
    {TEXT_25, VALUE_29},
    {NULL, 0},
};
static const Sint16 mountain_script_18[3] = {
#include "stg05/scripts/mountain_script_18.inc"
};
static const struct script_page mountain_runs_18[2] = {
    {TEXT_26, VALUE_30},
    {NULL, 0},
};
#else
/* each row's runs of pages in each text language, then each row's
 * script, which the five languages share, then the five tables, as US
 * lays them out. a script's words are the disc's, in its .inc file, and
 * a page's steps are the disc's too, in values.inc */
static const struct script_page mountain_japanese_runs_8[3] = {
    {TEXT_1, VALUE_1},
    {TEXT_2, VALUE_2},
    {NULL, 0},
};
static const struct script_page mountain_japanese_runs_9[2] = {
    {TEXT_3, VALUE_3},
    {NULL, 0},
};
static const struct script_page mountain_japanese_runs_10[2] = {
    {TEXT_4, VALUE_4},
    {NULL, 0},
};
static const struct script_page mountain_japanese_runs_11[3] = {
    {TEXT_5, VALUE_5},
    {TEXT_6, VALUE_6},
    {NULL, 0},
};
static const struct script_page mountain_japanese_runs_12[2] = {
    {TEXT_7, VALUE_7},
    {NULL, 0},
};
static const struct script_page mountain_japanese_runs_13[2] = {
    {TEXT_8, VALUE_8},
    {NULL, 0},
};
static const struct script_page mountain_japanese_runs_14[2] = {
    {TEXT_9, VALUE_9},
    {NULL, 0},
};
static const struct script_page mountain_japanese_runs_15[2] = {
    {TEXT_10, VALUE_10},
    {NULL, 0},
};
static const struct script_page mountain_japanese_runs_16[2] = {
    {TEXT_11, VALUE_11},
    {NULL, 0},
};
static const struct script_page mountain_japanese_runs_17[2] = {
    {TEXT_12, VALUE_12},
    {NULL, 0},
};
static const struct script_page mountain_japanese_runs_18[2] = {
    {TEXT_13, VALUE_13},
    {NULL, 0},
};
static const struct script_page mountain_english_runs_8[3] = {
    {TEXT_14, VALUE_14},
    {TEXT_15, VALUE_15},
    {NULL, 0},
};
static const struct script_page mountain_english_runs_9[2] = {
    {TEXT_16, VALUE_16},
    {NULL, 0},
};
static const struct script_page mountain_english_runs_10[2] = {
    {TEXT_17, VALUE_17},
    {NULL, 0},
};
static const struct script_page mountain_english_runs_11[3] = {
    {TEXT_18, VALUE_18},
    {TEXT_19, VALUE_19},
    {NULL, 0},
};
static const struct script_page mountain_english_runs_12[2] = {
    {TEXT_20, VALUE_20},
    {NULL, 0},
};
static const struct script_page mountain_english_runs_13[2] = {
    {TEXT_21, VALUE_21},
    {NULL, 0},
};
static const struct script_page mountain_english_runs_14[2] = {
    {TEXT_22, VALUE_22},
    {NULL, 0},
};
static const struct script_page mountain_english_runs_15[2] = {
    {TEXT_23, VALUE_23},
    {NULL, 0},
};
static const struct script_page mountain_english_runs_16[2] = {
    {TEXT_24, VALUE_24},
    {NULL, 0},
};
static const struct script_page mountain_english_runs_17[2] = {
    {TEXT_25, VALUE_25},
    {NULL, 0},
};
static const struct script_page mountain_english_runs_18[2] = {
    {TEXT_26, VALUE_26},
    {NULL, 0},
};
static const struct script_page mountain_french_runs_8[3] = {
    {TEXT_27, VALUE_27},
    {TEXT_28, VALUE_28},
    {NULL, 0},
};
static const struct script_page mountain_french_runs_9[2] = {
    {TEXT_29, VALUE_29},
    {NULL, 0},
};
static const struct script_page mountain_french_runs_10[2] = {
    {TEXT_30, VALUE_30},
    {NULL, 0},
};
static const struct script_page mountain_french_runs_11[3] = {
    {TEXT_31, VALUE_31},
    {TEXT_32, VALUE_32},
    {NULL, 0},
};
static const struct script_page mountain_french_runs_12[2] = {
    {TEXT_33, VALUE_33},
    {NULL, 0},
};
static const struct script_page mountain_french_runs_13[2] = {
    {TEXT_34, VALUE_34},
    {NULL, 0},
};
static const struct script_page mountain_french_runs_14[2] = {
    {TEXT_35, VALUE_35},
    {NULL, 0},
};
static const struct script_page mountain_french_runs_15[2] = {
    {TEXT_36, VALUE_36},
    {NULL, 0},
};
static const struct script_page mountain_french_runs_16[2] = {
    {TEXT_37, VALUE_37},
    {NULL, 0},
};
static const struct script_page mountain_french_runs_17[2] = {
    {TEXT_38, VALUE_38},
    {NULL, 0},
};
static const struct script_page mountain_french_runs_18[2] = {
    {TEXT_39, VALUE_39},
    {NULL, 0},
};
static const struct script_page mountain_spanish_runs_8[3] = {
    {TEXT_40, VALUE_40},
    {TEXT_41, VALUE_41},
    {NULL, 0},
};
static const struct script_page mountain_spanish_runs_9[2] = {
    {TEXT_42, VALUE_42},
    {NULL, 0},
};
static const struct script_page mountain_spanish_runs_10[2] = {
    {TEXT_43, VALUE_43},
    {NULL, 0},
};
static const struct script_page mountain_spanish_runs_11[3] = {
    {TEXT_44, VALUE_44},
    {TEXT_45, VALUE_45},
    {NULL, 0},
};
static const struct script_page mountain_spanish_runs_12[2] = {
    {TEXT_46, VALUE_46},
    {NULL, 0},
};
static const struct script_page mountain_spanish_runs_13[2] = {
    {TEXT_47, VALUE_47},
    {NULL, 0},
};
static const struct script_page mountain_spanish_runs_14[2] = {
    {TEXT_48, VALUE_48},
    {NULL, 0},
};
static const struct script_page mountain_spanish_runs_15[2] = {
    {TEXT_49, VALUE_49},
    {NULL, 0},
};
static const struct script_page mountain_spanish_runs_16[2] = {
    {TEXT_50, VALUE_50},
    {NULL, 0},
};
static const struct script_page mountain_spanish_runs_17[2] = {
    {TEXT_51, VALUE_51},
    {NULL, 0},
};
static const struct script_page mountain_spanish_runs_18[2] = {
    {TEXT_52, VALUE_52},
    {NULL, 0},
};
static const struct script_page mountain_german_runs_8[3] = {
    {TEXT_53, VALUE_53},
    {TEXT_54, VALUE_54},
    {NULL, 0},
};
static const struct script_page mountain_german_runs_9[2] = {
    {TEXT_55, VALUE_55},
    {NULL, 0},
};
static const struct script_page mountain_german_runs_10[2] = {
    {TEXT_56, VALUE_56},
    {NULL, 0},
};
static const struct script_page mountain_german_runs_11[3] = {
    {TEXT_57, VALUE_57},
    {TEXT_58, VALUE_58},
    {NULL, 0},
};
static const struct script_page mountain_german_runs_12[2] = {
    {TEXT_59, VALUE_59},
    {NULL, 0},
};
static const struct script_page mountain_german_runs_13[2] = {
    {TEXT_60, VALUE_60},
    {NULL, 0},
};
static const struct script_page mountain_german_runs_14[2] = {
    {TEXT_61, VALUE_61},
    {NULL, 0},
};
static const struct script_page mountain_german_runs_15[2] = {
    {TEXT_62, VALUE_62},
    {NULL, 0},
};
static const struct script_page mountain_german_runs_16[2] = {
    {TEXT_63, VALUE_63},
    {NULL, 0},
};
static const struct script_page mountain_german_runs_17[2] = {
    {TEXT_64, VALUE_64},
    {NULL, 0},
};
static const struct script_page mountain_german_runs_18[2] = {
    {TEXT_65, VALUE_65},
    {NULL, 0},
};
static const Sint16 mountain_script_1[3] = {
#include "stg05/scripts/mountain_script_1.inc"
};
static const Sint16 mountain_script_2[3] = {
#include "stg05/scripts/mountain_script_2.inc"
};
static const Sint16 mountain_script_3[5] = {
#include "stg05/scripts/mountain_script_3.inc"
};
static const Sint16 mountain_script_4[18] = {
#include "stg05/scripts/mountain_script_4.inc"
};
static const Sint16 mountain_script_5[9] = {
#include "stg05/scripts/mountain_script_5.inc"
};
static const Sint16 mountain_script_6[10] = {
#include "stg05/scripts/mountain_script_6.inc"
};
static const Sint16 mountain_script_7[14] = {
#include "stg05/scripts/mountain_script_7.inc"
};
static const Sint16 mountain_script_8[3] = {
#include "stg05/scripts/mountain_script_8.inc"
};
static const Sint16 mountain_script_9[3] = {
#include "stg05/scripts/mountain_script_9.inc"
};
static const Sint16 mountain_script_11[3] = {
#include "stg05/scripts/mountain_script_11.inc"
};
static const Sint16 mountain_script_12[3] = {
#include "stg05/scripts/mountain_script_12.inc"
};
static const Sint16 mountain_script_13[3] = {
#include "stg05/scripts/mountain_script_13.inc"
};
static const Sint16 mountain_script_14[3] = {
#include "stg05/scripts/mountain_script_14.inc"
};
static const Sint16 mountain_script_16[3] = {
#include "stg05/scripts/mountain_script_16.inc"
};
static const Sint16 mountain_script_17[3] = {
#include "stg05/scripts/mountain_script_17.inc"
};
static const Sint16 mountain_script_18[3] = {
#include "stg05/scripts/mountain_script_18.inc"
};
#endif

#if REGION <= REGION_JAPAN
/* 1ST_READ.BIN's stage_scripts names it for the stage */
const struct script_row mountain_script_table[MOUNTAIN_SCRIPT_ROWS] = {
    {NULL, (void *)mountain_runs_0},
    {(Sint16 *)mountain_script_1, NULL},
    {(Sint16 *)mountain_script_2, (void *)mountain_runs_2},
    {(Sint16 *)mountain_script_3, (void *)mountain_runs_3},
    {(Sint16 *)mountain_script_4, (void *)mountain_runs_4},
    {(Sint16 *)mountain_script_5, (void *)mountain_runs_5},
    {(Sint16 *)mountain_script_6, (void *)mountain_runs_6},
    {(Sint16 *)mountain_script_7, (void *)mountain_runs_7},
    {(Sint16 *)mountain_script_8, (void *)mountain_runs_8},
    {(Sint16 *)mountain_script_9, (void *)mountain_runs_9},
    {NULL, (void *)mountain_runs_10},
    {(Sint16 *)mountain_script_11, (void *)mountain_runs_11},
    {(Sint16 *)mountain_script_12, (void *)mountain_runs_12},
    {(Sint16 *)mountain_script_13, (void *)mountain_runs_13},
    {(Sint16 *)mountain_script_14, (void *)mountain_runs_14},
    {NULL, (void *)mountain_runs_15},
    {(Sint16 *)mountain_script_16, (void *)mountain_runs_16},
    {(Sint16 *)mountain_script_17, (void *)mountain_runs_17},
    {(Sint16 *)mountain_script_18, (void *)mountain_runs_18},
};
#else
/* 1ST_READ.BIN's stage_scripts names each language's table for the stage */
const struct script_row
    mountain_script_table[TEXT_LANGUAGES][MOUNTAIN_SCRIPT_ROWS] = {
        {
            {NULL, NULL},
            {(Sint16 *)mountain_script_1, NULL},
            {(Sint16 *)mountain_script_2, NULL},
            {(Sint16 *)mountain_script_3, NULL},
            {(Sint16 *)mountain_script_4, NULL},
            {(Sint16 *)mountain_script_5, NULL},
            {(Sint16 *)mountain_script_6, NULL},
            {(Sint16 *)mountain_script_7, NULL},
            {(Sint16 *)mountain_script_8, (void *)mountain_japanese_runs_8},
            {(Sint16 *)mountain_script_9, (void *)mountain_japanese_runs_9},
            {NULL, (void *)mountain_japanese_runs_10},
            {(Sint16 *)mountain_script_11, (void *)mountain_japanese_runs_11},
            {(Sint16 *)mountain_script_12, (void *)mountain_japanese_runs_12},
            {(Sint16 *)mountain_script_13, (void *)mountain_japanese_runs_13},
            {(Sint16 *)mountain_script_14, (void *)mountain_japanese_runs_14},
            {NULL, (void *)mountain_japanese_runs_15},
            {(Sint16 *)mountain_script_16, (void *)mountain_japanese_runs_16},
            {(Sint16 *)mountain_script_17, (void *)mountain_japanese_runs_17},
            {(Sint16 *)mountain_script_18, (void *)mountain_japanese_runs_18},
        },
        {
            {NULL, NULL},
            {(Sint16 *)mountain_script_1, NULL},
            {(Sint16 *)mountain_script_2, NULL},
            {(Sint16 *)mountain_script_3, NULL},
            {(Sint16 *)mountain_script_4, NULL},
            {(Sint16 *)mountain_script_5, NULL},
            {(Sint16 *)mountain_script_6, NULL},
            {(Sint16 *)mountain_script_7, NULL},
            {(Sint16 *)mountain_script_8, (void *)mountain_english_runs_8},
            {(Sint16 *)mountain_script_9, (void *)mountain_english_runs_9},
            {NULL, (void *)mountain_english_runs_10},
            {(Sint16 *)mountain_script_11, (void *)mountain_english_runs_11},
            {(Sint16 *)mountain_script_12, (void *)mountain_english_runs_12},
            {(Sint16 *)mountain_script_13, (void *)mountain_english_runs_13},
            {(Sint16 *)mountain_script_14, (void *)mountain_english_runs_14},
            {NULL, (void *)mountain_english_runs_15},
            {(Sint16 *)mountain_script_16, (void *)mountain_english_runs_16},
            {(Sint16 *)mountain_script_17, (void *)mountain_english_runs_17},
            {(Sint16 *)mountain_script_18, (void *)mountain_english_runs_18},
        },
        {
            {NULL, NULL},
            {(Sint16 *)mountain_script_1, NULL},
            {(Sint16 *)mountain_script_2, NULL},
            {(Sint16 *)mountain_script_3, NULL},
            {(Sint16 *)mountain_script_4, NULL},
            {(Sint16 *)mountain_script_5, NULL},
            {(Sint16 *)mountain_script_6, NULL},
            {(Sint16 *)mountain_script_7, NULL},
            {(Sint16 *)mountain_script_8, (void *)mountain_french_runs_8},
            {(Sint16 *)mountain_script_9, (void *)mountain_french_runs_9},
            {NULL, (void *)mountain_french_runs_10},
            {(Sint16 *)mountain_script_11, (void *)mountain_french_runs_11},
            {(Sint16 *)mountain_script_12, (void *)mountain_french_runs_12},
            {(Sint16 *)mountain_script_13, (void *)mountain_french_runs_13},
            {(Sint16 *)mountain_script_14, (void *)mountain_french_runs_14},
            {NULL, (void *)mountain_french_runs_15},
            {(Sint16 *)mountain_script_16, (void *)mountain_french_runs_16},
            {(Sint16 *)mountain_script_17, (void *)mountain_french_runs_17},
            {(Sint16 *)mountain_script_18, (void *)mountain_french_runs_18},
        },
        {
            {NULL, NULL},
            {(Sint16 *)mountain_script_1, NULL},
            {(Sint16 *)mountain_script_2, NULL},
            {(Sint16 *)mountain_script_3, NULL},
            {(Sint16 *)mountain_script_4, NULL},
            {(Sint16 *)mountain_script_5, NULL},
            {(Sint16 *)mountain_script_6, NULL},
            {(Sint16 *)mountain_script_7, NULL},
            {(Sint16 *)mountain_script_8, (void *)mountain_spanish_runs_8},
            {(Sint16 *)mountain_script_9, (void *)mountain_spanish_runs_9},
            {NULL, (void *)mountain_spanish_runs_10},
            {(Sint16 *)mountain_script_11, (void *)mountain_spanish_runs_11},
            {(Sint16 *)mountain_script_12, (void *)mountain_spanish_runs_12},
            {(Sint16 *)mountain_script_13, (void *)mountain_spanish_runs_13},
            {(Sint16 *)mountain_script_14, (void *)mountain_spanish_runs_14},
            {NULL, (void *)mountain_spanish_runs_15},
            {(Sint16 *)mountain_script_16, (void *)mountain_spanish_runs_16},
            {(Sint16 *)mountain_script_17, (void *)mountain_spanish_runs_17},
            {(Sint16 *)mountain_script_18, (void *)mountain_spanish_runs_18},
        },
        {
            {NULL, NULL},
            {(Sint16 *)mountain_script_1, NULL},
            {(Sint16 *)mountain_script_2, NULL},
            {(Sint16 *)mountain_script_3, NULL},
            {(Sint16 *)mountain_script_4, NULL},
            {(Sint16 *)mountain_script_5, NULL},
            {(Sint16 *)mountain_script_6, NULL},
            {(Sint16 *)mountain_script_7, NULL},
            {(Sint16 *)mountain_script_8, (void *)mountain_german_runs_8},
            {(Sint16 *)mountain_script_9, (void *)mountain_german_runs_9},
            {NULL, (void *)mountain_german_runs_10},
            {(Sint16 *)mountain_script_11, (void *)mountain_german_runs_11},
            {(Sint16 *)mountain_script_12, (void *)mountain_german_runs_12},
            {(Sint16 *)mountain_script_13, (void *)mountain_german_runs_13},
            {(Sint16 *)mountain_script_14, (void *)mountain_german_runs_14},
            {NULL, (void *)mountain_german_runs_15},
            {(Sint16 *)mountain_script_16, (void *)mountain_german_runs_16},
            {(Sint16 *)mountain_script_17, (void *)mountain_german_runs_17},
            {(Sint16 *)mountain_script_18, (void *)mountain_german_runs_18},
        },
};
#endif
