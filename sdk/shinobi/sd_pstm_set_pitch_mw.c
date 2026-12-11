#include <sg_xpt.h>
#include <shinobi.h>

SDE_ERR sdPstmSetPitchMw(SDPSTM handle, const Sint8 target_slot,
                         const Sint16 pitch, const Sint32 fade_time)
{
    return sdPstmSetPitch(handle, pitch, fade_time);
}
