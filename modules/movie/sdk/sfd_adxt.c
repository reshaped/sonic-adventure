/* the Sofdec audio decoder stage, through ADX talk. the stream's audio goes
 * from its ring into a stream joint, for an ADX talk player to play */
#include <sg_xpt.h>
#include <sj.h>
#include <sofdec.h>

#include "movie/sdk/sfd.h"

#if REGION <= REGION_JAPAN
/* the largest chunk the stage asks of the joint for one copy, and the most it
 * copies at once */
#define SFADXT_CHUNK_MAX 0x24000
#else
/* the most the stage copies onto the joint at once */
#endif
#define SFADXT_COPY_MAX 0x19000

#if REGION <= REGION_JAPAN
/* the player's server frequency, set with ADXT_SetSvrFreq: the times a second
 * its server runs */
#define SFADXT_SVRFREQ 25

#endif
/* a call for a ring the stage doesn't have */
#define SFADXT_ERR_NORING ((Sint32)0xff000c03)
/* a player, or a joint, that can't be created */
#define SFADXT_ERR_CREATE ((Sint32)0xff000c04)
#define SFADXT_ERR_SJ ((Sint32)0xff000c05)
/* a handle created before a ring and a work area are set */
#define SFADXT_ERR_PARA ((Sint32)0xff000c06)
#if REGION > REGION_JAPAN
/* the player's errors: any but ADXT_ERR_SHRTBUF and ADXT_ERR_SNDBLK, then
 * those two */
#define SFADXT_ERR_ADXT ((Sint32)0xff000c07)
#define SFADXT_ERR_SHRTBUF ((Sint32)0xff000c08)
#define SFADXT_ERR_SNDBLK ((Sint32)0xff000c09)
#endif

static Sint32 sfadxt_SupplyData(struct sfd_handle *hn);
static void sfadxt_CopyData(struct sfd_handle *hn, char *data, Sint32 len,
                            Sint32 *copied);
static void sfadxt_ChkPrepFlg(struct sfd_handle *hn);
static Bool sfadxt_IsPrepEnd(struct sfd_handle *hn);
static void sfadxt_ChkTermFlg(struct sfd_handle *hn);
static Sint32 sfadxt_RingGetRead(struct sfd_handle *hn, char **data,
                                 Sint32 *len);
static Sint32 sfadxt_CopyFlap(struct sfd_handle *hn, struct sfbuf_ring_inf *inf,
                              Sint32 flapsize, Sint32 *flapped, char **end);
static Sint32 sfadxt_RingAddRead(struct sfd_handle *hn, Sint32 len);
static Bool sfadxt_GetTermSrc(struct sfd_handle *hn);
static Bool sfadxt_GetTermDst(struct sfd_handle *hn);
static void sfadxt_SetTermDst(struct sfd_handle *hn, Bool flag);
static Sint32 sfadxt_InitInf(struct sfd_handle *hn, struct sfadxt *adxt);
#if REGION <= REGION_JAPAN
static ADXT sfadxt_CreateEx(struct sfadxt_para *para);
#else
static ADXT sfadxt_CreateEx(struct sfadxt_para *para, Sint32 svrfreq);
#endif
static void sfadxt_SetTimeFn(struct sfd_handle *hn);
static Sint32 sfadxt_GetTime(struct sfd_handle *hn, Sint32 *time,
                             Sint32 *tunit);
static Sint32 sfadxt_DestroySub(ADXT player);
#if REGION > REGION_JAPAN
static void sfadxt_WaitStart(struct sfd_handle *hn, Bool wait);
static void sfadxt_DoPause(struct sfd_handle *hn, Bool pause);
static void sfadxt_WtPause(ADXT player, Bool pause);
static void sfadxt_GetTimeOneFrmAudio(struct sfd_handle *hn, Sint32 *nsmpl,
                                      Sint32 sfreq);
#endif

/* the parameters the next handle's decoder takes */
static struct sfadxt_para sfadxt_para;
#if REGION > REGION_JAPAN
/* the player's last error. nothing reads it */
static Sint32 sfadxt_adxterr;
#endif

