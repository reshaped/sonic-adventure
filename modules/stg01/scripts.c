/* the stage's hint rows, which script_pick runs */
#include <sg_xpt.h>

#include "event/script.h"
#if REGION > REGION_JAPAN
#include "system/language.h"
#endif
#include "stg01/scripts.h"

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
#define TEXT_14_LENGTH 73
#define TEXT_15_LENGTH 63
#define TEXT_16_LENGTH 69
#define TEXT_17_LENGTH 47
#define TEXT_18_LENGTH 45
#else
#define TEXT_1_LENGTH 73
#define TEXT_2_LENGTH 63
#define TEXT_3_LENGTH 69
#define TEXT_4_LENGTH 47
#define TEXT_5_LENGTH 45
#define TEXT_6_LENGTH 57
#define TEXT_7_LENGTH 58
#define TEXT_8_LENGTH 65
#define TEXT_9_LENGTH 47
#define TEXT_10_LENGTH 42
#define TEXT_11_LENGTH 52
#define TEXT_12_LENGTH 67
#define TEXT_13_LENGTH 73
#define TEXT_14_LENGTH 73
#define TEXT_15_LENGTH 41
#define TEXT_16_LENGTH 48
#define TEXT_17_LENGTH 57
#define TEXT_18_LENGTH 49
#define TEXT_19_LENGTH 70
#define TEXT_20_LENGTH 67
#define TEXT_21_LENGTH 37
#define TEXT_22_LENGTH 46
#define TEXT_23_LENGTH 56
#define TEXT_24_LENGTH 54
#define TEXT_25_LENGTH 55
#define TEXT_26_LENGTH 65
#define TEXT_27_LENGTH 40
#define TEXT_28_LENGTH 46
#define TEXT_29_LENGTH 54
#endif
#include "stg01/scripts/text.inc"
#include "stg01/scripts/values.inc"

#if REGION <= REGION_JAPAN
/* up to beach_script_table, each row's script, if it has one, and then its
 * runs of pages. the build reads the scripts' words and the pages' steps
 * from the disc */
static const struct script_page beach_runs_0[4] = {
    {TEXT_1, VALUE_1},
    {TEXT_2, VALUE_2},
    {TEXT_3, VALUE_3},
    {NULL, 0},
};
static const Sint16 beach_script_1[3] = {
#include "stg01/scripts/beach_script_1.inc"
};
static const Sint16 beach_script_2[3] = {
#include "stg01/scripts/beach_script_2.inc"
};
static const struct script_page beach_runs_2[2] = {
    {TEXT_4, VALUE_4},
    {NULL, 0},
};
static const Sint16 beach_script_3[5] = {
#include "stg01/scripts/beach_script_3.inc"
};
static const struct script_page beach_runs_3[3] = {
    {TEXT_5, VALUE_5},
    {TEXT_6, VALUE_6},
    {NULL, 0},
};
static const Sint16 beach_script_4[18] = {
#include "stg01/scripts/beach_script_4.inc"
};
static const struct script_page beach_runs_4[9] = {
    {TEXT_7, VALUE_7}, {TEXT_8, VALUE_8},   {NULL, 0},
    {TEXT_9, VALUE_9}, {NULL, 0},           {TEXT_10, VALUE_10},
    {NULL, 0},         {TEXT_11, VALUE_11}, {NULL, 0},
};
static const Sint16 beach_script_5[9] = {
#include "stg01/scripts/beach_script_5.inc"
};
static const struct script_page beach_runs_5[4] = {
    {TEXT_12, VALUE_12},
    {NULL, 0},
    {TEXT_13, VALUE_13},
    {NULL, 0},
};
static const Sint16 beach_script_6[10] = {
#include "stg01/scripts/beach_script_6.inc"
};
static const struct script_page beach_runs_6[4] = {
    {TEXT_12, VALUE_14},
    {NULL, 0},
    {TEXT_13, VALUE_15},
    {NULL, 0},
};
static const Sint16 beach_script_7[14] = {
#include "stg01/scripts/beach_script_7.inc"
};
static const struct script_page beach_runs_7[4] = {
    {TEXT_12, VALUE_16},
    {NULL, 0},
    {TEXT_13, VALUE_17},
    {NULL, 0},
};
static const Sint16 beach_script_8[3] = {
#include "stg01/scripts/beach_script_8.inc"
};
static const struct script_page beach_runs_8[3] = {
    {TEXT_14, VALUE_18},
    {TEXT_15, VALUE_19},
    {NULL, 0},
};
static const Sint16 beach_script_9[3] = {
#include "stg01/scripts/beach_script_9.inc"
};
static const struct script_page beach_runs_9[2] = {
    {TEXT_16, VALUE_20},
    {NULL, 0},
};
#else
/* each row's runs of pages in each text language, then each row's
 * script, which the five languages share, then the five tables, as US
 * lays them out. a script's words are the disc's, in its .inc file, and
 * a page's steps are the disc's too, in values.inc */
