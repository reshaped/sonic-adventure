/* the strips E-102's lock-ons draw: e102_bonus.c's cubes, built as lines on
 * the heap. in US, a source of its own, after e102_bonus.c's code: its first
 * function starts on 32 past zero bytes, the linker's fill between objects */
#include <ninja.h>
#include <sg_xpt.h>

#include "player/e102.h"
#include "player/e102_bonus.h"
#include "system/task.h"

/* e102_bonus.c's cubes: the inner red and the outer yellow */
extern struct lockon_strip inner_cube;
extern struct lockon_strip outer_cube;

/* build strip->lines on the heap: for each segment, the two points its
 * indices name, with their colors */
static void strip_make(struct lockon_strip *strip)
{
    NJS_POINT3COL *lines = &strip->lines;
    Sint16 *indices = strip->indices;
    NJS_POINT3 *points = strip->points;
    NJS_COLOR *colors = strip->colors;
    int count = strip->count * 2;
    NJS_POINT3 *point;
    NJS_COLOR *color;
    int index;
    int i;

    point = lines->p = heap_alloc(count * sizeof(NJS_POINT3));
    color = lines->col = heap_alloc(count * sizeof(NJS_COLOR));
    lines->tex = NULL;
    lines->num = count;
    for (i = 0; i < count; i++) {
        index = *indices++;
        *point++ = points[index];
        *color++ = colors[index];
    }
}

/* SHC writes its body into e102_free_strips, its one caller. the image also
 * keeps this copy, at 0x8c0de844, which nothing calls. it isn't static, since
 * SHC would expand a static at its calls and write no copy of its own */
void e102_free_strip(struct lockon_strip *strip)
{
    heap_free(strip->lines.p);
    heap_free(strip->lines.col);
}

void e102_draw_strip(struct lockon_strip *strip, Uint32 attr)
{
    njDrawLine3D(&strip->lines, strip->count, attr);
}

void e102_make_strips(struct lockon_strip *inner, struct lockon_strip *outer)
{
    *inner = inner_cube;
    strip_make(inner);
    *outer = outer_cube;
    strip_make(outer);
}

void e102_free_strips(struct lockon_strip *inner, struct lockon_strip *outer)
{
    e102_free_strip(inner);
    e102_free_strip(outer);
}