void SFD_SetAdxtPara(struct sfadxt_para *para)
{
    /* @hack spelling: every store through (&sfadxt_para)->, which has SHC load
     * the record's address twice and spread it over R0 to R3 (0x8ced6d5c,
     * 0x8ced6d70). without it, SHC loads the address once, the object runs 12
     * bytes short, and 24 of 24 words differ */
    (&sfadxt_para)->rbufsize = para->rbufsize;
    (&sfadxt_para)->flapsize = para->flapsize;
    (&sfadxt_para)->rbuf = (char *)(((Sint32)para->rbuf + 31) & ~31);
    (&sfadxt_para)->nch = para->nch;
    (&sfadxt_para)->sfreq = para->sfreq;
    (&sfadxt_para)->worksize = para->worksize;
    (&sfadxt_para)->work = (char *)(((Sint32)para->work + 31) & ~31);
}

/* clear the parameters SFD_SetAdxtPara set. the stage's functions are
 * sfd_trfns, and none of them reads its three arguments */
Sint32 SFADXT_Init(struct sfd_handle *hn, Sint32 arg1, Sint32 arg2, Sint32 arg3)
{
    UTY_MemsetDword(&sfadxt_para, 0, sizeof(sfadxt_para) / sizeof(Uint32));
    return 0;
}

Sint32 SFADXT_Finish(struct sfd_handle *hn, Sint32 arg1, Sint32 arg2,
                     Sint32 arg3)
{
    return 0;
}

/* one server step: copy what the input offers into the joint, then update
 * the output's ready and ended flags. once the output has ended, a step does
 * nothing */
Sint32 SFADXT_ExecServer(struct sfd_handle *hn, Sint32 arg1, Sint32 arg2,
                         Sint32 arg3)
{
    Sint32 err;

#if REGION <= REGION_JAPAN
    if (sfadxt_GetTermDst(hn) == TRUE) {
        return 0;
    }
#else
    if (!SFSET_GetCond(hn, SFD_COND_AUDIO) || sfadxt_GetTermDst(hn) == TRUE) {
        return 0;
    }
#endif
    err = sfadxt_SupplyData(hn);
    sfadxt_ChkPrepFlg(hn);
    sfadxt_ChkTermFlg(hn);
    return err;
}

static Sint32 sfadxt_SupplyData(struct sfd_handle *hn)
{
    char *data;
    Sint32 len;
    Sint32 copied;
    Sint32 err;

    /* @hack spelling: the result assigned in the test, which SHC tests in R0
     * (TST R0,R0 at 0x8ced6de4) and copies to R4 in the branch's delay slot.
     * assigned first, it is copied to R4 to be tested, and 3 of 27 words
     * differ */
    if ((err = sfadxt_RingGetRead(hn, &data, &len)) != 0) {
        return err;
    }
    sfadxt_CopyData(hn, data, len, &copied);
    /* @hack spelling: the result assigned in the test, which SHC tests in R0
     * (TST R0,R0 at 0x8ced6dfc). assigned first, the test reads its copy in R4,
     * and 1 of 27 words differ */
    if ((err = sfadxt_RingAddRead(hn, copied)) != 0) {
        return err;
    }
    return err;
}

/* copy the len bytes at data into a free chunk of the joint, as far as the
 * chunk and SFADXT_COPY_MAX allow. the copied part goes on the joint's data
 * line, and *copied gets its length */
static void sfadxt_CopyData(struct sfd_handle *hn, char *data, Sint32 len,
                            Sint32 *copied)
{
    struct sfd_trn *trn;
    struct sfadxt *adxt;
#if REGION > REGION_JAPAN
    struct sfadxt_para *para;
#endif
    SJ sj;
    SJCK ck;
    SJCK rest;
    Sint32 cklen;
    char *dst;
    Sint32 n;

    trn = &hn->trntbl.trn[SFD_TR_AUDIO];
    adxt = &trn->u.adxt;
#if REGION <= REGION_JAPAN
    sj = adxt->sj;
    sj->vtbl->GetChunk(sj, SJ_LIN_FREE, SFADXT_CHUNK_MAX, &ck);
#else
    para = &adxt->para;
    sj = adxt->sj;
    sj->vtbl->GetChunk(sj, SJ_LIN_FREE, para->rbufsize, &ck);
#endif
    cklen = ck.len;
    dst = ck.data;
    if (len < cklen) {
        cklen = len;
    }
    n = (cklen < SFADXT_COPY_MAX) ? cklen : SFADXT_COPY_MAX;
    UTY_MemcpyByte((Uint8 *)dst, (Uint8 *)data, n);
    if (n == 0) {
        sj->vtbl->UngetChunk(sj, SJ_LIN_FREE, &ck);
    } else {
        SJ_SplitChunk(&ck, n, &ck, &rest);
        sj->vtbl->PutChunk(sj, SJ_LIN_DATA, &ck);
        sj->vtbl->UngetChunk(sj, SJ_LIN_FREE, &rest);
    }
    *copied = n;
}

