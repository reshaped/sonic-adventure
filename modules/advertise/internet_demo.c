/* the internet demo screen, which the mode menu's Internet item opens while
 * the internet is not ready: a show of ava_inetdemo's pictures to music, run
 * from a script of steps. Start goes back, and so does the music ending */
#include <mathf.h>
#include <ninja.h>
#include <sg_xpt.h>
#include <shinobi.h>
#include <sofdec.h>

#include "advertise/draw.h"
#include "advertise/internet_demo.h"
#include "advertise/screen.h"
#include "advertise/sound.h"
#include "advertise/textures.h"
#include "draw/draw.h"
#include "draw/screen.h"
#include "sound/stream.h"
#include "system/pad.h"
#include "system/task.h"
#include "system/util.h"

#include "advertise/internet_demo/values.inc"

/* no code sets state 1 */
enum internet_demo_state {
    INTERNET_DEMO_START = 0,
    INTERNET_DEMO_SHOW = 2,
    INTERNET_DEMO_DONE = 3
};

/* the steps the show runs before it goes back by itself */
#define SHOW_STEPS 5000

/* the screen's middle, which the rings close in on */
#define MIDDLE_X 325.0F
#define MIDDLE_Y 240.0F

/* a step of the script: a picture that fades in at its first place, moves
 * to its second, and fades out there */
#define STEP_DRAWN 0x001 /* drawn as below; else rings, with STEP_RINGS */
#define STEP_FRAMES 0x002 /* texture and texture2 run through 3 frames */
#define STEP_PATTERN 0x004 /* a picture of eight textures from texture */
#define STEP_BLINK 0x008 /* texture2 blinks, over count steps */
#define STEP_AFTER 0x010 /* start counts from the step before's */
#define STEP_FROM 0x020 /* its places are from the step before's second */
#define STEP_ALIGNED 0x040 /* texture2 lies on texture, not beside it */
#define STEP_SPOKES 0x080 /* count copies, running in to the middle */
#define STEP_SPRITE 0x100 /* drawn as a sprite, turned by ang */
#define STEP_RINGS 0x200 /* count rings, spreading out */
#define STEP_GROW 0x400 /* the pattern grows open as it fades in */
#define STEP_SINGLE (STEP_FRAMES | STEP_PATTERN | STEP_BLINK)
struct demo_step {
    int flags;
    int texture;
    int texture2; /* another texture, beside texture; none if negative */
    Float x, y; /* the first place */
    Float to_x, to_y; /* the second place, from the first */
    Float z;
    Float scale_x, scale_y;
    Float to_scale_x, to_scale_y;
    int ang;
    int start; /* the step of the show it starts on */
    int fade_in;
    int move;
    int fade_out;
    Uint32 color; /* as it starts */
    Uint32 shown_color;
    Uint32 end_color;
    int unused;
    int count; /* copies, rings, or steps of a frame or a blink */
};

struct internet_demo {
    enum screen_mode mode;
    int back;
    int next;
    Float z;
    Float fade;
    Uint32 tint;
    enum internet_demo_state state;
    int unused[2];
    int timer; /* the show's steps */
};

/* TRUE holds the show at its first steps */
static int paused = {VALUE_1};
/* how near to the middle the spokes' copies fade out, and the size they
 * shrink to there */
static Float spoke_fade = {VALUE_2};
static Float spoke_scale = {VALUE_3};
/* the height a growing pattern starts at */
static Float grow_scale = {VALUE_4};
/* the steps between rings */
static int ring_spacing = {VALUE_5};
static struct demo_step demo_script[46] = {
#include "advertise/internet_demo/demo_script.inc"
};

/* the screen's task. it lies in DEND, past the module's other data */
#pragma section END
static struct task *internet_demo_task = NULL;
#pragma section

static void internet_demo_run(struct internet_demo *work)
{
    switch (work->state) {
    case INTERNET_DEMO_START:
        work->state = INTERNET_DEMO_SHOW;
        work->timer = 0;
        break;
    case INTERNET_DEMO_SHOW:
        if (paused) {
            work->timer = 0;
        }
        if (work->timer++ > SHOW_STEPS ||
            ((pad_press_repeat[0] & PDD_DGT_ST) && textures_ready == TRUE)) {
            screen_go(work->next);
            se_choose();
            work->state = INTERNET_DEMO_DONE;
        } else if (!paused && stream_music_state() == ADXT_STAT_PLAYEND) {
            screen_go(work->next);
            work->state = INTERNET_DEMO_DONE;
        }
        break;
    case INTERNET_DEMO_DONE:
        break;
    }
}

