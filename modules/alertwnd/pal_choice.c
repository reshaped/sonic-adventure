/* ALERTWND's second screen: on a PAL console, a menu asks for the display's
 * frame rate, 50 Hz or 60 Hz, or a test of 60 Hz. the test switches the
 * display to 60 Hz, counts down 3, 2, 1 over a test picture, and switches
 * back. the menu's choice holds once the screen ends. much of its code is
 * a copy of ADVERTISE's: the fades of draw.c, the background of back.c and
 * the TV setting screen's */
#include <ninja.h>
#include <sg_xpt.h>
#include <shinobi.h>

#include "alertwnd/pal_choice.h"
#include "draw/draw.h"
#include "draw/fade.h"
#include "draw/screen.h"
#include "draw/text.h"
#include "hud/menu.h"
#include "main.h"
#include "sound/sound.h"
#include "sound/stream.h"
#include "system/frame.h"
#include "system/pad.h"
#include "system/task.h"
#include "system/texture.h"
#include "system/timer.h"
#include "system/util.h"

#define TEXT_1_LENGTH 9
#define TEXT_2_LENGTH 9
#define TEXT_3_LENGTH 9
#define TEXT_4_LENGTH 9
#define TEXT_5_LENGTH 9
#define TEXT_6_LENGTH 9
#define TEXT_7_LENGTH 9
#define TEXT_8_LENGTH 9
#define TEXT_9_LENGTH 6
#define TEXT_10_LENGTH 6
#define TEXT_11_LENGTH 6
#define TEXT_12_LENGTH 8
#define TEXT_13_LENGTH 8
#define TEXT_14_LENGTH 11
#define TEXT_15_LENGTH 11
#define TEXT_16_LENGTH 11
#define TEXT_17_LENGTH 11
#define TEXT_18_LENGTH 11
#define TEXT_19_LENGTH 11
#define TEXT_20_LENGTH 11
#define TEXT_21_LENGTH 11
#define TEXT_22_LENGTH 10
#define TEXT_23_LENGTH 13
#define TEXT_24_LENGTH 13
#define TEXT_25_LENGTH 13
#define TEXT_26_LENGTH 13
#define TEXT_27_LENGTH 12
#define TEXT_28_LENGTH 12
#define TEXT_29_LENGTH 12
#define TEXT_30_LENGTH 12
#define TEXT_31_LENGTH 12
#define TEXT_32_LENGTH 9
#include "alertwnd/pal_choice/text.inc"
#include "alertwnd/pal_choice/values.inc"

/* njInitSystem's 640x480 PAL display, not interlaced, as main.c names it */
#define RESOLUTION_640X480_PALNI (NJD_RESOLUTION_640x480_NTSCNI | 0x2)

/* the display system_boot_init set up: 0 for NTSC, 1 for PAL at 50 frames
 * a second and 2 for VGA (main.c). it has no name yet */
extern int dat_8c754c04;

/* the displays the menu chooses between, as pal_choice_set_display takes
 * them. PAL_DISPLAY_NONE changes nothing */
enum pal_display { PAL_DISPLAY_NONE, PAL_DISPLAY_50HZ, PAL_DISPLAY_60HZ };

/* tvsetting's textures */
enum {
    TVSETTING_COUNT_1 = 0,
    TVSETTING_COUNT_2 = 1,
    TVSETTING_COUNT_3 = 2,
    TVSETTING_50HZ = 3,
    TVSETTING_60HZ = 4,
    TVSETTING_PATTERN = 5, /* the test picture, in eight pieces */
    TVSETTING_TEST = TVSETTING_PATTERN + 8,
    TVSETTING_50HZ_NOTE_1 = 14,
    TVSETTING_50HZ_NOTE_2 = 15,
    TVSETTING_60HZ_NOTE_1 = 16,
    TVSETTING_60HZ_NOTE_2 = 17,
    TVSETTING_TEST_NOTE_1 = 18,
    TVSETTING_TEST_NOTE_2 = 19,
    TVSETTING_TEST_NOTE_3 = 20,
    TVSETTING_TEST_NOTE_4 = 21,
    TVSETTING_TITLE = 22,
    TVSETTING_TEXTURES = 23
};

/* the screen fades in, is shown, and fades out, as ADVERTISE's screens do */
enum pal_choice_mode {
    PAL_CHOICE_HIDDEN,
    PAL_CHOICE_OPENING,
    PAL_CHOICE_SHOWN,
    PAL_CHOICE_CLOSING
};

