/* the TV setting screen, which the options screen opens on a PAL console: a
 * menu of the display's frame rate, 50 Hz or 60 Hz, or a test of 60 Hz. the
 * test switches the display to 60 Hz, counts down 3, 2, 1 over a test
 * picture, and switches back. the display chosen is set as the screen
 * closes. ALERTWND's PAL choice screen is a copy of it */
#include <ninja.h>
#include <sg_xpt.h>

#include "advertise/back.h"
#include "advertise/draw.h"
#include "advertise/menus.h"
#include "advertise/screen.h"
#include "advertise/textures.h"
#include "advertise/tv_setting.h"
#include "draw/draw.h"
#include "draw/fade.h"
#include "draw/screen.h"
#include "draw/text.h"
#include "hud/menu.h"
#include "main.h"
#include "system/task.h"
#include "system/util.h"

#include "advertise/tv_setting/values.inc"

/* njInitSystem's 640x480 PAL display, not interlaced, main.c's
 * RESOLUTION_640x480_PALNI */
#define RESOLUTION_640X480_PALNI (NJD_RESOLUTION_640x480_NTSCNI | 0x2)

/* the display system_boot_init set up: 0 for NTSC, 1 for PAL at 50 frames
 * a second and 2 for VGA (main.c). it has no name yet */
extern int dat_8c754c04;

/* the displays the menu chooses between, as tv_setting_set_display takes
 * them. TV_DISPLAY_NONE changes nothing */
enum tv_display { TV_DISPLAY_NONE, TV_DISPLAY_50HZ, TV_DISPLAY_60HZ };

/* while it is shown: the menu opens, waits for a choice, and either the
 * screen goes on or the test runs, and the menu opens again */
enum tv_setting_state {
    TV_STATE_MENU = 0,
    TV_STATE_WAIT = 1,
    /* no code sets state 2 */
    TV_STATE_TEST_START = 3,
    TV_STATE_TEST = 4,
    TV_STATE_DONE = 5
};

/* the menu's items */
enum { TV_ITEM_50HZ, TV_ITEM_60HZ, TV_ITEM_TEST };

/* the steps each count of the test shows for */
#define TEST_PAGE_STEPS 60
/* the test's pages: the picture fading in, the counts 3, 2 and 1, and the
 * picture fading out */
#define TEST_PAGE_FADE_IN ((Uint32) - 1)
#define TEST_PAGE_FADE_OUT 3
#define TEST_PAGES 4

struct tv_setting {
    enum screen_mode mode;
    int back;
    int next;
    Float z;
    Float fade;
    Uint32 tint;
    enum tv_setting_state state;
    Sint8 unread[13];
    Sint8 cursor; /* the item the menu opens on */
    Uint32 page; /* the test's page */
    Uint32 timer; /* the steps the page has shown */
    Sint8 display; /* the display chosen, a tv_display */
};

/* a note under the menu, for each item: lines of tvsetting's textures */
struct tv_note {
    int count;
    const struct menu_item *lines;
    Float x, y; /* unread */
    int texture; /* unread: the item's label */
};

/* the notes' scale, and the box around them */
static Float note_scale_x = {VALUE_1};
static Float note_scale_y = {VALUE_2};
static Float note_box_x = {VALUE_3};
static Float note_box_y = {VALUE_4};
static Float note_box_width = {VALUE_5};
static Float note_box_height = {VALUE_6};
/* the count's size, how much it grows as it fades, and its middle */
static Float count_size = {VALUE_7};
static Float count_growth = {VALUE_8};
static Float count_x = {VALUE_9};
static Float count_y = {VALUE_10};

static struct menu_item note_50hz_lines[2] = {
    {VALUE_11, VALUE_12, TVSETTING_50HZ_NOTE_1},
    {VALUE_13, VALUE_14, TVSETTING_50HZ_NOTE_2},
};
static struct menu_item note_60hz_lines[2] = {
    {VALUE_15, VALUE_16, TVSETTING_60HZ_NOTE_1},
    {VALUE_17, VALUE_18, TVSETTING_60HZ_NOTE_2},
};
static struct menu_item note_test_lines[4] = {
    {VALUE_19, VALUE_20, TVSETTING_TEST_NOTE_1},
    {VALUE_21, VALUE_22, TVSETTING_TEST_NOTE_2},
    {VALUE_23, VALUE_24, TVSETTING_TEST_NOTE_3},
    {VALUE_25, VALUE_26, TVSETTING_TEST_NOTE_4},
};
static struct tv_note tv_notes[3] = {
    {2, note_50hz_lines, VALUE_27, VALUE_28, TVSETTING_50HZ},
    {2, note_60hz_lines, VALUE_29, VALUE_30, TVSETTING_60HZ},
    {4, note_test_lines, VALUE_31, VALUE_32, TVSETTING_TEST},
};

