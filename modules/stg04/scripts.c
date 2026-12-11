/* Speed Highway's script table. script_pick runs a row's script for an
 * O HINT or an O TIKAL. the script picks the pages the hint shows */
#include <sg_xpt.h>

#include "event/script.h"
#include "stg04/scripts.h"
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
#define TEXT_15_LENGTH 39
#define TEXT_16_LENGTH 69
#define TEXT_17_LENGTH 29
#define TEXT_18_LENGTH 27
#define TEXT_19_LENGTH 27
#define TEXT_20_LENGTH 53
#define TEXT_21_LENGTH 51
#define TEXT_22_LENGTH 61
#define TEXT_23_LENGTH 35
#define TEXT_24_LENGTH 63
#define TEXT_25_LENGTH 49
#else
#define TEXT_1_LENGTH 51
#define TEXT_2_LENGTH 39
#define TEXT_3_LENGTH 69
#define TEXT_4_LENGTH 29
#define TEXT_5_LENGTH 27
#define TEXT_6_LENGTH 27
#define TEXT_7_LENGTH 53
#define TEXT_8_LENGTH 51
#define TEXT_9_LENGTH 61
#define TEXT_10_LENGTH 35
#define TEXT_11_LENGTH 63
#define TEXT_12_LENGTH 49
#define TEXT_13_LENGTH 64
#define TEXT_14_LENGTH 50
#define TEXT_15_LENGTH 65
#define TEXT_16_LENGTH 47
#define TEXT_17_LENGTH 28
#define TEXT_18_LENGTH 24
#define TEXT_19_LENGTH 34
#define TEXT_20_LENGTH 24
#define TEXT_21_LENGTH 43
#define TEXT_22_LENGTH 31
#define TEXT_23_LENGTH 64
#define TEXT_24_LENGTH 50
#define TEXT_25_LENGTH 41
#define TEXT_26_LENGTH 63
#define TEXT_27_LENGTH 52
#define TEXT_28_LENGTH 54
#define TEXT_29_LENGTH 47
#define TEXT_30_LENGTH 73
#define TEXT_31_LENGTH 41
#define TEXT_32_LENGTH 28
#define TEXT_33_LENGTH 29
#define TEXT_34_LENGTH 45
#define TEXT_35_LENGTH 24
#define TEXT_36_LENGTH 33
#define TEXT_37_LENGTH 38
#define TEXT_38_LENGTH 29
#define TEXT_39_LENGTH 66
#define TEXT_40_LENGTH 60
#define TEXT_41_LENGTH 38
#define TEXT_42_LENGTH 57
#define TEXT_43_LENGTH 49
#define TEXT_44_LENGTH 64
#define TEXT_45_LENGTH 53
#define TEXT_46_LENGTH 67
#define TEXT_47_LENGTH 37
#define TEXT_48_LENGTH 26
#define TEXT_49_LENGTH 25
#define TEXT_50_LENGTH 44
#define TEXT_51_LENGTH 28
#define TEXT_52_LENGTH 34
#define TEXT_53_LENGTH 41
#define TEXT_54_LENGTH 65
#define TEXT_55_LENGTH 54
#define TEXT_56_LENGTH 41
#define TEXT_57_LENGTH 44
#define TEXT_58_LENGTH 50
#define TEXT_59_LENGTH 64
#define TEXT_60_LENGTH 47
#define TEXT_61_LENGTH 70
#define TEXT_62_LENGTH 40
#define TEXT_63_LENGTH 34
#define TEXT_64_LENGTH 30
#define TEXT_65_LENGTH 53
#define TEXT_66_LENGTH 33
#define TEXT_67_LENGTH 36
#define TEXT_68_LENGTH 29
#define TEXT_69_LENGTH 70
#define TEXT_70_LENGTH 52
#define TEXT_71_LENGTH 47
#define TEXT_72_LENGTH 53
#define TEXT_73_LENGTH 50
#endif
#include "stg04/scripts/text.inc"
#include "stg04/scripts/values.inc"