/* draw a picture of eight textures from first, laid out as back_parts lays
 * out ava_back's */
static void internet_demo_draw_pattern(int first, Float z)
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

/* the same, scaled about x and y */
static void internet_demo_draw_pattern_scaled(Float x, Float y, Float scale_x,
                                              Float scale_y, int first, Float z)
{
    screen_quad_draw_scaled(first++, x + ((0.0F - x) * scale_x),
                            y + ((0.0F - y) * scale_y), z, scale_x, scale_y);
    screen_quad_draw_scaled(first++, x + ((0.0F - x) * scale_x),
                            y + ((256.0F - y) * scale_y), z, scale_x, scale_y);
    screen_quad_draw_scaled(first++, x + ((256.0F - x) * scale_x),
                            y + ((0.0F - y) * scale_y), z, scale_x, scale_y);
    screen_quad_draw_scaled(first++, x + ((256.0F - x) * scale_x),
                            y + ((256.0F - y) * scale_y), z, scale_x, scale_y);
    screen_quad_draw_scaled(first++, x + ((512.0F - x) * scale_x),
                            y + ((0.0F - y) * scale_y), z, scale_x, scale_y);
    screen_quad_draw_scaled(first++, x + ((512.0F - x) * scale_x),
                            y + ((128.0F - y) * scale_y), z, scale_x, scale_y);
    screen_quad_draw_scaled(first++, x + ((512.0F - x) * scale_x),
                            y + ((256.0F - y) * scale_y), z, scale_x, scale_y);
    screen_quad_draw_scaled(first, x + ((512.0F - x) * scale_x),
                            y + ((384.0F - y) * scale_y), z, scale_x, scale_y);
}

/* draw texlist's texture as a sprite in color, its middle at x and y,
 * scaled and turned by ang */
