/* the stage's hint rows, which script_pick runs */
#include <sg_xpt.h>

#include "event/script.h"
#include "stg10/scripts.h"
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
#define TEXT_14_LENGTH 37
#define TEXT_15_LENGTH 33
#define TEXT_16_LENGTH 29
#define TEXT_17_LENGTH 31
#define TEXT_18_LENGTH 55
#define TEXT_19_LENGTH 59
#define TEXT_20_LENGTH 59
#define TEXT_21_LENGTH 47
#define TEXT_22_LENGTH 67
#define TEXT_23_LENGTH 59
#else
#define TEXT_1_LENGTH 37
#define TEXT_2_LENGTH 33
#define TEXT_3_LENGTH 29
#define TEXT_4_LENGTH 31
#define TEXT_5_LENGTH 55
#define TEXT_6_LENGTH 59
#define TEXT_7_LENGTH 59
#define TEXT_8_LENGTH 47
#define TEXT_9_LENGTH 67
#define TEXT_10_LENGTH 59
#define TEXT_11_LENGTH 43
#define TEXT_12_LENGTH 37
#define TEXT_13_LENGTH 37
#define TEXT_14_LENGTH 31
#define TEXT_15_LENGTH 55
#define TEXT_16_LENGTH 41
#define TEXT_17_LENGTH 43
#define TEXT_18_LENGTH 47
#define TEXT_19_LENGTH 32
#define TEXT_20_LENGTH 59
#define TEXT_21_LENGTH 55
#define TEXT_22_LENGTH 65
#define TEXT_23_LENGTH 50
#define TEXT_24_LENGTH 45
#define TEXT_25_LENGTH 32
#define TEXT_26_LENGTH 29
#define TEXT_27_LENGTH 40
#define TEXT_28_LENGTH 41
#define TEXT_29_LENGTH 35
#define TEXT_30_LENGTH 48
#define TEXT_31_LENGTH 29
#define TEXT_32_LENGTH 49
#define TEXT_33_LENGTH 74
#define TEXT_34_LENGTH 63
#define TEXT_35_LENGTH 48
#define TEXT_36_LENGTH 43
#define TEXT_37_LENGTH 37
#define TEXT_38_LENGTH 22
#define TEXT_39_LENGTH 52
#define TEXT_40_LENGTH 37
#define TEXT_41_LENGTH 48
#define TEXT_42_LENGTH 51
#define TEXT_43_LENGTH 34
#define TEXT_44_LENGTH 49
#define TEXT_45_LENGTH 64
#define TEXT_46_LENGTH 56
#define TEXT_47_LENGTH 50
#define TEXT_48_LENGTH 40
#define TEXT_49_LENGTH 33
#define TEXT_50_LENGTH 38
#define TEXT_51_LENGTH 41
#define TEXT_52_LENGTH 40
#define TEXT_53_LENGTH 49
#define TEXT_54_LENGTH 53
#define TEXT_55_LENGTH 26
#define TEXT_56_LENGTH 53
#define TEXT_57_LENGTH 75
#define TEXT_58_LENGTH 64
#endif
#include "stg10/scripts/text.inc"
#include "stg10/scripts/values.inc"