/* while it is shown: the menu opens, waits for a choice, and either the
 * screen closes or the test runs, and the menu opens again */
enum pal_choice_state {
    PAL_CHOICE_MENU,
    PAL_CHOICE_WAIT,
    PAL_CHOICE_UNUSED,
    PAL_CHOICE_TEST_START,
    PAL_CHOICE_TEST,
    PAL_CHOICE_DONE
};

/* the menu's items */
enum { PAL_ITEM_50HZ, PAL_ITEM_60HZ, PAL_ITEM_TEST, PAL_ITEMS };

/* the steps the menu waits with no button held before it chooses 50 Hz */
#define IDLE_STEPS 1500
/* the buttons that keep the menu waiting */
#define IDLE_BUTTONS                                                           \
    (PDD_DGT_TL | PDD_DGT_TR | PDD_DGT_TX | PDD_DGT_TY | PDD_DGT_KR |          \
     PDD_DGT_KL | PDD_DGT_KD | PDD_DGT_KU | PDD_DGT_ST | PDD_DGT_TA |          \
     PDD_DGT_TB)
/* the steps each count of the test shows for */
#define TEST_PAGE_STEPS 60
/* the test's pages: the picture fading in, the counts 3, 2 and 1, and the
 * picture fading out */
#define TEST_PAGE_FADE_IN ((Uint32) - 1)
#define TEST_PAGE_FADE_OUT 3
#define TEST_PAGES 4

struct pal_choice_work {
    enum pal_choice_mode mode;
    Float z;
    Float fade;
    Uint32 tint;
    enum pal_choice_state state;
    Sint8 unread[13];
    Sint8 cursor; /* the item the menu opens on */
    Uint32 page; /* the test's page */
    Uint32 timer; /* the steps the page has shown */
};

/* a note under the menu, for each item: lines of tvsetting's textures */
struct pal_note {
    int count;
    const struct menu_item *lines;
    Float x, y; /* unread */
    int texture; /* unread: the item's label */
};

static NJS_TEXNAME ava_back_textures[8] = {
    {TEXT_1, 0, 0}, {TEXT_2, 0, 0}, {TEXT_3, 0, 0}, {TEXT_4, 0, 0},
    {TEXT_5, 0, 0}, {TEXT_6, 0, 0}, {TEXT_7, 0, 0}, {TEXT_8, 0, 0},
};
static NJS_TEXLIST ava_back_texlist = {ava_back_textures, 8};
static NJS_TEXNAME tvsetting_textures[TVSETTING_TEXTURES] = {
    {TEXT_9, 0, 0},  {TEXT_10, 0, 0}, {TEXT_11, 0, 0}, {TEXT_12, 0, 0},
    {TEXT_13, 0, 0}, {TEXT_14, 0, 0}, {TEXT_15, 0, 0}, {TEXT_16, 0, 0},
    {TEXT_17, 0, 0}, {TEXT_18, 0, 0}, {TEXT_19, 0, 0}, {TEXT_20, 0, 0},
    {TEXT_21, 0, 0}, {TEXT_22, 0, 0}, {TEXT_23, 0, 0}, {TEXT_24, 0, 0},
    {TEXT_25, 0, 0}, {TEXT_26, 0, 0}, {TEXT_27, 0, 0}, {TEXT_28, 0, 0},
    {TEXT_29, 0, 0}, {TEXT_30, 0, 0}, {TEXT_31, 0, 0},
};
static NJS_TEXLIST tvsetting_texlist = {tvsetting_textures, TVSETTING_TEXTURES};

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

static const struct menu_item pal_items[PAL_ITEMS] = {
    {VALUE_11, VALUE_12, TVSETTING_50HZ},
    {VALUE_13, VALUE_14, TVSETTING_60HZ},
    {VALUE_15, VALUE_16, TVSETTING_TEST},
};
static void pal_choice_draw_note(struct menu_view *view);
static const struct menu pal_menu = {
    MENU_ROW,
    pal_choice_draw_note,
    &tvsetting_texlist,
    pal_items,
    &menu_default_sounds,
    VALUE_17,
    VALUE_18,
    VALUE_19,
    VALUE_20,
    VALUE_21,
    VALUE_22,
    VALUE_23,
    VALUE_24,
    VALUE_25,
    PAL_ITEMS,
    PAL_ITEMS,
};

