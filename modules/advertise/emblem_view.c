/* the emblem screen, which the trial menu's third item opens: a list of
 * pages at the left and, at the right, the page under the cursor: labels,
 * and the emblems the save has won, each in its place on the page. the page
 * grows downward from its top as the cursor comes to it */
#include <ninja.h>
#include <sg_xpt.h>
#include <shinobi.h>

#include "advertise/back.h"
#include "advertise/buttons.h"
#include "advertise/draw.h"
#include "advertise/emblem_view.h"
#include "advertise/records.h"
#include "advertise/screen.h"
#include "advertise/sound.h"
#include "advertise/textures.h"
#include "advertise/trial.h"
#include "draw/screen.h"
#include "hud/menu.h"
#include "progress/emblem.h"
#include "system/pad.h"
#include "system/task.h"

#include "advertise/emblem_view/values.inc"

/* the list shows at most LIST_ROWS pages at a time, and scrolls to keep the
 * cursor off its top and bottom rows */
#define LIST_ROWS 5
#define PAGES 10

/* ava_emblemview's textures */
enum {
    EMBLEMVIEW_TITLE = 0,
    EMBLEMVIEW_LABEL = 1, /* the plate behind a label */
    EMBLEMVIEW_LABEL_SMALL = 2,
    EMBLEMVIEW_LABEL_SHADOW = 3,
    /* each page's name in the list, and its title */
    EMBLEMVIEW_BACK_LABEL = 14
};

/* the texture of ava_emblem that is the emblem */
#define EMBLEM_TEXTURE 0x04000000

/* no code sets state 1 */
enum emblem_view_state { EMBLEM_VIEW_WAIT = 0, EMBLEM_VIEW_DONE = 2 };

/* a thing on a page. a label is a plate, in color; an emblem shows where the
 * save has won the mission it names */
#define ITEM_SMALL 0x01 /* a label on the small plate */
#define ITEM_NUMBERED 0x02 /* an emblem whose number is number */
#define ITEM_EMBLEM 0x04 /* an emblem of a character's stage and mission */
#define ITEM_EMBLEMS (ITEM_NUMBERED | ITEM_EMBLEM)
#define ITEM_RELATIVE 0x10 /* at x and y from the thing before it */
struct emblem_item {
    Sint8 flags;
    Sint8 story; /* the story whose character's mission it is */
    Sint16 stage;
    int number; /* the mission, or the emblem's number */
    Float x, y;
    Uint32 color;
};

/* a page: its name in the list, its title, the title's offset, its things,
 * and its box */
struct emblem_page {
    Sint16 label;
    Sint16 title;
    Float title_x;
    const struct emblem_item *items;
    int count;
    Float x, y, width, height;
};

struct emblem_view {
    enum screen_mode mode;
    int back;
    int next;
    Float z;
    Float fade;
    Uint32 tint;
    enum emblem_view_state state;
    Uint8 pages[PAGES]; /* the list's pages; all are 0 */
    Uint32 cursor_color;
    Float pulse;
    Float grow; /* how far the page has grown, from 0 to 1 */
    Angle blink;
    Sint8 count; /* the pages in the list */
    Uint8 alpha;
    Uint8 top; /* the page at the list's top row */
    Uint8 cursor; /* the page shown */
};

/* the title's place and the list's: its names, its items and the cursor,
 * each row spacing below the one before, and the arrows */
static Float title_x = {VALUE_1};
static Float title_y = {VALUE_2};
static Float name_x = {VALUE_3};
static Float name_y = {VALUE_4};
static Float name_spacing = {VALUE_5};
static Float item_x = {VALUE_6};
static Float item_y = {VALUE_7};
static Float item_spacing = {VALUE_8};
static Float item_scale_x = {VALUE_9};
static Float item_scale_y = {VALUE_10};
static Float cursor_x = {VALUE_11};
static Float cursor_y = {VALUE_12};
static Float cursor_spacing = {VALUE_13};
static Float cursor_scale_x = {VALUE_14};
static Float cursor_scale_y = {VALUE_15};
static Float arrow_x = {VALUE_16};
static Float arrow_up_y = {VALUE_17};
static Float arrow_down_x = {VALUE_18}; /* unread */
static Float arrow_down_y = {VALUE_19};

/* a label's plate: its scale, and the shadow drawn over it, offset, scaled
 * and in color */
