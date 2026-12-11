/* Ice Cap's script table. script_pick runs a row's script for an O HINT or
 * O TIKAL. the script picks the pages the hint shows */
#include <sg_xpt.h>

#include "event/script.h"
#include "stg08/scripts.h"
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
#define TEXT_14_LENGTH 71
#define TEXT_15_LENGTH 69
#define TEXT_16_LENGTH 55
#define TEXT_17_LENGTH 55
#define TEXT_18_LENGTH 53
#define TEXT_19_LENGTH 45
#define TEXT_20_LENGTH 37
#define TEXT_21_LENGTH 31
#else
#define TEXT_1_LENGTH 71
#define TEXT_2_LENGTH 69
#define TEXT_3_LENGTH 55
#define TEXT_4_LENGTH 55
#define TEXT_5_LENGTH 53
#define TEXT_6_LENGTH 45
#define TEXT_7_LENGTH 37
#define TEXT_8_LENGTH 31
#define TEXT_9_LENGTH 70
#define TEXT_10_LENGTH 51
#define TEXT_11_LENGTH 56
#define TEXT_12_LENGTH 46
#define TEXT_13_LENGTH 41
#define TEXT_14_LENGTH 43
#define TEXT_15_LENGTH 60
#define TEXT_16_LENGTH 35
#define TEXT_17_LENGTH 28
#define TEXT_18_LENGTH 59
#define TEXT_19_LENGTH 51
#define TEXT_20_LENGTH 58
#define TEXT_21_LENGTH 42
#define TEXT_22_LENGTH 32
#define TEXT_23_LENGTH 41
#define TEXT_24_LENGTH 63
#define TEXT_25_LENGTH 43
#define TEXT_26_LENGTH 28
#define TEXT_27_LENGTH 58
#define TEXT_28_LENGTH 55
#define TEXT_29_LENGTH 58
#define TEXT_30_LENGTH 50
#define TEXT_31_LENGTH 21
#define TEXT_32_LENGTH 49
#define TEXT_33_LENGTH 72
#define TEXT_34_LENGTH 38
#define TEXT_35_LENGTH 26
#define TEXT_36_LENGTH 68
#define TEXT_37_LENGTH 58
#define TEXT_38_LENGTH 68
#define TEXT_39_LENGTH 49
#define TEXT_40_LENGTH 32
#define TEXT_41_LENGTH 37
#define TEXT_42_LENGTH 65
#define TEXT_43_LENGTH 37
#define TEXT_44_LENGTH 32
#endif
#include "stg08/scripts/text.inc"
#include "stg08/scripts/values.inc"

#if REGION <= REGION_JAPAN
/* each row's script, then its runs, in row order. a script's words are the
 * disc's, in its .inc file. a page's steps are the disc's too, in values.inc */
static const struct script_page icecap_runs_0[4] = {
    {TEXT_1, VALUE_1},
    {TEXT_2, VALUE_2},
    {TEXT_3, VALUE_3},
    {NULL, 0},
};
static const Sint16 icecap_script_1[3] = {
#include "stg08/scripts/icecap_script_1.inc"
};
static const Sint16 icecap_script_2[3] = {
#include "stg08/scripts/icecap_script_2.inc"
};
static const struct script_page icecap_runs_2[2] = {
    {TEXT_4, VALUE_4},
    {NULL, 0},
};
static const Sint16 icecap_script_3[5] = {
#include "stg08/scripts/icecap_script_3.inc"
};
static const struct script_page icecap_runs_3[3] = {
    {TEXT_5, VALUE_5},
    {TEXT_6, VALUE_6},
    {NULL, 0},
};
static const Sint16 icecap_script_4[18] = {
#include "stg08/scripts/icecap_script_4.inc"
};
static const struct script_page icecap_runs_4[9] = {
    {TEXT_7, VALUE_7}, {TEXT_8, VALUE_8},   {NULL, 0},
    {TEXT_9, VALUE_9}, {NULL, 0},           {TEXT_10, VALUE_10},
    {NULL, 0},         {TEXT_11, VALUE_11}, {NULL, 0},
};
static const Sint16 icecap_script_5[9] = {
#include "stg08/scripts/icecap_script_5.inc"
};
static const struct script_page icecap_runs_5[4] = {
    {TEXT_12, VALUE_12},
    {NULL, 0},
    {TEXT_13, VALUE_13},
    {NULL, 0},
};
static const Sint16 icecap_script_6[10] = {
#include "stg08/scripts/icecap_script_6.inc"
};
static const struct script_page icecap_runs_6[4] = {
    {TEXT_12, VALUE_14},
    {NULL, 0},
    {TEXT_13, VALUE_15},
    {NULL, 0},
};
static const Sint16 icecap_script_7[14] = {
#include "stg08/scripts/icecap_script_7.inc"
};
static const struct script_page icecap_runs_7[4] = {
    {TEXT_12, VALUE_16},
    {NULL, 0},
    {TEXT_13, VALUE_17},
    {NULL, 0},
};
static const Sint16 icecap_script_8[3] = {
#include "stg08/scripts/icecap_script_8.inc"
};
static const struct script_page icecap_runs_8[3] = {
    {TEXT_14, VALUE_18},
    {TEXT_15, VALUE_19},
    {NULL, 0},
};
static const Sint16 icecap_script_9[3] = {
#include "stg08/scripts/icecap_script_9.inc"
};
static const struct script_page icecap_runs_9[2] = {
    {TEXT_16, VALUE_20},
    {NULL, 0},
};
static const Sint16 icecap_script_10[3] = {
#include "stg08/scripts/icecap_script_10.inc"
};
static const struct script_page icecap_runs_10[2] = {
    {TEXT_17, VALUE_21},
    {NULL, 0},
};
static const Sint16 icecap_script_11[3] = {
#include "stg08/scripts/icecap_script_11.inc"
};
static const struct script_page icecap_runs_11[3] = {
    {TEXT_18, VALUE_22},
    {TEXT_19, VALUE_23},
    {NULL, 0},
};
static const Sint16 icecap_script_12[3] = {
#include "stg08/scripts/icecap_script_12.inc"
};
static const struct script_page icecap_runs_12[2] = {
    {TEXT_20, VALUE_24},
    {NULL, 0},
};
static const Sint16 icecap_script_13[3] = {
#include "stg08/scripts/icecap_script_13.inc"
};
static const struct script_page icecap_runs_13[2] = {
    {TEXT_21, VALUE_25},
    {NULL, 0},
};
#else
/* each row's runs of pages in each text language, then each row's
 * script, which the five languages share, then the five tables, as US
 * lays them out. a script's words are the disc's, in its .inc file, and
 * a page's steps are the disc's too, in values.inc */
