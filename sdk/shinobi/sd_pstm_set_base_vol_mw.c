#include <sg_xpt.h>
#include <shinobi.h>

SDE_ERR sdPstmSetBaseVolMw(SDPSTM handle, const Sint8 target_slot,
                           const Sint8 base_vol)
{
    return sdPstmSetBaseVol(handle, base_vol);
}
