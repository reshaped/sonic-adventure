#if REGION <= REGION_JAPAN
/* ADX mono and stereo decoders, in integer arithmetic */
#else
/* ADX mono decoder. US 1.005 decodes mono in floating point, as
 * ADX_DecodeSteFloat (adx_dcda.c) decodes stereo: SA2's adx_dcd3.c holds the
 * same pair. Japan's integer decoders, ADX_DecodeMono2 and ADX_DecodeSte2,
 * are gone; the mono decoder keeps ADX_DecodeMono2's name, which
 * ADXSJD's expander (adx_xpnd.c) calls */
#endif
#include <sg_xpt.h>
#include <sofdec.h>

/* a block: a big-endian halfword scale, then 32 4-bit codes, two to a byte,
 * high code first */
#define BLOCK_CODES 32
/* the scale's top bit ends the stream, and its low 13 bits are the gain
 * less one */
#define SCALE_END 0x8000
#define SCALE_MASK 0x1fff
#if REGION <= REGION_JAPAN
#define SAMPLE_MAX 32767
#define SAMPLE_MIN (-32768)
#endif

#ifdef NONMATCHING
/* read a block's big-endian 16-bit scale bytewise so unaligned buffers work
 * without faulting or shifting a negative signed value */
static inline Uint16 adx_read_scale(const Uint8 *p)
{
    return (Uint16)(((unsigned)p[0] << 8) | p[1]);
}
#endif

#if REGION <= REGION_JAPAN
/* each byte's low code as a signed step; the high code is the signed byte
 * shifted right 4 */
static const int code_step[16] = {0,  1,  2,  3,  4,  5,  6,  7,
                                  -8, -7, -6, -5, -4, -3, -2, -1};
#else
/* a halfword byte swap, for a block's big-endian scale */
#define BIG_HALF(w) ((((w) >> 8) & 0xff) | (((w) << 8) & ~0xff))
#endif

#if REGION <= REGION_JAPAN
/* decode up to nblk blocks at ibuf into BLOCK_CODES samples each at obuf,
 * stopping at a block whose scale has SCALE_END. returns the blocks decoded.
 * delay holds the last two samples, newest first, and is updated unless
 * SCALE_END stops the decoder */
Sint32 ADX_DecodeMono2(Sint8 *ibuf, Sint32 nblk, Sint16 *obuf, Sint16 *delay,
                       Sint16 k0, Sint16 k1)
{
#ifdef NONMATCHING
    /* faster: mark decode pointers __restrict so GCC keeps filter state and
     * code_step in registers across PCM stores */
    {
        const Sint8 *__restrict in = ibuf;
        Sint16 *__restrict out = obuf;
        int newer = delay[0];
        int older = delay[1];
        int blk;

        for (blk = 0; blk < nblk; blk++) {
            Uint16 scale = adx_read_scale((const Uint8 *)in);
            int gain;
            int i;

            if (scale & SCALE_END) {
                return blk;
            }
            in += 2;
            gain = (scale & SCALE_MASK) + 1;
            for (i = 0; i < BLOCK_CODES; i += 2) {
                int code = *in++;
                int x;

                x = (gain * (code >> 4)) +
                    (((k0 * newer) + (k1 * older)) >> 12);
                if (x > SAMPLE_MAX) {
                    x = SAMPLE_MAX;
                } else if (x < SAMPLE_MIN) {
                    x = SAMPLE_MIN;
                }
                *out++ = (Sint16)x;
                older = newer;
                newer = x;

                x = (((k0 * newer) + (k1 * older)) >> 12) +
                    (gain * code_step[code & 15]);
                if (x > SAMPLE_MAX) {
                    x = SAMPLE_MAX;
                } else if (x < SAMPLE_MIN) {
                    x = SAMPLE_MIN;
                }
                *out++ = (Sint16)x;
                older = newer;
                newer = x;
            }
        }
        delay[0] = (Sint16)newer;
        delay[1] = (Sint16)older;
        return nblk;
    }
#else
    Sint8 *in = ibuf;
    int newer = delay[0];
    int older = delay[1];
    int blk;
    int i;
    int scale;
    int code;
    int x;
    int step;
    /* @hack spelling: gain declared after the sample's locals, which gives
     * MUL.L its operands as R9,R13 (0x8c66d280, 0x8c66d2c0). declared before
     * code, x and step, the operands swap and 2 of 125 words differ */
    int gain;

    for (blk = 0; blk < nblk; blk++) {
        /* @hack spelling: the scale swapped through i, the loop's counter,
         * which swaps it in R10, i's register (MOV R13,R10 at 0x8c66d242, MOV
         * #0,R10 at 0x8c66d262). in one expression, as ADX_DecodeSte2 swaps
         * it, the function is 4 bytes shorter and 73 of 125 words differ */
        scale = i = *(Sint16 *)in;
        i = (i >> 8) & 0xff;
        i |= (scale << 8) & ~0xff;
        scale = (Sint16)i;
        if (scale & SCALE_END) {
            return blk;
        }
        in += 2;
        gain = (scale & SCALE_MASK) + 1;
        for (i = 0; i < BLOCK_CODES; i += 2) {
            /* NOLINTNEXTLINE(bugprone-signed-char-misuse) */
            x = *in++;
            code = x;
            x >>= 4;
            x = (gain * x) + (((k0 * newer) + (k1 * older)) >> 12);
            if (x > SAMPLE_MAX) {
                *obuf = SAMPLE_MAX;
            } else if (x < SAMPLE_MIN) {
                *obuf = SAMPLE_MIN;
            } else {
                *obuf = x;
            }
            older = newer;
            newer = *obuf++;

            step = code_step[code & 15];
            x = (((k0 * newer) + (k1 * older)) >> 12) + (gain * step);
            if (x > SAMPLE_MAX) {
                *obuf = SAMPLE_MAX;
            } else if (x < SAMPLE_MIN) {
                *obuf = SAMPLE_MIN;
            } else {
                *obuf = x;
            }
            older = newer;
            newer = *obuf++;
        }
    }
    delay[0] = newer;
    delay[1] = older;
    return nblk;
#endif
}