#if REGION <= REGION_JAPAN
static const struct script_page final_runs_0[4] = {
    {TEXT_1, VALUE_1},
    {TEXT_2, VALUE_2},
    {TEXT_3, VALUE_3},
    {NULL, 0},
};
static const Sint16 final_script_1[3] = {
#include "stg10/scripts/final_script_1.inc"
};
static const Sint16 final_script_2[3] = {
#include "stg10/scripts/final_script_2.inc"
};
static const struct script_page final_runs_1[2] = {
    {TEXT_4, VALUE_4},
    {NULL, 0},
};
static const Sint16 final_script_3[5] = {
#include "stg10/scripts/final_script_3.inc"
};
static const struct script_page final_runs_3[3] = {
    {TEXT_5, VALUE_5},
    {TEXT_6, VALUE_6},
    {NULL, 0},
};
static const Sint16 final_script_4[18] = {
#include "stg10/scripts/final_script_4.inc"
};
static const struct script_page final_runs_4[9] = {
    {TEXT_7, VALUE_7}, {TEXT_8, VALUE_8},   {NULL, 0},
    {TEXT_9, VALUE_9}, {NULL, 0},           {TEXT_10, VALUE_10},
    {NULL, 0},         {TEXT_11, VALUE_11}, {NULL, 0},
};
static const Sint16 final_script_5[9] = {
#include "stg10/scripts/final_script_5.inc"
};
static const struct script_page final_runs_5[4] = {
    {TEXT_12, VALUE_12},
    {NULL, 0},
    {TEXT_13, VALUE_13},
    {NULL, 0},
};
static const Sint16 final_script_6[10] = {
#include "stg10/scripts/final_script_6.inc"
};
static const struct script_page final_runs_6[4] = {
    {TEXT_12, VALUE_14},
    {NULL, 0},
    {TEXT_13, VALUE_15},
    {NULL, 0},
};
static const Sint16 final_script_7[14] = {
#include "stg10/scripts/final_script_7.inc"
};
static const struct script_page final_runs_7[4] = {
    {TEXT_12, VALUE_16},
    {NULL, 0},
    {TEXT_13, VALUE_17},
    {NULL, 0},
};
static const Sint16 final_script_9[3] = {
#include "stg10/scripts/final_script_9.inc"
};
static const struct script_page final_runs_9[3] = {
    {TEXT_14, VALUE_18},
    {TEXT_15, VALUE_19},
    {NULL, 0},
};
static const Sint16 final_script_10[3] = {
#include "stg10/scripts/final_script_10.inc"
};
static const struct script_page final_runs_10[3] = {
    {TEXT_16, VALUE_20},
    {TEXT_17, VALUE_21},
    {NULL, 0},
};
static const Sint16 final_script_11[3] = {
#include "stg10/scripts/final_script_11.inc"
};
static const struct script_page final_runs_11[3] = {
    {TEXT_18, VALUE_22},
    {TEXT_19, VALUE_23},
    {NULL, 0},
};
static const Sint16 final_script_12[3] = {
#include "stg10/scripts/final_script_12.inc"
};
static const struct script_page final_runs_12[2] = {
    {TEXT_20, VALUE_24},
    {NULL, 0},
};
static const Sint16 final_script_13[3] = {
#include "stg10/scripts/final_script_13.inc"
};
static const struct script_page final_runs_13[2] = {
    {TEXT_21, VALUE_25},
    {NULL, 0},
};
static const Sint16 final_script_14[3] = {
#include "stg10/scripts/final_script_14.inc"
};
static const struct script_page final_runs_14[2] = {
    {TEXT_22, VALUE_26},
    {NULL, 0},
};
static const Sint16 final_script_15[3] = {
#include "stg10/scripts/final_script_15.inc"
};
static const struct script_page final_runs_15[2] = {
    {TEXT_23, VALUE_27},
    {NULL, 0},
};
#else
/* each row's runs of pages in each text language, then each row's
 * script, which the five languages share, then the five tables, as US
 * lays them out. a script's words are the disc's, in its .inc file, and
 * a page's steps are the disc's too, in values.inc */
