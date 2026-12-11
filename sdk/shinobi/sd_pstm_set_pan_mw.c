#include <sg_xpt.h>
#include <shinobi.h>

SDE_ERR sdPstmSetPanMw(SDPSTM handle, const Sint8 target_ch, const Sint8 pan,
                       const Sint32 fade_time)
{
    return sdPstmSetPan(handle, target_ch, pan, fade_time);
}
