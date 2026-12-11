/* ALERTWND's second screen: on a PAL console, the choice of the display's
 * frame rate, 50 Hz or 60 Hz, with a test of 60 Hz. much of its code is a
 * copy of ADVERTISE's (advertise/draw.h, advertise/back.h and the TV setting
 * screen, advertise/tv_setting.h) */
#ifndef ALERTWND_PAL_CHOICE_H
#define ALERTWND_PAL_CHOICE_H

#include <sg_xpt.h>

/* the screen's entries, which alertwnd_entries lists. start and end return
 * 0. step returns 0 until the screen has closed, then the display chosen: 1
 * for 50 Hz, 2 for 60 Hz. the screen has then switched the display to it */
int pal_choice_start(void);
int pal_choice_end(void);
int pal_choice_step(void);
/* ADVERTISE's color_fade_in: clear white at 0 to opaque white at 1. nothing
 * outside the screen calls it */
Uint32 pal_choice_fade_in(Float fade);

#endif
