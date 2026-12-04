/* the Dreamcast's crash screen: where the game stopped, written straight into
 * the frame buffer the screen shows, with no draw of the renderer's. each
 * exception and interrupt whose handler is still Shinobi's syIntBrkRteRte
 * writes it, with its cause, and stops there, on a stack of its own, where
 * syIntBrkRteRte would put the stopped code's registers back, set SR.BL and
 * jump to 0xac000010. dreamcast.h's port_stop writes it for a failure the
 * game names. a game that ends no frame and sends no picture to be shown for
 * CRASH_HANG vblanks writes it from the vblank interrupt, and goes on.
 *
 * the vblank's count finds a game that has stopped sending pictures while
 * the interrupt still runs. a priority-15 timer 2 watchdog (TUNI2, once a
 * second, armed on the first observed vblank callback; TMU1 belongs to the
 * game's frame timer in src/system/timer.c) watches the vblank counter itself
 * and writes a STALL report after STALL_TICKS seconds without a vblank,
 * catching hangs with SR.BL clear and SR.IMASK below 15 (including level 6 to
 * 14 or a wedged vblank/bus handler). a hang with SR.BL set, with SR.IMASK at
 * 15, or an exception under SR.BL (which resets the CPU) remains outside it.
 * the sound CPU plays on through each */
#ifndef ENGINE_DC_CRASH_H
#define ENGINE_DC_CRASH_H

/* a frame ended: the game is running. the first call joins the vblank's
 * chain */
void crash_frame(void);

#endif
