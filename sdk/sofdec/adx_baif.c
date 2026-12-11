/* ADX basic decoders' AIFF reader. COMM gives the format, with the rate as an
 * 80-bit float, and SSND the data's offset. the two may come in either
 * order */
#include <sg_xpt.h>
#include <sofdec.h>
#include <string.h>

#define ADXB_FORMAT_AIFF 3
/* pcm_encoding's codes: the width of a PCM format's samples */
#define ADXB_PCM16 0
#define ADXB_PCM8 1
#define ADXB_PCM4 2
/* "FORM", "AIFF", "COMM" and "SSND" as a little-endian read gives them */
#define AIFF_FORM 0x4d524f46UL
#define AIFF_AIFF 0x46464941UL
#define AIFF_COMM 0x4d4d4f43UL
#define AIFF_SSND 0x444e5353UL
/* the fewest bytes ADX_DecodeInfoAiff reads */
#define AIFF_MIN_SIZE 0x1000
/* the exponent of a rate whose integer part is its mantissa's top 16 bits:
 * the 80-bit format's bias, 0x3fff, plus 15 */
#define AIFF_RATE_EXP 0x400e
/* a little-endian read from bytes at any address, and the swaps that make
 * it big-endian */
#define ADX_LE16(p) ((p)[0] | ((p)[1] << 8))
#define ADX_LE32(p)                                                            \
    ((Uint32)(p)[0] | ((Uint32)(p)[1] << 8) | ((Uint32)(p)[2] << 16) |         \
     ((Uint32)(p)[3] << 24))
#define ADX_SWAP16(v) ((((v) >> 8) & 0xff) | (((v) << 8) & 0xff00))
#define ADX_SWAP32(v)                                                          \
    ((((v) >> 24) & 0xff) | (((v) >> 8) & 0xff00) |                            \
     (((Uint32)(v) << 8) & 0xff0000) | ((Uint32)(v) << 24))

/* one decode step's parameters. ADXB_EntryData sets the input. a header
 * reader sets the block layout, the ring and the filter, and get_wr sets where
 * the step writes */
typedef struct {
    Sint8 *ibuf;
    Sint32 nblk;
    Sint32 nch;
    Sint32 blklen;
    Sint32 blksmpl;
    Sint16 *obuf;
    Sint32 obufsize;
    Sint32 obufdist;
    /* get_wr's results: the write position in obuf, the samples of room from
     * there, and nleft, the samples left before decoding stops */
    Sint32 wpos;
    Sint32 nroom;
    Sint32 nleft;
    /* @hack type: k0 and k1 as an array, which SHC stores through coef's
     * address (MOV R14,R3 and ADD #124,R3 at 0x8c67561e, MOV.W R2,@R3 at
     * 0x8c67562c). as two fields, ADXB_DecodeHeaderWav, ADXB_DecodeHeaderSpsd
     * and ADXB_DecodeHeaderAdx are 8 bytes shorter together, and 221 of their
     * 356 words differ */
    Sint16 coef[2];
    Sint16 *dly;
    Sint32 unk_34;
} ADXB_DEC;