#if REGION <= REGION_JAPAN
/* each row's script, then its runs, where the row has them. a run is the pages
 * one branch picks, ended by a page whose text is null. the scripts' words
 * come from the disc, in their .inc files, and each page's steps in
 * values.inc */
static const struct script_page highway_runs_0[4] = {
    {TEXT_1, VALUE_1},
    {TEXT_2, VALUE_2},
    {TEXT_3, VALUE_3},
    {NULL, 0},
};
static const Sint16 highway_script_1[3] = {
#include "stg04/scripts/highway_script_1.inc"
};
static const Sint16 highway_script_2[3] = {
#include "stg04/scripts/highway_script_2.inc"
};
static const struct script_page highway_runs_2[2] = {
    {TEXT_4, VALUE_4},
    {NULL, 0},
};
static const Sint16 highway_script_3[5] = {
#include "stg04/scripts/highway_script_3.inc"
};
static const struct script_page highway_runs_3[3] = {
    {TEXT_5, VALUE_5},
    {TEXT_6, VALUE_6},
    {NULL, 0},
};
static const Sint16 highway_script_4[18] = {
#include "stg04/scripts/highway_script_4.inc"
};
static const struct script_page highway_runs_4[9] = {
    {TEXT_7, VALUE_7}, {TEXT_8, VALUE_8},   {NULL, 0},
    {TEXT_9, VALUE_9}, {NULL, 0},           {TEXT_10, VALUE_10},
    {NULL, 0},         {TEXT_11, VALUE_11}, {NULL, 0},
};
static const Sint16 highway_script_5[9] = {
#include "stg04/scripts/highway_script_5.inc"
};
static const struct script_page highway_runs_5[4] = {
    {TEXT_12, VALUE_12},
    {NULL, 0},
    {TEXT_13, VALUE_13},
    {NULL, 0},
};
static const Sint16 highway_script_6[10] = {
#include "stg04/scripts/highway_script_6.inc"
};
static const struct script_page highway_runs_6[4] = {
    {TEXT_12, VALUE_14},
    {NULL, 0},
    {TEXT_13, VALUE_15},
    {NULL, 0},
};
static const Sint16 highway_script_7[14] = {
#include "stg04/scripts/highway_script_7.inc"
};
static const struct script_page highway_runs_7[4] = {
    {TEXT_12, VALUE_16},
    {NULL, 0},
    {TEXT_13, VALUE_17},
    {NULL, 0},
};
static const Sint16 highway_script_8[3] = {
#include "stg04/scripts/highway_script_8.inc"
};
static const struct script_page highway_runs_8[3] = {
    {TEXT_14, VALUE_18},
    {TEXT_15, VALUE_19},
    {NULL, 0},
};
static const Sint16 highway_script_9[3] = {
#include "stg04/scripts/highway_script_9.inc"
};
static const struct script_page highway_runs_9[2] = {
    {TEXT_16, VALUE_20},
    {NULL, 0},
};
static const Sint16 highway_script_10[3] = {
#include "stg04/scripts/highway_script_10.inc"
};
static const struct script_page highway_runs_10[2] = {
    {TEXT_17, VALUE_21},
    {NULL, 0},
};
static const Sint16 highway_script_11[3] = {
#include "stg04/scripts/highway_script_11.inc"
};
static const struct script_page highway_runs_11[2] = {
    {TEXT_18, VALUE_22},
    {NULL, 0},
};
static const Sint16 highway_script_12[3] = {
#include "stg04/scripts/highway_script_12.inc"
};
static const struct script_page highway_runs_12[2] = {
    {TEXT_19, VALUE_23},
    {NULL, 0},
};
static const Sint16 highway_script_13[3] = {
#include "stg04/scripts/highway_script_13.inc"
};
static const struct script_page highway_runs_13[2] = {
    {TEXT_20, VALUE_24},
    {NULL, 0},
};
static const Sint16 highway_script_14[3] = {
#include "stg04/scripts/highway_script_14.inc"
};
static const struct script_page highway_runs_14[2] = {
    {TEXT_21, VALUE_25},
    {NULL, 0},
};
static const Sint16 highway_script_15[3] = {
#include "stg04/scripts/highway_script_15.inc"
};
static const struct script_page highway_runs_15[2] = {
    {TEXT_22, VALUE_26},
    {NULL, 0},
};
static const Sint16 highway_script_16[3] = {
#include "stg04/scripts/highway_script_16.inc"
};
static const struct script_page highway_runs_16[2] = {
    {TEXT_23, VALUE_27},
    {NULL, 0},
};
static const Sint16 highway_script_17[3] = {
#include "stg04/scripts/highway_script_17.inc"
};
static const struct script_page highway_runs_17[2] = {
    {TEXT_24, VALUE_28},
    {NULL, 0},
};
static const Sint16 highway_script_18[3] = {
#include "stg04/scripts/highway_script_18.inc"
};
static const struct script_page highway_runs_18[2] = {
    {TEXT_25, VALUE_29},
    {NULL, 0},
};
#else
/* each row's runs of pages in each text language, then each row's
 * script, which the five languages share, then the five tables, as US
 * lays them out. a script's words are the disc's, in its .inc file, and
 * a page's steps are the disc's too, in values.inc */