#if REGION <= REGION_JAPAN
/* the output is ready once the input is */
#else
/* the output is ready once the input is, and the player plays */
#endif
static void sfadxt_ChkPrepFlg(struct sfd_handle *hn)
{
    struct sfd_trn *trn;
    Sint32 ibuf;
    Sint32 obuf;

    trn = &hn->trntbl.trn[SFD_TR_AUDIO];
    ibuf = trn->ibuf;
    obuf = trn->obuf[0];
#if REGION <= REGION_JAPAN
    if (SFBUF_GetPrepFlg(hn, ibuf) == TRUE) {
        if (sfadxt_IsPrepEnd(hn)) {
            SFBUF_SetPrepFlg(hn, obuf, TRUE);
        }
    }
#else
    if (SFBUF_GetPrepFlg(hn, obuf) == TRUE) {
        return;
    }
    if (SFBUF_GetPrepFlg(hn, ibuf) != TRUE) {
        return;
    }
    if (!sfadxt_IsPrepEnd(hn)) {
        return;
    }
    SFBUF_SetPrepFlg(hn, obuf, TRUE);
#endif
}

#if REGION <= REGION_JAPAN
static Bool sfadxt_IsPrepEnd(struct sfd_handle *hn)
{
    return TRUE;
}
#else
/* the output is ready once the player plays */
static Bool sfadxt_IsPrepEnd(struct sfd_handle *hn)
{
    struct sfd_trn *trn;
    struct sfadxt *adxt;
    ADXT player;

    trn = &hn->trntbl.trn[SFD_TR_AUDIO];
    adxt = &trn->u.adxt;
    player = adxt->adxt;
    /* @hack spelling: TRUE and FALSE returned from an if, where returning the
     * test would do */
    if (ADXT_GetStat(player) == ADXT_STAT_PLAYING) {
        return TRUE;
    }
    return FALSE;
}
#endif

#if REGION <= REGION_JAPAN
/* the output has ended once the player has played to the end */
static void sfadxt_ChkTermFlg(struct sfd_handle *hn)
{
    struct sfd_trn *trn;
    struct sfadxt *adxt;
    ADXT player;
    Sint32 stat;

    trn = &hn->trntbl.trn[SFD_TR_AUDIO];
    adxt = &trn->u.adxt;
    player = adxt->adxt;
    stat = ADXT_GetStat(player);
    if (stat == ADXT_STAT_PLAYEND) {
        sfadxt_SetTermDst(hn, TRUE);
    }
}
#else
/* the output has ended once the player has played to the end, or has failed.
 * under SFD_COND_ADXT_ERR, a failure is the handle's error too */
static void sfadxt_ChkTermFlg(struct sfd_handle *hn)
{
    struct sfd_trn *trn;
    struct sfadxt *adxt;
    ADXT player;
    Sint32 stat;
    Sint32 err;

    trn = &hn->trntbl.trn[SFD_TR_AUDIO];
    adxt = &trn->u.adxt;
    player = adxt->adxt;
    stat = ADXT_GetStat(player);
    err = ADXT_GetErrCode(player);
    if (err != 0) {
        sfadxt_adxterr = err;
    }
    if (!SFSET_GetCond(hn, SFD_COND_ADXT_ERR)) {
        err = 0;
    }
    switch (err) {
    case ADXT_ERR_OK:
        break;
    case ADXT_ERR_SHRTBUF:
        SFLIB_SetErr(hn, SFADXT_ERR_SHRTBUF);
        break;
    case ADXT_ERR_SNDBLK:
        SFLIB_SetErr(hn, SFADXT_ERR_SNDBLK);
        break;
    default:
        SFLIB_SetErr(hn, SFADXT_ERR_ADXT);
        break;
    }
    if (stat == ADXT_STAT_PLAYEND || err != 0) {
        sfadxt_SetTermDst(hn, TRUE);
    }
}
#endif

