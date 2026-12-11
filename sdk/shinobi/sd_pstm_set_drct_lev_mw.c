#include <sg_xpt.h>
#include <shinobi.h>

SDE_ERR sdPstmSetDrctLevMw(SDPSTM handle, const Sint8 target_slot,
                           const Sint8 drct_lev)
{
    return sdPstmSetDrctLev(handle, drct_lev);
}