/* as ADX_DecodeMono2 for two channels, whose blocks alternate, left first.
 * nblk counts both channels' blocks. returns the blocks decoded before an end
 * scale, or else nblk. an odd nblk leaves its last block undecoded, though
 * the return counts it */
Sint32 ADX_DecodeSte2(Sint8 *ibuf, Sint32 nblk, Sint16 *obufl, Sint16 *delayl,
                      Sint16 *obufr, Sint16 *delayr, Sint16 k0, Sint16 k1)
{
#ifdef NONMATCHING
    /* faster: mark the input pointer __restrict so GCC keeps filter state and
     * code_step in registers across PCM stores */
    {
        const Sint8 *__restrict in = ibuf;
        Sint16 *outl = obufl;
        Sint16 *outr = obufr;
        int newer_l = delayl[0];
        int older_l = delayl[1];
        int newer_r = delayr[0];
        int older_r = delayr[1];
        int pairs = nblk / 2;
        int blk;

        for (blk = 0; blk < pairs; blk++) {
            Uint16 scale;
            int gain;
            int i;

            scale = adx_read_scale((const Uint8 *)in);
            if (scale & SCALE_END) {
                return blk * 2;
            }
            gain = (scale & SCALE_MASK) + 1;
            in += 2;
            for (i = 0; i < BLOCK_CODES; i += 2) {
                int code = *in++;
                int x;

                x = (gain * (code >> 4)) +
                    (((k0 * newer_l) + (k1 * older_l)) >> 12);
                if (x > SAMPLE_MAX) {
                    x = SAMPLE_MAX;
                } else if (x < SAMPLE_MIN) {
                    x = SAMPLE_MIN;
                }
                *outl++ = (Sint16)x;
                older_l = newer_l;
                newer_l = x;

                x = (((k0 * newer_l) + (k1 * older_l)) >> 12) +
                    (gain * code_step[code & 15]);
                if (x > SAMPLE_MAX) {
                    x = SAMPLE_MAX;
                } else if (x < SAMPLE_MIN) {
                    x = SAMPLE_MIN;
                }
                *outl++ = (Sint16)x;
                older_l = newer_l;
                newer_l = x;
            }

            scale = adx_read_scale((const Uint8 *)in);
            if (scale & SCALE_END) {
                return (blk * 2) + 1;
            }
            gain = (scale & SCALE_MASK) + 1;
            in += 2;
            for (i = 0; i < BLOCK_CODES; i += 2) {
                int code = *in++;
                int x;

                x = (gain * (code >> 4)) +
                    (((k0 * newer_r) + (k1 * older_r)) >> 12);
                if (x > SAMPLE_MAX) {
                    x = SAMPLE_MAX;
                } else if (x < SAMPLE_MIN) {
                    x = SAMPLE_MIN;
                }
                *outr++ = (Sint16)x;
                older_r = newer_r;
                newer_r = x;

                x = (((k0 * newer_r) + (k1 * older_r)) >> 12) +
                    (gain * code_step[code & 15]);
                if (x > SAMPLE_MAX) {
                    x = SAMPLE_MAX;
                } else if (x < SAMPLE_MIN) {
                    x = SAMPLE_MIN;
                }
                *outr++ = (Sint16)x;
                older_r = newer_r;
                newer_r = x;
            }
        }
        delayl[0] = (Sint16)newer_l;
        delayl[1] = (Sint16)older_l;
        delayr[0] = (Sint16)newer_r;
        delayr[1] = (Sint16)older_r;
        return nblk;
    }
#else
    Sint8 *in = ibuf;
    int newer_l = delayl[0];
    int older_l = delayl[1];
    int newer_r = delayr[0];
    int older_r = delayr[1];
    int blk;
    int before_left;
    int before_right;
    int i;
    int j;
    int code;
    int x;
    int step;
    int gain_l;
    int gain_r;
    Sint16 scale;

    /* before_left and before_right count the blocks decoded before this
     * pair's left block, and before its right one */
    for (blk = 0, before_right = 1, before_left = 0; blk < nblk / 2;
         blk++, before_right += 2, before_left += 2) {
        scale = (Sint16)(((*(Sint16 *)in >> 8) & 0xff) |
                         ((*(Sint16 *)in << 8) & ~0xff));
        if (scale & SCALE_END) {
            return before_left;
        }
        gain_l = (scale & SCALE_MASK) + 1;
        in += 2;
        for (i = 0; i < BLOCK_CODES; i += 2) {
            /* @hack redundant: a store to delayl[0] that never runs, which
             * puts before_left at @(28,R15) and before_right at @(32,R15)
             * (0x8c66d372, 0x8c66d36e); without it, 8 of 270 words differ */
            if (0) {
                delayl[0] = 0;
            }
            /* NOLINTNEXTLINE(bugprone-signed-char-misuse) */
            x = (code = *in++) >> 4;
            x = (gain_l * x) + (((k0 * newer_l) + (k1 * older_l)) >> 12);
            if (x > SAMPLE_MAX) {
                *obufl = SAMPLE_MAX;
            } else if (x < SAMPLE_MIN) {
                *obufl = SAMPLE_MIN;
            } else {
                *obufl = x;
            }
            older_l = newer_l;
            newer_l = *obufl++;

            step = code_step[code & 15];
            x = (((k0 * newer_l) + (k1 * older_l)) >> 12) + (gain_l * step);
            if (x > SAMPLE_MAX) {
                *obufl = SAMPLE_MAX;
            } else if (x < SAMPLE_MIN) {
                *obufl = SAMPLE_MIN;
            } else {
                *obufl = x;
            }
            older_l = newer_l;
            /* @hack spelling: newer_l loaded before obufl steps, in two
             * statements, which gives the load R2 and the loop's count R3
             * (MOV.W @R6+,R2 at 0x8c66d444, MOV.L @(8,R15),R3 at 0x8c66d448).
             * as newer_l = *obufl++, the two swap and 6 of 270 words differ */
            newer_l = *obufl;
            obufl++;
        }

        scale = (Sint16)(((*(Sint16 *)in >> 8) & 0xff) |
                         ((*(Sint16 *)in << 8) & ~0xff));
        if (scale & SCALE_END) {
            return before_right;
        }
        gain_r = (scale & SCALE_MASK) + 1;
        in += 2;
        for (j = 0; j < BLOCK_CODES; j += 2) {
            /* NOLINTNEXTLINE(bugprone-signed-char-misuse) */
            code = x = *in++;
            x >>= 4;
            x = (gain_r * x) + (((k0 * newer_r) + (k1 * older_r)) >> 12);
            if (x > SAMPLE_MAX) {
                *obufr = SAMPLE_MAX;
            } else if (x < SAMPLE_MIN) {
                *obufr = SAMPLE_MIN;
            } else {
                *obufr = x;
            }
            older_r = newer_r;
            newer_r = *obufr++;

            step = code_step[code & 15];
            x = (((k0 * newer_r) + (k1 * older_r)) >> 12) + (gain_r * step);
            if (x > SAMPLE_MAX) {
                *obufr = SAMPLE_MAX;
            } else if (x < SAMPLE_MIN) {
                *obufr = SAMPLE_MIN;
            } else {
                *obufr = x;
            }
            older_r = newer_r;
            newer_r = *obufr++;
        }
    }
    delayl[0] = newer_l;
    delayl[1] = older_l;
    delayr[0] = newer_r;
    delayr[1] = older_r;
    return nblk;
#endif
}
#else
#ifdef NONMATCHING
/* one code's sum, in AICAflow's adx_sh4.s order: gain * step, then
 * += c0 * newer, then += c1 * older, as a FMUL and two FMACs */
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