static const struct script_page icecap_japanese_runs_8[3] = {
    {TEXT_1, VALUE_1},
    {TEXT_2, VALUE_2},
    {NULL, 0},
};
static const struct script_page icecap_japanese_runs_9[2] = {
    {TEXT_3, VALUE_3},
    {NULL, 0},
};
static const struct script_page icecap_japanese_runs_10[2] = {
    {TEXT_4, VALUE_4},
    {NULL, 0},
};
static const struct script_page icecap_japanese_runs_11[3] = {
    {TEXT_5, VALUE_5},
    {TEXT_6, VALUE_6},
    {NULL, 0},
};
static const struct script_page icecap_japanese_runs_12[2] = {
    {TEXT_7, VALUE_7},
    {NULL, 0},
};
static const struct script_page icecap_japanese_runs_13[2] = {
    {TEXT_8, VALUE_8},
    {NULL, 0},
};
static const struct script_page icecap_english_runs_8[3] = {
    {TEXT_9, VALUE_9},
    {TEXT_10, VALUE_10},
    {NULL, 0},
};
static const struct script_page icecap_english_runs_9[2] = {
    {TEXT_11, VALUE_11},
    {NULL, 0},
};
static const struct script_page icecap_english_runs_10[3] = {
    {TEXT_12, VALUE_12},
    {TEXT_13, VALUE_13},
    {NULL, 0},
};
static const struct script_page icecap_english_runs_11[3] = {
    {TEXT_14, VALUE_14},
    {TEXT_15, VALUE_15},
    {NULL, 0},
};
static const struct script_page icecap_english_runs_12[2] = {
    {TEXT_16, VALUE_16},
    {NULL, 0},
};
static const struct script_page icecap_english_runs_13[2] = {
    {TEXT_17, VALUE_17},
    {NULL, 0},
};
static const struct script_page icecap_french_runs_8[3] = {
    {TEXT_18, VALUE_18},
    {TEXT_19, VALUE_19},
    {NULL, 0},
};
static const struct script_page icecap_french_runs_9[2] = {
    {TEXT_20, VALUE_20},
    {NULL, 0},
};
static const struct script_page icecap_french_runs_10[3] = {
    {TEXT_21, VALUE_21},
    {TEXT_22, VALUE_22},
    {NULL, 0},
};
static const struct script_page icecap_french_runs_11[3] = {
    {TEXT_23, VALUE_23},
    {TEXT_24, VALUE_24},
    {NULL, 0},
};
static const struct script_page icecap_french_runs_12[2] = {
    {TEXT_25, VALUE_25},
    {NULL, 0},
};
static const struct script_page icecap_french_runs_13[2] = {
    {TEXT_26, VALUE_26},
    {NULL, 0},
};
static const struct script_page icecap_spanish_runs_8[3] = {
    {TEXT_27, VALUE_27},
    {TEXT_28, VALUE_28},
    {NULL, 0},
};
static const struct script_page icecap_spanish_runs_9[2] = {
    {TEXT_29, VALUE_29},
    {NULL, 0},
};
static const struct script_page icecap_spanish_runs_10[3] = {
    {TEXT_30, VALUE_30},
    {TEXT_31, VALUE_31},
    {NULL, 0},
};
static const struct script_page icecap_spanish_runs_11[3] = {
    {TEXT_32, VALUE_32},
    {TEXT_33, VALUE_33},
    {NULL, 0},
};
static const struct script_page icecap_spanish_runs_12[2] = {
    {TEXT_34, VALUE_34},
    {NULL, 0},
};
static const struct script_page icecap_spanish_runs_13[2] = {
    {TEXT_35, VALUE_35},
    {NULL, 0},
};
static const struct script_page icecap_german_runs_8[3] = {
    {TEXT_36, VALUE_36},
    {TEXT_37, VALUE_37},
    {NULL, 0},
};
static const struct script_page icecap_german_runs_9[2] = {
    {TEXT_38, VALUE_38},
    {NULL, 0},
};
static const struct script_page icecap_german_runs_10[3] = {
    {TEXT_39, VALUE_39},
    {TEXT_40, VALUE_40},
    {NULL, 0},
};
static const struct script_page icecap_german_runs_11[3] = {
    {TEXT_41, VALUE_41},
    {TEXT_42, VALUE_42},
    {NULL, 0},
};
static const struct script_page icecap_german_runs_12[2] = {
    {TEXT_43, VALUE_43},
    {NULL, 0},
};
static const struct script_page icecap_german_runs_13[2] = {
    {TEXT_44, VALUE_44},
    {NULL, 0},
};
static const Sint16 icecap_script_1[3] = {
#include "stg08/scripts/icecap_script_1.inc"
};
static const Sint16 icecap_script_2[3] = {
#include "stg08/scripts/icecap_script_2.inc"
};
static const Sint16 icecap_script_3[5] = {
#include "stg08/scripts/icecap_script_3.inc"
};
static const Sint16 icecap_script_4[18] = {
#include "stg08/scripts/icecap_script_4.inc"
};
static const Sint16 icecap_script_5[9] = {
#include "stg08/scripts/icecap_script_5.inc"
};
static const Sint16 icecap_script_6[10] = {
#include "stg08/scripts/icecap_script_6.inc"
};
static const Sint16 icecap_script_7[14] = {
#include "stg08/scripts/icecap_script_7.inc"
};
static const Sint16 icecap_script_8[3] = {
#include "stg08/scripts/icecap_script_8.inc"
};
static const Sint16 icecap_script_9[3] = {
#include "stg08/scripts/icecap_script_9.inc"
};
static const Sint16 icecap_script_10[3] = {
#include "stg08/scripts/icecap_script_10.inc"
};
static const Sint16 icecap_script_11[3] = {
#include "stg08/scripts/icecap_script_11.inc"
};
static const Sint16 icecap_script_12[3] = {
#include "stg08/scripts/icecap_script_12.inc"
};
static const Sint16 icecap_script_13[3] = {
#include "stg08/scripts/icecap_script_13.inc"
};
#endif

