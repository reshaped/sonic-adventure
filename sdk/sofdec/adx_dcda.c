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
     * AdxQtblFloat0[256] and AdxQtblFloat1[256], and mark decode pointers
     * __restrict so GCC keeps state in registers across PCM stores */
    {
        const Uint8 *__restrict in = (const Uint8 *)ibuf;
        Sint16 *__restrict outl = obufl;
        Sint16 *__restrict outr = obufr;
        const Float *__restrict qtbl = AdxQtblFloat;
        Float newer_l = (Float)(delayl[0] << 16);
        Float older_l = (Float)(delayl[1] << 16);
        Float newer_r = (Float)(delayr[0] << 16);
        Float older_r = (Float)(delayr[1] << 16);
        Float c0 = (Float)(k0 << 4) * (1.0F / 65536.0F);
        Float c1 = (Float)(k1 << 4) * (1.0F / 65536.0F);
        int pairs = nblk / 2;
        int blk;

        for (blk = 0; blk < pairs; blk++) {
            int scale;
            Float gain;
            int i;

            scale = BIG_HALF(*(const Sint16 *)in);
            if ((Sint16)scale & SCALE_END) {
                return blk * 2;
            }
            gain = (Float)(((Sint16)scale & SCALE_MASK) + 1);
            in += 2;
            for (i = 0; i < BLOCK_CODES; i += 2) {
                Uint32 code = *in++;
                Float x;

                x = (c0 * newer_l) + (c1 * older_l) + (gain * qtbl[code >> 4]);
                older_l = newer_l;
                newer_l = x;
                *outl++ = (Sint16)((int)x >> 16);

                x = (c0 * newer_l) + (c1 * older_l) + (gain * qtbl[code & 15]);
                older_l = newer_l;
                newer_l = x;
                *outl++ = (Sint16)((int)x >> 16);
            }

            scale = BIG_HALF(*(const Sint16 *)in);
            if ((Sint16)scale & SCALE_END) {
                return (blk * 2) + 1;
            }
            gain = (Float)(((Sint16)scale & SCALE_MASK) + 1);
            in += 2;
            for (i = 0; i < BLOCK_CODES; i += 2) {
                Uint32 code = *in++;
                Float x;

                x = (c0 * newer_r) + (c1 * older_r) + (gain * qtbl[code >> 4]);
                older_r = newer_r;
                newer_r = x;
                *outr++ = (Sint16)((int)x >> 16);

                x = (c0 * newer_r) + (c1 * older_r) + (gain * qtbl[code & 15]);
                older_r = newer_r;
                newer_r = x;
                *outr++ = (Sint16)((int)x >> 16);
            }
        }
        delayl[0] = (Sint16)((int)newer_l >> 16);
        delayl[1] = (Sint16)((int)older_l >> 16);
        delayr[0] = (Sint16)((int)newer_r >> 16);
        delayr[1] = (Sint16)((int)older_r >> 16);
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
 * (tests/test_adx_decode.py). the declarations are <aicaflow/adx.h>'s, in
 * the SDK's types. each decodes whole blocks and checks no scale for the end
 * of the stream. sums holds the left channel's newer and older samples
 * scaled by 65536, the right's, then c0 and c1, or one channel's and then c0
 * and c1, and takes the new ones back */
void afx_adx_sh4_stereo(const void *data, Sint32 pairs, Sint16 *left,
                        Sint16 *right, Float *sums);
void afx_adx_sh4_mono(const void *data, Sint32 blocks, Sint16 *out, Float *sums,
                      Sint32 stride);

/* a block's bytes, and the operand cache's line. afx_adx_sh4_stereo claims
 * each line of its outputs by MOVCA.L without reading it, so each output
 * must start on one. ADXT_Create starts the ring on one, with the right
 * channel 0x2020 samples after the left, and each call decodes whole blocks
 * of 32 samples, so the game's outputs do */
#define BLOCK_BYTES 18
#define CACHE_LINE 32

static Sint32 ends_stream(const Sint8 *block)
{
    Sint16 scale = BIG_HALF(*(const Sint16 *)block);
    return scale & SCALE_END;
}

/* ADX_DecodeSteFloat, by the assembly where both outputs start on a line of
 * the cache, and by ADX_DecodeSteFloat itself otherwise. for the assembly,
 * find the first block whose scale ends the stream, as the C would come to
 * it, decode the pairs ahead of it, and return as the C does. at a left
 * block that ends it, that is before the pair. at a right block, it is after
 * the pair's left block, which the C has decoded by then. either way delayl
 * and delayr stay as they were */
Sint32 adx_decode_ste_aicaflow(Sint8 *ibuf, Sint32 nblk, Sint16 *obufl,
                               Sint16 *delayl, Sint16 *obufr, Sint16 *delayr,
                               Sint16 k0, Sint16 k1)
{
    Sint32 pair;
    Sint32 pairs = nblk / 2;
    Sint8 *in;
    Float sums[6];
    Float left[4];

    if ((((Uint32)obufl | (Uint32)obufr) & (CACHE_LINE - 1)) != 0) {
        return ADX_DecodeSteFloat(ibuf, nblk, obufl, delayl, obufr, delayr, k0,
                                  k1);
    }
    for (pair = 0; pair < pairs; pair++) {
        in = ibuf + pair * 2 * BLOCK_BYTES;
        if (ends_stream(in) || ends_stream(in + BLOCK_BYTES)) {
            break;
        }
    }
    sums[0] = (Float)(delayl[0] << 16);
    sums[1] = (Float)(delayl[1] << 16);
    sums[2] = (Float)(delayr[0] << 16);
    sums[3] = (Float)(delayr[1] << 16);
    sums[4] = (Float)(k0 << 4) / 65536.0F;
    sums[5] = (Float)(k1 << 4) / 65536.0F;
    afx_adx_sh4_stereo(ibuf, pair, obufl, obufr, sums);
    if (pair < pairs) {
        in = ibuf + pair * 2 * BLOCK_BYTES;
        if (ends_stream(in)) {
            return pair * 2;
        }
        left[0] = sums[0];
        left[1] = sums[1];
        left[2] = sums[4];
        left[3] = sums[5];
        afx_adx_sh4_mono(in, 1, obufl + pair * BLOCK_CODES, left,
                         2 * BLOCK_BYTES);
        return pair * 2 + 1;
    }
    delayl[0] = (int)sums[0] >> 16;
    delayl[1] = (int)sums[1] >> 16;
    delayr[0] = (int)sums[2] >> 16;
    delayr[1] = (int)sums[3] >> 16;
    return nblk;
}
#endif
#endif
#endif