static Float label_scale_x = {VALUE_20};
static Float label_scale_y = {VALUE_21};
static Float label_shadow_x = {VALUE_22};
static Float label_shadow_y = {VALUE_23};
static Float label_shadow_scale = {VALUE_24};
static Uint32 label_shadow_color = {VALUE_25};
static Float small_scale_x = {VALUE_26};
static Float small_scale_y = {VALUE_27};
static Float small_shadow_x = {VALUE_28};
static Float small_shadow_y = {VALUE_29};
static Float small_shadow_scale_x = {VALUE_30};
static Float small_shadow_scale_y = {VALUE_31};
static Uint32 small_shadow_color = {VALUE_32};

/* each page's things */
static struct emblem_item page_1_items[40] = {
#include "advertise/emblem_view/page_1_items.inc"
};
static struct emblem_item page_2_items[20] = {
#include "advertise/emblem_view/page_2_items.inc"
};
static struct emblem_item page_3_items[20] = {
#include "advertise/emblem_view/page_3_items.inc"
};
static struct emblem_item page_4_items[12] = {
#include "advertise/emblem_view/page_4_items.inc"
};
static struct emblem_item page_5_items[20] = {
#include "advertise/emblem_view/page_5_items.inc"
};
static struct emblem_item page_6_items[16] = {
#include "advertise/emblem_view/page_6_items.inc"
};
static struct emblem_item page_7_items[24] = {
#include "advertise/emblem_view/page_7_items.inc"
};
static struct emblem_item page_8_items[20] = {
#include "advertise/emblem_view/page_8_items.inc"
};
static struct emblem_item page_9_items[10] = {
#include "advertise/emblem_view/page_9_items.inc"
};
static struct emblem_item page_10_items[14] = {
#include "advertise/emblem_view/page_10_items.inc"
};
static struct emblem_page emblem_pages[PAGES] = {
#include "advertise/emblem_view/emblem_pages.inc"
};

/* the screen's task. it lies in DEND, past the module's other data */
#pragma section END
static struct task *emblem_view_task = NULL;
#pragma section

/* the page under the cursor: its box, and its things, scaled down from its
 * top by how far it has grown */
static void emblem_view_draw_page(struct emblem_view *work)
{
    Float place_x;
    const struct emblem_page *page;
    const struct emblem_item *colors;
    const struct emblem_item *item;
    const struct emblem_item *items = emblem_pages[work->cursor].items;
    const struct emblem_item *numbers;
    struct save *save;
    int count = emblem_pages[work->cursor].count;
    int number;
    Float x;
    Float place_y;
    int i;
    Float y;
    Float scale_x;
    Float grow;

    screen_quad_colors(0x78117bff, 0x78002e67, 0x78117bff, 0x78002e67);
    (void)(page = &emblem_pages[work->cursor])->x;
    x = page->x;
    scale_x = 1.0F;
    y = page->y;
    grow = work->grow;
    screen_box_draw(x + (0.0F * scale_x), y + (0.0F * grow), work->z - 6.0F,
                    page->width * scale_x, page->height * grow);
    i = 0;
    item = items;
    numbers = colors = items;
    (void)item->stage;
#ifdef NONMATCHING
    /* Relative offsets accumulate from the last absolute placement. */
    place_x = place_y = 0.0F;
#endif
    for (; i < count; i++) {
        if (items[i].flags & ITEM_RELATIVE) {
            place_x += items[i].x;
            place_y += items[i].y;
        } else {
            place_x = items[i].x;
            place_y = items[i].y;
        }
        if (items[i].flags & ITEM_EMBLEMS) {
            save = record_save();
            if (items[i].flags & ITEM_NUMBERED) {
                number = numbers->number;
            } else {
                number = emblem_mission_number(story_characters[item->story],
                                               item->stage, item->number);
            }
            if (emblem_check(save, number)) {
                njSetTexture(&ava_emblem_texlist);
                screen_quad_color(0xffffffff);
                screen_quad_draw_scaled(EMBLEM_TEXTURE,
                                        x + ((place_x - x) * scale_x),
                                        ((place_y - y) * grow) + y,
                                        work->z - 14.0F, 1.0F, grow * 1.0F);
            }
        } else {
            screen_quad_colors(0x78117bff, 0x78002e67, 0x78117bff, 0x78002e67);
            njSetTexture(&ava_emblemview_texlist);
            screen_quad_color(colors->color);
            if (colors->flags & ITEM_SMALL) {
                screen_quad_draw_scaled(
                    EMBLEMVIEW_LABEL_SMALL, x + ((place_x - x) * scale_x),
                    y + ((place_y - y) * grow), work->z - 12.0F,
                    small_scale_x * scale_x, grow * small_scale_y);
                screen_quad_color(small_shadow_color);
                screen_quad_draw_scaled(
                    EMBLEMVIEW_LABEL_SHADOW,
                    x + (scale_x * (small_shadow_x + place_x - x)),
                    y + ((small_shadow_y + place_y - y) * grow),
                    work->z - 10.0F,
                    small_scale_x * small_shadow_scale_x * scale_x,
                    small_scale_y * small_shadow_scale_y * grow);
            } else {
                screen_quad_draw_scaled(
                    EMBLEMVIEW_LABEL, x + ((place_x - x) * scale_x),
                    y + ((place_y - y) * grow), work->z - 12.0F,
                    label_scale_x * scale_x, grow * label_scale_y);
                screen_quad_color(label_shadow_color);
                screen_quad_draw_scaled(
                    EMBLEMVIEW_LABEL_SHADOW,
                    x + ((label_shadow_x + place_x - x) * scale_x),
                    ((label_shadow_y + place_y - y) * grow) + y,
                    work->z - 10.0F,
                    label_scale_x * label_shadow_scale * scale_x,
                    label_scale_y * label_shadow_scale * grow);
            }
        }
        colors = colors + 1;
        item = item + 1;
        numbers = numbers + 1;
    }
}