static const struct script_page final_japanese_runs_9[3] = {
    {TEXT_1, VALUE_1},
    {TEXT_2, VALUE_2},
    {NULL, 0},
};
static const struct script_page final_japanese_runs_10[3] = {
    {TEXT_3, VALUE_3},
    {TEXT_4, VALUE_4},
    {NULL, 0},
};
static const struct script_page final_japanese_runs_11[3] = {
    {TEXT_5, VALUE_5},
    {TEXT_6, VALUE_6},
    {NULL, 0},
};
static const struct script_page final_japanese_runs_12[2] = {
    {TEXT_7, VALUE_7},
    {NULL, 0},
};
static const struct script_page final_japanese_runs_13[2] = {
    {TEXT_8, VALUE_8},
    {NULL, 0},
};
static const struct script_page final_japanese_runs_14[2] = {
    {TEXT_9, VALUE_9},
    {NULL, 0},
};
static const struct script_page final_japanese_runs_15[2] = {
    {TEXT_10, VALUE_10},
    {NULL, 0},
};
static const struct script_page final_english_runs_9[3] = {
    {TEXT_11, VALUE_11},
    {TEXT_12, VALUE_12},
    {NULL, 0},
};
static const struct script_page final_english_runs_10[3] = {
    {TEXT_13, VALUE_13},
    {TEXT_14, VALUE_14},
    {NULL, 0},
};
static const struct script_page final_english_runs_11[4] = {
    {TEXT_15, VALUE_15},
    {TEXT_16, VALUE_16},
    {TEXT_17, VALUE_17},
    {NULL, 0},
};
static const struct script_page final_english_runs_12[3] = {
    {TEXT_18, VALUE_18},
    {TEXT_19, VALUE_19},
    {NULL, 0},
};
static const struct script_page final_english_runs_13[2] = {
    {TEXT_20, VALUE_20},
    {NULL, 0},
};
static const struct script_page final_english_runs_14[2] = {
    {TEXT_21, VALUE_21},
    {NULL, 0},
};
static const struct script_page final_english_runs_15[2] = {
    {TEXT_22, VALUE_22},
    {NULL, 0},
};
static const struct script_page final_french_runs_9[3] = {
    {TEXT_23, VALUE_23},
    {TEXT_24, VALUE_24},
    {NULL, 0},
};
static const struct script_page final_french_runs_10[3] = {
    {TEXT_25, VALUE_25},
    {TEXT_26, VALUE_26},
    {NULL, 0},
};
static const struct script_page final_french_runs_11[4] = {
    {TEXT_27, VALUE_27},
    {TEXT_28, VALUE_28},
    {TEXT_29, VALUE_29},
    {NULL, 0},
};
static const struct script_page final_french_runs_12[3] = {
    {TEXT_30, VALUE_30},
    {TEXT_31, VALUE_31},
    {NULL, 0},
};
static const struct script_page final_french_runs_13[2] = {
    {TEXT_32, VALUE_32},
    {NULL, 0},
};
static const struct script_page final_french_runs_14[2] = {
    {TEXT_33, VALUE_33},
    {NULL, 0},
};
static const struct script_page final_french_runs_15[2] = {
    {TEXT_34, VALUE_34},
    {NULL, 0},
};
static const struct script_page final_spanish_runs_9[3] = {
    {TEXT_35, VALUE_35},
    {TEXT_36, VALUE_36},
    {NULL, 0},
};
static const struct script_page final_spanish_runs_10[3] = {
    {TEXT_37, VALUE_37},
    {TEXT_38, VALUE_38},
    {NULL, 0},
};
static const struct script_page final_spanish_runs_11[4] = {
    {TEXT_39, VALUE_39},
    {TEXT_40, VALUE_40},
    {TEXT_41, VALUE_41},
    {NULL, 0},
};
static const struct script_page final_spanish_runs_12[3] = {
    {TEXT_42, VALUE_42},
    {TEXT_43, VALUE_43},
    {NULL, 0},
};
static const struct script_page final_spanish_runs_13[2] = {
    {TEXT_44, VALUE_44},
    {NULL, 0},
};
static const struct script_page final_spanish_runs_14[2] = {
    {TEXT_45, VALUE_45},
    {NULL, 0},
};
static const struct script_page final_spanish_runs_15[2] = {
    {TEXT_46, VALUE_46},
    {NULL, 0},
};
static const struct script_page final_german_runs_9[3] = {
    {TEXT_47, VALUE_47},
    {TEXT_48, VALUE_48},
    {NULL, 0},
};
static const struct script_page final_german_runs_10[3] = {
    {TEXT_49, VALUE_49},
    {TEXT_50, VALUE_50},
    {NULL, 0},
};
static const struct script_page final_german_runs_11[4] = {
    {TEXT_51, VALUE_51},
    {TEXT_52, VALUE_52},
    {TEXT_53, VALUE_53},
    {NULL, 0},
};
static const struct script_page final_german_runs_12[3] = {
    {TEXT_54, VALUE_54},
    {TEXT_55, VALUE_55},
    {NULL, 0},
};
static const struct script_page final_german_runs_13[2] = {
    {TEXT_56, VALUE_56},
    {NULL, 0},
};
static const struct script_page final_german_runs_14[2] = {
    {TEXT_57, VALUE_57},
    {NULL, 0},
};
static const struct script_page final_german_runs_15[2] = {
    {TEXT_58, VALUE_58},
    {NULL, 0},
};
static const Sint16 final_script_1[3] = {
#include "stg10/scripts/final_script_1.inc"
};
static const Sint16 final_script_2[3] = {
#include "stg10/scripts/final_script_2.inc"
};
static const Sint16 final_script_3[5] = {
#include "stg10/scripts/final_script_3.inc"
};
static const Sint16 final_script_4[18] = {
#include "stg10/scripts/final_script_4.inc"
};
static const Sint16 final_script_5[9] = {
#include "stg10/scripts/final_script_5.inc"
};
static const Sint16 final_script_6[10] = {
#include "stg10/scripts/final_script_6.inc"
};
static const Sint16 final_script_7[14] = {
#include "stg10/scripts/final_script_7.inc"
};
static const Sint16 final_script_9[3] = {
#include "stg10/scripts/final_script_9.inc"
};
static const Sint16 final_script_10[3] = {
#include "stg10/scripts/final_script_10.inc"
};
static const Sint16 final_script_11[3] = {
#include "stg10/scripts/final_script_11.inc"
};
static const Sint16 final_script_12[3] = {
#include "stg10/scripts/final_script_12.inc"
};
static const Sint16 final_script_13[3] = {
#include "stg10/scripts/final_script_13.inc"
};
static const Sint16 final_script_14[3] = {
#include "stg10/scripts/final_script_14.inc"
};
static const Sint16 final_script_15[3] = {
#include "stg10/scripts/final_script_15.inc"
};
#endif

