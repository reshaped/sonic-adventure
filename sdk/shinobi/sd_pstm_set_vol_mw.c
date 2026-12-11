#include <sg_xpt.h>
#include <shinobi.h>

SDE_ERR sdPstmSetVolMw(SDPSTM handle, const Sint8 target_ch, const Sint8 vol,
                       const Sint32 fade_time)
{
    return sdPstmSetVol(handle, target_ch, vol, fade_time);
}