typedef struct adxb_obj {
    Sint16 used;
    Sint16 unk_02;
    Sint32 stat;
    ADXPD xpd;
    Sint8 enc;
    Sint8 bps;
    Sint8 nch;
    Sint8 blklen;
    Sint32 blksmpl;
    Sint32 sfreq;
    Sint32 total;
    Sint16 cof;
    Sint16 unk_1e;
    Sint32 lp_ins_nsmpl;
    Sint16 nloop;
    Sint16 lp_type;
    Sint32 lp_start_pos;
    Sint32 lp_start_ofst;
    Sint32 lp_end_pos;
    Sint32 lp_end_ofst;
    Sint32 maxnch;
    Sint16 *pcmbuf; /* the ring the decoder writes */
    Sint32 pcmbsize; /* in samples of one channel */
    Sint32 pcmbdist; /* samples from the first channel's ring to the second's */
    Sint16 k0;
    Sint16 k1;
    Sint16 dly[ADXT_MAX_NCH];
    ADXB_DEC dec;
    ADXB_GETWR get_wr;
    void *get_obj;
    ADXB_ADDWR add_wr;
    void *add_obj;
    Sint32 nsmpl; /* the samples adxb_DefAddWr has counted */
    Sint32 wpos; /* adxb_DefGetWr's write position in pcmbuf */
    Sint32 dec_nsmpl; /* the samples of each channel the last step decoded */
    Sint32 dec_dtlen; /* the input bytes the last step decoded */
    Sint16 format;
    Sint16 pcm_encoding; /* a PCM format's ADXB_PCM code */
} ADXB_OBJ;

/* read an AIFF header: the rate, the channels, the bits and the samples of
 * each channel from COMM. returns the data's address, which SSND gives */
Uint8 *adxb_ParseAiffHeader(Uint8 *hdr, Sint32 *sfreq, Sint32 *nch, Sint32 *bps,
                            Sint32 *nsmpl)
{
    Uint8 *p = hdr;
    Uint8 *end;
    Sint32 form;
    /* @bug uninitialized: a header without SSND returns data unset */
#ifdef NONMATCHING
    /* initialize data to satisfy -Werror=maybe-uninitialized under GCC */
    Uint8 *data = NULL;
#else
    Uint8 *data;
#endif
    Sint32 fsize;
    Sint32 id;
    Sint32 csize;
    Uint32 ofst;
    Sint32 comm = 0;
    Sint32 ssnd = 0;
    Uint16 exp;
    Uint16 man;

    form = ADX_LE32(p);
    /* @hack spelling: p = p + 4, where p += 4 would do */
    p = p + 4;
    fsize = ADX_LE32(p);
    fsize = ADX_SWAP32(fsize);
    p += 4;
    id = ADX_LE32(p);
    p += 4;
    if (form != AIFF_FORM) {
        return NULL;
    }
    if (id != AIFF_AIFF) {
        return NULL;
    }
    end = p + fsize - 4;
    while (p < end) {
        id = ADX_LE32(p);
        p += 4;
        csize = ADX_LE32(p);
        csize = ADX_SWAP32(csize);
        p += 4;
        switch (id) {
        case AIFF_COMM:
            if (comm == 0) {
                if (csize < 18) {
                    return NULL;
                }
                *nch = ADX_LE16(p);
                *nch = ADX_SWAP16(*nch);
                p += 2;
                *nsmpl = ADX_LE32(p);
                *nsmpl = ADX_SWAP32(*nsmpl);
                p += 4;
                *bps = ADX_LE16(p);
                *bps = ADX_SWAP16(*bps);
                p += 2;
                exp = ADX_LE16(p);
                exp = ADX_SWAP16(exp);
                p += 2;
                man = ADX_LE16(p);
                man = ADX_SWAP16(man);
                *sfreq = man >> (AIFF_RATE_EXP - exp);
                p += 8;
                comm = 1;
                /* @hack redundant: the test of comm, just set */
                if (comm && ssnd) {
                    return data;
                }
            }
            break;
        case AIFF_SSND:
            if (ssnd == 0) {
                /* @hack spelling: the offset read through snd, a copy of p,
                 * where p would do */
                Uint8 *snd = p;

                ofst = ADX_LE32(snd);
                ofst = ADX_SWAP32(ofst);
                snd += 4;
                data = snd + ofst;
                p = snd;
                ssnd = 1;
                /* @hack redundant: the test of ssnd, just set */
                if (comm && ssnd) {
                    return data;
                }
            }
            break;
        default:
            p += (csize + 1) & ~1;
            break;
        }
    }
    return data;
}