#if REGION <= REGION_JAPAN
/* 1ST_READ.BIN's stage_scripts names it for the stage */
const struct script_row final_script_table[FINAL_SCRIPT_ROWS] = {
    {NULL, (void *)final_runs_0},
    {(Sint16 *)final_script_1, (void *)final_runs_1},
    {(Sint16 *)final_script_2, (void *)final_runs_1},
    {(Sint16 *)final_script_3, (void *)final_runs_3},
    {(Sint16 *)final_script_4, (void *)final_runs_4},
    {(Sint16 *)final_script_5, (void *)final_runs_5},
    {(Sint16 *)final_script_6, (void *)final_runs_6},
    {(Sint16 *)final_script_7, (void *)final_runs_7},
    {NULL, NULL},
    {(Sint16 *)final_script_9, (void *)final_runs_9},
    {(Sint16 *)final_script_10, (void *)final_runs_10},
    {(Sint16 *)final_script_11, (void *)final_runs_11},
    {(Sint16 *)final_script_12, (void *)final_runs_12},
    {(Sint16 *)final_script_13, (void *)final_runs_13},
    {(Sint16 *)final_script_14, (void *)final_runs_14},
    {(Sint16 *)final_script_15, (void *)final_runs_15},
};
#else
/* 1ST_READ.BIN's stage_scripts names each language's table for the stage */
const struct script_row final_script_table[TEXT_LANGUAGES][FINAL_SCRIPT_ROWS] =
    {
        {
            {NULL, NULL},
            {(Sint16 *)final_script_1, NULL},
            {(Sint16 *)final_script_2, NULL},
            {(Sint16 *)final_script_3, NULL},
            {(Sint16 *)final_script_4, NULL},
            {(Sint16 *)final_script_5, NULL},
            {(Sint16 *)final_script_6, NULL},
            {(Sint16 *)final_script_7, NULL},
            {NULL, NULL},
            {(Sint16 *)final_script_9, (void *)final_japanese_runs_9},
            {(Sint16 *)final_script_10, (void *)final_japanese_runs_10},
            {(Sint16 *)final_script_11, (void *)final_japanese_runs_11},
            {(Sint16 *)final_script_12, (void *)final_japanese_runs_12},
            {(Sint16 *)final_script_13, (void *)final_japanese_runs_13},
            {(Sint16 *)final_script_14, (void *)final_japanese_runs_14},
            {(Sint16 *)final_script_15, (void *)final_japanese_runs_15},
        },
        {
            {NULL, NULL},
            {(Sint16 *)final_script_1, NULL},
            {(Sint16 *)final_script_2, NULL},
            {(Sint16 *)final_script_3, NULL},
            {(Sint16 *)final_script_4, NULL},
            {(Sint16 *)final_script_5, NULL},
            {(Sint16 *)final_script_6, NULL},
            {(Sint16 *)final_script_7, NULL},
            {NULL, NULL},
            {(Sint16 *)final_script_9, (void *)final_english_runs_9},
            {(Sint16 *)final_script_10, (void *)final_english_runs_10},
            {(Sint16 *)final_script_11, (void *)final_english_runs_11},
            {(Sint16 *)final_script_12, (void *)final_english_runs_12},
            {(Sint16 *)final_script_13, (void *)final_english_runs_13},
            {(Sint16 *)final_script_14, (void *)final_english_runs_14},
            {(Sint16 *)final_script_15, (void *)final_english_runs_15},
        },
        {
            {NULL, NULL},
            {(Sint16 *)final_script_1, NULL},
            {(Sint16 *)final_script_2, NULL},
            {(Sint16 *)final_script_3, NULL},
            {(Sint16 *)final_script_4, NULL},
            {(Sint16 *)final_script_5, NULL},
            {(Sint16 *)final_script_6, NULL},
            {(Sint16 *)final_script_7, NULL},
            {NULL, NULL},
            {(Sint16 *)final_script_9, (void *)final_french_runs_9},
            {(Sint16 *)final_script_10, (void *)final_french_runs_10},
            {(Sint16 *)final_script_11, (void *)final_french_runs_11},
            {(Sint16 *)final_script_12, (void *)final_french_runs_12},
            {(Sint16 *)final_script_13, (void *)final_french_runs_13},
            {(Sint16 *)final_script_14, (void *)final_french_runs_14},
            {(Sint16 *)final_script_15, (void *)final_french_runs_15},
        },
        {
            {NULL, NULL},
            {(Sint16 *)final_script_1, NULL},
            {(Sint16 *)final_script_2, NULL},
            {(Sint16 *)final_script_3, NULL},
            {(Sint16 *)final_script_4, NULL},
            {(Sint16 *)final_script_5, NULL},
            {(Sint16 *)final_script_6, NULL},
            {(Sint16 *)final_script_7, NULL},
            {NULL, NULL},
            {(Sint16 *)final_script_9, (void *)final_spanish_runs_9},
            {(Sint16 *)final_script_10, (void *)final_spanish_runs_10},
            {(Sint16 *)final_script_11, (void *)final_spanish_runs_11},
            {(Sint16 *)final_script_12, (void *)final_spanish_runs_12},
            {(Sint16 *)final_script_13, (void *)final_spanish_runs_13},
            {(Sint16 *)final_script_14, (void *)final_spanish_runs_14},
            {(Sint16 *)final_script_15, (void *)final_spanish_runs_15},
        },
        {
            {NULL, NULL},
            {(Sint16 *)final_script_1, NULL},
            {(Sint16 *)final_script_2, NULL},
            {(Sint16 *)final_script_3, NULL},
            {(Sint16 *)final_script_4, NULL},
            {(Sint16 *)final_script_5, NULL},
            {(Sint16 *)final_script_6, NULL},
            {(Sint16 *)final_script_7, NULL},
            {NULL, NULL},
            {(Sint16 *)final_script_9, (void *)final_german_runs_9},
            {(Sint16 *)final_script_10, (void *)final_german_runs_10},
            {(Sint16 *)final_script_11, (void *)final_german_runs_11},
            {(Sint16 *)final_script_12, (void *)final_german_runs_12},
            {(Sint16 *)final_script_13, (void *)final_german_runs_13},
            {(Sint16 *)final_script_14, (void *)final_german_runs_14},
            {(Sint16 *)final_script_15, (void *)final_german_runs_15},
        },
};
#endif
