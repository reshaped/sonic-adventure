/* the emblem screen, which the trial menu's third item opens: a list of
 * pages, each a box of the emblems won. new in US 1.005, which links it after
 * dialog.c; Japan 1.007 has no counterpart */
#ifndef ADVERTISE_EMBLEM_VIEW_H
#define ADVERTISE_EMBLEM_VIEW_H

struct screen_links;
struct task;

/* the screen's create and destroy, which screen.c lists with the other
 * screens' */
struct task *emblem_view_create(struct screen_links *links);
void emblem_view_destroy(void);

#endif