/* the screen's task. it lies in DEND, past the module's other data */
#pragma section END
static struct task *tv_setting_task = NULL;
#pragma section

/* draw the test picture, eight textures from first laid out as
 * back_parts lays out ava_back's */
static void tv_setting_draw_pattern(int first, Float z)
{
    screen_quad_draw(first++, 0.0F, 0.0F, z);
    screen_quad_draw(first++, 0.0F, 256.0F, z);
    screen_quad_draw(first++, 256.0F, 0.0F, z);
    screen_quad_draw(first++, 256.0F, 256.0F, z);
    screen_quad_draw(first++, 512.0F, 0.0F, z);
    screen_quad_draw(first++, 512.0F, 128.0F, z);
    screen_quad_draw(first++, 512.0F, 256.0F, z);
    screen_quad_draw(first, 512.0F, 384.0F, z);
}

/* draw texlist's texture as a sprite in color, its middle at x and y,
 * scaled and turned by ang */
static void tv_setting_draw_sprite(Uint32 color, NJS_TEXLIST *texlist,
                                   int texture, Float x, Float y, Float z,
                                   Float scale_x, Float scale_y, Angle ang)
{
    NJS_TEXANIM anim;
    NJS_SPRITE sprite;

    anim.sx = 2;
    anim.sy = 2;
    anim.cx = 1;
    anim.cy = 1;
    anim.u1 = 0;
    anim.v1 = 0;
    anim.u2 = 0xff;
    anim.v2 = 0xff;
    anim.texid = texture;
    anim.attr = 0;
    sprite.p.x = x;
    sprite.p.y = y;
    sprite.p.z = z;
    sprite.sx = scale_x;
    sprite.sy = scale_y;
    sprite.ang = ang;
    sprite.tlist = texlist;
    sprite.tanim = &anim;
    njColorBlendingMode(NJD_SOURCE_COLOR, NJD_COLOR_BLENDING_SRCALPHA);
    njColorBlendingMode(NJD_DESTINATION_COLOR, NJD_COLOR_BLENDING_INVSRCALPHA);
    draw_control_save();
    njControl3D(NJD_CONTROL_3D_CONSTANT_MATERIAL);
    draw_set_material((color >> 24 & 0xff) * (1.0F / 256.0F),
                      (color >> 16 & 0xff) * (1.0F / 256.0F),
                      (color >> 8 & 0xff) * (1.0F / 256.0F),
                      (color & 0xff) * (1.0F / 256.0F));
    njDrawSprite2D(&sprite, 0, -z,
                   NJD_SPRITE_ANGLE | NJD_SPRITE_COLOR | NJD_SPRITE_ALPHA);
    draw_set_material(0.0F, 0.0F, 0.0F, 0.0F);
    draw_control_restore();
}

/* (tv_setting.h) */
void tv_setting_draw_note(struct menu_view *view)
{
    struct tv_note *note;
    int count;
    const struct menu_item *line;
    int i;

    njSetTexture(&tvsetting_texlist);
    screen_quad_color(0xffffffff);
    note = &tv_notes[view->cursor];
    count = note->count;
    line = note->lines;
    for (i = 0; i < count; i++) {
        screen_quad_draw_scaled(line->texture, line->x, line->y,
                                view->z - 10.0F, note_scale_x, note_scale_y);
        line++;
    }
    screen_quad_colors(0x78002e67, 0x78117bff, 0x78002e67, 0x78117bff);
    screen_box_draw(note_box_x, note_box_y, view->z - 8.0F, note_box_width,
                    note_box_height);
}

/* the menu opens again, on its first item, with no display chosen */
static void tv_setting_open(struct tv_setting *work)
{
    work[0].display = TV_DISPLAY_NONE;
    work[0].state = TV_STATE_MENU;
    work[0].cursor = TV_ITEM_50HZ;
}

/* release the screen's textures, change the display if display names one,
 * and load the textures again. keep records the display for the game */
