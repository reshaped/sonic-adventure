/* Sky Deck's script table. script_pick runs a row's script for an O HINT or
 * O TIKAL. the script picks the pages the hint shows */
#include <sg_xpt.h>

#include "event/script.h"
#if REGION > REGION_JAPAN
#include "system/language.h"
#endif
#include "stg06/scripts.h"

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
#define TEXT_14_LENGTH 37
#define TEXT_15_LENGTH 56
#define TEXT_16_LENGTH 21
#define TEXT_17_LENGTH 54
#define TEXT_18_LENGTH 72
#define TEXT_19_LENGTH 52
#define TEXT_20_LENGTH 13
#define TEXT_21_LENGTH 33
#define TEXT_22_LENGTH 27
#define TEXT_23_LENGTH 60
#define TEXT_24_LENGTH 42
#define TEXT_25_LENGTH 42
#define TEXT_26_LENGTH 33
#define TEXT_27_LENGTH 15
#define TEXT_28_LENGTH 42
#define TEXT_29_LENGTH 42
#else
#define TEXT_1_LENGTH 37
#define TEXT_2_LENGTH 56
#define TEXT_3_LENGTH 21
#define TEXT_4_LENGTH 54
#define TEXT_5_LENGTH 72
#define TEXT_6_LENGTH 55
#define TEXT_7_LENGTH 13
#define TEXT_8_LENGTH 33
#define TEXT_9_LENGTH 27
#define TEXT_10_LENGTH 61
#define TEXT_11_LENGTH 42
#define TEXT_12_LENGTH 42
#define TEXT_13_LENGTH 33
#define TEXT_14_LENGTH 15
#define TEXT_15_LENGTH 42
#define TEXT_16_LENGTH 42
#define TEXT_17_LENGTH 39
#define TEXT_18_LENGTH 53
#define TEXT_19_LENGTH 50
#define TEXT_20_LENGTH 31
#define TEXT_21_LENGTH 58
#define TEXT_22_LENGTH 60
#define TEXT_23_LENGTH 10
#define TEXT_24_LENGTH 43
#define TEXT_25_LENGTH 29
#define TEXT_26_LENGTH 62
#define TEXT_27_LENGTH 64
#define TEXT_28_LENGTH 42
#define TEXT_29_LENGTH 36
#define TEXT_30_LENGTH 31
#define TEXT_31_LENGTH 32
#define TEXT_32_LENGTH 35
#define TEXT_33_LENGTH 23
#define TEXT_34_LENGTH 53
#define TEXT_35_LENGTH 50
#define TEXT_36_LENGTH 36
#define TEXT_37_LENGTH 56
#define TEXT_38_LENGTH 48
#define TEXT_39_LENGTH 9
#define TEXT_40_LENGTH 42
#define TEXT_41_LENGTH 30
#define TEXT_42_LENGTH 66
#define TEXT_43_LENGTH 12
#define TEXT_44_LENGTH 63
#define TEXT_45_LENGTH 47
#define TEXT_46_LENGTH 48
#define TEXT_47_LENGTH 31
#define TEXT_48_LENGTH 33
#define TEXT_49_LENGTH 39
#define TEXT_50_LENGTH 58
#define TEXT_51_LENGTH 54
#define TEXT_52_LENGTH 41
#define TEXT_53_LENGTH 29
#define TEXT_54_LENGTH 71
#define TEXT_55_LENGTH 70
#define TEXT_56_LENGTH 15
#define TEXT_57_LENGTH 39
#define TEXT_58_LENGTH 31
#define TEXT_59_LENGTH 74
#define TEXT_60_LENGTH 69
#define TEXT_61_LENGTH 42
#define TEXT_62_LENGTH 51
#define TEXT_63_LENGTH 38
#define TEXT_64_LENGTH 35
#define TEXT_65_LENGTH 35
#define TEXT_66_LENGTH 43
#define TEXT_67_LENGTH 58
#define TEXT_68_LENGTH 68
#define TEXT_69_LENGTH 32
#define TEXT_70_LENGTH 45
#define TEXT_71_LENGTH 59
#define TEXT_72_LENGTH 8
#define TEXT_73_LENGTH 57
#define TEXT_74_LENGTH 35
#define TEXT_75_LENGTH 64
#define TEXT_76_LENGTH 63
#define TEXT_77_LENGTH 41
#define TEXT_78_LENGTH 10
#define TEXT_79_LENGTH 57
#define TEXT_80_LENGTH 37
#define TEXT_81_LENGTH 38
#define TEXT_82_LENGTH 49
#endif
#include "stg06/scripts/text.inc"
#include "stg06/scripts/values.inc"

