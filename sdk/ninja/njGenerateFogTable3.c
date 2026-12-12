#include <kamui.h>
#include <math.h>
#include <ninja.h>
#include <sg_xpt.h>

/* with the fog density -f, fog table entry i stands for the distance
 * -f / ENTRY_DIVISOR(i) */
#define ENTRY_DIVISOR(i)                                                       \
    ((Float)(1 << ((i) >> 4)) * ((Float)((i) & 15) + 16.0F) / 16.0F)

void njGenerateFogTable3(NJS_FOG_TABLE fog, Float n, Float f)
{
    Uint32 density = 0;
    /* @hack type: exponent a byte, though frexp stores an int there. SHC gives
     * it the whole frame word at @R15, which frexp's MOV.L stores fill
     * (0x8c11c23c, 0x8c11c26e), and the code reads and writes its low byte with
     * MOV.B (0x8c616818, 0x8c616820, 0x8c6168d8); as an int, whose low byte the
     * OR takes, those three are MOV.L and 3 of 266 words differ */
    Uint8 exponent;
    Float mantissa;
    Float distance;
    Float range;
    Int i;
    Int count;

    if (n < -65535.0F) {
        density = FOG_DENSITY_65536;
    } else {
        /* the density -f, packed as njGenerateFogDensity packs it */
#ifdef NONMATCHING
        /* keeps what the tag on exponent describes: exponent takes the low
         * byte of frexp's int, which SHC's MOV.B reads. GCC gives exponent
         * one byte, which frexp's store would run past */
        int power;

        mantissa = frexp(-f, &power);
        exponent = power;
#else
        mantissa = frexp(-f, (int *)&exponent);
#endif
        exponent--;
        mantissa *= 2.0F;
        /* @hack spelling: each test takes its step from mantissa and compares
         * the difference with 0, by an FADD and an FCMP/GT (0x8c61682e,
         * 0x8c616830); as mantissa >= step, the function is 106 bytes shorter
         * and 238 of 266 words differ */
        if (mantissa - 1.0F >= 0.0F) {
            mantissa -= 1.0F;
            density |= 0x8000;
        }
        if (mantissa - 0.5F >= 0.0F) {
            mantissa -= 0.5F;
            density |= 0x4000;
        }
        if (mantissa - 0.25F >= 0.0F) {
            mantissa -= 0.25F;
            density |= 0x2000;
        }
        if (mantissa - 0.125F >= 0.0F) {
            mantissa -= 0.125F;
            density |= 0x1000;
        }
        if (mantissa - 0.0625F >= 0.0F) {
            mantissa -= 0.0625F;
            density |= 0x800;
        }
        if (mantissa - 0.03125F >= 0.0F) {
            mantissa -= 0.03125F;
            density |= 0x400;
        }
        if (mantissa - 0.015625F >= 0.0F) {
            mantissa -= 0.015625F;
            density |= 0x200;
        }
        if (mantissa - 0.0078125F >= 0.0F) {
            mantissa -= 0.0078125F;
            density |= 0x100;
        }
        density |= exponent;
    }
    kmSetFogDensity(density);

    /* where n is no farther than an entry past the last would stand, the table
     * is njGenerateFogTable's */
    if (-n <= -f / ENTRY_DIVISOR(FOG_TABLE_ENTRIES)) {
        for (i = 0; i < FOG_TABLE_ENTRIES; i++) {
#ifdef DREAMCAST
#ifdef NONMATCHING
            /* an entry's divisor, a whole count of sixteenths, lies from 1 to
             * 248, so SH4ZAM's shz_invf_fsrra, FSRRA of its square, gives
             * its reciprocal within 2^-20. the table shades the picture
             * alone: kmSetFogTable truncates an entry times 255 to a byte,
             * which 2^-20 moves a step at most, where the entry lies on one */
            fog[i] = shz_invf_fsrra((Float)((1 << (i >> 4)) * ((i & 15) + 16)) /
                                    16.0F);
#else
            fog[i] =
                1.0F / ((Float)((1 << (i >> 4)) * ((i & 15) + 16)) / 16.0F);
#endif
#else
            fog[i] =
                1.0F / ((Float)((1 << (i >> 4)) * ((i & 15) + 16)) / 16.0F);
#endif
        }
    } else {
#ifdef NONMATCHING
        /* The divisors increase even across rows (31/16 to 2).
         * If entry zero at -f lies beyond -n, seven probes find
         * the last entry that does. Keep FDIV and the strict
         * comparison so a depth on the near plane gets zero fog. */
        if (n > f) {
            Int last = 0;
            Int step;

            for (step = FOG_TABLE_ENTRIES / 2; step; step >>= 1) {
                i = last + step;
                if (-n < -f / ENTRY_DIVISOR(i)) {
                    last = i;
                }
            }
            count = last + 1;
        } else {
            count = 0;
        }
#else
        /* count the entries farther than n, which come first */
        count = 0;
        for (i = 0; i < FOG_TABLE_ENTRIES; i++) {
            distance = -f / ENTRY_DIVISOR(i);
            if (-n < distance) {
                count++;
            }
        }
#endif
        /* n becomes the depth of the first entry no farther than n, where the
         * fog reaches 0 */
        distance = -f / ENTRY_DIVISOR(count);
#if REGION <= REGION_JAPAN
        /* @hack spelling: n set to the distance and then negated, which keeps
         * the loops' 15 in R4 and 1 in R5 (MOV #15,R4 at 0x8c6168fe, MOV #1,R5
         * at 0x8c6168e6); as n = -distance, the two trade and 10 of 266 words
         * differ */
        n = distance;
        n = -n;
        /* @hack spelling: i set before range, and the loop left without an
         * initializer, which keeps count in R14 and i in R7 (MOV #0,R14 at
         * 0x8c616996, MOV #0,R7 at 0x8c616998); as for (i = 0; ...), the two
         * trade, and so do 15 and 1, and 33 of 266 words differ */
#else
        n = -distance;
        /* @hack redundant: a dead use of n, never run, which has SHC 5.1 keep
         * the loops' 15 in R5 and 1 in R4 (MOV #15,R5 at 0x8c63fc66, MOV #1,R4
         * at 0x8c63fc72); without it, the two trade and 10 of 316 words
         * differ */
        if (0) {
            /* NOLINTNEXTLINE(clang-diagnostic-self-assign) */
            n = n;
        }
        /* @hack spelling: i set before range, and the loop left without an
         * initializer, which has SHC 5.1 put MOV R12,R6 ahead of the FLOAT at
         * 0x8c63fd46, as the image does; as for (i = 0; ...), 11 of 316
         * words differ */
#endif
        i = 0;
        range = n - f;
#ifdef DREAMCAST
#ifdef NONMATCHING
        /* the count above keeps FDIV's quotients: each decides whether an
         * entry lies farther than n, and FSRRA's could cross an n that one
         * equals, as windy.c's -10 equals -1200 / 120. the quotients here
         * fill the entries alone. the test of n above leaves an entry
         * counted only for f below 0. range is then -f less -f over the
         * count's divisor, 17/16 or more, so above 0 where count is 1 or
         * more, and each divisor lies from 1 to 248. the callers' f lie from
         * -9999 to -108. so SH4ZAM's shz_divf_fsrra and shz_invf_fsrra,
         * FSRRA of a divisor's square, give each quotient within 2^-20 of
         * it, which moves a byte of kmSetFogTable's a step at most */
        if (count > 0) {
            Float inverse_range = shz_invf_fsrra(range);

            for (; i < count; i++) {
                distance = shz_divf_fsrra(-f, ENTRY_DIVISOR(i));
                fog[i] = 1.0F - ((-f - distance) * inverse_range);
            }
        }
#else
        for (; i < count; i++) {
            distance = -f / ENTRY_DIVISOR(i);
            fog[i] = 1.0F - ((-f - distance) / range);
        }
#endif
#else
        for (; i < count; i++) {
            distance = -f / ENTRY_DIVISOR(i);
            fog[i] = 1.0F - ((-f - distance) / range);
        }
#endif
        for (i = count; i < FOG_TABLE_ENTRIES; i++) {
            fog[i] = 0.0F;
        }
    }
}
