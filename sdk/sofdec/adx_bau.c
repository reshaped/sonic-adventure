/* ADX basic decoders' Sun AU reader: G.711 mu-law, or 8-bit or 16-bit
 * linear PCM. the header's words and 16-bit samples are big-endian */
#include <sg_xpt.h>
#include <sofdec.h>
#include <string.h>

#define ADXB_FORMAT_AU 4
/* pcm_encoding's codes: the width of a PCM format's samples */
#define ADXB_PCM16 0
#define ADXB_PCM8 1
/* mu-law's code, which shares 4-bit PCM's */
#define ADXB_ULAW 2
/* ".snd", and the older ".sd" with a NUL, as a little-endian read gives
 * them */
#define AU_MAGIC 0x646e732eUL
#define AU_MAGIC_OLD 0x0064732eUL
/* the header's encodings, by Sun's numbers */
#define AU_ULAW 1
#define AU_LINEAR8 2
#define AU_LINEAR16 3
/* a little-endian read from bytes at any address, and the swaps that make
 * it big-endian */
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

/* each mu-law code's 16-bit linear sample */
static Sint16 ulaw_table[256] = {
#include "sofdec/adx_bau/ulaw_table.inc"
};

/* read an AU header of size bytes: the rate, the channels, the bits and the
 * samples of each channel, and the encoding's ADXB code. returns the data's
 * address, or NULL for a header it can't read */
Uint8 *adxb_ParseAuHeader(Uint8 *hdr, Sint32 size, Sint32 *sfreq, Sint32 *nch,
                          Sint32 *bps, Sint32 *total, Sint32 *pcmenc)
{
    Uint8 *p = hdr;
    Uint32 magic;
    Uint32 word;
    Uint32 ofst;
    Uint32 dtlen;
    Uint32 fmt;

    magic = ADX_LE32(p);
    p += 4;
    if (magic != AU_MAGIC_OLD && magic != AU_MAGIC) {
        return NULL;
    }
    word = ADX_LE32(p);
    p += 4;
    ofst = ADX_SWAP32(word);
    if (ofst > (Uint32)size) {
        return NULL;
    }
    word = ADX_LE32(p);
    dtlen = ADX_SWAP32(word);
    p += 4;
    word = ADX_LE32(p);
    fmt = ADX_SWAP32(word);
    p += 4;
    switch (fmt) {
    case AU_ULAW:
        *pcmenc = ADXB_ULAW;
        *bps = 8;
        break;
    case AU_LINEAR8:
        *pcmenc = ADXB_PCM8;
        *bps = 8;
        break;
    case AU_LINEAR16:
        *pcmenc = ADXB_PCM16;
        *bps = 16;
        break;
    default:
        return NULL;
    }
    *sfreq = ADX_LE32(p);
    *sfreq = ADX_SWAP32(*sfreq);
    p += 4;
    *nch = ADX_LE32(p);
    *nch = ADX_SWAP32(*nch);
    /* @hack spelling: a branch for each encoding and an else none reaches,
     * where one test for ADXB_PCM16 would do */
    if (*pcmenc == ADXB_ULAW) {
        *total = dtlen / *nch;
    } else if (*pcmenc == ADXB_PCM8) {
        *total = dtlen / *nch;
    } else if (*pcmenc == ADXB_PCM16) {
        *total = (dtlen >> 1) / *nch;
    } else {
        *total = 0x7fff0000;
    }
    /* @hack type: ofst added to hdr's address as a Uint32, where hdr + ofst
     * would do */
    return (Uint8 *)((Uint32)hdr + ofst);
}

Sint32 ADXB_CheckAu(Sint8 *hdr)
{
    if (memcmp(hdr, ".snd", 4) == 0 || memcmp(hdr, ".sd", 4) == 0) {
        return 1;
    }
    return 0;
}

/* read the AU header of size bytes at hdr. returns 0, or -1 for a header
 * shorter than its first two words or one it can't read */
Sint32 ADX_DecodeInfoAu(Sint8 *hdr, Sint32 size, Sint16 *dtofs, Sint8 *enc,
                        Sint8 *bps, Sint8 *blklen, Sint8 *nch, Sint32 *sfreq,
                        Sint32 *total, Sint32 *blksmpl, Sint32 *pcmenc)
{
    Sint32 rate;
    Sint32 nchan;
    Sint32 nbit;
    Sint32 nsmpl;
    Sint8 *data;
    Sint16 ofst;

    if (size < 8) {
        *dtofs = 0;
        return -1;
    }
    data = (Sint8 *)adxb_ParseAuHeader((Uint8 *)hdr, size, &rate, &nchan, &nbit,
                                       &nsmpl, pcmenc);
    if (data == NULL) {
        return -1;
    }
    /* @hack redundant: the else after a return, where its block alone would
     * do */
    else {
        ofst = data - hdr;
        *dtofs = ofst;
        if (ofst <= 0) {
            return -1;
        }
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

Sint32 ADXB_DecodeHeaderAu(ADXB adxb, Sint8 *hdr, Sint32 size)
{
    Sint16 dtofs;
    Sint32 pcmenc;
    Sint32 err;

    adxb->unk_02 = 1;
    err = ADX_DecodeInfoAu(hdr, size, &dtofs, &adxb->enc, &adxb->bps,
                           &adxb->blklen, &adxb->nch, &adxb->sfreq,
                           &adxb->total, &adxb->blksmpl, &pcmenc);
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
    adxb->format = ADXB_FORMAT_AU;
    adxb->pcm_encoding = pcmenc;
    memset(adxb->dly, 0, sizeof(adxb->dly));
    return dtofs;
}

/* run one step on 16-bit AU data, whose big-endian samples go to the rings
 * swapped */
void ADXB_ExecOneAu16(ADXB adxb)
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

/* as ADXB_ExecOneAu16, for 8-bit data, each sample in a word's high byte */
void ADXB_ExecOneAu8(ADXB adxb)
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
            adxb->dec_dtlen = n * adxb->nch;
            adxb->stat = ADXB_STAT_EXEC;
        }
    }
    if (adxb->stat == ADXB_STAT_EXEC) {
        adxb->add_wr(adxb->add_obj, adxb->dec_dtlen, adxb->dec_nsmpl);
        adxb->stat = ADXB_STAT_END;
    }
}

/* as ADXB_ExecOneAu8, for mu-law data, each code's linear sample */
void ADXB_ExecOneAuUlaw(ADXB adxb)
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
                    obufl[i] = ulaw_table[ibuf[i * 2]];
                    obufr[i] = ulaw_table[ibuf[(i * 2) + 1]];
                }
            } else {
                for (i = 0; i < n; i++) {
                    obufl[i] = ulaw_table[ibuf[i]];
                }
            }
            adxb->dec_nsmpl = n;
            adxb->dec_dtlen = n * adxb->nch;
            adxb->stat = ADXB_STAT_EXEC;
        }
    }
    if (adxb->stat == ADXB_STAT_EXEC) {
        adxb->add_wr(adxb->add_obj, adxb->dec_dtlen, adxb->dec_nsmpl);
        adxb->stat = ADXB_STAT_END;
    }
}

void ADXB_ExecOneAu(ADXB adxb)
{
    if (adxb->pcm_encoding == ADXB_ULAW) {
        ADXB_ExecOneAuUlaw(adxb);
    } else if (adxb->pcm_encoding == ADXB_PCM8) {
        ADXB_ExecOneAu8(adxb);
    } else {
        ADXB_ExecOneAu16(adxb);
    }
}