/* decode up to nblk blocks at ibuf into BLOCK_CODES samples each at obuf,
 * stopping at a block whose scale has SCALE_END, as ADX_DecodeSteFloat does
 * for one channel. returns the blocks decoded. delay holds the last two
 * samples, newest first, and is updated unless SCALE_END stops the decoder */
Sint32 ADX_DecodeMono2(Sint8 *ibuf, Sint32 nblk, Sint16 *obuf, Sint16 *delay,
                       Sint16 k0, Sint16 k1)
{
#ifdef NONMATCHING
    /* faster: index the 64-byte (2-cache-line) AdxQtblFloat[16] table by
     * nibble instead of thrashing 2 KB (64 cache lines) of D-cache across
     * AdxQtblFloat0[256] and AdxQtblFloat1[256], and mark decode pointers
     * __restrict so GCC keeps state in registers across PCM stores */
    {
        const Uint8 *__restrict in = (const Uint8 *)ibuf;
        Sint16 *__restrict out = obuf;
        const Float *__restrict qtbl = AdxQtblFloat;
        Float newer = (Float)delay[0] * 65536.0F;
        Float older = (Float)delay[1] * 65536.0F;
        Float c0 = (Float)k0 * (1.0F / 4096.0F);
        Float c1 = (Float)k1 * (1.0F / 4096.0F);
        int blk;

        for (blk = 0; blk < nblk; blk++) {
            Uint16 scale = adx_read_scale(in);
            Float gain;
            int i;

            if (scale & SCALE_END) {
                return blk;
            }
            gain = (Float)((scale & SCALE_MASK) + 1);
            in += 2;
            for (i = 0; i < BLOCK_CODES; i += 2) {
                Uint32 code = *in++;
                Float x;

                x = adx_predict(gain, qtbl[code >> 4], c0, c1, newer, older);
                older = newer;
                newer = x;
                *out++ = adx_q16_to_pcm(x);

                x = adx_predict(gain, qtbl[code & 15], c0, c1, newer, older);
                older = newer;
                newer = x;
                *out++ = adx_q16_to_pcm(x);
            }
        }
        delay[0] = adx_q16_to_pcm(newer);
        delay[1] = adx_q16_to_pcm(older);
        return nblk;
    }
#else
    /* @hack spelling: the locals declared in this order, as SA2's
     * ADX_DecodeMonoFloat declares them */
    Uint8 *in;
    int blk;
    Sint16 scale;
    int i;
    /* @hack redundant: register on code, sample and the floats, as in SA2 */
    register int code;
    register int sample;
    register Float c0;
    register Float c1;
    register Float newer;
    register Float older;
    register Float gain;
    register Float step;
    register Float x;

    in = (Uint8 *)ibuf;
    newer = (Float)(delay[0] << 16);
    older = (Float)(delay[1] << 16);
    c0 = (Float)(k0 << 4) / 65536.0F;
    c1 = (Float)(k1 << 4) / 65536.0F;

    for (blk = 0; blk < nblk; blk++) {
        scale = BIG_HALF(*(Sint16 *)in);
        if (scale & SCALE_END) {
            return blk;
        }
        gain = (Float)((scale & SCALE_MASK) + 1);
        in += 2;
        for (i = 0; i < BLOCK_CODES; i += 2) {
            code = *in++;

            step = AdxQtblFloat0[code];
            x = (c0 * newer) + (c1 * older) + (gain * step);
            older = newer;
            newer = x;
            sample = (int)x;
            *obuf++ = sample >> 16;

            step = AdxQtblFloat1[code];
            x = (c0 * newer) + (c1 * older) + (gain * step);
            older = newer;
            newer = x;
            sample = (int)x;
            *obuf++ = sample >> 16;
        }
    }
    delay[0] = (int)newer >> 16;
    delay[1] = (int)older >> 16;
    return nblk;
#endif
}
#endif
