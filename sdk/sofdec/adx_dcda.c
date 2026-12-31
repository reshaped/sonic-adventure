/* ADX stereo decoder, in floating point */
#include <sg_xpt.h>
#include <sofdec.h>

/* a block: a big-endian halfword scale, then 32 4-bit codes, two to a byte,
 * high code first */
#define BLOCK_CODES 32
/* the scale's top bit ends the stream, and its low 13 bits are the gain
 * less one */
#define SCALE_END 0x8000
#define SCALE_MASK 0x1fff

/* a halfword byte swap, for a block's big-endian scale */
#define BIG_HALF(w) ((((w) >> 8) & 0xff) | (((w) << 8) & ~0xff))

#ifdef NONMATCHING
/* read a block's big-endian 16-bit scale bytewise so unaligned buffers work
 * without faulting or shifting a negative signed value */
static inline Uint16 adx_read_scale(const Uint8 *p)
{
    return (Uint16)(((unsigned)p[0] << 8) | p[1]);
}

/* one code's sum, in AICAflow's adx_sh4.s order: gain * step, then
 * += c0 * newer, then += c1 * older, as a FMUL and two FMACs. __builtin_fmaf
 * keeps GCC from flipping the two FMACs under -ffast-math -Os */
static inline Float adx_predict(Float gain, Float step, Float c0, Float c1,
                                Float newer, Float older)
{
#ifdef DREAMCAST
    Float x = gain * step;

    x = __builtin_fmaf(c0, newer, x);
    return __builtin_fmaf(c1, older, x);
#else
    return (c0 * newer) + (c1 * older) + (gain * step);
#endif
}

/* a Q16 float sample as 16-bit signed PCM. on the Dreamcast an explicit
 * FTRC saturates past 32-bit int without C's undefined float-to-int cast,
 * keeping the decode inline at make dc's -Os (#13). a host saturates first,
 * since its cast of a value past int's range is undefined */
static inline Sint16 adx_q16_to_pcm(Float x)
{
#ifdef DREAMCAST
    int sample;

    __asm__("ftrc %1,fpul\n\tsts fpul,%0" : "=r"(sample) : "f"(x) : "fpul");
    return (Sint16)(sample >> 16);
#else
    if (x >= 2147483648.0F) {
        return 32767;
    }
    if (x <= -2147483648.0F) {
        return -32768;
    }
    return (Sint16)((int)x >> 16);
#endif
}
#endif

/* decode as ADX_DecodeSte2 does, in single precision, on samples scaled by
 * 65536 and with each step from AdxQtblFloat0 and AdxQtblFloat1. a sample
 * past 16 bits comes out as 32767 or -32768, since FTRC, the conversion to
 * int, saturates (0x8c66d63c). the history keeps the unclamped value, where
 * ADX_DecodeSte2's keeps the clamped one */