static struct menu_item note_50hz_lines[2] = {
    {VALUE_26, VALUE_27, TVSETTING_50HZ_NOTE_1},
    {VALUE_28, VALUE_29, TVSETTING_50HZ_NOTE_2},
};
static struct menu_item note_60hz_lines[2] = {
    {VALUE_30, VALUE_31, TVSETTING_60HZ_NOTE_1},
    {VALUE_32, VALUE_33, TVSETTING_60HZ_NOTE_2},
};
static struct menu_item note_test_lines[4] = {
    {VALUE_34, VALUE_35, TVSETTING_TEST_NOTE_1},
    {VALUE_36, VALUE_37, TVSETTING_TEST_NOTE_2},
    {VALUE_38, VALUE_39, TVSETTING_TEST_NOTE_3},
    {VALUE_40, VALUE_41, TVSETTING_TEST_NOTE_4},
};
static struct pal_note pal_notes[PAL_ITEMS] = {
    {2, note_50hz_lines, VALUE_42, VALUE_43, TVSETTING_50HZ},
    {2, note_60hz_lines, VALUE_44, VALUE_45, TVSETTING_60HZ},
    {4, note_test_lines, VALUE_46, VALUE_47, TVSETTING_TEST},
};

static struct task *pal_choice_task = NULL;
/* the display chosen, a pal_display. pal_choice_step returns it */
static int pal_choice_display = PAL_DISPLAY_NONE;
/* the steps the menu has waited with no button held */
static int pal_choice_idle = 0;

/* ADVERTISE's background, of ava_back's eight textures */
static struct {
    Sint16 count;
    struct screen_part parts[8];
} back_parts = {
    8,
    {{0, 0, 0},
     {1, 0, 256},
     {2, 256, 0},
     {3, 256, 256},
     {4, 512, 0},
     {5, 512, 128},
     {6, 512, 256},
     {7, 512, 384}},
};

/* release the screen's textures, change the display if display names one,
 * and load the textures again. keep records the display for the game */
