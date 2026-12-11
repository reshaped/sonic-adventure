/* the sound library's DSP effect, on AICAflow's DSP: what the stand-ins in
 * aicaflow_sound.c give sdSndSetFxPrg and sdSndSetFxOutPrm.
 *
 * the game's banks hold one program, "QSound&Reverb": an image of the
 * chip's DSP registers, its coefficients (COEF), its delay addresses
 * (MADRS) and its 128 steps (MPRO), which are AICAflow's DSP program as
 * they stand. its reverb reads the DSP's input 0 and writes the returns 0
 * and 1, and QSound reads the inputs 1 to 4 and writes the returns 2 and 3,
 * which AICAflow doesn't route. so the program's last steps are rewritten
 * here: each side's reverb, at its level, and QSound's output leave in one
 * sum through the returns 0 and 1, which play at the level and pan the
 * output bank gives the returns 2 and 3. the splits that play through
 * QSound alone are heard so, each on one of QSound's channels.
 *
 * a channel's place, as sdQsndSetPos gives it, is four of the program's
 * coefficients, which the SDK's driver took from a table of its own. the
 * disc's driver file holds AICAflow's firmware now, and the table behind
 * it (tools/qsound.py). a program's head says which coefficients are its
 * channels', as the SDK's driver reads it.
 *
 * the level the game gives an output counts from the bank's, as the SDK's
 * driver counts it: eight of its steps are one of the chip's, 3 dB. the
 * reverb's level is a coefficient of the program's too.
 *
 * the calls only record what the game asks for: afx_fx_frame, once a frame
 * from the main loop, installs the program, and gives the program that
 * runs the coefficients that changed, which keeps its delay. none of them
 * may be made from an interrupt handler */
#ifndef AICAFLOW_FX_H
#define AICAFLOW_FX_H

#include <stdint.h>

/* what the effect has counted since boot */
struct afx_fx_counts {
    uint32_t installs; /* the times AICAflow took the program */
    /* the times it refused it, as where sound memory has no room for the
     * program's delay: the effect is off then, until the game sets it */
    uint32_t refused;
#ifdef AICAFLOW_REPORT
    uint32_t ms_most; /* the longest an install has held the game */
#endif
};
extern struct afx_fx_counts afx_fx_counts;

/* keep the first program of the program bank, size bytes at data, in place
 * of the one there was. 0, or -1 for a bank that isn't one, or whose
 * program isn't the game's, or that finds no room here: then none is kept */
int afx_fx_program_attach(const void *data, uint32_t size);
/* keep the returns of the output bank's first output, in place of those
 * there were. 0, or -1 for a bank that isn't one */
int afx_fx_output_attach(const void *data, uint32_t size);
/* keep the table of QSound's places that begins at data, in place of none.
 * 0, or -1 for data that holds none, or that finds no room here: then
 * every channel stays where the bank's program has it */
int afx_fx_places_attach(const void *data);
/* have the program installed, at the next frame */
void afx_fx_set(void);
/* the level of output 0 or 1, the reverb's left and right, as
 * sdSndSetFxOutPrm gives it. any other output keeps the bank's */
void afx_fx_level(int output, int level);
/* the places of QSound's channels, as sdQsndSetPos gives them: a byte a
 * channel, whose top bit says the place is a new one */
void afx_fx_place(const int8_t *bytes);
/* turn the effect off and give its delay back to sound memory, for the
 * banks that are about to arrive, or once AICAflow's splash has had the
 * DSP: the next frame installs the program again, in the room left */
void afx_fx_release(void);
/* the frame's work, as the head of this file says */
void afx_fx_frame(void);

#endif
