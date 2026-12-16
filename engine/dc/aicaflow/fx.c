/* the sound library's DSP effect on AICAflow's DSP, as fx.h says */
#include <engine/dc/aicaflow/aicaflow_sound.h>
#include <engine/dc/aicaflow/fx.h>

#include <aicaflow/codec.h>
#include <aicaflow/dsp.h>
#include <aicaflow/host.h>
#include <aicaflow/result.h>
#ifdef AICAFLOW_REPORT
#include <platform_shim.h>
#endif

#include <stddef.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>

/* a bank's head: its type, then the count of its entries and the first
 * one's offset from the bank's start */
#define BANK_COUNT 0x0c
#define BANK_FIRST 0x10
/* a program: its name, the size of its delay ring (RBL), then the chip's
 * DSP registers from 0x3000 on, as the chip maps them, each in a word of
 * its own: COEF, MADRS and MPRO, four words a step */
#define PROGRAM_RBL 0x20
/* and, between them, what its QSound is, and the first of the coefficients
 * that place QSound's channels: the first channel's four lie
 * QSOUND_CHANNELS apart from there, and each further channel's one on */
#define PROGRAM_QSOUND 0x23
#define PROGRAM_QSOUND_FIRST 0x24
#define QSOUND_KINDS 0x30
#define QSOUND_FOUR 0x20 /* QSound of four channels */
#define QSOUND_CHANNELS 4
#define QSOUND_NONE 0xff
/* a place: its coefficients. the table holds PLACES of them, behind its
 * tag */
#define PLACE_COEFFICIENTS 4
#define PLACES 32
#define PLACES_TAG "QSND"
#define PLACES_BYTES (PLACES * PLACE_COEFFICIENTS * 2)
/* a channel's byte of sdQsndSetPos's: whether its place is new, and the
 * place */
#define PLACE_NEW 0x80
#define PLACE_BITS 0x7c
#define PLACE_SHIFT 2
#define PROGRAM_COEF 0x40
#define PROGRAM_MADRS 0x240
#define PROGRAM_MPRO 0x440
#define PROGRAM_BYTES (PROGRAM_MPRO + AFX_DSP_MPRO_WORDS * 4)
/* an output: the level and pan of each of the DSP's returns, a byte each.
 * the two that play are the returns 2 and 3's, QSound's */
#define OUTPUT_RETURNS 4
#define OUTPUT_BYTES (2 * OUTPUT_RETURNS)
#define OUTPUT_PLAYED 2
#define OUTPUTS_LEVELLED 2
/* a return's word: its level over its pan */
#define RETURN_LEVEL 0x0f
#define RETURN_LEVEL_SHIFT 8
#define RETURN_WORD 0x0f1f
/* the game's level for an output: LEVEL_STEPS of it are one of the chip's */
#define LEVEL_STEPS 8
#define LEVEL_MOST 127
/* a coefficient of 1, the largest, and of half a step of the chip's two, 3
 * dB, under it */
#define COEFFICIENT_ONE 32760
#define COEFFICIENT_STEP 23200
#define COEFFICIENT_BITS 0xfff8
/* the steps whose coefficients are the reverb's levels, left and right */
#define STEP_LEFT 123
#define STEP_RIGHT 125

/* a word of the program's steps: where it lies, what the game's program
 * holds there, and what plays */
struct fold {
    uint16_t at;
    uint16_t was;
    uint16_t is;
};

#define WORD(step, word) ((step) * 4 + (word))
/* the program's ends, rewritten. the reverb leaves its sides in TEMP 126
 * and 125, and wrote them to the returns 0 and 1 from there (steps 72 to
 * 75); QSound leaves its own in TEMP 120 and 119, and wrote them to the
 * returns 2 and 3 (steps 124 to 127), after a step that did nothing. now
 * step 123 takes the reverb's left by its coefficient, 124 adds QSound's,
 * 125 writes the sum to return 0 and takes the reverb's right, 126 adds
 * QSound's, and 127 writes that sum to return 1 */
static const struct fold folds[] = {
    {WORD(72, 0), 0xfc00, 0xfc00},  {WORD(73, 2), 0x1000, 0x0000},
    {WORD(74, 0), 0xfa00, 0xfa00},  {WORD(75, 2), 0x1100, 0x0000},
    {WORD(123, 0), 0x0000, 0xfc00}, {WORD(123, 1), 0x0000, 0x2000},
    {WORD(123, 2), 0x0000, 0x0002}, {WORD(124, 0), 0xf000, 0xf000},
    {WORD(124, 2), 0x0002, 0x0001}, {WORD(125, 0), 0x0000, 0xfa00},
    {WORD(125, 1), 0x0000, 0x2000}, {WORD(125, 2), 0x1200, 0x1002},
    {WORD(126, 0), 0xee00, 0xee00}, {WORD(126, 2), 0x0002, 0x0001},
    {WORD(127, 2), 0x1300, 0x1100},
};