static void internet_demo_draw_sprite(Uint32 color, NJS_TEXLIST *texlist,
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

/* the same, added to what is drawn under it */
static void internet_demo_draw_glow(Uint32 color, NJS_TEXLIST *texlist,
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
    njColorBlendingMode(NJD_DESTINATION_COLOR, NJD_COLOR_BLENDING_ONE);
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

/* the color part of the way from from to to, each channel held to 255 */
static Uint32 internet_demo_blend_color(Uint32 from, Uint32 to, Float part)
{
    Float to_a = to >> 24 & 0xff;
    Float to_r = to >> 16 & 0xff;
    Float to_g = to >> 8 & 0xff;
    Float to_b = to & 0xff;
    Float from_a = from >> 24 & 0xff;
    Float from_r = from >> 16 & 0xff;
    Float from_g = from >> 8 & 0xff;
    Float from_b = from & 0xff;
    int alpha = from_a + ((to_a - from_a) * part);
    int red = from_r + ((to_r - from_r) * part);
    int green = from_g + ((to_g - from_g) * part);
    int blue = from_b + ((to_b - from_b) * part);
    Uint32 color = 0;

    if (alpha & ~0xff) {
        color |= 0xff000000;
    } else {
        color |= (Uint32)(Uint8)alpha << 24;
    }
    if (red & ~0xff) {
        color |= 0x00ff0000;
    } else {
        color |= (Uint32)(Uint8)red << 16;
    }
    if (green & ~0xff) {
        color |= 0x0000ff00;
    } else {
        color |= (Uint32)(Uint8)green << 8;
    }
    if (blue & ~0xff) {
        color |= 0x000000ff;
    } else {
        color |= (Uint8)blue;
    }
    return color;
}

/* color tinted by tint, channel by channel */
static Uint32 internet_demo_tint_color(Uint32 color, Uint32 tint)
{
    Float tint_a = (tint >> 24 & 0xff) * (1.0F / 255.0F);
    Float tint_r = (tint >> 16 & 0xff) * (1.0F / 255.0F);
    Float tint_g = (tint >> 8 & 0xff) * (1.0F / 255.0F);
    Float tint_b = (tint & 0xff) * (1.0F / 255.0F);
    Float color_a = (color >> 24 & 0xff) * (1.0F / 255.0F);
    Float color_r = (color >> 16 & 0xff) * (1.0F / 255.0F);
    Float color_g = (color >> 8 & 0xff) * (1.0F / 255.0F);
    Float color_b = (color & 0xff) * (1.0F / 255.0F);
    Float alpha = tint_a * color_a;
    Float red = tint_r * color_r;
    Float green = tint_g * color_g;
    Float blue = tint_b * color_b;
    Uint32 tinted = 0;

    if (alpha >= 1.0F) {
        tinted |= 0xff000000;
    } else {
        tinted |= (Uint32)(alpha * 255.0F) << 24;
    }
    if (red >= 1.0F) {
        tinted |= 0x00ff0000;
    } else {
        tinted |= (Uint32)(red * 255.0F) << 16;
    }
    if (green >= 1.0F) {
        tinted |= 0x0000ff00;
    } else {
        tinted |= (Uint32)(green * 255.0F) << 8;
    }
    if (blue >= 1.0F) {
        tinted |= 0xff;
    } else {
        tinted |= (Uint32)(blue * 255.0F);
    }
    return tinted;
}

/* draw count rings of texture, one every spacing steps from time 0: each
 * grows from scale by speed a step and fades out as it reaches end. the
 * rings drawn */
static int internet_demo_draw_rings(NJS_TEXLIST *texlist, Uint32 texture,
                                    Uint32 color, Float x, Float y, Float z,
                                    int time, int spacing, int count,
                                    Float speed, Float scale, Float end)
{
    int drawn = 0;
    int i;
    int age;
    Uint32 faded;
    Float size;

    for (i = 0; i < count; i++) {
        age = time - (i * spacing);
        if (age >= 0) {
            size = scale + (speed * age);
            if (size < end) {
                faded = internet_demo_blend_color(0xffffffff, 0x00ffffff,
                                                  size / end);
                internet_demo_draw_glow(internet_demo_tint_color(color, faded),
                                        texlist, texture, x, y, z, size, size,
                                        0);
                drawn++;
            }
        }
    }
    return drawn;
}

/* draw the script's count steps at time work->timer */
static void internet_demo_draw_script(NJS_TEXLIST *texlist,
                                      struct internet_demo *work, Float z,
                                      struct demo_step *step, int count)
{
    int now = work->timer;
    int i;
    int life;
    int time;
    int shown;
    int texture2;
    int copy;
    int at;
    Angle ang;
    Uint32 color;
    Float x;
    Float y;
    Float to_x;
    Float to_y;
    Float scale_x;
    Float at_z;
    Float to_scale_x;
    Float scale_y;
    Float part;
    Float to_scale_y;
    Float turn;
    Float age;
    Float dx;
    Float dy;
    Float length;
    Float spacing;
    Float distance;
    Float grow;
    Uint32 faded;
    Float blend;

    for (i = 0; i < count; i++) {
        life = step->fade_out + step->fade_in + step->move;
        shown = step->fade_in + step->move;
        time = now - ((step->flags & STEP_AFTER) ? step[-1].start + step->start
                                                 : step->start);
        if (paused && !(step->flags & STEP_PATTERN)) {
            time = step->fade_in;
        }
        if (time >= 0 && life > time) {
            if (step->flags & STEP_FROM) {
                x = step[-1].to_x + step->x;
                y = step[-1].to_y + step->y;
                at_z = step[-1].z + step->z + z;
                to_x = x + step->to_x;
                to_y = y + step->to_y;
            } else {
                to_x = step->to_x;
                to_y = step->to_y;
                x = step->x;
                y = step->y;
                at_z = step->z + z;
            }
            scale_x = step->scale_x;
            scale_y = step->scale_y;
            to_scale_x = step->to_scale_x;
            to_scale_y = step->to_scale_y;
            part = (age = time) / life;
            scale_x = scale_x + ((to_scale_x - scale_x) * part);
            scale_y = scale_y + ((to_scale_y - scale_y) * part);
            turn = step->ang;
            if (time < step->fade_in) {
                blend = age / step->fade_in;
                color = internet_demo_blend_color(step->color,
                                                  step->shown_color, blend);
            } else if (time < step->move + step->fade_in) {
                part = (Float)(time - step->fade_in) / step->move;
                color = step->shown_color;
                x = x + ((to_x - x) * part);
                y = y + ((to_y - y) * part);
            } else {
                color = internet_demo_blend_color(
                    step->shown_color, step->end_color,
                    (Float)(time - step->fade_in - step->move) /
                        step->fade_out);
                x = to_x;
                y = to_y;
            }
            color = internet_demo_tint_color(color, work->tint);
            if (!(step->flags & STEP_DRAWN)) {
                if (step->flags & STEP_RINGS) {
                    internet_demo_draw_rings(
                        texlist, 11, color, x, y, at_z, time, ring_spacing,
                        step->count,
                        (to_scale_x - scale_x) /
                            (life - (ring_spacing * step->count)),
                        scale_x, to_scale_x);
                }
            } else {
                njSetTexture(texlist);
                ang = turn;
                if ((step->flags & STEP_SINGLE) == STEP_SINGLE) {
                    if (step->flags & STEP_SPRITE) {
                        internet_demo_draw_sprite(color, texlist, step->texture,
                                                  x, y, at_z, scale_x, scale_y,
                                                  ang);
                    } else {
                        screen_quad_color(color);
                        screen_quad_draw(step->texture, x, y, at_z);
                    }
                }
                if (step->flags & STEP_PATTERN) {
                    screen_quad_color(color);
                    if (step->flags & STEP_GROW) {
                        if (time >= step->fade_in) {
                            scale_x = 1.0F;
                            scale_y = 1.0F;
                        } else {
                            grow = age / step->fade_in;
                            if (grow > 0.5F) {
                                grow = (grow - 0.5F) * 2.0F;
                                scale_y =
                                    grow_scale + ((1.0F - grow_scale) * grow);
                                scale_x = 1.0F;
                            } else {
                                scale_y = grow_scale;
                                scale_x = grow * 2.0F;
                            }
                        }
                        if (grow > 1.0F) {
                            grow = 1.0F;
                        }
                        internet_demo_draw_pattern_scaled(MIDDLE_X, MIDDLE_Y,
                                                          scale_x, scale_y,
                                                          step->texture, at_z);
                    } else {
                        internet_demo_draw_pattern(step->texture, at_z);
                    }
                } else {
                    life = step->texture;
                    texture2 = step->texture2;
                    if (step->flags & STEP_FRAMES) {
                        life = step->texture + ((time / step->count) % 3);
                    }
                    if (texture2 >= 0 && (step->flags & STEP_FRAMES)) {
                        texture2 = step->texture2 + ((time / step->count) % 3);
                    }
                    if (step->flags & STEP_SPOKES) {
                        dx = MIDDLE_X - x;
                        dy = MIDDLE_Y - y;
                        distance = njSqrt((dx * dx) + (dy * dy));
                        length = distance * 0.25F;
                        spacing = length / step->count;
                        ang = atan2f(dx, -dy) * ANGLE_PER_RADIAN;
                        copy = 0;
                        for (; copy < step->count; copy = copy + 1) {
                            at = (int)(copy * spacing) + time;
                            at %= (int)length;
                            if ((((shown / length) + 1.0F) * length) > at) {
                                part = at / length;
                                to_scale_x =
                                    scale_x + ((spoke_scale - scale_x) * part);
                                blend =
                                    scale_y + ((spoke_scale - scale_y) * part);
                                to_x = x + (dx * part);
                                to_y = y + (dy * part);
                                age = MIDDLE_X - to_x;
                                turn = MIDDLE_Y - to_y;
                                distance = njSqrt((age * age) + (turn * turn));
                                faded = color;
                                if (distance < spoke_fade) {
                                    faded = internet_demo_tint_color(
                                        color, internet_demo_blend_color(
                                                   0x00ffffff, 0xffffffff,
                                                   distance / spoke_fade));
                                }
                                if (step->flags & STEP_SPRITE) {
                                    internet_demo_draw_sprite(
                                        faded, texlist, life, to_x, to_y, at_z,
                                        to_scale_x, blend, ang);
                                } else {
                                    screen_quad_color(color);
                                    screen_quad_draw_scaled(life, to_x, to_y,
                                                            at_z, to_scale_x,
                                                            blend);
                                }
                            }
                        }
                    } else {
                        if (step->flags & STEP_SPRITE) {
                            internet_demo_draw_sprite(color, texlist, life, x,
                                                      y, at_z, scale_x, scale_y,
                                                      ang);
                        } else {
                            screen_quad_color(color);
                            screen_quad_draw_scaled(life, x, y, at_z, scale_x,
                                                    scale_y);
                        }
                        if (texture2 >= 0) {
                            if (step->flags & STEP_BLINK) {
                                at = time % (step->count * 2);
                                if (at < step->count) {
                                    to_x = (Float)at / step->count;
                                } else {
                                    to_x = 1.0F - ((Float)(at - step->count) /
                                                   step->count);
                                }
                                faded = internet_demo_blend_color(
                                    0xffffffff, 0x00ffffff, to_x);
                                color = internet_demo_tint_color(color, faded);
                            }
                            to_scale_y = at_z + -0.1F;
                            if (step->flags & STEP_SPRITE) {
                                internet_demo_draw_sprite(
                                    color, texlist, texture2,
                                    x + ((step->flags & STEP_ALIGNED)
                                             ? 0.0F
                                             : scale_x * 2.0F),
                                    y, to_scale_y, scale_x, scale_y, ang);
                            } else {
                                screen_quad_color(color);
                                screen_quad_draw_scaled(
                                    texture2,
                                    x + ((step->flags & STEP_ALIGNED)
                                             ? 0.0F
                                             : scale_x * 256.0F),
                                    y, to_scale_y, scale_x, scale_y);
                            }
                        }
                    }
                }
            }
        }
        step++;
    }
    (void)texlist->textures;
}

static void internet_demo_init(struct task *task, struct screen_links *links)
{
    struct internet_demo *work = task->extra;

    work->back = links->back;
    work->next = links->next;
    work->z = 54000.0F;
    work->mode = SCREEN_HIDDEN;
    work->state = INTERNET_DEMO_START;
}

static void internet_demo_step(struct task *task)
{
    struct internet_demo *work = task->extra;

    if (ADVERTISE_WORK()->screen == SCREEN_INTERNET_DEMO &&
        work->mode == SCREEN_HIDDEN) {
        textures_load_screen(SCREEN_INTERNET_DEMO);
        work->state = INTERNET_DEMO_START;
        advertise_music_start(MUSIC_INVNCIBL);
        work->fade = 0.0F;
        work->mode = SCREEN_OPENING;
    }
    if (ADVERTISE_WORK()->last_screen == SCREEN_INTERNET_DEMO &&
        work->mode == SCREEN_SHOWN) {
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
        ADVERTISE_WORK()->shown = SCREEN_INTERNET_DEMO;
        internet_demo_run(work);
        break;
    case SCREEN_CLOSING:
        work->tint = color_fade_out(work->fade);
        work->fade += 0.1F;
        if (work->fade >= 1.0F) {
            textures_switch(SCREEN_INTERNET_DEMO);
            ADVERTISE_WORK()->closed = 1;
            work->mode = SCREEN_HIDDEN;
        }
        break;
    }
}

static void internet_demo_draw(struct task *task)
{
    struct internet_demo *work = task->extra;

    if (work->tint && work->state >= INTERNET_DEMO_SHOW) {
        screen_blend_alpha();
        screen_quad_tint(0xffffffff);
        internet_demo_draw_script(&ava_inetdemo_texlist, work, work->z,
                                  demo_script, 46);
    }
}

struct task *internet_demo_create(struct screen_links *links)
{
    struct task *task;
    struct internet_demo *work;

    if ((internet_demo_task = task = task_create(8, 3, internet_demo_step))) {
        work = heap_calloc(1, sizeof(struct internet_demo));
        task->extra = work;
        internet_demo_init(task, links);
        task->step = internet_demo_step;
        task->draw = internet_demo_draw;
    }
    return task;
}

void internet_demo_destroy(void)
{
    if (internet_demo_task) {
        task_destroy(internet_demo_task);
    }
}
