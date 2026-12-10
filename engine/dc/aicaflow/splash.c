/* AICAflow's splash with Ninja, as splash.h says. It follows AICAflow's own
 * (driver/splash/src/splash.c): the same timeline (splash_timeline.h), the
 * chip alone until the name comes in (NAME_FROM), "flow", the name's last
 * word, fading in as the chord lands (splash_word_fade), the drift closer as
 * it fades out, the logo as the same centre-line frames
 * (generated/aicaflow_logo.h), and the same strips. Each frame, each stroke
 * becomes an opaque core strip and a
 * one-pixel translucent edge on each side, whose offsets along the frames'
 * normals follow the zoom, so the edge stays one screen pixel wide however
 * close the view is.
 *
 * AICAflow's draws through the PVR's table fog over the program's
 * background. This one draws on the logos' black screen and puts the fog in
 * the vertices' colours: every stroke lies at the zoom's depth, but for a
 * hair of paint order, so the fog is one weight a frame (splash_fog). The
 * view is worked out here, and leaves XMTRX and Ninja's matrices alone.
 *
 * The sound (splash_audio.h) is AICAflow's splash_audio.c, in this image
 * too, which calls the main executable's AICAflow */
#include <engine/dc/aicaflow/splash.h>

#include <aicaflow/result.h>
#include <ninja.h>
#include <sg_xpt.h>
#include <sh4zam/shz_trig.h>
#include <shinobi.h>

#include <stddef.h>
#include <stdint.h>

#ifdef DREAMCAST
/* by its path, as AICAflow's sources find it as math.h */
#include "include/math.h"
#else
/* the PC's C library has all of it, and clang won't #include_next from a
 * header found by its path */
#include <math.h>
#endif

#include "splash_audio.h"
#include "splash_timeline.h"

/* the screen Ninja's 2D calls draw on, whose 16:9 view squeezes the logo
 * toward its middle as it does the game's other logos (njDrawPolygon) */
#define SCREEN_WIDTH 640.0F
#define SCREEN_HEIGHT 480.0F
/* after the picture, the sound rings out for SOUND_TAIL seconds once its
 * flow has ended, but for no longer than SOUND_TAIL_MAX past the picture */
#define SOUND_TAIL 1.2F
#define SOUND_TAIL_MAX 2.0F
/* a skip fades out over this long */
#define SKIP_SECONDS 0.5F
/* how much nearer each step of paint order draws */
#define DEPTH_STEP 0.001F
/* the vertices one njDrawPolygon draws. a longer strip goes in pieces, each
 * from the last one's final pair. it is even, so that each piece's triangles
 * keep the whole strip's winding */
#define STRIP_VERTICES 128

#define ARRAY_LEN(a) (sizeof(a) / sizeof((a)[0]))

/* logo units to screen pixels: x' = a x + b y + tx and y' = c x + d y + ty */
struct view {
    float a, b, c, d, tx, ty;
};

static struct {
    Bool active;
    Bool sound; /* the sound is loaded, and playing once started */
    Bool started; /* the first update has been */
    Bool skipped;
    float t; /* seconds since the first update */
    float fade_out_start, fade_out_end;
    float picture_end; /* when the picture is over */
    float picture_over; /* when it was over, or < 0 */
    float flow_ended; /* when the flow was first seen ended, or < 0 */
    Uint32 last; /* syTmrGetCount's count at the last update */
    splash_view_t view;
    size_t strokes; /* how many strokes to draw: the chip's, or all */
    /* 0 for black, 256 for full colour: the fade and the fog in one */
    Sint32 fade_q;
    /* the same for "flow", the strokes from AICAFLOW_WORD_FIRST on, which
     * fade in later */
    Sint32 word_q;
} s;

static NJS_POLYGON_VTX strip[STRIP_VERTICES];
static Int strip_used;

static float px_per_unit(void)
{
    return s.view.zoom *
           (SCREEN_WIDTH * SPLASH_WIDTH_FRACTION / AICAFLOW_VIEW_W);
}

/* the view's rotation and zoom about its focus, which goes to the screen's
 * middle */
static void view_set(struct view *m, float k)
{
    const shz_sincos_t turn = shz_sincosf(s.view.angle);

    m->a = k * turn.cos;
    m->b = -k * turn.sin;
    m->c = k * turn.sin;
    m->d = k * turn.cos;
    m->tx = SCREEN_WIDTH * 0.5F - m->a * s.view.fx - m->b * s.view.fy;
    m->ty = SCREEN_HEIGHT * 0.5F - m->c * s.view.fx - m->d * s.view.fy;
}

