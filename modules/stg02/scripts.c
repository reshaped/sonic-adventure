/* Windy Valley's script table. script_pick runs a row's script for an
 * O TIKAL. the script picks the pages the hint shows */
#include <sg_xpt.h>

#include "event/script.h"
#include "stg02/scripts.h"
#if REGION > REGION_JAPAN
#include "system/language.h"
#endif

#define TEXT_1_LENGTH 73
#define TEXT_2_LENGTH 63
#define TEXT_3_LENGTH 41
#define TEXT_4_LENGTH 71
#define TEXT_5_LENGTH 49
#define TEXT_6_LENGTH 63
#define TEXT_7_LENGTH 61
#define TEXT_8_LENGTH 31
#if REGION > REGION_JAPAN
#define TEXT_9_LENGTH 57
#define TEXT_10_LENGTH 58
#define TEXT_11_LENGTH 43
#define TEXT_12_LENGTH 55
#define TEXT_13_LENGTH 21
#define TEXT_14_LENGTH 64
#define TEXT_15_LENGTH 26
#define TEXT_16_LENGTH 35
#define TEXT_17_LENGTH 50
#define TEXT_18_LENGTH 17
#define TEXT_19_LENGTH 28
#define TEXT_20_LENGTH 67
#define TEXT_21_LENGTH 59
#define TEXT_22_LENGTH 43
#define TEXT_23_LENGTH 51
#define TEXT_24_LENGTH 21
#define TEXT_25_LENGTH 51
#define TEXT_26_LENGTH 34
#define TEXT_27_LENGTH 38
#define TEXT_28_LENGTH 51
#define TEXT_29_LENGTH 23
#define TEXT_30_LENGTH 28
#define TEXT_31_LENGTH 53
#define TEXT_32_LENGTH 70
#define TEXT_33_LENGTH 47
#define TEXT_34_LENGTH 64
#define TEXT_35_LENGTH 21
#define TEXT_36_LENGTH 53
#define TEXT_37_LENGTH 43
#define TEXT_38_LENGTH 35
#define TEXT_39_LENGTH 44
#define TEXT_40_LENGTH 25
#define TEXT_41_LENGTH 26
#define TEXT_42_LENGTH 53
#define TEXT_43_LENGTH 54
#define TEXT_44_LENGTH 47
#define TEXT_45_LENGTH 59
#define TEXT_46_LENGTH 19
#define TEXT_47_LENGTH 57
#define TEXT_48_LENGTH 29
#define TEXT_49_LENGTH 35
#define TEXT_50_LENGTH 52
#define TEXT_51_LENGTH 24
#define TEXT_52_LENGTH 38
#endif
#include "stg02/scripts/text.inc"
#include "stg02/scripts/values.inc"

#if REGION <= REGION_JAPAN
/* each row's script, then its runs, in row order. a script's words are the
 * disc's, in its .inc file. a page's steps are the disc's too, in values.inc */
static const Sint16 windy_script_0[3] = {
#include "stg02/scripts/windy_script_0.inc"
};
static const struct script_page windy_runs_0[3] = {
    {TEXT_1, VALUE_1},
    {TEXT_2, VALUE_2},
    {NULL, 0},
};
static const Sint16 windy_script_1[3] = {
#include "stg02/scripts/windy_script_1.inc"
};
static const struct script_page windy_runs_1[2] = {
    {TEXT_3, VALUE_3},
    {NULL, 0},
};
static const Sint16 windy_script_2[3] = {
#include "stg02/scripts/windy_script_2.inc"
};
static const struct script_page windy_runs_2[2] = {
    {TEXT_4, VALUE_4},
    {NULL, 0},
};
static const Sint16 windy_script_3[3] = {
#include "stg02/scripts/windy_script_3.inc"
};
static const struct script_page windy_runs_3[2] = {
    {TEXT_5, VALUE_5},
    {NULL, 0},
};
static const Sint16 windy_script_4[3] = {
#include "stg02/scripts/windy_script_4.inc"
};
static const struct script_page windy_runs_4[2] = {
    {TEXT_6, VALUE_6},
    {NULL, 0},
};
static const Sint16 windy_script_5[3] = {
#include "stg02/scripts/windy_script_5.inc"
};
static const struct script_page windy_runs_5[2] = {
    {TEXT_7, VALUE_7},
    {NULL, 0},
};
static const Sint16 windy_script_6[3] = {
#include "stg02/scripts/windy_script_6.inc"
};
static const struct script_page windy_runs_6[2] = {
    {TEXT_8, VALUE_8},
    {NULL, 0},
};
#else
/* each row's runs of pages in each text language, then each row's
 * script, which the five languages share, then the five tables, as US
 * lays them out. a script's words are the disc's, in its .inc file, and
 * a page's steps are the disc's too, in values.inc */