#if REGION <= REGION_JAPAN
const struct script_row icecap_script_table[ICECAP_SCRIPT_ROWS] = {
    {NULL, (void *)icecap_runs_0},
    {(Sint16 *)icecap_script_1, NULL},
    {(Sint16 *)icecap_script_2, (void *)icecap_runs_2},
    {(Sint16 *)icecap_script_3, (void *)icecap_runs_3},
    {(Sint16 *)icecap_script_4, (void *)icecap_runs_4},
    {(Sint16 *)icecap_script_5, (void *)icecap_runs_5},
    {(Sint16 *)icecap_script_6, (void *)icecap_runs_6},
    {(Sint16 *)icecap_script_7, (void *)icecap_runs_7},
    {(Sint16 *)icecap_script_8, (void *)icecap_runs_8},
    {(Sint16 *)icecap_script_9, (void *)icecap_runs_9},
    {(Sint16 *)icecap_script_10, (void *)icecap_runs_10},
    {(Sint16 *)icecap_script_11, (void *)icecap_runs_11},
    {(Sint16 *)icecap_script_12, (void *)icecap_runs_12},
    {(Sint16 *)icecap_script_13, (void *)icecap_runs_13},
};
#else
/* 1ST_READ.BIN's stage_scripts names each language's table for the stage */
const struct script_row
    icecap_script_table[TEXT_LANGUAGES][ICECAP_SCRIPT_ROWS] = {
        {
            {NULL, NULL},
            {(Sint16 *)icecap_script_1, NULL},
            {(Sint16 *)icecap_script_2, NULL},
            {(Sint16 *)icecap_script_3, NULL},
            {(Sint16 *)icecap_script_4, NULL},
            {(Sint16 *)icecap_script_5, NULL},
            {(Sint16 *)icecap_script_6, NULL},
            {(Sint16 *)icecap_script_7, NULL},
            {(Sint16 *)icecap_script_8, (void *)icecap_japanese_runs_8},
            {(Sint16 *)icecap_script_9, (void *)icecap_japanese_runs_9},
            {(Sint16 *)icecap_script_10, (void *)icecap_japanese_runs_10},
            {(Sint16 *)icecap_script_11, (void *)icecap_japanese_runs_11},
            {(Sint16 *)icecap_script_12, (void *)icecap_japanese_runs_12},
            {(Sint16 *)icecap_script_13, (void *)icecap_japanese_runs_13},
        },
        {
            {NULL, NULL},
            {(Sint16 *)icecap_script_1, NULL},
            {(Sint16 *)icecap_script_2, NULL},
            {(Sint16 *)icecap_script_3, NULL},
            {(Sint16 *)icecap_script_4, NULL},
            {(Sint16 *)icecap_script_5, NULL},
            {(Sint16 *)icecap_script_6, NULL},
            {(Sint16 *)icecap_script_7, NULL},
            {(Sint16 *)icecap_script_8, (void *)icecap_english_runs_8},
            {(Sint16 *)icecap_script_9, (void *)icecap_english_runs_9},
            {(Sint16 *)icecap_script_10, (void *)icecap_english_runs_10},
            {(Sint16 *)icecap_script_11, (void *)icecap_english_runs_11},
            {(Sint16 *)icecap_script_12, (void *)icecap_english_runs_12},
            {(Sint16 *)icecap_script_13, (void *)icecap_english_runs_13},
        },
        {
            {NULL, NULL},
            {(Sint16 *)icecap_script_1, NULL},
            {(Sint16 *)icecap_script_2, NULL},
            {(Sint16 *)icecap_script_3, NULL},
            {(Sint16 *)icecap_script_4, NULL},
            {(Sint16 *)icecap_script_5, NULL},
            {(Sint16 *)icecap_script_6, NULL},
            {(Sint16 *)icecap_script_7, NULL},
            {(Sint16 *)icecap_script_8, (void *)icecap_french_runs_8},
            {(Sint16 *)icecap_script_9, (void *)icecap_french_runs_9},
            {(Sint16 *)icecap_script_10, (void *)icecap_french_runs_10},
            {(Sint16 *)icecap_script_11, (void *)icecap_french_runs_11},
            {(Sint16 *)icecap_script_12, (void *)icecap_french_runs_12},
            {(Sint16 *)icecap_script_13, (void *)icecap_french_runs_13},
        },
        {
            {NULL, NULL},
            {(Sint16 *)icecap_script_1, NULL},
            {(Sint16 *)icecap_script_2, NULL},
            {(Sint16 *)icecap_script_3, NULL},
            {(Sint16 *)icecap_script_4, NULL},
            {(Sint16 *)icecap_script_5, NULL},
            {(Sint16 *)icecap_script_6, NULL},
            {(Sint16 *)icecap_script_7, NULL},
            {(Sint16 *)icecap_script_8, (void *)icecap_spanish_runs_8},
            {(Sint16 *)icecap_script_9, (void *)icecap_spanish_runs_9},
            {(Sint16 *)icecap_script_10, (void *)icecap_spanish_runs_10},
            {(Sint16 *)icecap_script_11, (void *)icecap_spanish_runs_11},
            {(Sint16 *)icecap_script_12, (void *)icecap_spanish_runs_12},
            {(Sint16 *)icecap_script_13, (void *)icecap_spanish_runs_13},
        },
        {
            {NULL, NULL},
            {(Sint16 *)icecap_script_1, NULL},
            {(Sint16 *)icecap_script_2, NULL},
            {(Sint16 *)icecap_script_3, NULL},
            {(Sint16 *)icecap_script_4, NULL},
            {(Sint16 *)icecap_script_5, NULL},
            {(Sint16 *)icecap_script_6, NULL},
            {(Sint16 *)icecap_script_7, NULL},
            {(Sint16 *)icecap_script_8, (void *)icecap_german_runs_8},
            {(Sint16 *)icecap_script_9, (void *)icecap_german_runs_9},
            {(Sint16 *)icecap_script_10, (void *)icecap_german_runs_10},
            {(Sint16 *)icecap_script_11, (void *)icecap_german_runs_11},
            {(Sint16 *)icecap_script_12, (void *)icecap_german_runs_12},
            {(Sint16 *)icecap_script_13, (void *)icecap_german_runs_13},
        },
};
#endif
