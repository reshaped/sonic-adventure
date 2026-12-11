#if REGION <= REGION_JAPAN
/* the card screen, the menus' first from the top: the game's title, after a
 * notice when no memory card is ready. Start goes on, and the title's music
 * ending starts the demo */
#else
/* the card screen, the menus' first from the top: the game's title, a model
 * whose surface ripples, with the logo zooming in over it. a save with no
 * memory card ready turns saving off. Start goes on, and the title's music
 * ending starts the demo */
#endif
#include <ninja.h>
#include <sg_xpt.h>
#include <shinobi.h>
#include <sofdec.h>

#if REGION <= REGION_JAPAN
#include "advertise/buttons.h"
#endif
#include "advertise/card.h"
#include "advertise/card_screen.h"
#include "advertise/dialog.h"
#include "advertise/draw.h"
#include "advertise/mode_select.h"
#include "advertise/screen.h"
#include "advertise/sound.h"
#include "advertise/textures.h"
#if REGION <= REGION_JAPAN
#include "draw/screen.h"
#else
#include "draw/draw.h"
#include "draw/model.h"
#include "draw/screen.h"
#include "draw/tree.h"
#endif
#include "main.h"
#include "object/common.h"
#include "save/card.h"
#include "sound/stream.h"
#include "system/pad.h"
#include "system/task.h"
#if REGION > REGION_JAPAN
#include "system/util.h"
#endif

#if REGION <= REGION_JAPAN
#define TEXT_1_LENGTH 38
#define TEXT_2_LENGTH 42
#define TEXT_3_LENGTH 22
#define TEXT_4_LENGTH 40
#define TEXT_5_LENGTH 40
#include "advertise/card_screen/text.inc"
#else
#define TEXT_1_LENGTH 10
#define TEXT_2_LENGTH 10
#define TEXT_3_LENGTH 10
#define TEXT_4_LENGTH 10
#define TEXT_5_LENGTH 10
#define TEXT_6_LENGTH 10
#define TEXT_7_LENGTH 10
#define TEXT_8_LENGTH 10
#define TEXT_9_LENGTH 22
#define TEXT_10_LENGTH 25
#define TEXT_11_LENGTH 61
#include "advertise/card_screen/text.inc"
#include "advertise/card_screen/values.inc"
#endif

#if REGION <= REGION_JAPAN
/* ava_gtitle0's textures: the title's eight pieces, which lie as mode select
 * lays ava_title's out */
enum {
    GTITLE0_PIECE_1,
    GTITLE0_PIECE_2,
    GTITLE0_PIECE_3,
    GTITLE0_PIECE_4,
    GTITLE0_PIECE_5,
    GTITLE0_PIECE_6,
    GTITLE0_PIECE_7,
    GTITLE0_PIECE_8
};
#else
/* ava_gtitle0's textures. the eight pieces of Japan's title stay unread. the
 * rest are named for how the title draws them: the blinking Start prompt,
 * the logo's two halves, a row of three pieces and one more piece */
enum {
    GTITLE0_PIECE_1,
    GTITLE0_PIECE_2,
    GTITLE0_PIECE_3,
    GTITLE0_PIECE_4,
    GTITLE0_PIECE_5,
    GTITLE0_PIECE_6,
    GTITLE0_PIECE_7,
    GTITLE0_PIECE_8,
    GTITLE0_START,
    GTITLE0_LOGO_LEFT,
    GTITLE0_LOGO_RIGHT,
    GTITLE0_ROW_1,
    GTITLE0_ROW_2,
    GTITLE0_ROW_3,
    GTITLE0_MARK
};
#endif

enum card_screen_state {
#if REGION <= REGION_JAPAN
    CARD_SCREEN_CHECK,
    CARD_SCREEN_NOTICE,
    CARD_SCREEN_TITLE,
    CARD_SCREEN_DONE
#else
    /* 1 is Japan's notice; US shows none */
    CARD_SCREEN_CHECK = 0,
    CARD_SCREEN_TITLE = 2,
    CARD_SCREEN_DONE = 3
#endif
};