static void pal_choice_set_display(int display, int keep)
{
    NJS_COLOR color;

    njReleaseTexture(&tvsetting_texlist);
    njReleaseTexture(&screen_box_texlist);
    njReleaseTexture(&menu_row_texlist);
    njReleaseTexture(&ava_back_texlist);
    switch (display) {
    case PAL_DISPLAY_50HZ:
    case PAL_DISPLAY_60HZ:
        njWaitVSync();
        njReleaseTextureAll();
        njExitPrint();
        if (display == PAL_DISPLAY_50HZ) {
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
    }
    texture_load_pvm(TEXT_32, &tvsetting_texlist);
    texture_load_pvm("adv_window", &screen_box_texlist);
    texture_load_pvm("ava_csr", &menu_row_texlist);
    texture_load_pvm("ava_back", &ava_back_texlist);
}

/* (pal_choice.h) SHC expands it inline in pal_choice_step_task,
 * its one caller */
Uint32 pal_choice_fade_in(Float fade)
{
    return menu_blend_color(0x00ffffff, 0xffffffff, fade);
}

/* ADVERTISE's color_fade_out */
static Uint32 pal_choice_fade_out(Float fade)
{
    if (fade < 0.75F) {
        return ((Uint32)((fade * 0.0F) + ((0.75F - fade) * 255.0F)) << 24) |
               0x00ffffff;
    }
    return 0;
}

/* ADVERTISE's back_draw */
static void pal_choice_draw_back(Float z)
{
    njSetTexture(&ava_back_texlist);
    screen_quad_color(0xffffffff);
    screen_parts_draw((struct screen_parts *)&back_parts, 0.0F, 0.0F, z);
}

/* draw the test picture, eight textures from first laid out as
 * back_parts lays out ava_back's */
static void pal_choice_draw_pattern(int first, Float z)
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
static void pal_choice_draw_sprite(Uint32 color, NJS_TEXLIST *texlist,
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

/* the menu's draw: the note on the item under the cursor, in a box */
static void pal_choice_draw_note(struct menu_view *view)
{
    struct pal_note *note;
    int count;
    const struct menu_item *line;
    int i;

    njSetTexture(&tvsetting_texlist);
    screen_quad_color(0xffffffff);
    note = &pal_notes[view->cursor];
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

/* the menu opens again, on its first item */
static void pal_choice_reset(struct pal_choice_work *work)
{
    /* @hack spelling: work[0], twice. SHC 5.1's -speed expands a function this
     * small inline in a caller later in the file; the two indexes make it
     * large enough to stay out of line, called from pal_choice_init (BSR at
     * 0x8c9012e2). without them, 22 of 22 words of pal_choice_init differ */
    work[0].state = PAL_CHOICE_MENU;
    work[0].cursor = PAL_ITEM_50HZ;
}

static void pal_choice_run(struct pal_choice_work *work)
{
    int item;

    /* nothing sets PAL_CHOICE_UNUSED. with a case for it beside
     * PAL_CHOICE_DONE's, the object's code runs 0x20 bytes longer */
    /* NOLINTNEXTLINE(clang-diagnostic-switch) */
    switch (work->state) {
    case PAL_CHOICE_MENU:
        work->state = PAL_CHOICE_WAIT;
        pal_choice_idle = 0;
        menu_popup(&pal_menu, work->cursor, NULL);
        break;
    case PAL_CHOICE_WAIT:
        if ((Sint8)(item = menu_result()) >= 0) {
            work->cursor = item;
            switch ((Sint8)item) {
            case PAL_ITEM_50HZ:
                pal_choice_display = PAL_DISPLAY_50HZ;
                work->mode = PAL_CHOICE_CLOSING;
                work->state = PAL_CHOICE_DONE;
                break;
            case PAL_ITEM_60HZ:
                pal_choice_display = PAL_DISPLAY_60HZ;
                work->mode = PAL_CHOICE_CLOSING;
                work->state = PAL_CHOICE_DONE;
                break;
            case PAL_ITEM_TEST:
                work->state = PAL_CHOICE_TEST_START;
                break;
            default:
                pal_choice_display =
                    dat_8c754c04 == 1 ? PAL_DISPLAY_50HZ : PAL_DISPLAY_60HZ;
                work->mode = PAL_CHOICE_CLOSING;
                work->state = PAL_CHOICE_DONE;
                break;
            }
        } else {
            if (!(per_info[0]->on & IDLE_BUTTONS)) {
                pal_choice_idle++;
            } else {
                pal_choice_idle = 0;
            }
            if (pal_choice_idle > IDLE_STEPS) {
                pal_choice_display = PAL_DISPLAY_50HZ;
                work->mode = PAL_CHOICE_CLOSING;
                work->state = PAL_CHOICE_DONE;
            }
        }
        break;
    case PAL_CHOICE_TEST_START:
        work->state = PAL_CHOICE_TEST;
        work->timer = 0;
        work->page = TEST_PAGE_FADE_IN;
        pal_choice_set_display(PAL_DISPLAY_60HZ, FALSE);
        /* fall through */
    case PAL_CHOICE_TEST:
        if (work->timer++ > TEST_PAGE_STEPS) {
            work->timer = 0;
            work->page++;
            if (work->page >= TEST_PAGES) {
                work->state = PAL_CHOICE_MENU;
                pal_choice_set_display(dat_8c754c04 == 1 ? PAL_DISPLAY_50HZ
                                                         : PAL_DISPLAY_60HZ,
                                       FALSE);
            }
        }
        break;
    case PAL_CHOICE_DONE:
        break;
    }
}

/* the title, on its band */
static void pal_choice_draw_title(struct pal_choice_work *work)
{
    screen_quad_color(0xffffffff);
    njSetTexture(&tvsetting_texlist);
    screen_quad_draw(TVSETTING_TITLE, 32.0F, 42.0F, work->z - 12.0F);
    screen_band_draw(0.0F, 32.0F, work->z - 10.0F, 565.0F, 42.0F);
}

/* the test: the picture, and over it the count */
static void pal_choice_draw_test(struct pal_choice_work *work)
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
    if (work->state != PAL_CHOICE_TEST) {
        return;
    }
    color = 0xffffffff;
    /* @hack spelling: page read inside the test, so that SHC loads it
     * after the constants it hoists (0x8c9010c4); as a statement before
     * color, 3 instructions of the block are scheduled elsewhere */
    if (page = work->page, page <= 2) {
        /* @hack redundant: an empty block, so that SHC orders the stores
         * of ang, count_color and the scales as US does (0x8c9010e0 to
         * 0x8c9010f0); without it, 157 of 277 words differ */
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
        pal_choice_draw_sprite(count_color, &tvsetting_texlist,
                               TVSETTING_COUNT_3 - work->page, count_x, count_y,
                               work->z - 12.0F, scale_x, scale_y, ang);
    } else {
        /* @hack redundant: an empty block, which starts a new block of the
         * code generator so that the fix-up of the unsigned timer to float
         * takes r3 as US has it (0x8c9011d0); without it, r1 and 2 of 277
         * words differ */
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
    /* @hack redundant: a call never made, which changes the allocator's
     * ranks so that ang, count_color, &count_size and color take r13 to
     * r10 and 0, 0x00ffffff take r6, r7 as US has them (0x8c9010c2 to
     * 0x8c9010e4); without it, 42 of 277 words differ */
    if (0U) {
        njSetTexture(&tvsetting_texlist);
    }
    screen_quad_color(color);
    z = work->z - 8.0F;
    pal_choice_draw_pattern(TVSETTING_PATTERN, z);
}

static void pal_choice_init(struct task *task)
{
    struct pal_choice_work *work = task->extra;

    work->z = 100.0F;
    work->mode = PAL_CHOICE_HIDDEN;
    work->state = PAL_CHOICE_MENU;
    work->cursor = PAL_ITEM_50HZ;
    pal_choice_reset(work);
    work->fade = 0.0F;
    work->mode = PAL_CHOICE_OPENING;
}

static void pal_choice_step_task(struct task *task)
{
    struct pal_choice_work *work = task->extra;

    switch (work->mode) {
    case PAL_CHOICE_HIDDEN:
        work->fade = 0.0F;
        work->tint = 0;
        break;
    case PAL_CHOICE_OPENING:
        work->tint = pal_choice_fade_in(work->fade);
        work->fade += 0.1F;
        if (work->fade >= 1.0F) {
            work->mode = PAL_CHOICE_SHOWN;
        }
        break;
    case PAL_CHOICE_SHOWN:
        work->fade = 0.0F;
        work->tint = 0xffffffff;
        pal_choice_run(work);
        break;
    case PAL_CHOICE_CLOSING:
        work->tint = pal_choice_fade_out(work->fade);
        work->fade += 0.1F;
        if (work->fade >= 1.0F) {
            work->mode = PAL_CHOICE_HIDDEN;
        }
        break;
    }
}

static void pal_choice_draw(struct task *task)
{
    struct pal_choice_work *work = task->extra;

    if (work->tint) {
        screen_blend_alpha();
        screen_quad_tint(work->tint);
        if (work->state != PAL_CHOICE_TEST) {
            pal_choice_draw_back(work->z - 2.0F);
        }
        pal_choice_draw_title(work);
        pal_choice_draw_test(work);
    }
}

static struct task *pal_choice_create(void)
{
    struct task *task;
    struct pal_choice_work *work;

    if ((pal_choice_task = task = task_create(0, 4, pal_choice_step_task))) {
        work = heap_calloc(1, sizeof(struct pal_choice_work));
        task->extra = work;
        texture_load_pvm(TEXT_32, &tvsetting_texlist);
        texture_load_pvm("adv_window", &screen_box_texlist);
        texture_load_pvm("ava_csr", &menu_row_texlist);
        texture_load_pvm("ava_back", &ava_back_texlist);
        menu_create();
        pal_choice_init(task);
        task->step = pal_choice_step_task;
        task->draw = pal_choice_draw;
    }
    return task;
}

static void pal_choice_destroy(void)
{
    if (pal_choice_task) {
        pal_choice_set_display(pal_choice_display, TRUE);
        task_destroy(pal_choice_task);
        pal_choice_task = NULL;
        menu_kill();
        njReleaseTexture(&tvsetting_texlist);
        njReleaseTexture(&screen_box_texlist);
        njReleaseTexture(&menu_row_texlist);
        njReleaseTexture(&ava_back_texlist);
    }
}

int pal_choice_start(void)
{
    NJS_COLOR color;

    stream_destroy();
    sound_load_file("mobile1.mlt");
    frame_pacing_init(1, 1);
    heap_init();
    task_init();
    stream_reset();
    njSetBackColor(0xff000000, 0xff000000, 0xff000000);
    color.argb.a = 0;
    color.argb.r = 0;
    color.argb.g = 0;
    color.argb.b = 0;
    fade_set_cover(&color);
    texture_release_characters();
    njReleaseTextureAll();
    screen_quad_init();
    pal_choice_create();
    pal_choice_display = PAL_DISPLAY_NONE;
    return 0;
}

int pal_choice_end(void)
{
    pal_choice_destroy();
    task_destroy_all();
    njReleaseTextureAll();
    return 0;
}

int pal_choice_step(void)
{
    pad_scan();
    pad_enable();
    task_step_all();
    njTextureFilterMode(NJD_TEXTUREFILTER_BILINEAR);
    njFogDisable();
    task_draw_all();
    draw_off = FALSE;
    return pal_choice_display;
}
