/* ALERTWND's entry points: two screens main.c shows at boot, each a start,
 * an end and a step. the main loop calls them through alertwnd_entries, the
 * table at the module's head */
#ifndef ALERTWND_ALERTWND_H
#define ALERTWND_ALERTWND_H

struct alertwnd_screen {
    int (*start)(void);
    int (*end)(void);
    int (*step)(void);
};

/* the notice that no port holds a memory card, then the choice of a PAL
 * display's frame rate */
extern struct alertwnd_screen alertwnd_entries[2];

#endif