Sint32 ADXB_CheckAiff(Sint8 *hdr)
{
    if (memcmp(hdr, "FORM", 4) == 0 && memcmp(hdr + 8, "AIFF", 4) == 0) {
        return 1;
    }
    return 0;
}

/* read the AIFF header of size bytes at hdr. returns 0, or -1 for a header
 * shorter than AIFF_MIN_SIZE or one it can't read */
Sint32 ADX_DecodeInfoAiff(Sint8 *hdr, Sint32 size, Sint16 *dtofs, Sint8 *enc,
                          Sint8 *bps, Sint8 *blklen, Sint8 *nch, Sint32 *sfreq,
                          Sint32 *total, Sint32 *blksmpl)
{
    Sint32 rate;
    Sint32 nchan;
    Sint32 nbit;
    Sint32 nsmpl;
    Sint8 *data;

    if (size < AIFF_MIN_SIZE) {
        *dtofs = 0;
        return -1;
    }
    data = (Sint8 *)adxb_ParseAiffHeader((Uint8 *)hdr, &rate, &nchan, &nbit,
                                         &nsmpl);
    if (data == NULL) {
        return -1;
    }
    /* @hack spelling: the store of *dtofs inside the test, where a statement
     * of its own would do */
    if ((*dtofs = data - hdr) <= 0) {
        return -1;
    }
    *sfreq = rate;
    *nch = nchan;
    *bps = nbit;
    *total = nsmpl;
    *enc = -1;
    *blklen = *nch * *bps / 8;
    *blksmpl = 1;
    return 0;
}

Sint32 ADXB_DecodeHeaderAiff(ADXB adxb, Sint8 *hdr, Sint32 size)
{
    Sint16 dtofs;
    Sint32 err;

    adxb->unk_02 = 1;
    err = ADX_DecodeInfoAiff(hdr, size, &dtofs, &adxb->enc, &adxb->bps,
                             &adxb->blklen, &adxb->nch, &adxb->sfreq,
                             &adxb->total, &adxb->blksmpl);
    if (err < 0) {
        return 0;
    }
    adxb->cof = 0;
    adxb->k1 = 0;
    adxb->k0 = 0;
    adxb->lp_type = 0;
    adxb->nloop = 0;
    adxb->lp_end_ofst = 0;
    adxb->lp_end_pos = 0;
    adxb->lp_start_ofst = 0;
    adxb->lp_start_pos = 0;
    adxb->lp_ins_nsmpl = 0;
    /* NOLINTNEXTLINE(bugprone-signed-char-misuse) */
    adxb->dec.nch = adxb->nch;
    /* NOLINTNEXTLINE(bugprone-signed-char-misuse) */
    adxb->dec.blklen = adxb->blklen;
    adxb->dec.blksmpl = adxb->blksmpl;
    adxb->dec.obuf = adxb->pcmbuf;
    adxb->dec.obufsize = adxb->pcmbsize;
    adxb->dec.obufdist = adxb->pcmbdist;
    adxb->dec.coef[0] = adxb->k0;
    adxb->dec.coef[1] = adxb->k1;
    adxb->dec.dly = adxb->dly;
    adxb->wpos = 0;
    adxb->nsmpl = 0;
    adxb->format = ADXB_FORMAT_AIFF;
    if (adxb->bps == 8) {
        adxb->pcm_encoding = ADXB_PCM8;
    } else {
        adxb->pcm_encoding = ADXB_PCM16;
    }
    memset(adxb->dly, 0, sizeof(adxb->dly));
    return dtofs;
}

/* run one step on 16-bit AIFF data, whose big-endian samples go to the rings
 * swapped, as ADXB_ExecOneWav16 copies WAV data */