#if REGION <= REGION_JAPAN
/* each row's script, then its runs, in row order. a script's words are the
 * disc's, in its .inc file. a page's steps are the disc's too, in values.inc */
static const struct script_page sky_deck_runs_0[4] = {
    {TEXT_1, VALUE_1},
    {TEXT_2, VALUE_2},
    {TEXT_3, VALUE_3},
    {NULL, 0},
};
static const Sint16 sky_deck_script_1[3] = {
#include "stg06/scripts/sky_deck_script_1.inc"
};
static const Sint16 sky_deck_script_2[3] = {
#include "stg06/scripts/sky_deck_script_2.inc"
};
static const struct script_page sky_deck_runs_2[2] = {
    {TEXT_4, VALUE_4},
    {NULL, 0},
};
static const Sint16 sky_deck_script_3[5] = {
#include "stg06/scripts/sky_deck_script_3.inc"
};
static const struct script_page sky_deck_runs_3[3] = {
    {TEXT_5, VALUE_5},
    {TEXT_6, VALUE_6},
    {NULL, 0},
};
static const Sint16 sky_deck_script_4[18] = {
#include "stg06/scripts/sky_deck_script_4.inc"
};
static const struct script_page sky_deck_runs_4[9] = {
    {TEXT_7, VALUE_7}, {TEXT_8, VALUE_8},   {NULL, 0},
    {TEXT_9, VALUE_9}, {NULL, 0},           {TEXT_10, VALUE_10},
    {NULL, 0},         {TEXT_11, VALUE_11}, {NULL, 0},
};
static const Sint16 sky_deck_script_5[9] = {
#include "stg06/scripts/sky_deck_script_5.inc"
};
static const struct script_page sky_deck_runs_5[4] = {
    {TEXT_12, VALUE_12},
    {NULL, 0},
    {TEXT_13, VALUE_13},
    {NULL, 0},
};
static const Sint16 sky_deck_script_6[10] = {
#include "stg06/scripts/sky_deck_script_6.inc"
};
static const struct script_page sky_deck_runs_6[4] = {
    {TEXT_12, VALUE_14},
    {NULL, 0},
    {TEXT_13, VALUE_15},
    {NULL, 0},
};
static const Sint16 sky_deck_script_7[14] = {
#include "stg06/scripts/sky_deck_script_7.inc"
};
static const struct script_page sky_deck_runs_7[4] = {
    {TEXT_12, VALUE_16},
    {NULL, 0},
    {TEXT_13, VALUE_17},
    {NULL, 0},
};
static const Sint16 sky_deck_script_8[3] = {
#include "stg06/scripts/sky_deck_script_8.inc"
};
static const struct script_page sky_deck_runs_8[3] = {
    {TEXT_14, VALUE_18},
    {TEXT_15, VALUE_19},
    {NULL, 0},
};
static const Sint16 sky_deck_script_9[3] = {
#include "stg06/scripts/sky_deck_script_9.inc"
};
static const struct script_page sky_deck_runs_9[3] = {
    {TEXT_16, VALUE_20},
    {TEXT_17, VALUE_21},
    {NULL, 0},
};
static const Sint16 sky_deck_script_10[3] = {
#include "stg06/scripts/sky_deck_script_10.inc"
};
static const struct script_page sky_deck_runs_10[2] = {
    {TEXT_18, VALUE_22},
    {NULL, 0},
};
static const Sint16 sky_deck_script_11[3] = {
#include "stg06/scripts/sky_deck_script_11.inc"
};
static const struct script_page sky_deck_runs_11[2] = {
    {TEXT_19, VALUE_23},
    {NULL, 0},
};
static const struct script_page sky_deck_runs_12[5] = {
    {TEXT_20, VALUE_24}, {TEXT_21, VALUE_25}, {TEXT_22, VALUE_26},
    {TEXT_23, VALUE_27}, {NULL, 0},
};
static const struct script_page sky_deck_runs_13[4] = {
    {TEXT_20, VALUE_28},
    {TEXT_24, VALUE_29},
    {TEXT_25, VALUE_30},
    {NULL, 0},
};
static const struct script_page sky_deck_runs_14[4] = {
    {TEXT_20, VALUE_31},
    {TEXT_26, VALUE_32},
    {TEXT_27, VALUE_33},
    {NULL, 0},
};
static const struct script_page sky_deck_runs_15[4] = {
    {TEXT_20, VALUE_34},
    {TEXT_28, VALUE_35},
    {TEXT_29, VALUE_36},
    {NULL, 0},
};
#else
/* each row's runs of pages in each text language, then each row's
 * script, which the five languages share, then the five tables, as US
 * lays them out. a script's words are the disc's, in its .inc file, and
 * a page's steps are the disc's too, in values.inc */