/* the run of input to read, in *data and *len. it runs to the ring's end, or,
 * once sfadxt_CopyFlap has set an end, to the end of the copy past it. the
 * stage keeps the copy's length in the ring's dlm_len, and that end in its
 * dlm_end */
static Sint32 sfadxt_RingGetRead(struct sfd_handle *hn, char **data,
                                 Sint32 *len)
{
    struct sfd_trn *trn;
    Sint32 ibuf;
    struct sfbuf_ring_inf inf;
    char *dlm;
#if REGION > REGION_JAPAN
    char *scan;
#endif
    char *area;
    Sint32 arealen;
    Sint32 flapped;
    char *end;
    Sint32 flapsize;
    Sint32 err;

    trn = &hn->trntbl.trn[SFD_TR_AUDIO];
    ibuf = trn->ibuf;
    err = SFBUF_RingGetRead(hn, ibuf, &inf);
    if (err != 0) {
        return err;
    }
#if REGION <= REGION_JAPAN
    SFBUF_RingGetDlm(hn, ibuf, &dlm, &flapped, &end, &flapsize);
#else
    SFBUF_RingGetDlm(hn, ibuf, &dlm, &scan, &flapped, &end, &flapsize);
#endif
    err = sfadxt_CopyFlap(hn, &inf, flapsize, &flapped, &end);
    if (err != 0) {
        return SFLIB_SetErr(hn, err);
    }
    /* @hack spelling: the reads through (&inf)->, which form inf's address
     * afresh for each (ADD #24,R4 at 0x8ced6fc4, ADD #24,R5 at 0x8ced6fcc).
     * without it, SHC reads inf on the stack directly, the object runs 12 bytes
     * short, and 44 of 91 words differ */
    area = (&inf)->area;
    arealen = (&inf)->len;
    if (end != NULL) {
        *len = end - area;
    } else {
        *len = arealen;
    }
    *data = area;
#if REGION <= REGION_JAPAN
    SFBUF_RingSetDlm(hn, ibuf, dlm, flapped, end);
#else
    SFBUF_RingSetDlm(hn, ibuf, dlm, scan, flapped, end);
#endif
    return 0;
}

/* copy the data that wraps to the ring's top into the margin after the ring's
 * end. the copy goes on from the *flapped bytes copied before, up to flapsize
 * in all. nothing is copied once *end is set, or while no data wraps. once
 * flapsize bytes are copied, or the input has ended, *end is set to the end of
 * the copy */
static Sint32 sfadxt_CopyFlap(struct sfd_handle *hn, struct sfbuf_ring_inf *inf,
                              Sint32 flapsize, Sint32 *flapped, char **end)
{
    char *area;
    Sint32 arealen;
    char *wrap;
    Sint32 wraplen;
    Sint32 n;
    char *src;
    char *dst;

    if (*end != NULL) {
        return 0;
    }
    area = inf->area;
    arealen = inf->len;
    wrap = inf->wrap;
    wraplen = inf->wraplen;
    if (wraplen == 0) {
        return 0;
    }
    n = (wraplen - *flapped < flapsize - *flapped) ? wraplen - *flapped
                                                   : flapsize - *flapped;
    src = wrap + *flapped;
    dst = area + (arealen + *flapped);
    UTY_MemcpyByte((Uint8 *)dst, (Uint8 *)src, n);
    *flapped += n;
    if (*flapped == flapsize || sfadxt_GetTermSrc(hn) == TRUE) {
        *end = dst + n;
    }
    return 0;
}

static Sint32 sfadxt_RingAddRead(struct sfd_handle *hn, Sint32 len)
{
    struct sfd_trn *trn;
    Sint32 ibuf;
    Sint32 err;

    trn = &hn->trntbl.trn[SFD_TR_AUDIO];
    ibuf = trn->ibuf;
    /* @hack spelling: the result assigned in the test, which SHC tests in R0
     * (TST R0,R0 at 0x8ced709a) and copies to R5 in the branch's delay slot.
     * assigned first, it is copied to R4 to be tested, and 4 of 26 words
     * differ */
    if ((err = SFBUF_RingAddRead(hn, ibuf, len)) != 0) {
        return err;
    }
    return 0;
}

