/* AICAflow on Shinobi: what a program calls beside AICAflow's own API.
 * README.md says how to build it and what it takes from the SDK */
#ifndef AICAFLOW_SHINOBI_H
#define AICAFLOW_SHINOBI_H

/* take the sound chip's DMA channel. call it before afx_init(), with
 * Shinobi's hardware and heap up and its sound library down: AICAflow
 * replaces that library's ARM7 driver, and the library holds the channel.
 * it returns 0, or -1 where the channel is open already */
int afx_shinobi_init(void);
/* give the channel back. call it after afx_shutdown() */
void afx_shinobi_exit(void);
/* handle what the sound processor has reported, and so call AICAflow's end
 * and loop callbacks. call it once a frame from the main loop. AICAflow's
 * calls that take its lock do this too, so those callbacks may run within
 * any of them.
 *
 * those calls must not be made from an interrupt handler. the stream calls
 * that aicaflow/stream.h names as lock-free may be */
void afx_shinobi_poll(void);

/* the layer's hardware self-test (selftest.c), in the library where dc.mk's
 * AICAFLOW builds it. it starts AICAflow, plays two streams, and shuts it
 * down again, so call it while the SDK's sound library is down */
void aicaflow_selftest(void);

#endif
