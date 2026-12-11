/* the lap: LAP and its number, at the top right of the screen */
#include <ninja.h>
#include <sg_xpt.h>

#include "minicart/lap.h"
#include "minicart/object_textures.h" /* NOLINT(misc-include-cleaner) */

/* the frames are obj_mini_cart_texlist's textures: cart_lap0 for the label,
 * and cart_lap1 to cart_lap3 for the digits. the stage loads them from
 * OBJ_MINI_CART */

static const NJS_TEXANIM lap_label_frame[1] = {
#include "minicart/lap/lap_label_frame.inc"
};
static const NJS_TEXANIM lap_digit_frames[3] = {
#include "minicart/lap/lap_digit_frames.inc"
};
#if REGION <= REGION_JAPAN
static const NJS_SPRITE lap_label = {
#include "minicart/lap/lap_label.inc"
};
static const NJS_SPRITE lap_digit = {
#include "minicart/lap/lap_digit.inc"
};
#else
static NJS_SPRITE lap_label = {
#include "minicart/lap/lap_label.inc"
};
static NJS_SPRITE lap_digit = {
#include "minicart/lap/lap_digit.inc"
};
#endif

#if REGION > REGION_JAPAN
/* how far down the screen the label and the digit stand. each draw puts
 * them there */
#define LABEL_Y 96.0F
#define DIGIT_Y 99.0F

#endif
/* the digit's depth is a little nearer than the label's, so the digit
 * draws over it */
void lap_draw(Sint8 lap)
{
#ifdef NONMATCHING
    /* the port's 16:9 squeezes the lap about the screen's right edge */
    port_wide_anchor = WIDE_RIGHT;
#endif
#if REGION <= REGION_JAPAN
    njDrawSprite2D((NJS_SPRITE *)&lap_label, 0, -2.001F, NJD_SPRITE_ALPHA);
    njDrawSprite2D((NJS_SPRITE *)&lap_digit, lap, -2.0F, NJD_SPRITE_ALPHA);
#else
    lap_label.p.y = LABEL_Y;
    lap_digit.p.y = DIGIT_Y;
    njDrawSprite2D(&lap_label, 0, -2.001F, NJD_SPRITE_ALPHA);
    njDrawSprite2D(&lap_digit, lap, -2.0F, NJD_SPRITE_ALPHA);
#endif
#ifdef NONMATCHING
    port_wide_anchor = WIDE_MIDDLE;
#endif
}
