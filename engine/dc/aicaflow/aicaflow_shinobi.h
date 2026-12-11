/* AICAflow on Shinobi: what the stand-ins call beside AICAflow's own API
 * (aicaflow_sound.c) */
#ifndef AICAFLOW_SHINOBI_H
#define AICAFLOW_SHINOBI_H

/* take the sound chip's DMA channel. call it before afx_init(), with
 * Shinobi's hardware and heap up: AICAflow replaces the sound library's
 * ARM7 driver, which would hold the channel. it returns 0, also where the
 * channel is taken already, or -1 where the channel won't open */
int afx_shinobi_init(void);
/* handle what the sound processor has reported, and so call AICAflow's end
 * and loop callbacks. call it once a frame from the main loop. AICAflow's
 * calls that take its lock do this too, so those callbacks may run within
 * any of them.
 *
 * those calls must not be made from an interrupt handler. the stream calls
 * that aicaflow/stream.h names as lock-free may be */
void afx_shinobi_poll(void);

#endif
