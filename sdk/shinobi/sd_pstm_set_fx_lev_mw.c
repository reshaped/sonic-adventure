#include <sg_xpt.h>
#include <shinobi.h>

SDE_ERR sdPstmSetFxLev(SDPSTM handle, Sint8 fx_lev);

SDE_ERR sdPstmSetFxLevMw(SDPSTM handle, const Sint8 target_slot,
                         const Sint8 fx_lev)
{
    return sdPstmSetFxLev(handle, fx_lev);
}
