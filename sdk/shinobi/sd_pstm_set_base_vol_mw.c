#include <sg_xpt.h>
#include <shinobi.h>

SDE_ERR sdPstmSetBasePrmMw(SDPSTM handle, Sint32 ch, Sint8 vol, Sint32 pan,
                           Sint32 fxch, Sint32 fxlev, Sint32 drctlev)
{
    (void)ch;
    (void)pan;
    (void)fxch;
    (void)fxlev;
    (void)drctlev;
    return sdPstmSetBaseVol(handle, vol);
}