void ADXB_ExecOneAiff16(ADXB adxb)
{
    ADXB_DEC *dec = &adxb->dec;
    Uint16 *ibuf = (Uint16 *)dec->ibuf;
    Sint16 *obuf;
    Sint16 *obufl;
    Sint16 *obufr;
    Sint32 n;
    Sint32 i;
    Uint16 smpl;

    if (adxb->stat == ADXB_STAT_PREP) {
        if (ADXPD_GetStat(adxb->xpd) == ADXPD_STAT_STOP) {
            adxb->get_wr(adxb->get_obj, &dec->wpos, &dec->nroom, &dec->nleft);
            n = dec->obufsize - dec->wpos;
            if (n > dec->nroom) {
                n = dec->nroom;
            }
            if (n > dec->nblk) {
                n = dec->nblk;
            }
            obuf = dec->obuf;
            obufl = obuf + dec->wpos;
            if (adxb->nch == 2) {
                obufr = obuf + (dec->obufdist + dec->wpos);
                for (i = 0; i < n; i++) {
                    smpl = ibuf[i * 2];
                    obufl[i] = (smpl << 8) | (smpl >> 8);
                    smpl = ibuf[(i * 2) + 1];
                    obufr[i] = (smpl << 8) | (smpl >> 8);
                }
            } else {
                for (i = 0; i < n; i++) {
                    smpl = ibuf[i];
                    obufl[i] = (smpl << 8) | (smpl >> 8);
                }
            }
            adxb->dec_nsmpl = n;
            adxb->dec_dtlen = n * adxb->nch * 2;
            adxb->stat = ADXB_STAT_EXEC;
        }
    }
    if (adxb->stat == ADXB_STAT_EXEC) {
        adxb->add_wr(adxb->add_obj, adxb->dec_dtlen, adxb->dec_nsmpl);
        adxb->stat = ADXB_STAT_END;
    }
}

/* as ADXB_ExecOneAiff16, for 8-bit data, each sample in a word's high byte */
void ADXB_ExecOneAiff8(ADXB adxb)
{
    ADXB_DEC *dec = &adxb->dec;
    Uint8 *ibuf = (Uint8 *)dec->ibuf;
    Sint16 *obuf;
    Sint16 *obufl;
    Sint16 *obufr;
    Sint32 n;
    Sint32 i;

    if (adxb->stat == ADXB_STAT_PREP) {
        if (ADXPD_GetStat(adxb->xpd) == ADXPD_STAT_STOP) {
            adxb->get_wr(adxb->get_obj, &dec->wpos, &dec->nroom, &dec->nleft);
            n = dec->obufsize - dec->wpos;
            if (n > dec->nroom) {
                n = dec->nroom;
            }
            if (n > dec->nblk) {
                n = dec->nblk;
            }
            obuf = dec->obuf;
            obufl = obuf + dec->wpos;
            if (adxb->nch == 2) {
                obufr = obuf + (dec->obufdist + dec->wpos);
                for (i = 0; i < n; i++) {
                    obufl[i] = ibuf[i * 2] << 8;
                    obufr[i] = ibuf[(i * 2) + 1] << 8;
                }
            } else {
                for (i = 0; i < n; i++) {
                    obufl[i] = ibuf[i] << 8;
                }
            }
            adxb->dec_nsmpl = n;
            /* @bug arithmetic: the step counts 2 bytes of each 1-byte
             * sample as read (SHLL R4 at 0x8c669bcc), as the 16-bit step
             * does */
            adxb->dec_dtlen = n * adxb->nch * 2;
            adxb->stat = ADXB_STAT_EXEC;
        }
    }
    if (adxb->stat == ADXB_STAT_EXEC) {
        adxb->add_wr(adxb->add_obj, adxb->dec_dtlen, adxb->dec_nsmpl);
        adxb->stat = ADXB_STAT_END;
    }
}

void ADXB_ExecOneAiff(ADXB adxb)
{
    if (adxb->pcm_encoding == ADXB_PCM8) {
        ADXB_ExecOneAiff8(adxb);
    } else {
        ADXB_ExecOneAiff16(adxb);
    }
}