static void tv_setting_set_display(int display, int keep)
{
    NJS_COLOR color;

    textures_switch(SCREEN_TV_SETTING);
    switch (display) {
    case TV_DISPLAY_50HZ:
    case TV_DISPLAY_60HZ:
        njWaitVSync();
        njReleaseTextureAll();
        njExitPrint();
        if (display == TV_DISPLAY_50HZ) {
            if (keep) {
                dat_8c754c04 = 1;
            }
            njChangeSystem(RESOLUTION_640X480_PALNI,
                           NJD_FRAMEBUFFER_MODE_RGB565, 1);
        } else {
            if (keep) {
                dat_8c754c04 = 0;
            }
            njChangeSystem(NJD_RESOLUTION_640x480_NTSCNI,
                           NJD_FRAMEBUFFER_MODE_RGB565, 1);
        }
        njInitVertexBuffer(-1, 0, 0x20000, 0, 0x8000);
        njInitPrint(NULL, 0, 0);
        text_style_init(NULL, 0, 0);
        njPrintSize(16);
        njWaitVSync();
        game_release_textures();
        display_reset_full();
        njSetBackColor(0xff000000, 0xff000000, 0xff000000);
        color.argb.a = 0;
        color.argb.r = 0;
        color.argb.g = 0;
        color.argb.b = 0;
        fade_set_cover(&color);
        break;
    default:
        break;
    }
    textures_load_screen(SCREEN_TV_SETTING);
}

static void tv_setting_run(struct tv_setting *work)
{
    int item;

    switch (work->state) {
    case TV_STATE_MENU:
        work->state = TV_STATE_WAIT;
        /* NOLINTNEXTLINE(clang-diagnostic-deprecated-non-prototype) */
        advertise_menu_popup(TV_SETTING_MENU, work->cursor, NULL);
        break;
    case TV_STATE_WAIT:
        if ((Sint8)(item = menu_result()) >= 0) {
            work->cursor = item;
            switch ((Sint8)item) {
            case TV_ITEM_50HZ:
                work->display = TV_DISPLAY_50HZ;
                screen_go(work->next);
                work->state = TV_STATE_DONE;
                break;
            case TV_ITEM_60HZ:
                work->display = TV_DISPLAY_60HZ;
                screen_go(work->next);
                work->state = TV_STATE_DONE;
                break;
            case TV_ITEM_TEST:
                work->state = TV_STATE_TEST_START;
                break;
            default:
                screen_go(work->back);
                work->state = TV_STATE_DONE;
                break;
            }
        }
        break;
    case TV_STATE_TEST_START:
        tv_setting_set_display(TV_DISPLAY_60HZ, FALSE);
        work->state = TV_STATE_TEST;
        work->timer = 0;
        work->page = TEST_PAGE_FADE_IN;
        /* fall through */
    case TV_STATE_TEST:
        if (work->timer++ > TEST_PAGE_STEPS) {
            work->timer = 0;
            work->page++;
            if (work->page >= TEST_PAGES) {
                tv_setting_set_display(dat_8c754c04 == 1 ? TV_DISPLAY_50HZ
                                                         : TV_DISPLAY_60HZ,
                                       FALSE);
                work->state = TV_STATE_MENU;
            }
        }
        break;
    case TV_STATE_DONE:
        break;
    }
}

/* the title, on its band */
static void tv_setting_draw_title(struct tv_setting *work)
{
    screen_quad_color(0xffffffff);
    njSetTexture(&tvsetting_texlist);
    screen_quad_draw(TVSETTING_TITLE, 32.0F, 42.0F, work->z - 12.0F);
    screen_band_draw(0.0F, 32.0F, work->z - 10.0F, 565.0F, 42.0F);
}