static Bool sfadxt_GetTermSrc(struct sfd_handle *hn)
{
    struct sfd_trn *trn;
    Sint32 ibuf;

    trn = &hn->trntbl.trn[SFD_TR_AUDIO];
    ibuf = trn->ibuf;
    return SFBUF_GetTermFlg(hn, ibuf);
}

static Bool sfadxt_GetTermDst(struct sfd_handle *hn)
{
    struct sfd_trn *trn;
    Sint32 obuf;

    trn = &hn->trntbl.trn[SFD_TR_AUDIO];
    obuf = trn->obuf[0];
    return SFBUF_GetTermFlg(hn, obuf);
}

static void sfadxt_SetTermDst(struct sfd_handle *hn, Bool flag)
{
    struct sfd_trn *trn;
    Sint32 obuf;

    trn = &hn->trntbl.trn[SFD_TR_AUDIO];
    obuf = trn->obuf[0];
    SFBUF_SetTermFlg(hn, obuf, flag);
}

#if REGION <= REGION_JAPAN
/* create the handle's player, and the joint it reads, over the ring and work
 * SFD_SetAdxtPara set. a joint that can't be created leaves the player
 * undestroyed. on success, the handle's time comes from the player */
Sint32 SFADXT_Create(struct sfd_handle *hn, Sint32 arg1, Sint32 arg2,
                     Sint32 arg3)
{
    struct sfd_trn *trn;
    struct sfadxt *adxt;
    struct sfadxt_para *para;
    ADXT player;
    SJ sj;
    Sint32 err;

    trn = &hn->trntbl.trn[SFD_TR_AUDIO];
    adxt = &trn->u.adxt;
    para = &adxt->para;
    err = sfadxt_InitInf(hn, adxt);
    if (err != 0) {
        return err;
    }
    player = sfadxt_CreateEx(para);
    if (player == NULL) {
        return SFLIB_SetErr(hn, SFADXT_ERR_CREATE);
    }
    sj = SJRBF_Create(para->rbuf, para->rbufsize, para->flapsize);
    if (sj == NULL) {
        return SFLIB_SetErr(hn, SFADXT_ERR_SJ);
    }
    adxt->adxt = player;
    adxt->sj = sj;
    sfadxt_SetTimeFn(hn);
    return 0;
}
#else
/* create the handle's player, and the joint it reads, over the ring and work
 * SFD_SetAdxtPara set. a joint that can't be created leaves the player
 * undestroyed. on success the player starts on the joint, paused until
 * SFADXT_Start, and the handle's time comes from the player */
Sint32 SFADXT_Create(struct sfd_handle *hn, Sint32 arg1, Sint32 arg2,
                     Sint32 arg3)
{
    struct sfd_trn *trn;
    struct sfd_trn *out;
    struct sfaoap *aoap;
    struct sfadxt *adxt;
    struct sfadxt_para *para;
    ADXT player;
    SJ sj;
    Sint32 err;

    if (!SFSET_GetCond(hn, SFD_COND_AUDIO)) {
        return 0;
    }
    trn = &hn->trntbl.trn[SFD_TR_AUDIO];
    adxt = &trn->u.adxt;
    para = &adxt->para;
    err = sfadxt_InitInf(hn, adxt);
    if (err != 0) {
        return err;
    }
    player = sfadxt_CreateEx(para, SFSET_GetCond(hn, SFD_COND_ADXT_SVRFREQ));
    if (player == NULL) {
        return SFLIB_SetErr(hn, SFADXT_ERR_CREATE);
    }
    sj = SJRBF_Create(para->rbuf, para->rbufsize, para->flapsize);
    if (sj == NULL) {
        return SFLIB_SetErr(hn, SFADXT_ERR_SJ);
    }
    adxt->adxt = player;
    adxt->sj = sj;
    out = &hn->trntbl.trn[SFD_TR_AUDIO_OUT];
    aoap = &out->u.aoap;
    aoap->rna = player->rna;
    ADXT_StartSj(player, sj);
    sfadxt_WaitStart(hn, TRUE);
    sfadxt_SetTimeFn(hn);
    return 0;
}
#endif