static const struct script_page beach_japanese_runs_8[3] = {
    {TEXT_1, VALUE_1},
    {TEXT_2, VALUE_2},
    {NULL, 0},
};
static const struct script_page beach_japanese_runs_9[2] = {
    {TEXT_3, VALUE_3},
    {NULL, 0},
};
static const struct script_page beach_japanese_runs_10[2] = {
    {TEXT_4, VALUE_4},
    {NULL, 0},
};
static const struct script_page beach_japanese_runs_11[2] = {
    {TEXT_5, VALUE_5},
    {NULL, 0},
};
static const struct script_page beach_english_runs_8[3] = {
    {TEXT_6, VALUE_6},
    {TEXT_7, VALUE_7},
    {NULL, 0},
};
static const struct script_page beach_english_runs_9[3] = {
    {TEXT_8, VALUE_8},
    {TEXT_9, VALUE_9},
    {NULL, 0},
};
static const struct script_page beach_english_runs_10[2] = {
    {TEXT_10, VALUE_10},
    {NULL, 0},
};
static const struct script_page beach_english_runs_11[2] = {
    {TEXT_11, VALUE_11},
    {NULL, 0},
};
static const struct script_page beach_french_runs_8[3] = {
    {TEXT_12, VALUE_12},
    {TEXT_13, VALUE_13},
    {NULL, 0},
};
static const struct script_page beach_french_runs_9[3] = {
    {TEXT_14, VALUE_14},
    {TEXT_15, VALUE_15},
    {NULL, 0},
};
static const struct script_page beach_french_runs_10[2] = {
    {TEXT_16, VALUE_16},
    {NULL, 0},
};
static const struct script_page beach_french_runs_11[2] = {
    {TEXT_17, VALUE_17},
    {NULL, 0},
};
static const struct script_page beach_spanish_runs_8[3] = {
    {TEXT_18, VALUE_18},
    {TEXT_19, VALUE_19},
    {NULL, 0},
};
static const struct script_page beach_spanish_runs_9[3] = {
    {TEXT_20, VALUE_20},
    {TEXT_21, VALUE_21},
    {NULL, 0},
};
static const struct script_page beach_spanish_runs_10[2] = {
    {TEXT_22, VALUE_22},
    {NULL, 0},
};
static const struct script_page beach_spanish_runs_11[2] = {
    {TEXT_23, VALUE_23},
    {NULL, 0},
};
static const struct script_page beach_german_runs_8[3] = {
    {TEXT_24, VALUE_24},
    {TEXT_25, VALUE_25},
    {NULL, 0},
};
static const struct script_page beach_german_runs_9[3] = {
    {TEXT_26, VALUE_26},
    {TEXT_27, VALUE_27},
    {NULL, 0},
};
static const struct script_page beach_german_runs_10[2] = {
    {TEXT_28, VALUE_28},
    {NULL, 0},
};
static const struct script_page beach_german_runs_11[2] = {
    {TEXT_29, VALUE_29},
    {NULL, 0},
};
static const Sint16 beach_script_1[3] = {
#include "stg01/scripts/beach_script_1.inc"
};
static const Sint16 beach_script_2[3] = {
#include "stg01/scripts/beach_script_2.inc"
};
static const Sint16 beach_script_3[5] = {
#include "stg01/scripts/beach_script_3.inc"
};
static const Sint16 beach_script_4[18] = {
#include "stg01/scripts/beach_script_4.inc"
};
static const Sint16 beach_script_5[9] = {
#include "stg01/scripts/beach_script_5.inc"
};
static const Sint16 beach_script_6[10] = {
#include "stg01/scripts/beach_script_6.inc"
};
static const Sint16 beach_script_7[14] = {
#include "stg01/scripts/beach_script_7.inc"
};
static const Sint16 beach_script_8[3] = {
#include "stg01/scripts/beach_script_8.inc"
};
static const Sint16 beach_script_9[3] = {
#include "stg01/scripts/beach_script_9.inc"
};
#endif
static const Sint16 beach_script_10[3] = {
#include "stg01/scripts/beach_script_10.inc"
};
#if REGION <= REGION_JAPAN
static const struct script_page beach_runs_10[2] = {
    {TEXT_17, VALUE_21},
    {NULL, 0},
};
#endif
static const Sint16 beach_script_11[3] = {
#include "stg01/scripts/beach_script_11.inc"
};
#if REGION <= REGION_JAPAN
static const struct script_page beach_runs_11[2] = {
    {TEXT_18, VALUE_22},
    {NULL, 0},
};
#endif

