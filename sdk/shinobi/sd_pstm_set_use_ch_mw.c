#include <sg_xpt.h>
#include <shinobi.h>

SDE_ERR sdPstmSetUseChMw(SDPSTM handle, const Sint8 use_ch)
{
    return sdPstmSetUseCh(handle, use_ch);
}