Sint32 ADX_DecodeSteFloat(Sint8 *ibuf, Sint32 nblk, Sint16 *obufl,
                          Sint16 *delayl, Sint16 *obufr, Sint16 *delayr,
                          Sint16 k0, Sint16 k1)
{
#ifdef NONMATCHING
    /* faster: index the 64-byte (2-cache-line) AdxQtblFloat[16] table by
     * nibble instead of thrashing 2 KB (64 cache lines) of D-cache across
     * AdxQtblFloat0[256] and AdxQtblFloat1[256], and mark read-only pointers
     * __restrict so GCC keeps state in registers across PCM stores */
    {
        const Uint8 *__restrict in = (const Uint8 *)ibuf;
        Sint16 *outl = obufl;
        Sint16 *outr = obufr;
        const Float *__restrict qtbl = AdxQtblFloat;
        Float newer_l = (Float)delayl[0] * 65536.0F;
        Float older_l = (Float)delayl[1] * 65536.0F;
        Float newer_r = (Float)delayr[0] * 65536.0F;
        Float older_r = (Float)delayr[1] * 65536.0F;
        Float c0 = (Float)k0 * (1.0F / 4096.0F);
        Float c1 = (Float)k1 * (1.0F / 4096.0F);
        int pairs = nblk / 2;
        int blk;

        for (blk = 0; blk < pairs; blk++) {
            Uint16 scale;
            Float gain;
            int i;

            scale = adx_read_scale(in);
            if (scale & SCALE_END) {
                return blk * 2;
            }
            gain = (Float)((scale & SCALE_MASK) + 1);
            in += 2;
            for (i = 0; i < BLOCK_CODES; i += 2) {
                Uint32 code = *in++;
                Float x;

                x = adx_predict(gain, qtbl[code >> 4], c0, c1, newer_l,
                                older_l);
                older_l = newer_l;
                newer_l = x;
                *outl++ = adx_q16_to_pcm(x);

                x = adx_predict(gain, qtbl[code & 15], c0, c1, newer_l,
                                older_l);
                older_l = newer_l;
                newer_l = x;
                *outl++ = adx_q16_to_pcm(x);
            }

            scale = adx_read_scale(in);
            if (scale & SCALE_END) {
                return (blk * 2) + 1;
            }
            gain = (Float)((scale & SCALE_MASK) + 1);
            in += 2;
            for (i = 0; i < BLOCK_CODES; i += 2) {
                Uint32 code = *in++;
                Float x;

                x = adx_predict(gain, qtbl[code >> 4], c0, c1, newer_r,
                                older_r);
                older_r = newer_r;
                newer_r = x;
                *outr++ = adx_q16_to_pcm(x);

                x = adx_predict(gain, qtbl[code & 15], c0, c1, newer_r,
                                older_r);
                older_r = newer_r;
                newer_r = x;
                *outr++ = adx_q16_to_pcm(x);
            }
        }
        delayl[0] = adx_q16_to_pcm(newer_l);
        delayl[1] = adx_q16_to_pcm(older_l);
        delayr[0] = adx_q16_to_pcm(newer_r);
        delayr[1] = adx_q16_to_pcm(older_r);
        return nblk;
    }
#else
    /* @hack spelling: the locals declared in this order, which puts c0 in FR7
     * and c1 in FR8 (FDIV FR4,FR7 at 0x8c66d5d4, FDIV FR4,FR8 at 0x8c66d5d8).
     * declared in the order they are first set, the function is 4 bytes
     * shorter and 144 of 240 words differ */
    int blk;
    int before_right;
    int before_left;
    Float step;
    Uint8 *in;
    Float x;
    Float newer_l;
    Float c1;
    Float gain;
    Float newer_r;
    Float older_l;
    int code;
    Float c0;
    int scale;
    int i;
    Float older_r;
    /* @hack redundant: register on sample, which keeps it and the code out of
     * the frame; without it, both go to the frame, the function is 24 bytes
     * longer and 237 of 240 words differ */
    register int sample;

    in = (Uint8 *)ibuf;
    newer_l = (Float)(delayl[0] << 16);
    older_l = (Float)(delayl[1] << 16);
    newer_r = (Float)(delayr[0] << 16);
    older_r = (Float)(delayr[1] << 16);
    c0 = (Float)(k0 << 4) / 65536.0F;
    c1 = (Float)(k1 << 4) / 65536.0F;

    /* before_left and before_right count the blocks decoded before this
     * pair's left block, and before its right one */
    /* @hack spelling: before_right = before_right + 2, which keeps blk at
     * @R15, before_left at @(4,R15) and before_right at @(8,R15) (0x8c66d5be,
     * 0x8c66d5ce, 0x8c66d5ca). as before_right += 2, the three take other
     * slots and 12 of 240 words differ */
    for (blk = 0, before_right = 1, before_left = 0; blk < nblk / 2;
         blk++, before_right = before_right + 2, before_left += 2) {
        scale = BIG_HALF(*(Sint16 *)in);
        if ((Sint16)scale & SCALE_END) {
            return before_left;
        }
        gain = (Float)(((Sint16)scale & SCALE_MASK) + 1);
        in += 2;
        for (i = 0; i < BLOCK_CODES; i += 2) {
            code = *in++;

            /* @hack spelling: each step through step, a local, which keeps
             * newer_l in FR9 and older_l in FR2 (FMOV FR3,FR9 at 0x8c66d58c,
             * FMOV FR3,FR2 at 0x8c66d59c). read in the sum, 80 of 240 words
             * differ */
            step = AdxQtblFloat0[code];
            x = (c0 * newer_l) + (c1 * older_l) + (gain * step);
            older_l = newer_l;
            newer_l = x;
            sample = (int)x;
            *obufl++ = sample >> 16;

            step = AdxQtblFloat1[code];
            x = (c0 * newer_l) + (c1 * older_l) + (gain * step);
            older_l = newer_l;
            newer_l = x;
            sample = (int)x;
            *obufl++ = sample >> 16;
        }

        scale = BIG_HALF(*(Sint16 *)in);
        if ((Sint16)scale & SCALE_END) {
            return before_right;
        }
        gain = (Float)(((Sint16)scale & SCALE_MASK) + 1);
        in += 2;
        for (i = 0; i < BLOCK_CODES; i += 2) {
            code = *in++;

            step = AdxQtblFloat0[code];
            x = (c0 * newer_r) + (c1 * older_r) + (gain * step);
            older_r = newer_r;
            newer_r = x;
            sample = (int)x;
            *obufr++ = sample >> 16;

            step = AdxQtblFloat1[code];
            x = (c0 * newer_r) + (c1 * older_r) + (gain * step);
            older_r = newer_r;
            newer_r = x;
            sample = (int)x;
            *obufr++ = sample >> 16;
        }
    }
    delayl[0] = (int)newer_l >> 16;
    delayl[1] = (int)older_l >> 16;
    delayr[0] = (int)newer_r >> 16;
    delayr[1] = (int)older_r >> 16;

    return nblk;
#endif
}