#if REGION > REGION_JAPAN
/* the title waits TITLE_STEPS steps before Start or the music's end counts.
 * the row of pieces fades in from ROW_STEPS steps after the screen has
 * opened, at ROW_FADE of alpha a step, and the count stops at SHOWN_STEPS */
#define TITLE_STEPS 180
#define ROW_STEPS 30
#define ROW_FADE 6.37499976F
#define SHOWN_STEPS 70

#endif
struct card_screen {
    enum screen_mode mode;
    int back;
    int next;
    Float z;
    Float fade;
    Uint32 tint;
    enum card_screen_state state;
#if REGION <= REGION_JAPAN
    struct task *notice;
    Sint8 has_card;
#else
    struct task *notice; /* unread in US */
    Sint8 has_card;
    int timer; /* the steps the title has waited, up to TITLE_STEPS */
    Uint32 blink; /* the Start prompt's phase */
    struct task *camera;
    Uint32 frame; /* the title's draws so far */
    Uint32 shown; /* the steps since the screen opened, up to SHOWN_STEPS */
    Bool music_started;
#endif
};

#if REGION <= REGION_JAPAN
static char *card_screen_notice_lines[5] = {
    TEXT_1, TEXT_2, TEXT_3, TEXT_4, TEXT_5,
};
static const struct dialog_spec card_screen_notice = {
    card_screen_notice_lines, 5, 1, 320.0F, 240.0F, 10.0F, -1, -16,
};
#else
/* the title's model: two halves of a sheet, front and back, each of
 * TITLE_POINTS points that the draw moves, and their eight textures */
#define TITLE_POINTS 1071

static NJS_TEXNAME title_texnames[8] = {
    {TEXT_1, 0, 0}, {TEXT_2, 0, 0}, {TEXT_3, 0, 0}, {TEXT_4, 0, 0},
    {TEXT_5, 0, 0}, {TEXT_6, 0, 0}, {TEXT_7, 0, 0}, {TEXT_8, 0, 0},
};
static NJS_TEXLIST title_texlist = {title_texnames, 8};

static NJS_MATERIAL title_front_materials[8] = {
#include "advertise/card_screen/title_front_materials.inc"
};

static Sint16 title_front_strips0[1600] = {
#include "advertise/card_screen/title_front_strips0.inc"
};

static Sint16 title_front_strips1[400] = {
#include "advertise/card_screen/title_front_strips1.inc"
};

static Sint16 title_front_strips2[400] = {
#include "advertise/card_screen/title_front_strips2.inc"
};

static Sint16 title_front_strips3[1600] = {
#include "advertise/card_screen/title_front_strips3.inc"
};

static NJS_COLOR title_front_uvs0[1600] = {
#include "advertise/card_screen/title_front_uvs0.inc"
};

static NJS_COLOR title_front_uvs1[400] = {
#include "advertise/card_screen/title_front_uvs1.inc"
};

static NJS_COLOR title_front_uvs2[400] = {
#include "advertise/card_screen/title_front_uvs2.inc"
};

static NJS_COLOR title_front_uvs3[1600] = {
#include "advertise/card_screen/title_front_uvs3.inc"
};

static NJS_MESHSET title_front_meshsets[4] = {
#include "advertise/card_screen/title_front_meshsets.inc"
};

static NJS_POINT3 title_front_points[TITLE_POINTS] = {
#include "advertise/card_screen/title_front_points.inc"
};

static NJS_VECTOR title_front_normals[TITLE_POINTS] = {
#include "advertise/card_screen/title_front_normals.inc"
};

static NJS_MODEL title_front_model = {
#include "advertise/card_screen/title_front_model.inc"
};

static NJS_OBJECT title_front_object = {
#include "advertise/card_screen/title_front_object.inc"
};

static NJS_MATERIAL title_back_materials[8] = {
#include "advertise/card_screen/title_back_materials.inc"
};

static Sint16 title_back_strips0[400] = {
#include "advertise/card_screen/title_back_strips0.inc"
};

static Sint16 title_back_strips1[400] = {
#include "advertise/card_screen/title_back_strips1.inc"
};