static const struct script_page highway_japanese_runs_8[3] = {
    {TEXT_1, VALUE_1},
    {TEXT_2, VALUE_2},
    {NULL, 0},
};
static const struct script_page highway_japanese_runs_9[2] = {
    {TEXT_3, VALUE_3},
    {NULL, 0},
};
static const struct script_page highway_japanese_runs_10[2] = {
    {TEXT_4, VALUE_4},
    {NULL, 0},
};
static const struct script_page highway_japanese_runs_11[2] = {
    {TEXT_5, VALUE_5},
    {NULL, 0},
};
static const struct script_page highway_japanese_runs_12[2] = {
    {TEXT_6, VALUE_6},
    {NULL, 0},
};
static const struct script_page highway_japanese_runs_13[2] = {
    {TEXT_7, VALUE_7},
    {NULL, 0},
};
static const struct script_page highway_japanese_runs_14[2] = {
    {TEXT_8, VALUE_8},
    {NULL, 0},
};
static const struct script_page highway_japanese_runs_15[2] = {
    {TEXT_9, VALUE_9},
    {NULL, 0},
};
static const struct script_page highway_japanese_runs_16[2] = {
    {TEXT_10, VALUE_10},
    {NULL, 0},
};
static const struct script_page highway_japanese_runs_17[2] = {
    {TEXT_11, VALUE_11},
    {NULL, 0},
};
static const struct script_page highway_japanese_runs_18[2] = {
    {TEXT_12, VALUE_12},
    {NULL, 0},
};
static const struct script_page highway_english_runs_8[3] = {
    {TEXT_13, VALUE_13},
    {TEXT_14, VALUE_14},
    {NULL, 0},
};
static const struct script_page highway_english_runs_9[3] = {
    {TEXT_15, VALUE_15},
    {TEXT_16, VALUE_16},
    {NULL, 0},
};
static const struct script_page highway_english_runs_10[2] = {
    {TEXT_17, VALUE_17},
    {NULL, 0},
};
static const struct script_page highway_english_runs_11[3] = {
    {TEXT_18, VALUE_18},
    {TEXT_19, VALUE_19},
    {NULL, 0},
};
static const struct script_page highway_english_runs_12[2] = {
    {TEXT_20, VALUE_20},
    {NULL, 0},
};
static const struct script_page highway_english_runs_13[3] = {
    {TEXT_21, VALUE_21},
    {TEXT_22, VALUE_22},
    {NULL, 0},
};
static const struct script_page highway_english_runs_14[2] = {
    {TEXT_23, VALUE_23},
    {NULL, 0},
};
static const struct script_page highway_english_runs_15[2] = {
    {TEXT_24, VALUE_24},
    {NULL, 0},
};
static const struct script_page highway_english_runs_16[2] = {
    {TEXT_25, VALUE_25},
    {NULL, 0},
};
static const struct script_page highway_english_runs_17[2] = {
    {TEXT_26, VALUE_26},
    {NULL, 0},
};
static const struct script_page highway_english_runs_18[2] = {
    {TEXT_27, VALUE_27},
    {NULL, 0},
};
static const struct script_page highway_french_runs_8[3] = {
    {TEXT_28, VALUE_28},
    {TEXT_29, VALUE_29},
    {NULL, 0},
};
static const struct script_page highway_french_runs_9[3] = {
    {TEXT_30, VALUE_30},
    {TEXT_31, VALUE_31},
    {NULL, 0},
};
static const struct script_page highway_french_runs_10[2] = {
    {TEXT_32, VALUE_32},
    {NULL, 0},
};
static const struct script_page highway_french_runs_11[3] = {
    {TEXT_33, VALUE_33},
    {TEXT_34, VALUE_34},
    {NULL, 0},
};
static const struct script_page highway_french_runs_12[2] = {
    {TEXT_35, VALUE_35},
    {NULL, 0},
};
static const struct script_page highway_french_runs_13[4] = {
    {TEXT_36, VALUE_36},
    {TEXT_37, VALUE_37},
    {TEXT_38, VALUE_38},
    {NULL, 0},
};
static const struct script_page highway_french_runs_14[2] = {
    {TEXT_39, VALUE_39},
    {NULL, 0},
};
static const struct script_page highway_french_runs_15[3] = {
    {TEXT_40, VALUE_40},
    {TEXT_40, VALUE_41},
    {NULL, 0},
};
static const struct script_page highway_french_runs_16[2] = {
    {TEXT_41, VALUE_42},
    {NULL, 0},
};
static const struct script_page highway_french_runs_17[2] = {
    {TEXT_42, VALUE_43},
    {NULL, 0},
};
static const struct script_page highway_french_runs_18[2] = {
    {TEXT_43, VALUE_44},
    {NULL, 0},
};
static const struct script_page highway_spanish_runs_8[3] = {
    {TEXT_44, VALUE_45},
    {TEXT_45, VALUE_46},
    {NULL, 0},
};
static const struct script_page highway_spanish_runs_9[3] = {
    {TEXT_46, VALUE_47},
    {TEXT_47, VALUE_48},
    {NULL, 0},
};
static const struct script_page highway_spanish_runs_10[2] = {
    {TEXT_48, VALUE_49},
    {NULL, 0},
};
static const struct script_page highway_spanish_runs_11[3] = {
    {TEXT_49, VALUE_50},
    {TEXT_50, VALUE_51},
    {NULL, 0},
};
static const struct script_page highway_spanish_runs_12[2] = {
    {TEXT_51, VALUE_52},
    {NULL, 0},
};
static const struct script_page highway_spanish_runs_13[3] = {
    {TEXT_52, VALUE_53},
    {TEXT_53, VALUE_54},
    {NULL, 0},
};
static const struct script_page highway_spanish_runs_14[2] = {
    {TEXT_54, VALUE_55},
    {NULL, 0},
};
static const struct script_page highway_spanish_runs_15[2] = {
    {TEXT_55, VALUE_56},
    {NULL, 0},
};
static const struct script_page highway_spanish_runs_16[2] = {
    {TEXT_56, VALUE_57},
    {NULL, 0},
};
static const struct script_page highway_spanish_runs_17[2] = {
    {TEXT_57, VALUE_58},
    {NULL, 0},
};
static const struct script_page highway_spanish_runs_18[2] = {
    {TEXT_58, VALUE_59},
    {NULL, 0},
};
static const struct script_page highway_german_runs_8[3] = {
    {TEXT_59, VALUE_60},
    {TEXT_60, VALUE_61},
    {NULL, 0},
};
static const struct script_page highway_german_runs_9[3] = {
    {TEXT_61, VALUE_62},
    {TEXT_62, VALUE_63},
    {NULL, 0},
};
static const struct script_page highway_german_runs_10[2] = {
    {TEXT_63, VALUE_64},
    {NULL, 0},
};
static const struct script_page highway_german_runs_11[3] = {
    {TEXT_64, VALUE_65},
    {TEXT_65, VALUE_66},
    {NULL, 0},
};
static const struct script_page highway_german_runs_12[2] = {
    {TEXT_66, VALUE_67},
    {NULL, 0},
};
static const struct script_page highway_german_runs_13[3] = {
    {TEXT_67, VALUE_68},
    {TEXT_68, VALUE_69},
    {NULL, 0},
};
static const struct script_page highway_german_runs_14[2] = {
    {TEXT_69, VALUE_70},
    {NULL, 0},
};
static const struct script_page highway_german_runs_15[2] = {
    {TEXT_70, VALUE_71},
    {NULL, 0},
};
static const struct script_page highway_german_runs_16[2] = {
    {TEXT_71, VALUE_72},
    {NULL, 0},
};
static const struct script_page highway_german_runs_17[2] = {
    {TEXT_72, VALUE_73},
    {NULL, 0},
};
static const struct script_page highway_german_runs_18[2] = {
    {TEXT_73, VALUE_74},
    {NULL, 0},
};
static const Sint16 highway_script_1[3] = {
#include "stg04/scripts/highway_script_1.inc"
};
static const Sint16 highway_script_2[3] = {
#include "stg04/scripts/highway_script_2.inc"
};
static const Sint16 highway_script_3[5] = {
#include "stg04/scripts/highway_script_3.inc"
};
static const Sint16 highway_script_4[18] = {
#include "stg04/scripts/highway_script_4.inc"
};
static const Sint16 highway_script_5[9] = {
#include "stg04/scripts/highway_script_5.inc"
};
static const Sint16 highway_script_6[10] = {
#include "stg04/scripts/highway_script_6.inc"
};
static const Sint16 highway_script_7[14] = {
#include "stg04/scripts/highway_script_7.inc"
};
static const Sint16 highway_script_8[3] = {
#include "stg04/scripts/highway_script_8.inc"
};
static const Sint16 highway_script_9[3] = {
#include "stg04/scripts/highway_script_9.inc"
};
static const Sint16 highway_script_10[3] = {
#include "stg04/scripts/highway_script_10.inc"
};
static const Sint16 highway_script_11[3] = {
#include "stg04/scripts/highway_script_11.inc"
};
static const Sint16 highway_script_12[3] = {
#include "stg04/scripts/highway_script_12.inc"
};
static const Sint16 highway_script_13[3] = {
#include "stg04/scripts/highway_script_13.inc"
};
static const Sint16 highway_script_14[3] = {
#include "stg04/scripts/highway_script_14.inc"
};
static const Sint16 highway_script_15[3] = {
#include "stg04/scripts/highway_script_15.inc"
};
static const Sint16 highway_script_16[3] = {
#include "stg04/scripts/highway_script_16.inc"
};
static const Sint16 highway_script_17[3] = {
#include "stg04/scripts/highway_script_17.inc"
};
static const Sint16 highway_script_18[3] = {
#include "stg04/scripts/highway_script_18.inc"
};
#endif