/* a frame's colour over black: its alpha, the stroke's opacity, and fade_q
 * in one weight of 0 to 256, as AICAflow's splash blends it over its
 * background */
static Uint32 shade(Uint32 argb, Sint32 fade_q)
{
    const Uint32 a = argb >> 24;
    const Uint32 q = ((a + (a >> 7)) * (Uint32)fade_q) >> 8;

    return (((argb >> 16 & 0xffU) * q >> 8) << 16) |
           (((argb >> 8 & 0xffU) * q >> 8) << 8) | ((argb & 0xffU) * q >> 8);
}

/* stroke n's fade: "flow"'s, or the rest of the logo's */
static Sint32 stroke_fade(size_t n)
{
    return n >= AICAFLOW_WORD_FIRST ? s.word_q : s.fade_q;
}

static void strip_end(Int trans)
{
    if (strip_used >= 3) {
        njDrawPolygon(strip, strip_used, trans);
    }
    strip_used = 0;
}

/* frame f's point offset along its normal, into the strip, nearer by the
 * stroke's paint order, depth */
static void strip_put(const struct view *m, const logo_frame_t *f, float offset,
                      Uint16 depth, Uint32 argb, Int trans)
{
    const float x = f->x + f->nx * offset, y = f->y + f->ny * offset;
    NJS_POLYGON_VTX *v;

    if (strip_used == STRIP_VERTICES) {
        njDrawPolygon(strip, STRIP_VERTICES, trans);
        strip[0] = strip[STRIP_VERTICES - 2];
        strip[1] = strip[STRIP_VERTICES - 1];
        strip_used = 2;
    }
    v = &strip[strip_used++];
    v->x = m->a * x + m->b * y + m->tx;
    v->y = m->c * x + m->d * y + m->ty;
    v->z = s.view.zoom * (1.0F + DEPTH_STEP * (float)depth);
    v->col = argb;
}

/* the opaque cores, from one inner edge to the other. a thin stroke far
 * away has none, only its two edges meeting in the middle */
static void draw_cores(const struct view *m, float k)
{
    size_t n;
    Uint16 i;

    for (n = 0; n < s.strokes; n++) {
        const logo_stroke_t *stroke = &aicaflow_strokes[n];
        const logo_frame_t *f = &aicaflow_frames[stroke->first];
        const float inner_px = stroke->r * k - 0.5F;
        const Sint32 fade_q = stroke_fade(n);
        float inner;

        if (inner_px <= 0.0F) {
            continue;
        }
        inner = inner_px / k;
        for (i = 0; i < stroke->count; i++) {
            const Uint32 argb = 0xff000000U | shade(f[i].rgb, fade_q);

            strip_put(m, &f[i], inner, stroke->depth, argb, FALSE);
            strip_put(m, &f[i], -inner, stroke->depth, argb, FALSE);
        }
        strip_end(FALSE);
    }
}

/* the edges, one pixel from the inner edge, at the stroke's coverage, out to
 * the outer, at none, on each side. a side leaves out the frames that turn
 * inside the stroke */
static void draw_edges(const struct view *m, float k)
{
    size_t n;
    Uint16 i;
    int side;

    for (n = 0; n < s.strokes; n++) {
        const logo_stroke_t *stroke = &aicaflow_strokes[n];
        const logo_frame_t *f = &aicaflow_frames[stroke->first];
        const float r_px = stroke->r * k;
        const float inner = fmaxf(0.0F, r_px - 0.5F) / k;
        const float outer = (r_px + 0.5F) / k;
        const Uint32 alpha = (Uint32)(fminf(1.0F, 2.0F * r_px) * 255.0F + 0.5F)
                             << 24;
        const Sint32 fade_q = stroke_fade(n);

        for (side = 1; side >= -1; side -= 2) {
            for (i = 0; i < stroke->count; i++) {
                const Uint32 rgb = shade(f[i].rgb, fade_q);

                if (f[i].side == -side) {
                    continue;
                }
                strip_put(m, &f[i], (float)side * outer, stroke->depth, rgb,
                          TRUE);
                strip_put(m, &f[i], (float)side * inner, stroke->depth,
                          alpha | rgb, TRUE);
            }
            strip_end(TRUE);
        }
    }
}