static const struct script_page windy_japanese_runs_0[3] = {
    {TEXT_1, VALUE_1},
    {TEXT_2, VALUE_2},
    {NULL, 0},
};
static const struct script_page windy_japanese_runs_1[2] = {
    {TEXT_3, VALUE_3},
    {NULL, 0},
};
static const struct script_page windy_japanese_runs_2[2] = {
    {TEXT_4, VALUE_4},
    {NULL, 0},
};
static const struct script_page windy_japanese_runs_3[2] = {
    {TEXT_5, VALUE_5},
    {NULL, 0},
};
static const struct script_page windy_japanese_runs_4[2] = {
    {TEXT_6, VALUE_6},
    {NULL, 0},
};
static const struct script_page windy_japanese_runs_5[2] = {
    {TEXT_7, VALUE_7},
    {NULL, 0},
};
static const struct script_page windy_japanese_runs_6[2] = {
    {TEXT_8, VALUE_8},
    {NULL, 0},
};
static const struct script_page windy_english_runs_0[3] = {
    {TEXT_9, VALUE_9},
    {TEXT_10, VALUE_10},
    {NULL, 0},
};
static const struct script_page windy_english_runs_1[2] = {
    {TEXT_11, VALUE_11},
    {NULL, 0},
};
static const struct script_page windy_english_runs_2[3] = {
    {TEXT_12, VALUE_12},
    {TEXT_13, VALUE_13},
    {NULL, 0},
};
static const struct script_page windy_english_runs_3[2] = {
    {TEXT_14, VALUE_14},
    {NULL, 0},
};
static const struct script_page windy_english_runs_4[3] = {
    {TEXT_15, VALUE_15},
    {TEXT_16, VALUE_16},
    {NULL, 0},
};
static const struct script_page windy_english_runs_5[3] = {
    {TEXT_17, VALUE_17},
    {TEXT_18, VALUE_18},
    {NULL, 0},
};
static const struct script_page windy_english_runs_6[2] = {
    {TEXT_19, VALUE_19},
    {NULL, 0},
};
static const struct script_page windy_french_runs_0[3] = {
    {TEXT_20, VALUE_20},
    {TEXT_21, VALUE_21},
    {NULL, 0},
};
static const struct script_page windy_french_runs_1[2] = {
    {TEXT_22, VALUE_22},
    {NULL, 0},
};
static const struct script_page windy_french_runs_2[3] = {
    {TEXT_23, VALUE_23},
    {TEXT_24, VALUE_24},
    {NULL, 0},
};
static const struct script_page windy_french_runs_3[2] = {
    {TEXT_25, VALUE_25},
    {NULL, 0},
};
static const struct script_page windy_french_runs_4[3] = {
    {TEXT_26, VALUE_26},
    {TEXT_27, VALUE_27},
    {NULL, 0},
};
static const struct script_page windy_french_runs_5[3] = {
    {TEXT_28, VALUE_28},
    {TEXT_29, VALUE_29},
    {NULL, 0},
};
static const struct script_page windy_french_runs_6[2] = {
    {TEXT_30, VALUE_30},
    {NULL, 0},
};
static const struct script_page windy_spanish_runs_0[3] = {
    {TEXT_31, VALUE_31},
    {TEXT_32, VALUE_32},
    {NULL, 0},
};
static const struct script_page windy_spanish_runs_1[2] = {
    {TEXT_33, VALUE_33},
    {NULL, 0},
};
static const struct script_page windy_spanish_runs_2[3] = {
    {TEXT_34, VALUE_34},
    {TEXT_35, VALUE_35},
    {NULL, 0},
};
static const struct script_page windy_spanish_runs_3[2] = {
    {TEXT_36, VALUE_36},
    {NULL, 0},
};
static const struct script_page windy_spanish_runs_4[3] = {
    {TEXT_37, VALUE_37},
    {TEXT_38, VALUE_38},
    {NULL, 0},
};
static const struct script_page windy_spanish_runs_5[3] = {
    {TEXT_39, VALUE_39},
    {TEXT_40, VALUE_40},
    {NULL, 0},
};
static const struct script_page windy_spanish_runs_6[2] = {
    {TEXT_41, VALUE_41},
    {NULL, 0},
};
static const struct script_page windy_german_runs_0[3] = {
    {TEXT_42, VALUE_42},
    {TEXT_43, VALUE_43},
    {NULL, 0},
};
static const struct script_page windy_german_runs_1[2] = {
    {TEXT_44, VALUE_44},
    {NULL, 0},
};
static const struct script_page windy_german_runs_2[3] = {
    {TEXT_45, VALUE_45},
    {TEXT_46, VALUE_46},
    {NULL, 0},
};
static const struct script_page windy_german_runs_3[2] = {
    {TEXT_47, VALUE_47},
    {NULL, 0},
};
static const struct script_page windy_german_runs_4[3] = {
    {TEXT_48, VALUE_48},
    {TEXT_49, VALUE_49},
    {NULL, 0},
};
static const struct script_page windy_german_runs_5[3] = {
    {TEXT_50, VALUE_50},
    {TEXT_51, VALUE_51},
    {NULL, 0},
};
static const struct script_page windy_german_runs_6[2] = {
    {TEXT_52, VALUE_52},
    {NULL, 0},
};
static const Sint16 windy_script_0[3] = {
#include "stg02/scripts/windy_script_0.inc"
};
static const Sint16 windy_script_1[3] = {
#include "stg02/scripts/windy_script_1.inc"
};
static const Sint16 windy_script_2[3] = {
#include "stg02/scripts/windy_script_2.inc"
};
static const Sint16 windy_script_3[3] = {
#include "stg02/scripts/windy_script_3.inc"
};
static const Sint16 windy_script_4[3] = {
#include "stg02/scripts/windy_script_4.inc"
};
static const Sint16 windy_script_5[3] = {
#include "stg02/scripts/windy_script_5.inc"
};
static const Sint16 windy_script_6[3] = {
#include "stg02/scripts/windy_script_6.inc"
};
#endif

