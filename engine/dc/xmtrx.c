/* The Dreamcast paired-FTRV batch point kernel. */
#include "engine/dc/xmtrx.h"

#include <stdint.h>

/* a point's three floats, in bytes. the asm adds them to end as #12 */
#define POINT_BYTES 12

/* FV0 and FV4 take the points by turns. each half pass loads a point and issues
 * its FTRV. it then stores the point before, whose FTRV the half pass before
 * issued: 12 instructions lie between that FTRV and the first store in FV4's
 * half pass, and 13 in FV0's. DT counts the points left to load. where none is
 * left, a half pass branches to the stores of the point whose FTRV it issued.
 * DT runs among the stores, and ahead of the first point's FTRV, since neither
 * FTRV nor a store changes T.
 *
 * the stores fill a point's floats backwards by pre-decrement, so end starts
 * POINT_BYTES past out. after a point's loads, skip takes in from the end of
 * its floats to the next point. after a point's stores, step takes end from
 * its first float to POINT_BYTES past the next point's. */
void zam_xmtrx_transform_points(const void *in, uint32_t in_stride, void *out,
                                uint32_t out_stride, uint32_t count)
{
    const float *src = (const float *)in;
    float *end = (float *)out;
    uint32_t skip = in_stride - POINT_BYTES;
    uint32_t step = out_stride + POINT_BYTES;

    __asm__ volatile(
        "tst %[count],%[count]\n\t"
        "bt 9f\n\t"
        "add #12,%[end]\n\t"
        "fmov.s @%[in]+,fr0\n\t"
        "fmov.s @%[in]+,fr1\n\t"
        "fmov.s @%[in]+,fr2\n\t"
        "fldi1 fr3\n\t"
        "dt %[count]\n\t"
        "ftrv xmtrx,fv0\n\t"
        "bt/s 7f\n\t"
        "add %[skip],%[in]\n"
        "1:\n\t"
        "fmov.s @%[in]+,fr4\n\t"
        "fmov.s @%[in]+,fr5\n\t"
        "fmov.s @%[in]+,fr6\n\t"
        "fldi1 fr7\n\t"
        "ftrv xmtrx,fv4\n\t"
        "add %[skip],%[in]\n\t"
        "fmov.s fr2,@-%[end]\n\t"
        "dt %[count]\n\t"
        "fmov.s fr1,@-%[end]\n\t"
        "fmov.s fr0,@-%[end]\n\t"
        "bt/s 8f\n\t"
        "add %[step],%[end]\n\t"
        "fmov.s @%[in]+,fr0\n\t"
        "fmov.s @%[in]+,fr1\n\t"
        "fmov.s @%[in]+,fr2\n\t"
        "fldi1 fr3\n\t"
        "add %[skip],%[in]\n\t"
        "ftrv xmtrx,fv0\n\t"
        "fmov.s fr6,@-%[end]\n\t"
        "dt %[count]\n\t"
        "fmov.s fr5,@-%[end]\n\t"
        "fmov.s fr4,@-%[end]\n\t"
        "bf/s 1b\n\t"
        "add %[step],%[end]\n"
        "7:\n\t"
        "fmov.s fr2,@-%[end]\n\t"
        "fmov.s fr1,@-%[end]\n\t"
        "bra 9f\n\t"
        "fmov.s fr0,@-%[end]\n"
        "8:\n\t"
        "fmov.s fr6,@-%[end]\n\t"
        "fmov.s fr5,@-%[end]\n\t"
        "fmov.s fr4,@-%[end]\n"
        "9:"
        : [in] "+&r"(src), [end] "+&r"(end), [count] "+&r"(count),
          "+m"(*(float (*)[])out)
        : [skip] "r"(skip), [step] "r"(step), "m"(*(const float (*)[])in)
        : "fr0", "fr1", "fr2", "fr3", "fr4", "fr5", "fr6", "fr7", "t");
}
