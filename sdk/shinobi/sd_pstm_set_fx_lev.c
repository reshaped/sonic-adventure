#include "shinobi/sd_work.h"
#include <sg_xpt.h>
#include <shinobi.h>

#define HOST_PSTM_FX_LEV 0x2a
#define LEVEL_CENTER 0x80

SDE_ERR sdPstmSetFxLev(SDPSTM handle, const Sint8 fx_lev)
{
    static struct sd_host_command stream_fx_lev_command;
    SDE_ERR err;
    Sint32 level;

    if (sdgWrkPtr == NULL) {
        err = SDE_ERR_NO_INIT;
        goto error;
    } else if (!handle) {
        err = SDE_ERR_HANDLE_NULL;
        goto error;
    }
    level = fx_lev + LEVEL_CENTER;
    stream_fx_lev_command.command = HOST_PSTM_FX_LEV;
    stream_fx_lev_command.params[0] = ((struct sd_port *)handle)->number;
    stream_fx_lev_command.params[1] = level;
    err = sdSetHostCmd(&stream_fx_lev_command);

error:
    if (err != SDE_ERR_NOTHING) {
        sdSysErrTrap((void *)sdPstmSetFxLev, err);
    }
    return err;
}
