/* ADX basic decoders' SPSD reader. every depth's data goes to the rings as
 * 16-bit words, and pcm_encoding keeps the depth for ADXB_GetOutBps */
#include <sg_xpt.h>
#include <sofdec.h>
#include <string.h>

/* pcm_encoding's codes: the width of a PCM format's samples */
#define ADXB_PCM16 0
#define ADXB_PCM8 1
#define ADXB_PCM4 2
/* the header's format byte. 2 and 3 both hold 4-bit samples */
#define SPSD_16BIT 0
#define SPSD_8BIT 1
#define SPSD_4BIT 2
#define SPSD_4BIT_ALT 3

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

/* an SPSD header's fields */
typedef struct {
    char id[4];
    Uint8 rsv04[3];
    Uint8 dtofs; /* the data's offset, in 16-byte units */
    Uint8 format;
    Uint8 nch; /* the channels less 1 */
    Uint8 rsv0a[2];
    Sint32 dtlen;
    Uint8 rsv10[26];
    Uint16 sfreq;
} ADXB_SPSDHDR;

/* read the SPSD header at hdr. *blklen gets 2 and *blksmpl 1, a block of one
 * 16-bit word, and *total gets the data's length over 2. *pcmenc gets the
 * depth's ADXB_PCM code. returns 0 */
Sint32 ADX_DecodeInfoSpsd(ADXB_SPSDHDR *hdr, Sint32 size, Sint16 *dtofs,
                          Sint8 *enc, Sint8 *bps, Sint8 *blklen, Sint8 *nch,
                          Sint32 *sfreq, Sint32 *total, Sint32 *blksmpl,
                          Sint16 *pcmenc)
{
    /* @hack spelling: dtofs and nch read through spsd, a copy of hdr, where
     * hdr would do */
    ADXB_SPSDHDR *spsd = hdr;
    Sint32 *dtlen;
    Uint8 format;

    *dtofs = spsd->dtofs << 4;
    *nch = spsd->nch + 1;
    *sfreq = hdr->sfreq;
    format = hdr->format;
    /* @hack spelling: dtlen set by a comma in the switch's expression, where
     * a statement of its own would do */
    switch (dtlen = &hdr->dtlen, format) {
    case SPSD_16BIT:
        *bps = 16;
        *blklen = *nch * 2;
        *blksmpl = 1;
        *total = *dtlen / 2;
        *pcmenc = ADXB_PCM16;
        break;
    case SPSD_8BIT:
        *bps = 8;
        *blklen = *nch;
        *blksmpl = 1;
        *total = *dtlen;
        *pcmenc = ADXB_PCM8;
        break;
    case SPSD_4BIT:
    case SPSD_4BIT_ALT:
        *bps = 4;
        *blklen = *nch;
        *blksmpl = 2;
        *total = *dtlen * 2;
        *pcmenc = ADXB_PCM4;
        break;
    }
    /* these replace every store of the switch but *pcmenc's */
    *blklen = 2;
    *blksmpl = 1;
    *total = *dtlen / 2;
    *bps = 16;
    *enc = -1;
    return 0;
}

Sint32 ADXB_DecodeHeaderSpsd(ADXB adxb, Uint8 *hdr, Sint32 size)
{
    Sint16 dtofs;
    Sint32 err;

    adxb->unk_02 = 1;
    err =
        ADX_DecodeInfoSpsd((ADXB_SPSDHDR *)hdr, size, &dtofs, &adxb->enc,
                           &adxb->bps, &adxb->blklen, &adxb->nch, &adxb->sfreq,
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
    adxb->format = ADXB_FORMAT_SPSD;
    memset(adxb->dly, 0, sizeof(adxb->dly));
    return dtofs;
}

/* run one step on SPSD data, which goes to the rings as ADXB_ExecOneWav16's
 * 16-bit WAV data does */
void ADXB_ExecOneSpsd(ADXB adxb)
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

Sint32 ADXB_CheckSpsd(Uint8 *hdr)
{
    if (memcmp(hdr, "SPSD", 4) == 0) {
        return 1;
    }
    return 0;
}