#if REGION <= REGION_JAPAN
const struct script_row highway_script_table[HIGHWAY_SCRIPT_ROWS] = {
    {NULL, (void *)highway_runs_0},
    {(Sint16 *)highway_script_1, NULL},
    {(Sint16 *)highway_script_2, (void *)highway_runs_2},
    {(Sint16 *)highway_script_3, (void *)highway_runs_3},
    {(Sint16 *)highway_script_4, (void *)highway_runs_4},
    {(Sint16 *)highway_script_5, (void *)highway_runs_5},
    {(Sint16 *)highway_script_6, (void *)highway_runs_6},
    {(Sint16 *)highway_script_7, (void *)highway_runs_7},
    {(Sint16 *)highway_script_8, (void *)highway_runs_8},
    {(Sint16 *)highway_script_9, (void *)highway_runs_9},
    {(Sint16 *)highway_script_10, (void *)highway_runs_10},
    {(Sint16 *)highway_script_11, (void *)highway_runs_11},
    {(Sint16 *)highway_script_12, (void *)highway_runs_12},
    {(Sint16 *)highway_script_13, (void *)highway_runs_13},
    {(Sint16 *)highway_script_14, (void *)highway_runs_14},
    {(Sint16 *)highway_script_15, (void *)highway_runs_15},
    {(Sint16 *)highway_script_16, (void *)highway_runs_16},
    {(Sint16 *)highway_script_17, (void *)highway_runs_17},
    {(Sint16 *)highway_script_18, (void *)highway_runs_18},
};
#else
/* 1ST_READ.BIN's stage_scripts names each language's table for the stage */
const struct script_row
    highway_script_table[TEXT_LANGUAGES][HIGHWAY_SCRIPT_ROWS] = {
        {
            {NULL, NULL},
            {(Sint16 *)highway_script_1, NULL},
            {(Sint16 *)highway_script_2, NULL},
            {(Sint16 *)highway_script_3, NULL},
            {(Sint16 *)highway_script_4, NULL},
            {(Sint16 *)highway_script_5, NULL},
            {(Sint16 *)highway_script_6, NULL},
            {(Sint16 *)highway_script_7, NULL},
            {(Sint16 *)highway_script_8, (void *)highway_japanese_runs_8},
            {(Sint16 *)highway_script_9, (void *)highway_japanese_runs_9},
            {(Sint16 *)highway_script_10, (void *)highway_japanese_runs_10},
            {(Sint16 *)highway_script_11, (void *)highway_japanese_runs_11},
            {(Sint16 *)highway_script_12, (void *)highway_japanese_runs_12},
            {(Sint16 *)highway_script_13, (void *)highway_japanese_runs_13},
            {(Sint16 *)highway_script_14, (void *)highway_japanese_runs_14},
            {(Sint16 *)highway_script_15, (void *)highway_japanese_runs_15},
            {(Sint16 *)highway_script_16, (void *)highway_japanese_runs_16},
            {(Sint16 *)highway_script_17, (void *)highway_japanese_runs_17},
            {(Sint16 *)highway_script_18, (void *)highway_japanese_runs_18},
        },
        {
            {NULL, NULL},
            {(Sint16 *)highway_script_1, NULL},
            {(Sint16 *)highway_script_2, NULL},
            {(Sint16 *)highway_script_3, NULL},
            {(Sint16 *)highway_script_4, NULL},
            {(Sint16 *)highway_script_5, NULL},
            {(Sint16 *)highway_script_6, NULL},
            {(Sint16 *)highway_script_7, NULL},
            {(Sint16 *)highway_script_8, (void *)highway_english_runs_8},
            {(Sint16 *)highway_script_9, (void *)highway_english_runs_9},
            {(Sint16 *)highway_script_10, (void *)highway_english_runs_10},
            {(Sint16 *)highway_script_11, (void *)highway_english_runs_11},
            {(Sint16 *)highway_script_12, (void *)highway_english_runs_12},
            {(Sint16 *)highway_script_13, (void *)highway_english_runs_13},
            {(Sint16 *)highway_script_14, (void *)highway_english_runs_14},
            {(Sint16 *)highway_script_15, (void *)highway_english_runs_15},
            {(Sint16 *)highway_script_16, (void *)highway_english_runs_16},
            {(Sint16 *)highway_script_17, (void *)highway_english_runs_17},
            {(Sint16 *)highway_script_18, (void *)highway_english_runs_18},
        },
        {
            {NULL, NULL},
            {(Sint16 *)highway_script_1, NULL},
            {(Sint16 *)highway_script_2, NULL},
            {(Sint16 *)highway_script_3, NULL},
            {(Sint16 *)highway_script_4, NULL},
            {(Sint16 *)highway_script_5, NULL},
            {(Sint16 *)highway_script_6, NULL},
            {(Sint16 *)highway_script_7, NULL},
            {(Sint16 *)highway_script_8, (void *)highway_french_runs_8},
            {(Sint16 *)highway_script_9, (void *)highway_french_runs_9},
            {(Sint16 *)highway_script_10, (void *)highway_french_runs_10},
            {(Sint16 *)highway_script_11, (void *)highway_french_runs_11},
            {(Sint16 *)highway_script_12, (void *)highway_french_runs_12},
            {(Sint16 *)highway_script_13, (void *)highway_french_runs_13},
            {(Sint16 *)highway_script_14, (void *)highway_french_runs_14},
            {(Sint16 *)highway_script_15, (void *)highway_french_runs_15},
            {(Sint16 *)highway_script_16, (void *)highway_french_runs_16},
            {(Sint16 *)highway_script_17, (void *)highway_french_runs_17},
            {(Sint16 *)highway_script_18, (void *)highway_french_runs_18},
        },
        {
            {NULL, NULL},
            {(Sint16 *)highway_script_1, NULL},
            {(Sint16 *)highway_script_2, NULL},
            {(Sint16 *)highway_script_3, NULL},
            {(Sint16 *)highway_script_4, NULL},
            {(Sint16 *)highway_script_5, NULL},
            {(Sint16 *)highway_script_6, NULL},
            {(Sint16 *)highway_script_7, NULL},
            {(Sint16 *)highway_script_8, (void *)highway_spanish_runs_8},
            {(Sint16 *)highway_script_9, (void *)highway_spanish_runs_9},
            {(Sint16 *)highway_script_10, (void *)highway_spanish_runs_10},
            {(Sint16 *)highway_script_11, (void *)highway_spanish_runs_11},
            {(Sint16 *)highway_script_12, (void *)highway_spanish_runs_12},
            {(Sint16 *)highway_script_13, (void *)highway_spanish_runs_13},
            {(Sint16 *)highway_script_14, (void *)highway_spanish_runs_14},
            {(Sint16 *)highway_script_15, (void *)highway_spanish_runs_15},
            {(Sint16 *)highway_script_16, (void *)highway_spanish_runs_16},
            {(Sint16 *)highway_script_17, (void *)highway_spanish_runs_17},
            {(Sint16 *)highway_script_18, (void *)highway_spanish_runs_18},
        },
        {
            {NULL, NULL},
            {(Sint16 *)highway_script_1, NULL},
            {(Sint16 *)highway_script_2, NULL},
            {(Sint16 *)highway_script_3, NULL},
            {(Sint16 *)highway_script_4, NULL},
            {(Sint16 *)highway_script_5, NULL},
            {(Sint16 *)highway_script_6, NULL},
            {(Sint16 *)highway_script_7, NULL},
            {(Sint16 *)highway_script_8, (void *)highway_german_runs_8},
            {(Sint16 *)highway_script_9, (void *)highway_german_runs_9},
            {(Sint16 *)highway_script_10, (void *)highway_german_runs_10},
            {(Sint16 *)highway_script_11, (void *)highway_german_runs_11},
            {(Sint16 *)highway_script_12, (void *)highway_german_runs_12},
            {(Sint16 *)highway_script_13, (void *)highway_german_runs_13},
            {(Sint16 *)highway_script_14, (void *)highway_german_runs_14},
            {(Sint16 *)highway_script_15, (void *)highway_german_runs_15},
            {(Sint16 *)highway_script_16, (void *)highway_german_runs_16},
            {(Sint16 *)highway_script_17, (void *)highway_german_runs_17},
            {(Sint16 *)highway_script_18, (void *)highway_german_runs_18},
        },
};
#endif
