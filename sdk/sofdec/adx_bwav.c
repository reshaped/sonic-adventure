/* ADX basic decoders' WAV reader, for 16-bit, 8-bit and 4-bit data. 4-bit
 * samples go to the rings packed, four to a 16-bit word */
#include <sg_xpt.h>
#include <sofdec.h>
#include <string.h>

/* pcm_encoding's codes: the width of a PCM format's samples */
#define ADXB_PCM16 0
#define ADXB_PCM8 1
#define ADXB_PCM4 2
/* where ADX_DecodeInfoWav reads a WAV file's fmt chunk: past the RIFF header's
 * 12 bytes and the chunk's ID and length */
#define WAV_FMT_BODY 20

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

/* the RIFF form type and the data chunk's ID. ADX_DecodeInfoWav looks for the
 * data chunk alone, so adxb_wave_id is unused */
static char *adxb_wave_id = "WAVE";
static char *adxb_data_id = "data";

/* the body of a WAV file's fmt chunk */
typedef struct {
    Sint16 tag;
    Sint16 nch;
    Sint32 sfreq;
    Sint32 byterate;
    Sint16 blkalign;
    Sint16 bps;
} ADXB_WAVFMT;

/* read the WAV header of size bytes at hdr. the format comes from the fmt
 * chunk at WAV_FMT_BODY. the data follows the first 4-byte word that reads
 * "data" and the length after it, and *dtofs gets its offset. for 4-bit data,
 * *blklen gets 2 bytes for each channel and *blksmpl 4, and *total gets each
 * channel's 2-byte units, and the samples go out packed in 16-bit words.
 * *pcmenc gets the depth's ADXB_PCM code. returns 0, or -1 when no word reads
 * "data", which writes no output */
Sint32 ADX_DecodeInfoWav(Sint8 *hdr, Sint32 size, Sint16 *dtofs, Sint8 *enc,
                         Sint8 *bps, Sint8 *blklen, Sint8 *nch, Sint32 *sfreq,
                         Sint32 *total, Sint32 *blksmpl, Sint16 *pcmenc)
{
    ADXB_WAVFMT *fmt = (ADXB_WAVFMT *)(hdr + WAV_FMT_BODY);
    Sint32 *chunk = (Sint32 *)hdr;
    Sint32 i;
    Uint32 dtlen;

    for (i = 0; i < (Sint32)(size / sizeof(Sint32)); i++) {
        if (chunk[i] == *(Sint32 *)adxb_data_id) {
            break;
        }
    }
    if (i == (Sint32)(size / sizeof(Sint32))) {
        return -1;
    }
    dtlen = chunk[i + 1];
    *dtofs = (i + 2) * 4;
    *enc = -1;
    *sfreq = fmt->sfreq;
    *nch = fmt->nch;
    *bps = fmt->bps;
    *blklen = fmt->blkalign;
    *total = (Sint32)dtlen / *blklen;
    *blksmpl = 1;
    if (*bps == 16) {
        *pcmenc = ADXB_PCM16;
    } else if (*bps == 8) {
        *pcmenc = ADXB_PCM8;
    } else if (*bps == 4) {
        *blklen = *nch * 2;
        *blksmpl = 4;
        *total = dtlen / 2 / *nch;
        *bps = 16;
        *pcmenc = ADXB_PCM4;
    }
    return 0;
}

Sint32 ADXB_DecodeHeaderWav(ADXB adxb, Uint8 *hdr, Sint32 size)
{
    Sint16 dtofs;
    Sint32 err;

    adxb->unk_02 = 1;
    err = ADX_DecodeInfoWav((Sint8 *)hdr, size, &dtofs, &adxb->enc, &adxb->bps,
                            &adxb->blklen, &adxb->nch, &adxb->sfreq,
                            &adxb->total, &adxb->blksmpl, &adxb->pcm_encoding);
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
    adxb->format = ADXB_FORMAT_WAV;
    memset(adxb->dly, 0, sizeof(adxb->dly));
    return dtofs;
}

/* run one step on 16-bit WAV data. it copies as many samples of each channel
 * as the ring's end, the room and the data allow. two channels' interleaved
 * samples go to their two rings */
void ADXB_ExecOneWav16(ADXB adxb)
{
    ADXB_DEC *dec = &adxb->dec;
    Sint16 *ibuf = (Sint16 *)dec->ibuf;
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
                /* @hack spelling: obufr summed from obuf as obufdist + wpos,
                 * which reads wpos again (MOV.L @(32,R13),R3 at 0x8c675dc6).
                 * as obufl + obufdist, the function is 4 bytes shorter and 76
                 * of 116 words differ */
                obufr = obuf + (dec->obufdist + dec->wpos);
                for (i = 0; i < n; i++) {
                    obufl[i] = ibuf[i * 2];
                    obufr[i] = ibuf[(i * 2) + 1];
                }
            } else {
                for (i = 0; i < n; i++) {
                    obufl[i] = ibuf[i];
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

/* as ADXB_ExecOneWav16, for 8-bit WAV data, each sample in a word's high
 * byte. the unsigned samples keep their silence at 128 */
void ADXB_ExecOneWav8(ADXB adxb)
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
                    /* @bug arithmetic: a mono sample goes out as its byte,
                     * unshifted (MOV.W R3,@R5 at 0x8c66a9ba with no SHLL8),
                     * where stereo samples go out in the high byte */
                    obufl[i] = ibuf[i];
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

/* as ADXB_ExecOneWav16, for 4-bit WAV data, which goes out packed. each
 * sample is a low byte and then a high byte. two channels interleave by byte:
 * both low bytes, then both high bytes */
void ADXB_ExecOneWav4(ADXB adxb)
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
                /* @hack spelling: obufr summed as in ADXB_ExecOneWav16, which
                 * reads wpos again (MOV.L @(32,R13),R3 at 0x8c675ebc). as
                 * obufl + obufdist, 122 of 145 words differ */
                obufr = obuf + (dec->obufdist + dec->wpos);
                for (i = 0; i < n; i++) {
                    obufl[i] = (ibuf[(i * 4) + 2] << 8) | ibuf[i * 4];
                    obufr[i] = (ibuf[(i * 4) + 3] << 8) | ibuf[(i * 4) + 1];
                }
            } else {
                for (i = 0; i < n; i++) {
                    obufl[i] = (ibuf[(i * 2) + 1] << 8) | ibuf[i * 2];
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

Sint32 ADXB_CheckWav(Uint8 *hdr)
{
    if (memcmp(hdr, "RIFF", 4) == 0 && memcmp(hdr + 8, "WAVE", 4) == 0) {
        return 1;
    }
    return 0;
}

void ADXB_ExecOneWav(ADXB adxb)
{
    if (adxb->pcm_encoding == ADXB_PCM4) {
        ADXB_ExecOneWav4(adxb);
    } else if (adxb->pcm_encoding == ADXB_PCM8) {
        ADXB_ExecOneWav8(adxb);
    } else if (adxb->pcm_encoding == ADXB_PCM16) {
        ADXB_ExecOneWav16(adxb);
    }
}
