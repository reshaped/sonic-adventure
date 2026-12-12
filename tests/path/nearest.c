/* The path's distance and its travel coordinate are independent results.
 * Feed the latter back through the sampler, including at a repeated point. */
#include <assert.h>
#include <math.h>
#include "path/path.h"
#include "system/util.h"

Float njSqrt(Float n)
{
    return sqrtf(n);
}

Float njUnitVector(NJS_VECTOR *v)
{
    Float length = sqrtf(v->x * v->x + v->y * v->y + v->z * v->z);
    assert(length > 0);
    v->x /= length;
    v->y /= length;
    v->z /= length;
    return length;
}

Float njSin(Angle n)
{
    assert(n == 0);
    return 0;
}
Float njCos(Angle n)
{
    assert(n == 0);
    return 1;
}
Angle angle_difference(Angle from, Angle to)
{
    return to - from;
}
Float float_wrap(Float value, Float period)
{
    return period == 0 ? 0 : value - floorf(value / period) * period;
}

static void folded(Float d, Bool first)
{
    struct path_point points[] = {
        {0, 0, 1, {d, d, 1}}, {0, 0, 1, {d, d, 2}}, {0, 0, 0, {0, 0, 1}}};
    struct path path = {PATH_STOP, 3, 2, points, NULL};
    NJS_POINT3 query = {0, 0, 0}, nearest;
    Float along;
    assert(path_find_nearest(&path, &query, &nearest, &along) == 1);
    assert(nearest.x == (first ? d : 0) && nearest.y == nearest.x &&
           nearest.z == 1);
    /* The host rounds the second segment's length up. SH-4 rounds
     * toward zero, so the target test expects exactly 2 here. */
    assert(along == (first ? 0 : 0x1.000002p1F));
}

int main(void)
{
    struct path_point points[] = {
        {0}, {0, 0, 10, {0, 0, 0}}, {0, 0, 0, {10, 0, 0}}};
    struct path path = {PATH_STOP, 3, 11, points, NULL};
    struct path_sample sample = {0};
    NJS_POINT3 query = {3, 0, 0};
    Uint32 index;
    Float along = -1;

    folded(0, TRUE);
    folded(0x1p-12F, TRUE);
    folded(0x1p-11F, FALSE);
    assert(path_find_nearest(&path, &query, NULL, &along) == 0);
    assert(along == 4);
    sample.distance = along;
    assert(path_sample(&path, &sample) && sample.pos.x == 3);
    query.x = 10;
    assert(path_find_nearest(&path, &query, NULL, &along) == 0);
    assert(along == 11);
    sample.distance = along;
    path.length = 10;
    assert(!path_sample(&path, &sample));
    path.length = 11;
    assert(path_sample(&path, &sample) && sample.pos.x == 10 &&
           sample.ahead.x == 0);
    assert(path_find_segment(&path, 10, &index) && index == 1);
    assert(path_find_segment(&path, 11, &index) && index == 3);
    path.points = &points[2];
    path.count = 1;
    sample.distance = 0;
    assert(path_sample(&path, &sample) && sample.pos.x == 10 &&
           sample.ahead.x == 0);
    path.ends = PATH_LOOP;
    assert(path_sample(&path, &sample) && sample.pos.x == 10 &&
           sample.ahead.x == 0);
    path.count = 0;
    path.points = NULL;
    assert(!path_sample(&path, &sample));
    assert(path_find_segment(&path, 1, &index) && index == 0);
    assert(isinf(path_find_nearest(&path, &query, NULL, &along)) &&
           along == 11);
    return 0;
}