static Sint32 sfadxt_InitInf(struct sfd_handle *hn, struct sfadxt *adxt)
{
    if ((&sfadxt_para)->rbuf == NULL || (&sfadxt_para)->work == NULL) {
        return SFLIB_SetErr(hn, SFADXT_ERR_PARA);
    }
    adxt->para = sfadxt_para;
    adxt->adxt = NULL;
    adxt->sj = NULL;
#if REGION <= REGION_JAPAN
    adxt->time = 0;
    adxt->tunit = 1;
#else
    adxt->time = -1;
    adxt->tunit = 1;
    adxt->wait_start = FALSE;
    adxt->discard = 0;
#endif
    return 0;
}

#if REGION <= REGION_JAPAN
static ADXT sfadxt_CreateEx(struct sfadxt_para *para)
{
    ADXT player;

    player = ADXT_Create(para->nch, para->work, para->worksize);
    if (player == NULL) {
        return NULL;
    }
    ADXT_SetSvrFreq(player, SFADXT_SVRFREQ);
    return player;
}
#else
static ADXT sfadxt_CreateEx(struct sfadxt_para *para, Sint32 svrfreq)
{
    ADXT player;

    player = ADXT_Create(para->nch, para->work, para->worksize);
    if (player == NULL) {
        return NULL;
    }
    ADXT_SetSvrFreq(player, svrfreq);
    ADXT_SetAutoRcvr(player, ADXT_RMODE_NOACT);
    return player;
}
#endif

/* make the player the handle's time source */
static void sfadxt_SetTimeFn(struct sfd_handle *hn)
{
    SFSET_SetCond(hn, SFD_COND_TIME_SRC, SFTIM_SRC_AUDIO);
    SFTIM_SetTimeFn(hn, sfadxt_GetTime, SFTIM_SRC_AUDIO);
#if REGION > REGION_JAPAN
    /* @hack redundant: a return where the function ends; without it, the
     * US build no longer matches (sfadxt_SetTimeFn, 0x8ced1442), count
     * unmeasured */
    return; /* NOLINT(readability-redundant-control-flow) */
#endif
}

#if REGION <= REGION_JAPAN
/* the handle's time from the player. it is SFTIM_NOT_YET before the handle's
 * time starts, and the player's time while the handle plays. otherwise it is
 * the time the player gave last */
static Sint32 sfadxt_GetTime(struct sfd_handle *hn, Sint32 *time, Sint32 *tunit)
{
    struct sfd_trn *trn;
    struct sfadxt *adxt;
    ADXT player;

    trn = &hn->trntbl.trn[SFD_TR_AUDIO];
    adxt = &trn->u.adxt;
    player = adxt->adxt;
    /* @hack spelling: an empty arm for the failed check, which has adxt's time
     * pass through R3 and its unit through R2 (0x8ced7280, 0x8ced7286). as one
     * test of the check, the two trade registers, and 4 of 49 words differ */
    if (!SFTIM_ChkRegularTime(hn, time, tunit)) {
    } else {
        *time = adxt->time;
        *tunit = adxt->tunit;
        if (hn->stat == SFD_STAT_PLAY) {
            ADXT_GetTime(player, time, tunit);
            adxt->time = *time;
            adxt->tunit = *tunit;
        }
    }
    return 0;
}
#else
/* the handle's time from the player. it is SFTIM_NOT_YET before the handle's
 * time starts. while the handle plays it is the player's time, which never
 * runs back. otherwise it is the latest time the player gave */
static Sint32 sfadxt_GetTime(struct sfd_handle *hn, Sint32 *time, Sint32 *tunit)
{
    struct sfd_trn *trn;
    struct sfadxt *adxt;
    ADXT player;
    Sint32 ncount;
    Sint32 tscale;

    trn = &hn->trntbl.trn[SFD_TR_AUDIO];
    adxt = &trn->u.adxt;
    player = adxt->adxt;
    if (SFTIM_ChkRegularTime(hn, time, tunit)) {
        if (hn->stat == SFD_STAT_PLAY) {
            ADXT_GetTime(player, &ncount, &tscale);
            if (adxt->time < ncount) {
                adxt->time = ncount;
                adxt->tunit = tscale;
            }
        }
        *time = adxt->time;
        *tunit = adxt->tunit;
    }
    return 0;
}
#endif

