/* the TV setting screen, which the options screen opens: the display's frame
 * rate on a PAL console. US 1.005 links it after dialog.c, and Japan 1.007
 * has no counterpart */
#ifndef ADVERTISE_TV_SETTING_H
#define ADVERTISE_TV_SETTING_H

struct menu_view;
struct screen_links;
struct task;

/* the screen's create and destroy, which screen.c lists with the other
 * screens' */
struct task *tv_setting_create(struct screen_links *links);
void tv_setting_destroy(void);

/* the TV setting menu's draw, which menus.c names: the note on the item under
 * the cursor, in a box */
void tv_setting_draw_note(struct menu_view *view);

#endif