/* the test: the picture, and over it the count */
static void tv_setting_draw_test(struct tv_setting *work)
{
    Uint32 color;
    Uint32 count_color;
    Uint32 alpha;
    Uint32 page;
    Angle ang;
    Float size;
    Float scale_x;
    Float scale_y;
    Float part;
    Float sine;
    Float level;
    Float fade;
    Float z;

    njSetTexture(&tvsetting_texlist);
    if (work->state != TV_STATE_TEST) {
        return;
    }
    color = 0xffffffff;
    /* @hack spelling: page read inside the test, so that SHC loads it
     * after the constants it hoists (0x8c90e6c4), as in pal_choice.c */
    if (page = work->page, page <= 2) {
        /* @hack redundant: an empty block that never runs. without it, 153 of
         * tv_setting_draw_test's 235 words differ */
        if (0U) {
        }
        ang = 0;
        scale_x = scale_y = (size = count_size);
        count_color = 0xffffffff;
        if (work->timer > 40) {
            part = (work->timer - 40) * 0.05F;
            size += part * count_growth;
            scale_x = scale_y = size;
            ang = part * 32767.999F;
            alpha = part * 255.0F;
            if (alpha > 0xff) {
                alpha = 0xff;
            }
            count_color = ((0xff - alpha) << 24) | 0x00ffffff;
        }
        if (work->timer < 14) {
            sine = njSin(work->timer * 4746.158F) + 1.0F;
            scale_x = (0.2F + (sine * 0.8F)) * count_size;
            scale_y = (0.3F + ((2.0F - sine) * 0.7F)) * count_size;
        }
        tv_setting_draw_sprite(count_color, &tvsetting_texlist,
                               TVSETTING_COUNT_3 - work->page, count_x, count_y,
                               work->z - 12.0F, scale_x, scale_y, ang);
    } else {
        /* @hack redundant: an empty block, which opens the branch so that the
         * fix-up of the unsigned timer to float takes r3 (MOV.L at
         * 0x8c90e7d0), as in pal_choice.c; without it, r1 and 2 of 235 words
         * differ */
        if (1) {
        }
        level = work->timer * (1.0F / 60.0F);
        level = level >= 1.0F ? 1.0F : level;
        fade = level * 255.0F;
        if (work->page == TEST_PAGE_FADE_IN) {
            alpha = fade;
        } else if (work->page == TEST_PAGE_FADE_OUT) {
            alpha = 255.0F - fade;
        } else {
            alpha = 0;
        }
        if (alpha > 0xff) {
            alpha = 0xff;
        }
        color = (alpha << 24) | 0x00ffffff;
    }
    /* @hack redundant: a call that is never made. without it, 35 of 235
     * words differ */
    if (0U) {
        njSetTexture(&tvsetting_texlist);
    }
    screen_quad_color(color);
    z = work->z - 8.0F;
    tv_setting_draw_pattern(TVSETTING_PATTERN, z);
}

static void tv_setting_init(struct task *task, struct screen_links *links)
{
    struct tv_setting *work = task->extra;

    work->back = links->back;
    work->next = links->next;
    work->z = 58000.0F;
    /* @hack spelling: copy, a copy of work, as game_bug_init has it. SHC then
     * holds work in R1 and 0 in R4 (MOV.L @(44,R4),R1 and MOV #0,R4 at
     * 0x8c90e8cc). without it, work takes R4 and 0 takes R5, and 9 of 17
     * words differ */
    {
        struct tv_setting *copy = work;

        copy->mode = SCREEN_HIDDEN;
        copy->display = TV_DISPLAY_NONE;
        copy->state = TV_STATE_MENU;
        copy->cursor = TV_ITEM_50HZ;
    }
}

static void tv_setting_step(struct task *task)
{
    struct tv_setting *work = task->extra;

    if (ADVERTISE_WORK()->screen == SCREEN_TV_SETTING &&
        work->mode == SCREEN_HIDDEN) {
        textures_load_screen(SCREEN_TV_SETTING);
        tv_setting_open(work);
        work->fade = 0.0F;
        work->mode = SCREEN_OPENING;
    }
    if (ADVERTISE_WORK()->last_screen == SCREEN_TV_SETTING &&
        work->mode == SCREEN_SHOWN) {
        if (work->display) {
            tv_setting_set_display(work->display, TRUE);
        }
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
        ADVERTISE_WORK()->shown = SCREEN_TV_SETTING;
        tv_setting_run(work);
        break;
    case SCREEN_CLOSING:
        work->tint = color_fade_out(work->fade);
        work->fade += 0.1F;
        if (work->fade >= 1.0F) {
            textures_switch(SCREEN_TV_SETTING);
            ADVERTISE_WORK()->closed = 1;
            work->mode = SCREEN_HIDDEN;
        }
        break;
    }
}

static void tv_setting_draw(struct task *task)
{
    struct tv_setting *work = task->extra;

    if (work->tint) {
        screen_blend_alpha();
        screen_quad_tint(work->tint);
        if (work->state != TV_STATE_TEST) {
            back_draw(work->z - 2.0F);
        }
        tv_setting_draw_title(work);
        tv_setting_draw_test(work);
    }
}

struct task *tv_setting_create(struct screen_links *links)
{
    struct task *task;
    struct tv_setting *work;

    if ((tv_setting_task = task = task_create(0, 4, tv_setting_step))) {
        work = heap_calloc(1, sizeof(struct tv_setting));
        task->extra = work;
        tv_setting_init(task, links);
        task->step = tv_setting_step;
        task->draw = tv_setting_draw;
    }
    return task;
}

void tv_setting_destroy(void)
{
    if (tv_setting_task) {
        task_destroy(tv_setting_task);
    }
}
