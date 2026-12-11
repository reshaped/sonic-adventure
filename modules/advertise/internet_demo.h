/* the internet demo screen: a show of pictures to music, run from a script.
 * new in US 1.005, which links it after dialog.c; Japan 1.007 has no
 * counterpart */
#ifndef ADVERTISE_INTERNET_DEMO_H
#define ADVERTISE_INTERNET_DEMO_H

struct screen_links;
struct task;

/* the screen's create and destroy, which screen.c lists with the other
 * screens' */
struct task *internet_demo_create(struct screen_links *links);
void internet_demo_destroy(void);

#endif