#ifdef AICAFLOW_REPORT
struct afx_fx_counts afx_fx_counts;
#endif

/* the program, once a bank has given one, and whether it is the game's */
static afx_dsp_program_t *scene;
static uint8_t kept;
static uint8_t ring;
/* the first of the program's coefficients that place a channel, or
 * QSOUND_NONE */
static uint8_t qsound;
/* QSound's places, once the driver's file has given them */
static uint16_t (*places)[PLACE_COEFFICIENTS];
/* each channel's place, the channels the game has placed, and those whose
 * place the program that runs doesn't have */
static uint8_t placed[QSOUND_CHANNELS];
static uint8_t known;
static uint8_t moved;
/* the output bank's returns, and whether a bank has given them */
static uint8_t returns[OUTPUT_BYTES];
static uint8_t returned;
/* the levels the game gives the outputs 0 and 1 */
static int8_t levels[OUTPUTS_LEVELLED];
/* whether the program that runs isn't the one kept, and whether its levels
 * aren't the game's */
static uint8_t behind;
static uint8_t levelled;

/* count registers, each the low half of a word of the bank's */
static void registers_read(uint16_t *to, const uint8_t *from, uint32_t count)
{
    for (; count != 0; count--, from += 4) {
        *to++ = afx_read16(from);
    }
}

/* the first entry of the bank of type, size bytes at data, where the bank
 * holds its bytes, or null */
static const uint8_t *bank_first(const void *data, uint32_t size,
                                 const char *type, uint32_t bytes)
{
    const uint8_t *bank = data;
    uint32_t at;

    if (bank == NULL || size < BANK_FIRST + 4 || memcmp(bank, type, 4) != 0 ||
        afx_read32(bank + BANK_COUNT) == 0) {
        return NULL;
    }
    at = afx_read32(bank + BANK_FIRST);
    return afx_range(at, bytes, size) ? bank + at : NULL;
}

int afx_fx_program_attach(const void *data, uint32_t size)
{
    const uint8_t *program = bank_first(data, size, "SFPB", PROGRAM_BYTES);
    uint16_t *words;
    uint32_t i;

    kept = 0;
    if (program == NULL) {
        return -1;
    }
    if (scene == NULL) {
        scene = malloc(sizeof(*scene));
        if (scene == NULL) {
            return -1;
        }
    }
    words = scene->words;
    registers_read(words, program + PROGRAM_MPRO, AFX_DSP_MPRO_WORDS);
    registers_read(words + AFX_DSP_MPRO_WORDS, program + PROGRAM_COEF,
                   AFX_DSP_COEFFICIENTS);
    registers_read(words + AFX_DSP_MPRO_WORDS + AFX_DSP_COEFFICIENTS,
                   program + PROGRAM_MADRS, AFX_DSP_ADDRESSES);
    ring = program[PROGRAM_RBL];
    qsound = QSOUND_NONE;
    if ((program[PROGRAM_QSOUND] & QSOUND_KINDS) == QSOUND_FOUR &&
        program[PROGRAM_QSOUND_FIRST] <=
            AFX_DSP_COEFFICIENTS - QSOUND_CHANNELS * PLACE_COEFFICIENTS) {
        qsound = program[PROGRAM_QSOUND_FIRST];
    }
    for (i = 0; i < sizeof(folds) / sizeof(folds[0]); i++) {
        if (words[folds[i].at] != folds[i].was) {
            return -1;
        }
        words[folds[i].at] = folds[i].is;
    }
    kept = 1;
    /* the program that runs is the last one: install this one */
    behind = 1;
    return 0;
}

int afx_fx_output_attach(const void *data, uint32_t size)
{
    const uint8_t *output = bank_first(data, size, "SFOB", OUTPUT_BYTES);

    returned = 0;
    if (output == NULL) {
        return -1;
    }
    memcpy(returns, output, OUTPUT_BYTES);
    returned = 1;
    /* the returns are the install's: install again */
    behind = 1;
    return 0;
}

