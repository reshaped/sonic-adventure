/* the Dreamcast's crash screen: where the game stopped, written straight into
 * the frame buffer the screen shows, with no draw of the renderer's. each
 * exception and interrupt whose handler is still Shinobi's syIntBrkRteRte
 * writes it, with its cause, and stops there, on a stack of its own, where
 * syIntBrkRteRte would put the stopped code's registers back, set SR.BL and
 * jump to 0xac000010. what a retail console does there is not established.
 * dreamcast.h's port_stop writes it for a failure the game names. a game
 * that ends no frame and sends no picture to be shown for CRASH_HANG vblanks
 * writes it from the vblank interrupt, and goes on.
 *
 * the vblank's count finds a game that has stopped sending pictures while
 * the interrupt still runs. it finds no stop in which no vblank runs its
 * chain: a loop with SR.BL set or interrupts masked at level 6 or above, as
 * each handler runs until it lowers its mask, one in a handler the vblank's
 * chain runs ahead of its own, and an exception under SR.BL, which resets
 * the CPU. the sound CPU plays on through each */
#ifndef ENGINE_DC_CRASH_H
#define ENGINE_DC_CRASH_H

/* a frame ended: the game is running. the first call joins the vblank's
 * chain */
void crash_frame(void);

#endif
