/* the sprite that blinks over a target. US 1.005 builds it apart from
 * piece.c, whose object Japan 1.007's holds it in: the linker's zero fill
 * runs before blink_draw (0x8c05bb10 to 0x8c05bb20), where SHC would fill
 * piece.c's code with NOPs */
#include <ninja.h>
#include <sg_xpt.h>

#include "camera/camera.h"
#include "object/target_blink.h"
#include "system/frame.h"
#include "system/task.h"
#include "system/texlists.h" /* NOLINT(misc-include-cleaner) */
#include "system/util.h"

/* the blink's vars: the phase of its blinking, which gains blink_speed a
 * step */
struct blink_vars {
    Uint32 phase;
};

#define BLINK(work) ((struct blink_vars *)&(work)->vars)

/* the blink is EFF_REGULAR's hit texture cut in two: the top, and the
 * bottom, which drops away from it a notch at a time */
static NJS_TEXLIST blink_texlist = {
#include "object/target_blink/blink_texlist.inc"
};
static NJS_TEXANIM blink_texanims[2] = {
#include "object/target_blink/blink_texanims.inc"
};
static NJS_SPRITE blink_sprite = {
#include "object/target_blink/blink_sprite.inc"
};
/* the phase the blink turns a step. a whole turn is 0x10000, which takes
 * just over 60 steps */
static Uint32 blink_speed = 0x444;
/* how many times faster than the phase a pulse turns. blink_draw works
 * the pulse out and never uses it */
static Sint32 blink_pulse = 4;
static Sint32 dat_8c1d03b8 = -5461;
/* the blink's scale for each unit of its depth, which keeps its size on
 * the screen */
static Float blink_size = 0.01F;
/* the phase the blink turns for each notch its bottom drops */
static Uint32 blink_drop_phase = 0x1000;
/* @hack type: the blink's color as four Floats, which
 * njSetConstantMaterial reads as one NJS_ARGB from blink_alpha. blink_draw
 * loads each Float's own address from the pool (MOV.L at 0x8c05ecb0 to
 * 0x8c05ecb8). ISO C leaves the read past blink_alpha undefined, but SHC
 * lays the four out in a row. as one NJS_ARGB, 154 of blink_draw's 156
 * words differ */
#ifdef NONMATCHING
/* keeps the read the tag names: this side's four are the members of one
 * NJS_ARGB */
static NJS_ARGB blink_color = {1.0F, 0.0F, 0.0F, 0.0F};
#define blink_alpha blink_color.a
#define blink_red blink_color.r
#define blink_green blink_color.g
#define blink_blue blink_color.b
#else
static Float blink_alpha = 1.0F;
static Float blink_red = 0.0F;
static Float blink_green = 0.0F;
static Float blink_blue = 0.0F;
#endif

/* the blink faces the camera at a scale that keeps its size on the screen,
 * and draws only at a depth between 1 and 500. its top is red while
 * |sin(phase)| is at least 0.5, and yellow otherwise. its bottom is yellow.
 * in turn, it draws 1, 2 and 3 notches below the top, then not at all */
static void blink_draw(struct task *task)
{
    struct task_work *work = task->work;
    NJS_POINT3 screen;
    Float size;
    Float green;
    int drop;

    if (frame_step != 0) {
        return;
    }
    njColorBlendingMode(NJD_SOURCE_COLOR, NJD_COLOR_BLENDING_SRCALPHA);
    njColorBlendingMode(NJD_DESTINATION_COLOR, NJD_COLOR_BLENDING_INVSRCALPHA);
    njPushMatrix(NULL);
    njCalcPoint(NULL, &work->pos, &screen);
    if (screen.z > 1.0F && screen.z < 500.0F) {
        size = screen.z * blink_size;
        blink_sprite.sx = blink_sprite.sy = size;
        njTranslateV(NULL, &work->pos);
        TURN(njRotateY, camera_work->ang.y);
        TURN(njRotateX, camera_work->ang.x);
        blink_sprite.p.z = 10.0F;
        blink_sprite.p.y = size * 13.75F;
        green = (njAbs(njSin(BLINK(work)->phase)) >= 0.5F) ? 0.0F : 1.0F;
        blink_red = 1.0F;
        blink_green = green;
        blink_blue = 0.0F;
        njSetConstantMaterial((NJS_ARGB *)&blink_alpha);
        njDrawSprite3D(&blink_sprite, 0,
                       NJD_SPRITE_ALPHA | NJD_SPRITE_SCALE | NJD_SPRITE_COLOR);
        drop = (BLINK(work)->phase / blink_drop_phase) & 3;
        if (drop > 0) {
            blink_sprite.p.y -= drop * size * 3.75F;
            /* @hack redundant: the pulse's sine, made absolute and stored in
             * green, which nothing reads (FABS FR0 at 0x8c05ed10); as a bare
             * call, the function runs 2 bytes short and 23 of 156 words
             * differ */
            green = njAbs(njSin(BLINK(work)->phase * blink_pulse));
            blink_red = 1.0F;
            blink_green = 1.0F;
            blink_blue = 0.0F;
            njSetConstantMaterial((NJS_ARGB *)&blink_alpha);
            njDrawSprite3D(&blink_sprite, 1,
                           NJD_SPRITE_ALPHA | NJD_SPRITE_SCALE |
                               NJD_SPRITE_COLOR);
        }
    }
    njPopMatrix(1);
}

static void blink_step(struct task *task)
{
    struct task_work *work = task->work;

    BLINK(work)->phase += blink_speed;
    blink_draw(task);
}

void target_blink_start(struct task *task)
{
    task->step = blink_step;
    task->draw = blink_draw;
}