static Sint16 title_back_strips2[1600] = {
#include "advertise/card_screen/title_back_strips2.inc"
};

static Sint16 title_back_strips3[1600] = {
#include "advertise/card_screen/title_back_strips3.inc"
};

static NJS_COLOR title_back_uvs0[400] = {
#include "advertise/card_screen/title_back_uvs0.inc"
};

static NJS_COLOR title_back_uvs1[400] = {
#include "advertise/card_screen/title_back_uvs1.inc"
};

static NJS_COLOR title_back_uvs2[1600] = {
#include "advertise/card_screen/title_back_uvs2.inc"
};

static NJS_COLOR title_back_uvs3[1600] = {
#include "advertise/card_screen/title_back_uvs3.inc"
};

static NJS_MESHSET title_back_meshsets[4] = {
#include "advertise/card_screen/title_back_meshsets.inc"
};

static NJS_POINT3 title_back_points[TITLE_POINTS] = {
#include "advertise/card_screen/title_back_points.inc"
};

static NJS_VECTOR title_back_normals[TITLE_POINTS] = {
#include "advertise/card_screen/title_back_normals.inc"
};

static NJS_MODEL title_back_model = {
#include "advertise/card_screen/title_back_model.inc"
};

static NJS_OBJECT title_back_object = {
#include "advertise/card_screen/title_back_object.inc"
};

/* the root over both halves, which the draw draws */
static NJS_OBJECT title_object = {
#include "advertise/card_screen/title_object.inc"
};

/* the title model's scale and place */
static Float title_scale_x = {VALUE_1};
static Float title_scale_y = {VALUE_2};
static Float title_x = {VALUE_3};
static Float title_y = {VALUE_4};
static Float title_z = {VALUE_5};
/* the ripple: its wavelength in units, the angle it turns through a unit of
 * phase, its height, the distance over which it halves, and the phase's
 * speed. sway_speed sets how fast the whole title sways */
static Float wave_length = {VALUE_6};
static int wave_angle = {VALUE_7};
static Float wave_height = {VALUE_8};
static Float wave_falloff = {VALUE_9};
static int wave_speed = {VALUE_10};
static Uint32 sway_speed = {VALUE_11};
/* the color the logo is drawn in, then the places of the Start prompt, the
 * logo, the row and the mark */
static Uint32 logo_color = {VALUE_12};
static Float start_x = {VALUE_13};
static Float start_y = {VALUE_14};
static Float logo_x = {VALUE_15};
static Float logo_y = {VALUE_16};
static Float row_x = {VALUE_17};
static Float row_y = {VALUE_18};
static Float mark_x = {VALUE_19};
static Float mark_y = {VALUE_20};
/* Japan's notice, now three lines, which US keeps though nothing shows it */
static char *card_screen_notice_lines[3] = {
    TEXT_9,
    TEXT_10,
    TEXT_11,
};
static const struct dialog_spec card_screen_notice = {
    card_screen_notice_lines, 3, 1, 320.0F, 240.0F, 10.0F, -1, -16,
};
/* the light the model is drawn in */
static Float light_x = {VALUE_21};
static Float light_y = {VALUE_22};
static Float light_z = {VALUE_23};
#endif

static struct task *card_screen_task;

static Bool card_screen_any_card(void)
{
    int drive;

    for (drive = 0; drive < CARD_DRIVES; drive++) {
        if (card_find_save(drive)) {
            return TRUE;
        }
    }
    return FALSE;
}