int afx_fx_places_attach(const void *data)
{
    const uint8_t *table = data;

    if (places != NULL || memcmp(table, PLACES_TAG, 4) != 0) {
        return -1;
    }
    places = malloc(PLACES_BYTES);
    if (places == NULL) {
        return -1;
    }
    memcpy(places, table + 4, PLACES_BYTES);
    return 0;
}

void afx_fx_release(void)
{
    (void)afx_dsp_scene_disable();
    behind = 1;
}

void afx_fx_level(int output, int level)
{
    if (output >= 0 && output < OUTPUTS_LEVELLED && levels[output] != level) {
        levels[output] = (int8_t)level;
        levelled = 1;
    }
}

void afx_fx_place(const int8_t *bytes)
{
    uint32_t channel;

    if (places == NULL) {
        return;
    }
    for (channel = 0; channel < QSOUND_CHANNELS; channel++) {
        if (bytes[channel] & PLACE_NEW) {
            placed[channel] =
                (uint8_t)((bytes[channel] & PLACE_BITS) >> PLACE_SHIFT);
            known |= (uint8_t)(1U << channel);
            moved |= (uint8_t)(1U << channel);
        }
    }
}

/* the coefficient that plays the reverb at output's level: the bank's and
 * the game's in one, as the SDK's driver adds them, each of the chip's
 * steps under its highest 3 dB lower, and none at its lowest */
static uint16_t level_coefficient(int output)
{
    int level =
        levels[output] + LEVEL_STEPS * (returns[2 * output] & RETURN_LEVEL);
    uint32_t under;
    uint32_t coefficient;

    if (level > LEVEL_MOST) {
        level = LEVEL_MOST;
    }
    if (level < LEVEL_STEPS) {
        return 0;
    }
    under = (uint32_t)(RETURN_LEVEL - level / LEVEL_STEPS);
    coefficient =
        (under & 1 ? COEFFICIENT_STEP : COEFFICIENT_ONE) >> (under >> 1);
    return (uint16_t)(coefficient & COEFFICIENT_BITS);
}

/* the word of return, 0 or 1: the bank's for the return QSound wrote */
static uint16_t return_word(int index)
{
    const uint8_t *at = &returns[2 * (OUTPUT_PLAYED + index)];

    return (uint16_t)((at[0] << RETURN_LEVEL_SHIFT | at[1]) & RETURN_WORD);
}

/* give the program's coefficient at index the value: the program that
 * runs, if it is the game's, or else the one the frame is about to
 * install. a program AICAflow says isn't running is one to install */
static void coefficient_set(uint32_t index, uint16_t value)
{
    scene->words[AFX_DSP_MPRO_WORDS + index] = value;
    if (!behind &&
        afx_dsp_scene_coefficient((uint8_t)index, (int16_t)value) != AFX_OK) {
        behind = 1;
    }
}

void afx_fx_frame(void)
{
    uint16_t *words;
    uint32_t channel;
    uint32_t i;
#ifdef AICAFLOW_REPORT
    uint32_t began = (uint32_t)afx_host_timer_ms_gettime64();
#endif

    if (!kept || !returned) {
        return;
    }
    /* a program to install takes every level and place the game has given,
     * as its bank's coefficients are all it has */
    if (behind || levelled) {
        coefficient_set(STEP_LEFT, level_coefficient(0));
        coefficient_set(STEP_RIGHT, level_coefficient(1));
    }
    for (channel = 0; qsound != QSOUND_NONE && channel < QSOUND_CHANNELS;
         channel++) {
        if (((behind ? known : moved) >> channel & 1) != 0) {
            for (i = 0; i < PLACE_COEFFICIENTS; i++) {
                coefficient_set(qsound + i * QSOUND_CHANNELS + channel,
                                places[placed[channel]][i]);
            }
        }
    }
    levelled = 0;
    moved = 0;
    if (!behind) {
        return;
    }
    behind = 0;
    words = scene->words;
    words[AFX_DSP_PROGRAM_WORDS - 2] = return_word(0);
    words[AFX_DSP_PROGRAM_WORDS - 1] = return_word(1);
    if (afx_dsp_scene_program_ring(scene, sizeof(*scene), ring) == AFX_OK) {
        AFX_COUNT(afx_fx_counts.installs++);
    } else {
        AFX_COUNT(afx_fx_counts.refused++);
    }
#ifdef AICAFLOW_REPORT
    began = (uint32_t)afx_host_timer_ms_gettime64() - began;
    if (began > afx_fx_counts.ms_most) {
        afx_fx_counts.ms_most = began;
    }
#endif
}