#if REGION <= REGION_JAPAN
const struct script_row windy_script_table[WINDY_SCRIPT_ROWS] = {
    {(Sint16 *)windy_script_0, (void *)windy_runs_0},
    {(Sint16 *)windy_script_1, (void *)windy_runs_1},
    {(Sint16 *)windy_script_2, (void *)windy_runs_2},
    {(Sint16 *)windy_script_3, (void *)windy_runs_3},
    {(Sint16 *)windy_script_4, (void *)windy_runs_4},
    {(Sint16 *)windy_script_5, (void *)windy_runs_5},
    {(Sint16 *)windy_script_6, (void *)windy_runs_6},
};
#else
/* 1ST_READ.BIN's stage_scripts names each language's table for the stage */
const struct script_row windy_script_table[TEXT_LANGUAGES][WINDY_SCRIPT_ROWS] =
    {
        {
            {(Sint16 *)windy_script_0, (void *)windy_japanese_runs_0},
            {(Sint16 *)windy_script_1, (void *)windy_japanese_runs_1},
            {(Sint16 *)windy_script_2, (void *)windy_japanese_runs_2},
            {(Sint16 *)windy_script_3, (void *)windy_japanese_runs_3},
            {(Sint16 *)windy_script_4, (void *)windy_japanese_runs_4},
            {(Sint16 *)windy_script_5, (void *)windy_japanese_runs_5},
            {(Sint16 *)windy_script_6, (void *)windy_japanese_runs_6},
        },
        {
            {(Sint16 *)windy_script_0, (void *)windy_english_runs_0},
            {(Sint16 *)windy_script_1, (void *)windy_english_runs_1},
            {(Sint16 *)windy_script_2, (void *)windy_english_runs_2},
            {(Sint16 *)windy_script_3, (void *)windy_english_runs_3},
            {(Sint16 *)windy_script_4, (void *)windy_english_runs_4},
            {(Sint16 *)windy_script_5, (void *)windy_english_runs_5},
            {(Sint16 *)windy_script_6, (void *)windy_english_runs_6},
        },
        {
            {(Sint16 *)windy_script_0, (void *)windy_french_runs_0},
            {(Sint16 *)windy_script_1, (void *)windy_french_runs_1},
            {(Sint16 *)windy_script_2, (void *)windy_french_runs_2},
            {(Sint16 *)windy_script_3, (void *)windy_french_runs_3},
            {(Sint16 *)windy_script_4, (void *)windy_french_runs_4},
            {(Sint16 *)windy_script_5, (void *)windy_french_runs_5},
            {(Sint16 *)windy_script_6, (void *)windy_french_runs_6},
        },
        {
            {(Sint16 *)windy_script_0, (void *)windy_spanish_runs_0},
            {(Sint16 *)windy_script_1, (void *)windy_spanish_runs_1},
            {(Sint16 *)windy_script_2, (void *)windy_spanish_runs_2},
            {(Sint16 *)windy_script_3, (void *)windy_spanish_runs_3},
            {(Sint16 *)windy_script_4, (void *)windy_spanish_runs_4},
            {(Sint16 *)windy_script_5, (void *)windy_spanish_runs_5},
            {(Sint16 *)windy_script_6, (void *)windy_spanish_runs_6},
        },
        {
            {(Sint16 *)windy_script_0, (void *)windy_german_runs_0},
            {(Sint16 *)windy_script_1, (void *)windy_german_runs_1},
            {(Sint16 *)windy_script_2, (void *)windy_german_runs_2},
            {(Sint16 *)windy_script_3, (void *)windy_german_runs_3},
            {(Sint16 *)windy_script_4, (void *)windy_german_runs_4},
            {(Sint16 *)windy_script_5, (void *)windy_german_runs_5},
            {(Sint16 *)windy_script_6, (void *)windy_german_runs_6},
        },
};
#endif