#if REGION <= REGION_JAPAN
static void card_screen_open(struct card_screen *work)
{
    textures_load_screen(SCREEN_CARD);
    card_pick_summary();
    if (menu_state.mode_visits || menu_state.card_noticed == 1) {
        advertise_music_play(TUNE_TITLE2);
        /* @hack spelling: next set through card_screen_task, whose extra is
         * work. SHC then reads card_screen_task and stores through its extra
         * (MOV.L R0,@(8,R1) at 0x8c9086e0). through work, it stores through
         * R14, the function runs 6 bytes short, card_screen_run moves, and 26
         * of 46 words differ */
        ((struct card_screen *)card_screen_task->extra)->next = SCREEN_MODE;
        mode_select_back_card();
        work->state = CARD_SCREEN_TITLE;
    } else {
        /* @hack spelling: has_card assigned in the test. SHC then tests the
         * result in R0 (EXTS.B R0,R0 at 0x8c9086f2). assigned first, SHC
         * reads has_card back from the work, and 15 of 46 words differ */
        if ((work->has_card = card_screen_any_card())) {
            advertise_music_play(TUNE_TITLE2);
        }
        work->state = CARD_SCREEN_CHECK;
    }
}
#else
static void card_screen_open(struct card_screen *work)
{
    struct task_work *camera;

    screen_palettes_grays();
    draw_set_light(0.0F, 0.0F, -1.0F);
    if (work->camera == NULL) {
        if ((work->camera = task_create(TASK_WORK, 0, screen_view_from_task))) {
            camera = work->camera->work;
            camera->ang.x = camera->ang.y = camera->ang.z = 0;
            camera->pos.x = camera->pos.y = camera->pos.z = 0.0F;
        }
    }
    work->frame = 0;
    textures_load_screen(SCREEN_CARD);
    card_pick_summary();
    if (menu_state.mode_visits || menu_state.card_noticed == 1) {
        ((struct card_screen *)card_screen_task->extra)->next = SCREEN_MODE;
        mode_select_back_card();
        work->state = CARD_SCREEN_TITLE;
    } else {
        if ((work->has_card = card_screen_any_card())) {
        }
        work->state = CARD_SCREEN_CHECK;
    }
    work->music_started = FALSE;
}

static void card_screen_close(struct card_screen *work)
{
    if (work->camera) {
        task_destroy(work->camera);
        work->camera = NULL;
    }
}
#endif

#if REGION <= REGION_JAPAN
static void card_screen_run(struct card_screen *work)
{
    switch (work->state) {
    case CARD_SCREEN_CHECK:
        if (work->has_card != 0) {
            work->state = CARD_SCREEN_TITLE;
        } else {
            menu_state.card_noticed = 1;
            work->notice = dialog_create(3, &card_screen_notice);
            work->state = CARD_SCREEN_NOTICE;
        }
        break;
    case CARD_SCREEN_NOTICE:
        if (pad_choose_pressed() && dialog_mode(work->notice) == DIALOG_SHOWN) {
            dialog_close(work->notice);
            if (!card_screen_any_card()) {
                /* @hack spelling: next set through card_screen_task, as in
                 * card_screen_open (MOV.L R0,@(8,R1) at 0x8c9087ce). through
                 * work, the function runs 6 bytes short, the functions after
                 * it move, and 72 of 116 words differ */
                ((struct card_screen *)card_screen_task->extra)->next =
                    SCREEN_MODE;
                mode_select_back_card();
                save_disabled = TRUE;
                save_drive = 0;
                save_slot = 0;
            }
            advertise_music_play(TUNE_TITLE2);
            work->state = CARD_SCREEN_TITLE;
        }
        break;
    case CARD_SCREEN_TITLE:
        if ((pad_press_repeat[0] & PDD_DGT_ST) && textures_ready == TRUE) {
            screen_go(work->next);
            se_choose();
            work->state = CARD_SCREEN_DONE;
            break;
        }
        if (pad_back_pressed() && textures_ready == TRUE) {
            break;
        }
        if (advertise_music_state() == ADXT_STAT_PLAYEND) {
            ADVERTISE_WORK()->choice = MENU_DEMO;
            screen_go(SCREEN_NONE);
            work->state = CARD_SCREEN_DONE;
        }
        break;
    case CARD_SCREEN_DONE:
        break;
    }
}
#else
static void card_screen_run(struct card_screen *work)
{
    switch (work->state) {
    case CARD_SCREEN_CHECK:
        if (work->has_card == 0) {
            menu_state.card_noticed = 1;
            ((struct card_screen *)card_screen_task->extra)->next = SCREEN_MODE;
            mode_select_back_card();
            save_disabled = TRUE;
            save_drive = 0;
            save_slot = 0;
        }
        work->state = CARD_SCREEN_TITLE;
        work->timer = 0;
        work->blink = 0;
        break;
    case CARD_SCREEN_TITLE:
        if (!work->music_started) {
            work->music_started = TRUE;
            advertise_music_play(TUNE_TITLE2);
        }
        if (work->timer < TITLE_STEPS) {
            work->timer++;
            work->blink = 0;
            break;
        }
        if ((pad_press_repeat[0] & PDD_DGT_ST) && textures_ready == TRUE) {
            screen_go(work->next);
            se_choose();
            work->state = CARD_SCREEN_DONE;
            break;
        }
        if (advertise_music_state() == ADXT_STAT_PLAYEND) {
            ADVERTISE_WORK()->choice = MENU_DEMO;
            screen_go(SCREEN_NONE);
            work->state = CARD_SCREEN_DONE;
        }
        break;
    case CARD_SCREEN_DONE:
        break;
    }
}
#endif