static const struct script_page sky_deck_japanese_runs_8[3] = {
    {TEXT_1, VALUE_1},
    {TEXT_2, VALUE_2},
    {NULL, 0},
};
static const struct script_page sky_deck_japanese_runs_9[3] = {
    {TEXT_3, VALUE_3},
    {TEXT_4, VALUE_4},
    {NULL, 0},
};
static const struct script_page sky_deck_japanese_runs_10[2] = {
    {TEXT_5, VALUE_5},
    {NULL, 0},
};
static const struct script_page sky_deck_japanese_runs_11[2] = {
    {TEXT_6, VALUE_6},
    {NULL, 0},
};
static const struct script_page sky_deck_japanese_runs_12[5] = {
    {TEXT_7, VALUE_7},   {TEXT_8, VALUE_8}, {TEXT_9, VALUE_9},
    {TEXT_10, VALUE_10}, {NULL, 0},
};
static const struct script_page sky_deck_japanese_runs_13[4] = {
    {TEXT_7, VALUE_11},
    {TEXT_11, VALUE_12},
    {TEXT_12, VALUE_13},
    {NULL, 0},
};
static const struct script_page sky_deck_japanese_runs_14[4] = {
    {TEXT_7, VALUE_14},
    {TEXT_13, VALUE_15},
    {TEXT_14, VALUE_16},
    {NULL, 0},
};
static const struct script_page sky_deck_japanese_runs_15[4] = {
    {TEXT_7, VALUE_17},
    {TEXT_15, VALUE_18},
    {TEXT_16, VALUE_19},
    {NULL, 0},
};
static const struct script_page sky_deck_english_runs_8[3] = {
    {TEXT_17, VALUE_20},
    {TEXT_18, VALUE_21},
    {NULL, 0},
};
static const struct script_page sky_deck_english_runs_9[3] = {
    {TEXT_19, VALUE_22},
    {TEXT_20, VALUE_23},
    {NULL, 0},
};
static const struct script_page sky_deck_english_runs_10[2] = {
    {TEXT_21, VALUE_24},
    {NULL, 0},
};
static const struct script_page sky_deck_english_runs_11[2] = {
    {TEXT_22, VALUE_25},
    {NULL, 0},
};
static const struct script_page sky_deck_english_runs_12[5] = {
    {TEXT_23, VALUE_26}, {TEXT_24, VALUE_27}, {TEXT_25, VALUE_28},
    {TEXT_26, VALUE_29}, {NULL, 0},
};
static const struct script_page sky_deck_english_runs_13[4] = {
    {TEXT_23, VALUE_30},
    {TEXT_27, VALUE_31},
    {TEXT_28, VALUE_32},
    {NULL, 0},
};
static const struct script_page sky_deck_english_runs_14[4] = {
    {TEXT_23, VALUE_33},
    {TEXT_29, VALUE_34},
    {TEXT_30, VALUE_35},
    {NULL, 0},
};
static const struct script_page sky_deck_english_runs_15[4] = {
    {TEXT_23, VALUE_36},
    {TEXT_31, VALUE_37},
    {TEXT_32, VALUE_38},
    {NULL, 0},
};
static const struct script_page sky_deck_french_runs_8[3] = {
    {TEXT_33, VALUE_39},
    {TEXT_34, VALUE_40},
    {NULL, 0},
};
static const struct script_page sky_deck_french_runs_9[3] = {
    {TEXT_35, VALUE_41},
    {TEXT_36, VALUE_42},
    {NULL, 0},
};
static const struct script_page sky_deck_french_runs_10[2] = {
    {TEXT_37, VALUE_43},
    {NULL, 0},
};
static const struct script_page sky_deck_french_runs_11[2] = {
    {TEXT_38, VALUE_44},
    {NULL, 0},
};
static const struct script_page sky_deck_french_runs_12[5] = {
    {TEXT_39, VALUE_45}, {TEXT_40, VALUE_46}, {TEXT_41, VALUE_47},
    {TEXT_42, VALUE_48}, {NULL, 0},
};
static const struct script_page sky_deck_french_runs_13[4] = {
    {TEXT_43, VALUE_49},
    {TEXT_44, VALUE_50},
    {TEXT_45, VALUE_51},
    {NULL, 0},
};
static const struct script_page sky_deck_french_runs_14[4] = {
    {TEXT_43, VALUE_52},
    {TEXT_46, VALUE_53},
    {TEXT_47, VALUE_54},
    {NULL, 0},
};
static const struct script_page sky_deck_french_runs_15[4] = {
    {TEXT_43, VALUE_55},
    {TEXT_48, VALUE_56},
    {TEXT_49, VALUE_57},
    {NULL, 0},
};
static const struct script_page sky_deck_spanish_runs_8[3] = {
    {TEXT_50, VALUE_58},
    {TEXT_51, VALUE_59},
    {NULL, 0},
};
static const struct script_page sky_deck_spanish_runs_9[3] = {
    {TEXT_52, VALUE_60},
    {TEXT_53, VALUE_61},
    {NULL, 0},
};
static const struct script_page sky_deck_spanish_runs_10[2] = {
    {TEXT_54, VALUE_62},
    {NULL, 0},
};
static const struct script_page sky_deck_spanish_runs_11[2] = {
    {TEXT_55, VALUE_63},
    {NULL, 0},
};
static const struct script_page sky_deck_spanish_runs_12[5] = {
    {TEXT_56, VALUE_64}, {TEXT_57, VALUE_65}, {TEXT_58, VALUE_66},
    {TEXT_59, VALUE_67}, {NULL, 0},
};
static const struct script_page sky_deck_spanish_runs_13[4] = {
    {TEXT_56, VALUE_68},
    {TEXT_60, VALUE_69},
    {TEXT_61, VALUE_70},
    {NULL, 0},
};
static const struct script_page sky_deck_spanish_runs_14[4] = {
    {TEXT_56, VALUE_71},
    {TEXT_62, VALUE_72},
    {TEXT_63, VALUE_73},
    {NULL, 0},
};
static const struct script_page sky_deck_spanish_runs_15[4] = {
    {TEXT_56, VALUE_74},
    {TEXT_64, VALUE_75},
    {TEXT_65, VALUE_76},
    {NULL, 0},
};
static const struct script_page sky_deck_german_runs_8[3] = {
    {TEXT_66, VALUE_77},
    {TEXT_67, VALUE_78},
    {NULL, 0},
};
static const struct script_page sky_deck_german_runs_9[3] = {
    {TEXT_68, VALUE_79},
    {TEXT_69, VALUE_80},
    {NULL, 0},
};
static const struct script_page sky_deck_german_runs_10[2] = {
    {TEXT_70, VALUE_81},
    {NULL, 0},
};
static const struct script_page sky_deck_german_runs_11[2] = {
    {TEXT_71, VALUE_82},
    {NULL, 0},
};
static const struct script_page sky_deck_german_runs_12[5] = {
    {TEXT_72, VALUE_83}, {TEXT_73, VALUE_84}, {TEXT_74, VALUE_85},
    {TEXT_75, VALUE_86}, {NULL, 0},
};
static const struct script_page sky_deck_german_runs_13[4] = {
    {TEXT_72, VALUE_87},
    {TEXT_76, VALUE_88},
    {TEXT_77, VALUE_89},
    {NULL, 0},
};
static const struct script_page sky_deck_german_runs_14[4] = {
    {TEXT_78, VALUE_90},
    {TEXT_79, VALUE_91},
    {TEXT_80, VALUE_92},
    {NULL, 0},
};
static const struct script_page sky_deck_german_runs_15[4] = {
    {TEXT_72, VALUE_93},
    {TEXT_81, VALUE_94},
    {TEXT_82, VALUE_95},
    {NULL, 0},
};
static const Sint16 sky_deck_script_1[3] = {
#include "stg06/scripts/sky_deck_script_1.inc"
};
static const Sint16 sky_deck_script_2[3] = {
#include "stg06/scripts/sky_deck_script_2.inc"
};
static const Sint16 sky_deck_script_3[5] = {
#include "stg06/scripts/sky_deck_script_3.inc"
};
static const Sint16 sky_deck_script_4[18] = {
#include "stg06/scripts/sky_deck_script_4.inc"
};
static const Sint16 sky_deck_script_5[9] = {
#include "stg06/scripts/sky_deck_script_5.inc"
};
static const Sint16 sky_deck_script_6[10] = {
#include "stg06/scripts/sky_deck_script_6.inc"
};
static const Sint16 sky_deck_script_7[14] = {
#include "stg06/scripts/sky_deck_script_7.inc"
};
static const Sint16 sky_deck_script_8[3] = {
#include "stg06/scripts/sky_deck_script_8.inc"
};
static const Sint16 sky_deck_script_9[3] = {
#include "stg06/scripts/sky_deck_script_9.inc"
};
static const Sint16 sky_deck_script_10[3] = {
#include "stg06/scripts/sky_deck_script_10.inc"
};
static const Sint16 sky_deck_script_11[3] = {
#include "stg06/scripts/sky_deck_script_11.inc"
};
#endif