void aicaflow_splash_draw(void)
{
    struct view m;
    float k;

    if (!s.active || s.fade_q <= 0) {
        return;
    }
    k = px_per_unit();
    view_set(&m, k);
    njFogDisable();
    njColorBlendingMode(NJD_SOURCE_COLOR, NJD_COLOR_BLENDING_SRCALPHA);
    njColorBlendingMode(NJD_DESTINATION_COLOR, NJD_COLOR_BLENDING_INVSRCALPHA);
    draw_cores(&m, k);
    draw_edges(&m, k);
    njFogEnable();
}

/* unload the sound, which turns its DSP scene off, and put the game's effect
 * program back where the game has set one */
static void sound_unload(void)
{
    splash_audio_unload();
}

void aicaflow_splash_begin(void)
{
    aicaflow_splash_end();
    s.started = FALSE;
    s.skipped = FALSE;
    s.t = 0.0F;
    s.fade_out_start = FADE_OUT_START;
    s.fade_out_end = FADE_OUT_END;
    s.picture_end = SPLASH_SECONDS;
    s.picture_over = -1.0F;
    s.flow_ended = -1.0F;
    s.view = splash_view_at(0.0F);
    s.strokes = AICAFLOW_MARK_STROKES;
    s.fade_q = 0;
    s.word_q = 0;
    s.active = TRUE;
    if (splash_audio_load() == AFX_OK) {
        s.sound = TRUE;
    } else {
        sound_unload();
    }
}

/* fades out from wherever the fade is now, to nothing in SKIP_SECONDS or
 * less */
static void fade_out_now(void)
{
    float now;

    s.skipped = TRUE;
    if (s.t >= s.picture_end) {
        return; /* only the sound's tail was left */
    }
    now = splash_fade(s.t, s.fade_out_start, s.fade_out_end);
    s.fade_out_start = s.t - (1.0F - now) * SKIP_SECONDS;
    s.fade_out_end = s.fade_out_start + SKIP_SECONDS;
    s.picture_end = fminf(s.picture_end, s.fade_out_end);
}

Bool aicaflow_splash_update(Bool skip)
{
    const Uint32 now = syTmrGetCount();
    float t, left, fade;

    if (!s.active) {
        return FALSE;
    }
    /* the first update starts the clock and the sound together */
    if (!s.started) {
        s.started = TRUE;
        if (s.sound && splash_audio_start() != AFX_OK) {
            sound_unload();
            s.sound = FALSE;
        }
    } else {
        s.t += (float)syTmrCountToMicro(syTmrDiffCount(s.last, now)) * 1e-6F;
    }
    s.last = now;
    if (skip && !s.skipped) {
        fade_out_now();
    }
    t = s.t;
    fade = splash_fade(t, s.fade_out_start, s.fade_out_end);
    s.view = splash_view_at(fminf(t, SPLASH_SECONDS));
    /* the fade-out drifts closer, a skip's too */
    if (t > s.fade_out_start) {
        s.view.zoom *= splash_fade_zoom(1.0F - fade);
    }
    s.strokes =
        t >= NAME_FROM ? ARRAY_LEN(aicaflow_strokes) : AICAFLOW_MARK_STROKES;
    s.fade_q =
        t >= s.picture_end
            ? 0
            : (Sint32)(fade * (1.0F - splash_fog(s.view.zoom)) * 256.0F + 0.5F);
    s.word_q = (Sint32)((float)s.fade_q * splash_word_fade(t) + 0.5F);
    if (s.sound) {
        if (s.skipped) {
            left =
                splash_clamp((s.fade_out_end - t) / SKIP_SECONDS, 0.0F, 1.0F);
            splash_audio_gain((uint8_t)lroundf(255.0F * left * left));
        }
        if (s.flow_ended < 0.0F && splash_audio_ended()) {
            s.flow_ended = t;
        }
    }
    if (t < s.picture_end) {
        return TRUE;
    }
    if (s.picture_over < 0.0F) {
        s.picture_over = t;
    }
    if (!s.sound || s.skipped) {
        return FALSE;
    }
    /* the picture is over: the DSP rings out after the flow's end */
    if (s.flow_ended >= 0.0F) {
        return t < s.flow_ended + SOUND_TAIL;
    }
    return t < s.picture_over + SOUND_TAIL_MAX;
}

void aicaflow_splash_end(void)
{
    if (s.active && s.sound) {
        sound_unload();
    }
    s.active = FALSE;
    s.sound = FALSE;
}
