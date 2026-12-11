/* ALERTWND's first screen: at boot, with no memory card in any port, a
 * dialog says that the game cannot be saved until one is inserted */
#ifndef ALERTWND_CARD_NOTICE_H
#define ALERTWND_CARD_NOTICE_H

/* card_notice_start resets the tasks, the heap and the textures, and opens
 * the dialog. card_notice_step runs a frame: it returns 0 until A or Start
 * closes the dialog, then -1, and OVERLAY_RESET on the pads' quit, which ends
 * every task. card_notice_end releases the dialog's texture. start and end
 * return 0 */
int card_notice_start(void);
int card_notice_end(void);
int card_notice_step(void);

#endif