/* the page's title, over the page */
static void emblem_view_draw_page_title(struct emblem_view *work)
{
    screen_quad_colors(0x78117bff, 0x78002e67, 0x78117bff, 0x78002e67);
    njSetTexture(&ava_emblemview_texlist);
    screen_quad_color(0xffffffff);
    screen_quad_draw(emblem_pages[work->cursor].title,
                     title_x + emblem_pages[work->cursor].title_x, title_y,
                     work->z - 14.0F);
}

/* the list: a box, the names of the pages on its rows, the cursor, and the
 * arrows where it scrolls on */
static void emblem_view_draw_list(struct emblem_view *work)
{
    int rows = work->count > LIST_ROWS ? LIST_ROWS : work->count;
    int row;
    Uint32 color;

    screen_quad_colors(0x78117bff, 0x78002e67, 0x78117bff, 0x78002e67);
    screen_box_draw(32.0F, 152.0F, work->z - 6.0F, 208.0F, 276.0F);
    for (row = 0; row < rows; row++) {
        njSetTexture(&ava_emblemview_texlist);
        screen_quad_color(0xffffffff);
        screen_quad_draw(
            emblem_pages[work->top + row].label,
            (emblem_pages[work->top + row].label == EMBLEMVIEW_BACK_LABEL
                 ? -64.0F
                 : 0.0F) +
                name_x,
            name_y + (row * name_spacing), work->z - 12.0F);
        if (work->cursor == work->top + row) {
            /* @hack type: alpha passed as a Sint8, as mini_game_select.c
             * has it. SHC then passes the byte as MOV.B loads it */
            /* NOLINTNEXTLINE(clang-diagnostic-deprecated-non-prototype) */
            menu_draw_column_cursor(
                (Sint8)work->alpha, cursor_x, cursor_y + (row * cursor_spacing),
                work->z - 14.0F, work->pulse * cursor_scale_x,
                work->pulse * cursor_scale_y);
            color = work->cursor_color;
        } else {
            color = 0xff12b4ff;
        }
        menu_draw_column_item(color, item_x, item_y + (row * item_spacing),
                              work->z - 8.0F, item_scale_x, item_scale_y);
    }
    if (work->top > 0) {
        scroll_arrow_draw(TRUE, arrow_x, arrow_up_y, work->z - 12.0F);
    }
    if (work->top + LIST_ROWS < work->count) {
        scroll_arrow_draw(FALSE, arrow_x, arrow_down_y, work->z - 12.0F);
    }
}

/* the list, of every page */
static void emblem_view_list_pages(struct emblem_view *work)
{
    /* @hack type: i a byte. as an int, 27 of emblem_view_list_pages's 27
     * words differ */
    Uint8 i;

    work->count = 0;
    /* NOLINTNEXTLINE(bugprone-too-small-loop-variable) */
    for (i = 0; i < sizeof(emblem_pages) / sizeof(emblem_pages[0]); i++) {
        work->pages[work->count] = 0;
        work->count++;
    }
}

static void emblem_view_reset(struct emblem_view *work)
{
    emblem_view_list_pages(work);
    work->state = EMBLEM_VIEW_WAIT;
    work->blink = 0;
    work->pulse = 1.0F;
    work->alpha = 0xff;
}

static void emblem_view_open(struct emblem_view *work)
{
    textures_load_screen(SCREEN_EMBLEM_VIEW);
    advertise_music_play(TUNE_TRIAL);
    emblem_view_reset(work);
    work->top = 0;
    work->grow = 0.0F;
    work->cursor = 0;
}

