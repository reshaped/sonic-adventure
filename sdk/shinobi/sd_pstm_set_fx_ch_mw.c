#include <sg_xpt.h>
#include <shinobi.h>

SDE_ERR sdPstmSetFxChMw(SDPSTM handle, const Sint8 target_slot,
                        const Sint8 fx_in_ch, const Sint8 fx_base_lev)
{
    return sdPstmSetFxCh(handle, fx_in_ch, fx_base_lev);
}
