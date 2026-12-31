/* owner.c's calls beyond those it defines under Kamui's names, for its 60 fps
 * frame. sa_present_mode sets the rate. a split frame shows two pictures for
 * one frame of play, and present.c flips the first by owner_flip_on */
#ifndef ENGINE_DC_OWNER_H
#define ENGINE_DC_OWNER_H

#include <kamui.h>

/* where on is TRUE, show each picture when rendered, at 60 fps. each vblank
 * that owner.c's count_down lets through shows the last render. it also
 * starts the oldest picture the tile accelerator finished, whether a flip
 * waits or not. a flip waits for the tile accelerator to take its lists. it
 * waits for the slot before it, whose bank the next slot takes, to be past
 * its render. kmFlipFrameBuffer's flip also waits for such a vblank. where on
 * is FALSE the frame turns Kamui's at the first such vblank where no finished
 * picture waits. Kamui's frame starts a render only as a flip ends.
 * a flip ahead of that vblank waits for it, so it goes on in Kamui's frame.
 * sa_present_mode calls owner_sixty once a frame */
void owner_sixty(int on);
/* discard the overflowed bank's polygon DMA and pending list-end events.
 * the Kamui request queues implement this alongside their interrupt handler.
 * a texture transfer ahead of the polygons ends only in that handler, so the
 * caller runs in the foreground with the level 6 interrupt enabled, as
 * owner.c's flips and kmResetPointer do */
void owner_discard_lists(void);
/* kmFlipFrameBuffer for a split frame's first picture. at 60 fps its flip
 * waits for no vblank. it goes on once the tile accelerator has the lists
 * and the next slot's bank is free */
KMSTATUS owner_flip_on(void);

/* TMU0 counts and SH-4 cycle rates calibrated against hardware VBlank
 * interrupts, initialized to stock 200 MHz values */
extern volatile KMDWORD owner_vsync_counts;
extern volatile KMDWORD owner_pal_vsync_counts;
extern volatile KMDWORD owner_counts_per_second;
extern volatile KMDWORD owner_counts_per_4ms;
extern volatile KMDWORD owner_cycles_hundredth;

static inline KMDWORD owner_counts_to_micro(KMDWORD counts)
{
    KMDWORD k = owner_counts_per_4ms;
    KMDWORD blocks = counts / k;
    KMDWORD rest = ((counts % k) * 4000U) / k;

    if (blocks > 1073741U || (blocks == 1073741U && rest > 3280U)) {
        return 0xfffffff0U;
    }
    return blocks * 4000U + rest;
}

#ifdef OWNER_PICTURES
enum { STOP_ON_REFUSAL = 1, STOP_ON_HOLD = 2, FROZEN = 4, RESTART = 8 };
enum { MAIN_RECORDS = 32, IRQ_RECORDS = 64 };

struct picture_record {
    KMDWORD sequence, tick, mark, serial, detail;
};

/* Each mark counts in events[mark - 1]. The foreground writes the
 * first four counts and the presenter results. The handler writes
 * the remaining counts and the display figures. Each set of event
 * counts must add up to its ring's published count. */
enum { PICTURE_EVENTS = 11, PICTURE_RESULTS = 12 };
struct picture_totals {
    KMDWORD events[PICTURE_EVENTS];
    KMDWORD results[PICTURE_RESULTS];
    KMDWORD extra_steps, first_flips, late_pairs;
    KMDWORD overflows, unfinished, fast_holds, render_pending;
    KMDWORD field_skips, blocked;
    KMDWORD pipeline[8];
    KMDWORD streak, longest;
};

struct picture_history {
    KMDWORD control, main_count, irq_count;
    struct picture_record main[MAIN_RECORDS];
    struct picture_record irq[IRQ_RECORDS];
    KMDWORD generation;
    struct picture_totals totals;
};
extern volatile struct picture_history owner_pictures;

/* The readout supplies the step that just finished and the outcome it
 * would display. The owner adds the slot and interrupt history. */
void owner_note_step(KMDWORD step);
void owner_note_result(KMDWORD result, int refused);
#endif

#endif