Sint32 SFADXT_Destroy(struct sfd_handle *hn, Sint32 arg1, Sint32 arg2,
                      Sint32 arg3)
{
    struct sfd_trn *trn;
    struct sfadxt *adxt;
    ADXT player;
    SJ sj;
    Sint32 err;

    trn = &hn->trntbl.trn[SFD_TR_AUDIO];
    adxt = &trn->u.adxt;
    player = adxt->adxt;
    sj = adxt->sj;
#if REGION > REGION_JAPAN
    if (player == NULL) {
        return 0;
    }
#endif
    sj->vtbl->Destroy(sj);
    /* @hack spelling: sfadxt_DestroySub's result through err, which keeps the
     * call a BSR (0x8ced72d0). returned directly, it becomes a BRA after the
     * epilogue, and 8 of 21 words differ */
    err = sfadxt_DestroySub(player);
    return err;
}

static Sint32 sfadxt_DestroySub(ADXT player)
{
    ADXT_Destroy(player);
    return 0;
}

Sint32 SFADXT_Standby(struct sfd_handle *hn, Sint32 arg1, Sint32 arg2,
                      Sint32 arg3)
{
    return 0;
}

#if REGION <= REGION_JAPAN
/* start the player on the joint */
#else
/* let the player run, unless the handle is paused */
#endif
Sint32 SFADXT_Start(struct sfd_handle *hn, Sint32 arg1, Sint32 arg2,
                    Sint32 arg3)
{
    struct sfd_trn *trn;
    struct sfadxt *adxt;
#if REGION <= REGION_JAPAN
    ADXT player;
    SJ sj;
#else
    /* NOLINTNEXTLINE(clang-diagnostic-unused-but-set-variable) */
    ADXT player;
#endif

    trn = &hn->trntbl.trn[SFD_TR_AUDIO];
    adxt = &trn->u.adxt;
#if REGION <= REGION_JAPAN
    player = adxt->adxt;
    sj = adxt->sj;
    ADXT_StartSj(player, sj);
#else
    /* @hack redundant: player, set and never read. SHC drops the read, but
     * keeps the address it reads through, adxt (ADD #8,R5 at 0x8ced157c) */
    player = adxt->adxt;
    sfadxt_WaitStart(hn, FALSE);
#endif
    return 0;
}

Sint32 SFADXT_Stop(struct sfd_handle *hn, Sint32 arg1, Sint32 arg2, Sint32 arg3)
{
    struct sfd_trn *trn;
    struct sfadxt *adxt;
    ADXT player;

    trn = &hn->trntbl.trn[SFD_TR_AUDIO];
    adxt = &trn->u.adxt;
    player = adxt->adxt;
    ADXT_Stop(player);
    return 0;
}

#if REGION <= REGION_JAPAN
/* the stage leaves the player playing through a pause */
Sint32 SFADXT_Pause(struct sfd_handle *hn, Sint32 arg1, Sint32 arg2,
                    Sint32 arg3)
{
    struct sfd_trn *trn;
    struct sfadxt *adxt;
    /* NOLINTNEXTLINE(clang-diagnostic-unused-but-set-variable) */
    ADXT player;

    trn = &hn->trntbl.trn[SFD_TR_AUDIO];
    adxt = &trn->u.adxt;
    /* @hack redundant: player, set and never read. SHC drops the read, but
     * keeps the address it reads through, adxt (ADD #16,R4 at 0x8ced732a).
     * without it, that ADD goes too, and 5 of 7 words differ */
    player = adxt->adxt;
    return 0;
}
#else
/* pause or resume the player. a step drops a picture's worth of samples from
 * the paused player's output, and keeps what it could not drop for the next */