#if REGION <= REGION_JAPAN
const struct script_row sky_deck_script_table[SKY_DECK_SCRIPT_ROWS] = {
    {NULL, (void *)sky_deck_runs_0},
    {(Sint16 *)sky_deck_script_1, NULL},
    {(Sint16 *)sky_deck_script_2, (void *)sky_deck_runs_2},
    {(Sint16 *)sky_deck_script_3, (void *)sky_deck_runs_3},
    {(Sint16 *)sky_deck_script_4, (void *)sky_deck_runs_4},
    {(Sint16 *)sky_deck_script_5, (void *)sky_deck_runs_5},
    {(Sint16 *)sky_deck_script_6, (void *)sky_deck_runs_6},
    {(Sint16 *)sky_deck_script_7, (void *)sky_deck_runs_7},
    {(Sint16 *)sky_deck_script_8, (void *)sky_deck_runs_8},
    {(Sint16 *)sky_deck_script_9, (void *)sky_deck_runs_9},
    {(Sint16 *)sky_deck_script_10, (void *)sky_deck_runs_10},
    {(Sint16 *)sky_deck_script_11, (void *)sky_deck_runs_11},
    {NULL, (void *)sky_deck_runs_12},
    {NULL, (void *)sky_deck_runs_13},
    {NULL, (void *)sky_deck_runs_14},
    {NULL, (void *)sky_deck_runs_15},
};
#else
/* 1ST_READ.BIN's stage_scripts names each language's table for the stage */
const struct script_row
    sky_deck_script_table[TEXT_LANGUAGES][SKY_DECK_SCRIPT_ROWS] = {
        {
            {NULL, NULL},
            {(Sint16 *)sky_deck_script_1, NULL},
            {(Sint16 *)sky_deck_script_2, NULL},
            {(Sint16 *)sky_deck_script_3, NULL},
            {(Sint16 *)sky_deck_script_4, NULL},
            {(Sint16 *)sky_deck_script_5, NULL},
            {(Sint16 *)sky_deck_script_6, NULL},
            {(Sint16 *)sky_deck_script_7, NULL},
            {(Sint16 *)sky_deck_script_8, (void *)sky_deck_japanese_runs_8},
            {(Sint16 *)sky_deck_script_9, (void *)sky_deck_japanese_runs_9},
            {(Sint16 *)sky_deck_script_10, (void *)sky_deck_japanese_runs_10},
            {(Sint16 *)sky_deck_script_11, (void *)sky_deck_japanese_runs_11},
            {NULL, (void *)sky_deck_japanese_runs_12},
            {NULL, (void *)sky_deck_japanese_runs_13},
            {NULL, (void *)sky_deck_japanese_runs_14},
            {NULL, (void *)sky_deck_japanese_runs_15},
        },
        {
            {NULL, NULL},
            {(Sint16 *)sky_deck_script_1, NULL},
            {(Sint16 *)sky_deck_script_2, NULL},
            {(Sint16 *)sky_deck_script_3, NULL},
            {(Sint16 *)sky_deck_script_4, NULL},
            {(Sint16 *)sky_deck_script_5, NULL},
            {(Sint16 *)sky_deck_script_6, NULL},
            {(Sint16 *)sky_deck_script_7, NULL},
            {(Sint16 *)sky_deck_script_8, (void *)sky_deck_english_runs_8},
            {(Sint16 *)sky_deck_script_9, (void *)sky_deck_english_runs_9},
            {(Sint16 *)sky_deck_script_10, (void *)sky_deck_english_runs_10},
            {(Sint16 *)sky_deck_script_11, (void *)sky_deck_english_runs_11},
            {NULL, (void *)sky_deck_english_runs_12},
            {NULL, (void *)sky_deck_english_runs_13},
            {NULL, (void *)sky_deck_english_runs_14},
            {NULL, (void *)sky_deck_english_runs_15},
        },
        {
            {NULL, NULL},
            {(Sint16 *)sky_deck_script_1, NULL},
            {(Sint16 *)sky_deck_script_2, NULL},
            {(Sint16 *)sky_deck_script_3, NULL},
            {(Sint16 *)sky_deck_script_4, NULL},
            {(Sint16 *)sky_deck_script_5, NULL},
            {(Sint16 *)sky_deck_script_6, NULL},
            {(Sint16 *)sky_deck_script_7, NULL},
            {(Sint16 *)sky_deck_script_8, (void *)sky_deck_french_runs_8},
            {(Sint16 *)sky_deck_script_9, (void *)sky_deck_french_runs_9},
            {(Sint16 *)sky_deck_script_10, (void *)sky_deck_french_runs_10},
            {(Sint16 *)sky_deck_script_11, (void *)sky_deck_french_runs_11},
            {NULL, (void *)sky_deck_french_runs_12},
            {NULL, (void *)sky_deck_french_runs_13},
            {NULL, (void *)sky_deck_french_runs_14},
            {NULL, (void *)sky_deck_french_runs_15},
        },
        {
            {NULL, NULL},
            {(Sint16 *)sky_deck_script_1, NULL},
            {(Sint16 *)sky_deck_script_2, NULL},
            {(Sint16 *)sky_deck_script_3, NULL},
            {(Sint16 *)sky_deck_script_4, NULL},
            {(Sint16 *)sky_deck_script_5, NULL},
            {(Sint16 *)sky_deck_script_6, NULL},
            {(Sint16 *)sky_deck_script_7, NULL},
            {(Sint16 *)sky_deck_script_8, (void *)sky_deck_spanish_runs_8},
            {(Sint16 *)sky_deck_script_9, (void *)sky_deck_spanish_runs_9},
            {(Sint16 *)sky_deck_script_10, (void *)sky_deck_spanish_runs_10},
            {(Sint16 *)sky_deck_script_11, (void *)sky_deck_spanish_runs_11},
            {NULL, (void *)sky_deck_spanish_runs_12},
            {NULL, (void *)sky_deck_spanish_runs_13},
            {NULL, (void *)sky_deck_spanish_runs_14},
            {NULL, (void *)sky_deck_spanish_runs_15},
        },
        {
            {NULL, NULL},
            {(Sint16 *)sky_deck_script_1, NULL},
            {(Sint16 *)sky_deck_script_2, NULL},
            {(Sint16 *)sky_deck_script_3, NULL},
            {(Sint16 *)sky_deck_script_4, NULL},
            {(Sint16 *)sky_deck_script_5, NULL},
            {(Sint16 *)sky_deck_script_6, NULL},
            {(Sint16 *)sky_deck_script_7, NULL},
            {(Sint16 *)sky_deck_script_8, (void *)sky_deck_german_runs_8},
            {(Sint16 *)sky_deck_script_9, (void *)sky_deck_german_runs_9},
            {(Sint16 *)sky_deck_script_10, (void *)sky_deck_german_runs_10},
            {(Sint16 *)sky_deck_script_11, (void *)sky_deck_german_runs_11},
            {NULL, (void *)sky_deck_german_runs_12},
            {NULL, (void *)sky_deck_german_runs_13},
            {NULL, (void *)sky_deck_german_runs_14},
            {NULL, (void *)sky_deck_german_runs_15},
        },
};
#endif