#if REGION <= REGION_JAPAN
/* 1ST_READ.BIN's stage_scripts names it for the stage */
const struct script_row beach_script_table[BEACH_SCRIPT_ROWS] = {
    {NULL, (void *)beach_runs_0},
    {(Sint16 *)beach_script_1, NULL},
    {(Sint16 *)beach_script_2, (void *)beach_runs_2},
    {(Sint16 *)beach_script_3, (void *)beach_runs_3},
    {(Sint16 *)beach_script_4, (void *)beach_runs_4},
    {(Sint16 *)beach_script_5, (void *)beach_runs_5},
    {(Sint16 *)beach_script_6, (void *)beach_runs_6},
    {(Sint16 *)beach_script_7, (void *)beach_runs_7},
    {(Sint16 *)beach_script_8, (void *)beach_runs_8},
    {(Sint16 *)beach_script_9, (void *)beach_runs_9},
    {(Sint16 *)beach_script_10, (void *)beach_runs_10},
    {(Sint16 *)beach_script_11, (void *)beach_runs_11},
};
#else
/* 1ST_READ.BIN's stage_scripts names each language's table for the stage */
const struct script_row beach_script_table[TEXT_LANGUAGES][BEACH_SCRIPT_ROWS] =
    {
        {
            {NULL, NULL},
            {(Sint16 *)beach_script_1, NULL},
            {(Sint16 *)beach_script_2, NULL},
            {(Sint16 *)beach_script_3, NULL},
            {(Sint16 *)beach_script_4, NULL},
            {(Sint16 *)beach_script_5, NULL},
            {(Sint16 *)beach_script_6, NULL},
            {(Sint16 *)beach_script_7, NULL},
            {(Sint16 *)beach_script_8, (void *)beach_japanese_runs_8},
            {(Sint16 *)beach_script_9, (void *)beach_japanese_runs_9},
            {(Sint16 *)beach_script_10, (void *)beach_japanese_runs_10},
            {(Sint16 *)beach_script_11, (void *)beach_japanese_runs_11},
        },
        {
            {NULL, NULL},
            {(Sint16 *)beach_script_1, NULL},
            {(Sint16 *)beach_script_2, NULL},
            {(Sint16 *)beach_script_3, NULL},
            {(Sint16 *)beach_script_4, NULL},
            {(Sint16 *)beach_script_5, NULL},
            {(Sint16 *)beach_script_6, NULL},
            {(Sint16 *)beach_script_7, NULL},
            {(Sint16 *)beach_script_8, (void *)beach_english_runs_8},
            {(Sint16 *)beach_script_9, (void *)beach_english_runs_9},
            {(Sint16 *)beach_script_10, (void *)beach_english_runs_10},
            {(Sint16 *)beach_script_11, (void *)beach_english_runs_11},
        },
        {
            {NULL, NULL},
            {(Sint16 *)beach_script_1, NULL},
            {(Sint16 *)beach_script_2, NULL},
            {(Sint16 *)beach_script_3, NULL},
            {(Sint16 *)beach_script_4, NULL},
            {(Sint16 *)beach_script_5, NULL},
            {(Sint16 *)beach_script_6, NULL},
            {(Sint16 *)beach_script_7, NULL},
            {(Sint16 *)beach_script_8, (void *)beach_french_runs_8},
            {(Sint16 *)beach_script_9, (void *)beach_french_runs_9},
            {(Sint16 *)beach_script_10, (void *)beach_french_runs_10},
            {(Sint16 *)beach_script_11, (void *)beach_french_runs_11},
        },
        {
            {NULL, NULL},
            {(Sint16 *)beach_script_1, NULL},
            {(Sint16 *)beach_script_2, NULL},
            {(Sint16 *)beach_script_3, NULL},
            {(Sint16 *)beach_script_4, NULL},
            {(Sint16 *)beach_script_5, NULL},
            {(Sint16 *)beach_script_6, NULL},
            {(Sint16 *)beach_script_7, NULL},
            {(Sint16 *)beach_script_8, (void *)beach_spanish_runs_8},
            {(Sint16 *)beach_script_9, (void *)beach_spanish_runs_9},
            {(Sint16 *)beach_script_10, (void *)beach_spanish_runs_10},
            {(Sint16 *)beach_script_11, (void *)beach_spanish_runs_11},
        },
        {
            {NULL, NULL},
            {(Sint16 *)beach_script_1, NULL},
            {(Sint16 *)beach_script_2, NULL},
            {(Sint16 *)beach_script_3, NULL},
            {(Sint16 *)beach_script_4, NULL},
            {(Sint16 *)beach_script_5, NULL},
            {(Sint16 *)beach_script_6, NULL},
            {(Sint16 *)beach_script_7, NULL},
            {(Sint16 *)beach_script_8, (void *)beach_german_runs_8},
            {(Sint16 *)beach_script_9, (void *)beach_german_runs_9},
            {(Sint16 *)beach_script_10, (void *)beach_german_runs_10},
            {(Sint16 *)beach_script_11, (void *)beach_german_runs_11},
        },
};
#endif
