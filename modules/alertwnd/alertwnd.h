/* ALERTWND's entry points: two screens main.c shows at boot, each a start,
 * an end and a step. the main loop calls them through alertwnd_entries, the
 * table at the module's head */
#ifndef ALERTWND_ALERTWND_H
#define ALERTWND_ALERTWND_H

enum alertwnd_screen_index {
    ALERTWND_CARD_NOTICE = 0,
    ALERTWND_PAL_CHOICE = 1,
    ALERTWND_SCREEN_COUNT = 2
};

struct alertwnd_screen {
    int (*start)(void);
    int (*end)(void);
    int (*step)(void);
};

/* the notice that no port holds a memory card, then the choice of a PAL
 * display's frame rate */
extern struct alertwnd_screen alertwnd_entries[ALERTWND_SCREEN_COUNT];

#endif
