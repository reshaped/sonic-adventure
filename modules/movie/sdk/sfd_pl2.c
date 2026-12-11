/* the calls that change how a handle plays: pause and standby */
#include <sg_xpt.h>

#include "movie/sdk/sfd.h"

/* the errors the calls record through SFLIB_SetErr, for a handle that is not
 * valid */
#define SFPL2_ERR_PASTAT ((Sint32)0xff000141)
#define SFPL2_ERR_PAUSE ((Sint32)0xff000142)
#define SFPL2_ERR_STANDBY ((Sint32)0xff000143)

static Sint32 sfpl2_Pause(struct sfd_handle *hn, Sint32 mode);
static Sint32 sfpl2_TrPause(struct sfd_handle *hn, Sint32 mode);

/* whether the handle is paused */
Sint32 SFD_GetPaStat(struct sfd_handle *hn)
{
    if (SFLIB_CheckHn(hn) != 0) {
        return SFLIB_SetErr(NULL, SFPL2_ERR_PASTAT);
    }
    return hn->pause;
}

/* pause the handle, or resume it. a pause while paused steps it on one
 * picture */
Sint32 SFD_Pause(struct sfd_handle *hn, Bool pause)
{
    Sint32 old;
    Sint32 mode;
    Sint32 result;

    if (SFLIB_CheckHn(hn) != 0) {
        return SFLIB_SetErr(NULL, SFPL2_ERR_PAUSE);
    }
    old = hn->pause;
    if (pause == FALSE) {
        mode = SFD_RESUME;
    } else if (old == FALSE) {
        mode = SFD_PAUSE;
    } else {
        mode = SFD_STEP;
    }
    hn->pause = pause;
    result = sfpl2_Pause(hn, mode);
    return result;
}

/* a step needs the handle playing, and any change a handle that is asked to
 * stand by or play. the time and the audio output follow it */
static Sint32 sfpl2_Pause(struct sfd_handle *hn, Sint32 mode)
{
    Sint32 req;
    Sint32 result;

    if (mode == SFD_STEP && hn->stat != SFD_STAT_PLAY) {
        return 0;
    }
    req = hn->req;
    if (req != SFD_STAT_STBY && req != SFD_STAT_PLAY) {
        return 0;
    }
    SFTIM_Pause(hn, mode);
    result = sfpl2_TrPause(hn, mode);
    return result;
}

static Sint32 sfpl2_TrPause(struct sfd_handle *hn, Sint32 mode)
{
    Sint32 err;

    if ((err = SFTRN_CallTrtTrif(hn, SFD_TR_AUDIO_OUT, SFD_SLOT_PAUSE, mode,
                                 0)) != 0) {
        return err;
    }
    return 0;
}

Sint32 SFD_Standby(struct sfd_handle *hn)
{
    if (SFLIB_CheckHn(hn) != 0) {
        return SFLIB_SetErr(NULL, SFPL2_ERR_STANDBY);
    }
    return SFPL2_Standby(hn);
}

/* ask the handle to stand by */
Sint32 SFPL2_Standby(struct sfd_handle *hn)
{
    hn->req = SFD_STAT_STBY;
    return 0;
}