#if REGION <= REGION_JAPAN
static void card_screen_draw_title(Float z)
{
    njSetTexture(&ava_gtitle0_texlist);
    screen_quad_color(0xffffffff);
    screen_quad_draw(GTITLE0_PIECE_1, 0.0F, 0.0F, z - 4.0F);
    screen_quad_draw(GTITLE0_PIECE_2, 0.0F, 256.0F, z - 4.0F);
    screen_quad_draw(GTITLE0_PIECE_3, 256.0F, 0.0F, z - 4.0F);
    screen_quad_draw(GTITLE0_PIECE_4, 256.0F, 256.0F, z - 4.0F);
    screen_quad_draw(GTITLE0_PIECE_5, 512.0F, 0.0F, z - 4.0F);
    screen_quad_draw(GTITLE0_PIECE_6, 512.0F, 128.0F, z - 4.0F);
    screen_quad_draw(GTITLE0_PIECE_7, 512.0F, 256.0F, z - 4.0F);
    screen_quad_draw(GTITLE0_PIECE_8, 512.0F, 384.0F, z - 4.0F);
}
#else
/* the Start prompt's alpha for phase: up from 0 to 255 and back down, every
 * 512 */
static Uint8 card_screen_pulse(Uint32 phase)
{
    int alpha = phase;

    phase &= 0x1ff;
    if (phase >= 0x100) {
        alpha = -1 - alpha;
    }
    return alpha;
}

