/* Sofdec handle state and conditions, as callers read and set them */
#include <sg_xpt.h>

#include "movie/sdk/sfd.h"

/* error codes for a call on an invalid handle */
#if REGION <= REGION_JAPAN
#define SFD_ERR_GETHNSTAT ((Sint32)0xff000103)
#define SFD_ERR_SETCOND ((Sint32)0xff000104)
#define SFD_ERR_GETCOND ((Sint32)0xff000105)
#define SFD_ERR_GETINF ((Sint32)0xff000106)
#define SFD_ERR_AUTOVIDEO ((Sint32)0xff000107)
#define SFD_ERR_AUTOAUDIO ((Sint32)0xff000108)
#else
#define SFD_ERR_GETHNSTAT ((Sint32)0xff000111)
#define SFD_ERR_SETCOND ((Sint32)0xff000112)
#define SFD_ERR_GETCOND ((Sint32)0xff000113)
#define SFD_ERR_GETINF ((Sint32)0xff000114)
#define SFD_ERR_AUTOVIDEO ((Sint32)0xff000115)
#define SFD_ERR_AUTOAUDIO ((Sint32)0xff000116)
#define SFD_ERR_GETTRHN ((Sint32)0xff000117)

static void sfset_SetCondAll(Sint32 no, Sint32 val);
static Bool sfset_IsCondValid(struct sfd_handle *hn, Sint32 no, Sint32 val);
#endif

Sint32 SFD_GetSvrStat(void)
{
    /* @hack spelling: the result through stat, which keeps the call a JSR
     * (0x8ced4b50); returned directly, it becomes a tail jump to
     * SFPLY_DecideSvrStat and 7 of 7 words differ */
    Sint32 stat;

    stat = SFPLY_DecideSvrStat();
    return stat;
}

Sint32 SFD_GetHnStat(struct sfd_handle *hn)
{
    if (SFLIB_CheckHn(hn) != 0) {
        return SFLIB_SetErr(NULL, SFD_ERR_GETHNSTAT);
    }
    return hn->stat;
}

#if REGION <= REGION_JAPAN
Sint32 SFD_SetCond(struct sfd_handle *hn, Sint32 no, Sint32 val)
{
    if (SFLIB_CheckHn(hn) != 0) {
        return SFLIB_SetErr(NULL, SFD_ERR_SETCOND);
    }
    SFSET_SetCond(hn, no, val);
    return 0;
}
#else
/* set a condition of hn, or with hn NULL, of every handle in use and of the
 * library, for handles created after */
Sint32 SFD_SetCond(struct sfd_handle *hn, Sint32 no, Sint32 val)
{
    if (hn == NULL) {
        sfset_SetCondAll(no, val);
        SFLIB_libwork.cond[no] = val;
    } else {
        if (SFLIB_CheckHn(hn) != 0) {
            return SFLIB_SetErr(NULL, SFD_ERR_SETCOND);
        }
        SFSET_SetCond(hn, no, val);
    }
    return 0;
}
#endif

#if REGION <= REGION_JAPAN
/* setting SFD_COND_TIME_SRC switches the time source at once */
void SFSET_SetCond(struct sfd_handle *hn, Sint32 no, Sint32 val)
{
    hn->cond[no] = val;
    if (no == SFD_COND_TIME_SRC) {
        SFTIM_SetMasterTimeFn(hn);
    }
}
#else
static void sfset_SetCondAll(Sint32 no, Sint32 val)
{
    Sint32 nhn;
    struct sfd_handle *hn;
    Sint32 i;

    nhn = SFLIB_libwork.nhn;
    hn = SFLIB_libwork.hn;
    /* @bug logic: sets the first handle's condition, nhn times while it is in
     * use, and no other handle's (0x8ced43d6) */
    for (i = 0; i < nhn; i++) {
        if (hn->stat > SFD_STAT_FREE) {
            SFSET_SetCond(hn, no, val);
        }
    }
}

/* set a condition of hn, unless it turns on audio or video for a handle
 * without that stage. a new time source takes effect at once */
void SFSET_SetCond(struct sfd_handle *hn, Sint32 no, Sint32 val)
{
    if (sfset_IsCondValid(hn, no, val)) {
        hn->cond[no] = val;
        if (no == SFD_COND_TIME_SRC) {
            SFTIM_SetMasterTimeFn(hn);
        }
    }
}
#endif

#if REGION <= REGION_JAPAN
Sint32 SFD_GetCond(struct sfd_handle *hn, Sint32 no, Sint32 *val)
{
    if (SFLIB_CheckHn(hn) != 0) {
        return SFLIB_SetErr(NULL, SFD_ERR_GETCOND);
    }
    *val = SFSET_GetCond(hn, no);
    return 0;
}
#else
static Bool sfset_IsCondValid(struct sfd_handle *hn, Sint32 no, Sint32 val)
{
    if (no == SFD_COND_AUDIO && val == TRUE &&
        SFTRN_IsSetup(hn, SFD_TR_AUDIO) == 0) {
        return FALSE;
    }
    if (no == SFD_COND_VIDEO && val == TRUE &&
        SFTRN_IsSetup(hn, SFD_TR_VIDEO) == 0) {
        return FALSE;
    }
    return TRUE;
}

/* get a condition of hn, or with hn NULL, the library's */
Sint32 SFD_GetCond(struct sfd_handle *hn, Sint32 no, Sint32 *val)
{
    if (hn == NULL) {
        *val = SFLIB_libwork.cond[no];
    } else {
        if (SFLIB_CheckHn(hn) != 0) {
            return SFLIB_SetErr(NULL, SFD_ERR_GETCOND);
        }
        *val = SFSET_GetCond(hn, no);
    }
    return 0;
}
#endif

Sint32 SFSET_GetCond(struct sfd_handle *hn, Sint32 no)
{
    return hn->cond[no];
}

Sint32 SFD_GetMvInf(struct sfd_handle *hn, struct sfd_mvinf *mvinf)
{
    if (SFLIB_CheckHn(hn) != 0) {
        return SFLIB_SetErr(NULL, SFD_ERR_GETINF);
    }
    *mvinf = hn->mvinf;
    return 0;
}

Sint32 SFD_GetPlyInf(struct sfd_handle *hn, struct sfd_plyinf *plyinf)
{
    if (SFLIB_CheckHn(hn) != 0) {
        return SFLIB_SetErr(NULL, SFD_ERR_GETINF);
    }
    *plyinf = hn->plyinf;
    return 0;
}

/* SFD_SetAutoVideo and SFD_SetAutoAudio only check the handle; they store
 * nothing */
Sint32 SFD_SetAutoVideo(struct sfd_handle *hn, Bool on)
{
    if (SFLIB_CheckHn(hn) != 0) {
        return SFLIB_SetErr(NULL, SFD_ERR_AUTOVIDEO);
    }
    return 0;
}

Sint32 SFD_SetAutoAudio(struct sfd_handle *hn, Bool on)
{
    if (SFLIB_CheckHn(hn) != 0) {
        return SFLIB_SetErr(NULL, SFD_ERR_AUTOAUDIO);
    }
    return 0;
}

#if REGION > REGION_JAPAN
/* get the handle of stage trno's own decoder */
Sint32 SFD_GetTrHn(struct sfd_handle *hn, Sint32 trno, void **trhn)
{
    if (SFLIB_CheckHn(hn) != 0) {
        return SFLIB_SetErr(NULL, SFD_ERR_GETTRHN);
    }
    *trhn = hn->trntbl.trn[trno].u.hn;
    return 0;
}

#endif