#ifdef DREAMCAST
#ifdef NONMATCHING
#ifdef AICAFLOW_ADX
/* make dc's AICAFLOW builds decode stereo blocks by adx_decode_ste_aicaflow,
 * below, which ADXPD_ExecHndl calls in ADX_DecodeSteFloat's place
 * (adx_xpnd.c). ADX_DecodeSteFloat itself is as it is in every build, so it
 * keeps its size, and with it the place config/1st_read/kernel.txt's warm
 * row gives it.
 *
 * the assembly is AICAflow's driver/sh4/src/adx_sh4.s, which gives the
 * samples and the history ADX_DecodeSteFloat gives, bit for bit: its sums
 * take the steps GCC gives the C's, a FMUL and two FMACs in the same order
 * (tests/test_adx_decode.py). the declaration is <aicaflow/adx.h>'s, in the
 * SDK's types. it decodes whole pairs of blocks and checks no scale for the
 * end of the stream. sums holds the left channel's newer and older samples
 * scaled by 65536, the right's, then c0 and c1, and takes the new ones
 * back */
void afx_adx_sh4_stereo(const void *data, Sint32 pairs, Sint16 *left,
                        Sint16 *right, Float *sums);

/* a block's bytes, and the operand cache's line. afx_adx_sh4_stereo claims
 * each line of its outputs by MOVCA.L without reading it, so each output
 * must start on one. ADXT_Create starts the ring on one, with the right
 * channel 0x2020 samples after the left, and each call decodes whole blocks
 * of 32 samples, so the game's outputs do */
#define BLOCK_BYTES 18
#define CACHE_LINE 32

/* ADX_DecodeSteFloat, by the assembly where both outputs start on a line of
 * the cache and no block of the pairs ends the stream, and by
 * ADX_DecodeSteFloat itself otherwise, as at a stream's last call. either
 * leaves a block without its pair, and returns nblk */
Sint32 adx_decode_ste_aicaflow(Sint8 *ibuf, Sint32 nblk, Sint16 *obufl,
                               Sint16 *delayl, Sint16 *obufr, Sint16 *delayr,
                               Sint16 k0, Sint16 k1)
{
    Sint32 pairs = nblk / 2;
    Sint32 i;
    Float sums[6];

    for (i = 0; i < 2 * pairs; i++) {
        if (adx_read_scale((const Uint8 *)ibuf + i * BLOCK_BYTES) & SCALE_END) {
            break;
        }
    }
    if (i < 2 * pairs || ((Uint32)ibuf & 1) ||
        (((Uint32)obufl | (Uint32)obufr) & (CACHE_LINE - 1)) != 0) {
        return ADX_DecodeSteFloat(ibuf, nblk, obufl, delayl, obufr, delayr, k0,
                                  k1);
    }
    sums[0] = (Float)delayl[0] * 65536.0F;
    sums[1] = (Float)delayl[1] * 65536.0F;
    sums[2] = (Float)delayr[0] * 65536.0F;
    sums[3] = (Float)delayr[1] * 65536.0F;
    sums[4] = (Float)k0 * (1.0F / 4096.0F);
    sums[5] = (Float)k1 * (1.0F / 4096.0F);
    afx_adx_sh4_stereo(ibuf, pairs, obufl, obufr, sums);
    delayl[0] = adx_q16_to_pcm(sums[0]);
    delayl[1] = adx_q16_to_pcm(sums[1]);
    delayr[0] = adx_q16_to_pcm(sums[2]);
    delayr[1] = adx_q16_to_pcm(sums[3]);
    return nblk;
}
#endif
#endif
#endif