static void card_screen_draw_title(struct card_screen *work, Float z)
{
    Float *point;
    Float *moved;
    Float *normal;
    Float shade;
    Float *end;
    Float x;
    Float y;
    Float distance;
    Float falloff;
    Float bright;
    Float sine;
    Float wave;
    Float scale_x;
    Float scale_y;
    Float zoom;
    Uint32 phase;
    Uint32 alpha;
    Uint32 color;
    Uint8 pulse;

    bright = 0.2F + (0.0039138943F * (Float)((work->tint >> 24) & 0xff));
    draw_set_light(light_x, light_y, light_z);
    njSetTexture(&ava_gtitle0_texlist);
    screen_quad_color(0xfeffffff);
    njPushMatrix(NULL);
    njTranslate(NULL, title_x, title_y, title_z);
    njScale(NULL, title_scale_x, title_scale_y, 1.0F);
    njRotateX(NULL, NJM_DEG_ANG(90));
    phase = work->frame++ * wave_speed;
    wave = 0.7F + (0.15F * (njSin((Float)(phase * sway_speed) + 7.0F) + 1.0F));
    if (work->mode == SCREEN_OPENING) {
        work->shown = 0;
    } else if (work->shown < SHOWN_STEPS) {
        work->shown++;
    }
    point = &title_front_points[0].x;
    moved = &title_front_points[0].y;
    normal = &title_front_normals[0].y;
    end = (Float *)&title_front_points[TITLE_POINTS];
    for (; point < end;) {
        x = *point++;
        point++;
        y = *point++;
        distance = njSqrt((x * x) + (y * y));
        falloff = 1.0F + (distance * (1.0F / wave_falloff));
        sine = njSin(((Float)phase - (distance / wave_length)) *
                     (Float)wave_angle) /
               falloff;
        shade = 1.0F - ((y + 21.0F) * 0.0238095238F);
        *moved++ = wave_height * sine * wave;
        moved++;
        moved++;
        *normal++ = (1.0F + (wave * (shade * sine))) * 0.5F;
        normal++;
        normal++;
    }
    point = &title_back_points[0].x;
    moved = &title_back_points[0].y;
    normal = &title_back_normals[0].y;
    end = (Float *)&title_back_points[TITLE_POINTS];
    for (; point < end;) {
        x = *point++;
        point++;
        y = *point++;
        distance = njSqrt((x * x) + (y * y));
        falloff = 1.0F + (distance * (1.0F / wave_falloff));
        sine = njSin(((Float)phase - (distance / wave_length)) *
                     (Float)wave_angle) /
               falloff;
        shade = 1.0F - ((y + 21.0F) * 0.0238095238F);
        *moved++ = wave_height * sine * wave;
        moved++;
        moved++;
        *normal++ = (1.0F + (wave * (shade * sine))) * 0.5F;
        normal++;
        normal++;
    }
    njTextureFilterMode(0);
    draw_control_save();
    draw_attr_save();
    njControl3D(NJD_CONTROL_3D_CONSTANT_ATTR |
                NJD_CONTROL_3D_CONSTANT_MATERIAL);
    draw_set_material((Float)((work->tint >> 24) & 0xff) * 0.00390625F, 1.0F,
                      1.0F, 1.0F);
    draw_attr_clear(0, NJD_FLAG_IGNORE_SPECULAR);
    draw_tree(&title_object);
    draw_set_material(0.0F, 0.0F, 0.0F, 0.0F);
    draw_attr_restore();
    draw_control_restore();
    njPopMatrix(1);
    pulse = card_screen_pulse(work->blink);
    color = (pulse << 24) + 0x00ffffff;
    screen_quad_color(color);
    screen_quad_draw(GTITLE0_START, start_x, start_y, 1.0F);
    screen_quad_color(0xffffffff);
    screen_quad_color(logo_color);
    if (work->mode == SCREEN_CLOSING) {
        scale_x = zoom = 1.0F + ((1.0F - bright) * 0.5F);
        scale_y = zoom;
    } else if (bright > 0.8F) {
        if (bright > 1.0F) {
            scale_x = scale_y = 1.0F;
        } else {
            scale_x = scale_y = 1.0F + ((bright - 0.8F) * 0.499999985F);
        }
    } else {
        scale_x = scale_y = 1.0F + (3.0F * (1.0F - (bright * 1.25F)));
    }
    screen_quad_draw_scaled(
        GTITLE0_LOGO_LEFT, (logo_x - (scale_x * 256.0F)) + 256.0F,
        (logo_y - (scale_y * 85.0F)) + 85.0F, 0.5F, scale_x, scale_y);
    screen_quad_draw_scaled(GTITLE0_LOGO_RIGHT, logo_x + 256.0F,
                            (logo_y - (scale_y * 85.0F)) + 85.0F, 0.5F, scale_x,
                            scale_y);
    screen_quad_color(0xffffffff);
    screen_quad_draw(GTITLE0_LOGO_LEFT, logo_x, logo_y, 0.6F);
    screen_quad_draw(GTITLE0_LOGO_RIGHT, logo_x + 256.0F, logo_y, 0.6F);
    if (work->shown > ROW_STEPS) {
        alpha = (Float)(work->shown - ROW_STEPS) * ROW_FADE;
        if (alpha > 0xff) {
            alpha = 0xff;
        }
        color = (alpha << 24) + 0x00ffffff;
    } else {
        color = 0x00ffffff;
    }
    screen_quad_color(color);
    screen_quad_draw(GTITLE0_ROW_1, row_x, row_y, 2.0F);
    screen_quad_draw(GTITLE0_ROW_2, row_x + 128.0F, row_y, 2.0F);
    screen_quad_draw(GTITLE0_ROW_3, row_x + 256.0F, row_y, 2.0F);
    screen_quad_draw(GTITLE0_MARK, mark_x, mark_y, 2.0F);
    screen_quad_color(0xfeffffff);
}
#endif