static void emblem_view_run(struct emblem_view *work)
{
    menu_cursor_step(&work->alpha, &work->blink, &work->pulse);
    work->cursor_color = 0xffff0000;
    switch (work->state) {
    case EMBLEM_VIEW_WAIT:
        work->cursor_color = menu_blend_color(
            0xff12b4ff, 0xffff0000, (njCos(work->blink) + 1.0F) * 0.5F);
        if (pad_press_repeat[0] & PDD_DGT_KU) {
            if (work->cursor > 0) {
                work->pulse = 1.5F;
                work->cursor--;
                if (work->top > 0 && work->cursor < work->top + 2) {
                    work->top--;
                }
                work->grow = 0.0F;
                se_move();
            }
        } else if (pad_press_repeat[0] & PDD_DGT_KD) {
            if (work->cursor < work->count - 1) {
                work->pulse = 1.5F;
                work->cursor++;
                if (work->cursor > work->top + 2 &&
                    work->top + LIST_ROWS < work->count) {
                    work->top++;
                }
                work->grow = 0.0F;
                se_move();
            }
        } else if (pad_choose_pressed()) {
            screen_go(work->next);
            work->state = EMBLEM_VIEW_DONE;
        } else if (pad_back_pressed() && textures_ready == TRUE) {
            screen_go(work->back);
            se_cancel();
            work->state = EMBLEM_VIEW_DONE;
        }
        break;
    case EMBLEM_VIEW_DONE:
        break;
    }
    work->grow += 0.1F;
    if (work->grow >= 1.0F) {
        work->grow = 1.0F;
    }
}

/* the title, on its band */
static void emblem_view_draw_title(struct emblem_view *work)
{
    screen_quad_color(0xffffffff);
    njSetTexture(&ava_emblemview_texlist);
    screen_quad_draw(EMBLEMVIEW_TITLE, 32.0F, 42.0F, work->z - 14.0F);
    screen_band_draw(0.0F, 32.0F, work->z - 8.0F, 565.0F, 42.0F);
}

static void emblem_view_init(struct task *task, struct screen_links *links)
{
    struct emblem_view *work = task->extra;

    work->back = links->back;
    work->next = links->next;
    work->z = 58000.0F;
    work->mode = SCREEN_HIDDEN;
    emblem_view_reset(work);
}

static void emblem_view_step(struct task *task)
{
    struct emblem_view *work = task->extra;

    if (ADVERTISE_WORK()->screen == SCREEN_EMBLEM_VIEW &&
        work->mode == SCREEN_HIDDEN) {
        emblem_view_open(work);
        work->fade = 0.0F;
        work->mode = SCREEN_OPENING;
    }
    if (ADVERTISE_WORK()->last_screen == SCREEN_EMBLEM_VIEW &&
        work->mode == SCREEN_SHOWN) {
        work->fade = 0.0F;
        work->mode = SCREEN_CLOSING;
    }
    switch (work->mode) {
    case SCREEN_HIDDEN:
        work->fade = 0.0F;
        work->tint = 0;
        break;
    case SCREEN_OPENING:
        work->tint = color_fade_in(work->fade);
        work->fade += 0.1F;
        if (work->fade >= 1.0F) {
            work->mode = SCREEN_SHOWN;
        }
        break;
    case SCREEN_SHOWN:
        work->fade = 0.0F;
        work->tint = 0xffffffff;
        ADVERTISE_WORK()->shown = SCREEN_EMBLEM_VIEW;
        emblem_view_run(work);
        break;
    case SCREEN_CLOSING:
        work->tint = color_fade_out(work->fade);
        work->fade += 0.1F;
        if (work->fade >= 1.0F) {
            textures_switch(SCREEN_EMBLEM_VIEW);
            ADVERTISE_WORK()->closed = 1;
            work->mode = SCREEN_HIDDEN;
        }
        break;
    }
}

static void emblem_view_draw(struct task *task)
{
    struct emblem_view *work = task->extra;

    if (work->tint) {
        screen_blend_alpha();
        screen_quad_tint(work->tint);
        back_draw(work->z - 2.0F);
        emblem_view_draw_title(work);
        emblem_view_draw_list(work);
        emblem_view_draw_page_title(work);
        emblem_view_draw_page(work);
    }
}

struct task *emblem_view_create(struct screen_links *links)
{
    struct task *task;
    struct emblem_view *work;

    if ((emblem_view_task = task = task_create(0, 4, emblem_view_step))) {
        work = heap_calloc(1, sizeof(struct emblem_view));
        task->extra = work;
        emblem_view_init(task, links);
        task->step = emblem_view_step;
        task->draw = emblem_view_draw;
    }
    return task;
}

void emblem_view_destroy(void)
{
    if (emblem_view_task) {
        task_destroy(emblem_view_task);
    }
}