Sint32 SFADXT_Pause(struct sfd_handle *hn, Sint32 mode, Sint32 arg2,
                    Sint32 arg3)
{
    struct sfd_trn *trn;
    struct sfadxt *adxt;
    ADXT player;
    Sint32 nsmpl;
    Sint32 sfreq;
    Sint32 total;
    Sint32 ndiscard;

    trn = &hn->trntbl.trn[SFD_TR_AUDIO];
    adxt = &trn->u.adxt;
    player = adxt->adxt;
    switch (mode) {
    case SFD_RESUME:
        adxt->discard = 0;
        sfadxt_DoPause(hn, FALSE);
        break;
    case SFD_PAUSE:
        sfadxt_DoPause(hn, TRUE);
        break;
    case SFD_STEP:
        sfreq = adxt->tunit;
        sfadxt_GetTimeOneFrmAudio(hn, &nsmpl, sfreq);
        total = nsmpl + adxt->discard;
        ndiscard = ADXT_DiscardSmpl(player, total);
        adxt->discard = total - ndiscard;
        break;
    }
    return 0;
}
#endif

#if REGION > REGION_JAPAN
/* the player runs only while the stage isn't waiting for SFADXT_Start and the
 * handle isn't paused */
static void sfadxt_WaitStart(struct sfd_handle *hn, Bool wait)
{
    struct sfd_trn *trn;
    struct sfadxt *adxt;
    ADXT player;

    trn = &hn->trntbl.trn[SFD_TR_AUDIO];
    adxt = &trn->u.adxt;
    player = adxt->adxt;
    adxt->wait_start = wait;
    if (!wait && hn->pause == TRUE) {
        return;
    }
    sfadxt_WtPause(player, wait);
}

static void sfadxt_DoPause(struct sfd_handle *hn, Bool pause)
{
    struct sfd_trn *trn;
    struct sfadxt *adxt;
    ADXT player;

    trn = &hn->trntbl.trn[SFD_TR_AUDIO];
    adxt = &trn->u.adxt;
    player = adxt->adxt;
    if (!pause && adxt->wait_start == TRUE) {
        return;
    }
    sfadxt_WtPause(player, pause);
}

static void sfadxt_WtPause(ADXT player, Bool pause)
{
    ADXT_Pause(player, pause);
}

/* the samples at sfreq of one picture of the movie */
static void sfadxt_GetTimeOneFrmAudio(struct sfd_handle *hn, Sint32 *nsmpl,
                                      Sint32 sfreq)
{
    Sint32 time;
    Sint32 tunit;

    SFTIM_GetTimeOneFrmVideo(hn, &time, &tunit);
    *nsmpl = UTY_MulAbDivC(sfreq, time, tunit);
}

#endif
/* SFADXT_GetWrite, SFADXT_AddWrite, SFADXT_GetRead and SFADXT_AddRead each
 * record SFADXT_ERR_NORING as the handle's error, and return it. the stage has
 * no ring of its own: the player reads the joint directly */
Sint32 SFADXT_GetWrite(struct sfd_handle *hn, Sint32 arg1, Sint32 arg2,
                       Sint32 arg3)
{
    return SFLIB_SetErr(hn, SFADXT_ERR_NORING);
}

Sint32 SFADXT_AddWrite(struct sfd_handle *hn, Sint32 arg1, Sint32 arg2,
                       Sint32 arg3)
{
    return SFLIB_SetErr(hn, SFADXT_ERR_NORING);
}

Sint32 SFADXT_GetRead(struct sfd_handle *hn, Sint32 arg1, Sint32 arg2,
                      Sint32 arg3)
{
    return SFLIB_SetErr(hn, SFADXT_ERR_NORING);
}

Sint32 SFADXT_AddRead(struct sfd_handle *hn, Sint32 arg1, Sint32 arg2,
                      Sint32 arg3)
{
    return SFLIB_SetErr(hn, SFADXT_ERR_NORING);
}

const struct sfd_trif SFD_tr_ad_adxt = {{
    SFADXT_Init,
    SFADXT_Finish,
    SFADXT_ExecServer,
    SFADXT_Create,
    SFADXT_Destroy,
    SFADXT_Standby,
    SFADXT_Start,
    SFADXT_Stop,
    SFADXT_Pause,
    SFADXT_GetWrite,
    SFADXT_AddWrite,
    SFADXT_GetRead,
    SFADXT_AddRead,
}};