static void card_screen_init(struct task *task, struct screen_links *links)
{
    struct card_screen *work = task->extra;

    work->back = links->back;
    work->next = links->next;
    work->z = 54000.0F;
    work->mode = SCREEN_HIDDEN;
    work->state = CARD_SCREEN_CHECK;
}

static void card_screen_step(struct task *task)
{
    struct card_screen *work = task->extra;

    if (ADVERTISE_WORK()->screen == SCREEN_CARD &&
        work->mode == SCREEN_HIDDEN) {
        card_screen_open(work);
        work->fade = 0.0F;
        work->mode = SCREEN_OPENING;
    }
    if (ADVERTISE_WORK()->last_screen == SCREEN_CARD &&
        work->mode == SCREEN_SHOWN) {
#if REGION <= REGION_JAPAN
        textures_load_screen(SCREEN_CARD);
#else
        card_screen_close(work);
#endif
        work->fade = 0.0F;
        work->mode = SCREEN_CLOSING;
    }
    switch (work->mode) {
    case SCREEN_HIDDEN:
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
        work->tint = 0xffffffff;
        ADVERTISE_WORK()->shown = SCREEN_CARD;
        card_screen_run(work);
#if REGION <= REGION_JAPAN
        break;
    case SCREEN_CLOSING:
#else
        work->blink += 8;
        break;
    case SCREEN_CLOSING:
        work->blink = 0;
#endif
        work->tint = color_fade_out(work->fade);
        work->fade += 0.1F;
        if (work->fade >= 1.0F) {
            textures_switch(SCREEN_CARD);
            ADVERTISE_WORK()->closed = 1;
            work->mode = SCREEN_HIDDEN;
        }
        break;
    }
}

#if REGION <= REGION_JAPAN
static void card_screen_draw(struct task *task)
{
    struct card_screen *work = task->extra;

    if (work->tint && work->state >= CARD_SCREEN_TITLE) {
        /* @hack spelling: the three calls as one expression. SHC then calls the
         * title's draw and returns (BSR at 0x8c908a7e). as three statements,
         * the draw becomes a tail jump, the function runs 4 bytes longer, and
         * 7 of 22 words differ */
        screen_blend_alpha(), screen_quad_tint(work->tint),
            card_screen_draw_title(work->z);
    }
}
#else
static void card_screen_draw(struct task *task)
{
    struct card_screen *work = task->extra;

    if (work->tint && work->state >= CARD_SCREEN_CHECK) {
        /* @hack spelling: the three calls as one expression. SHC then calls the
         * title's draw and returns */
        screen_blend_alpha(), screen_quad_tint(work->tint),
            card_screen_draw_title(work, work->z);
    }
}
#endif

struct task *card_screen_create(struct screen_links *links)
{
    struct task *task;
    struct card_screen *work;

#if REGION <= REGION_JAPAN
    /* @hack spelling: the task assigned in the test. SHC then tests it in R0
     * (TST R0,R0 at 0x8c908ad4), and copies it to R14 after. assigned first,
     * it is copied to R14 and tested there, and 2 of 32 words differ */
#else
    /* @hack spelling: the task assigned in the test. SHC then tests it in R0,
     * and copies it to R14 after */
#endif
    if ((card_screen_task = task =
             task_create(TASK_EXTRA, 3, card_screen_step))) {
        work = heap_calloc(1, sizeof(struct card_screen));
        task->extra = work;
        card_screen_init(task, links);
        task->step = card_screen_step;
        task->draw = card_screen_draw;
    }
    return task;
}

void card_screen_destroy(void)
{
    if (card_screen_task) {
        task_destroy(card_screen_task);
    }
}

void card_screen_next_mode(void)
{
    ((struct card_screen *)card_screen_task->extra)->next = SCREEN_MODE;
}
