#include <sg_xpt.h>
#include <shinobi.h>

SDE_ERR sdPstmResetPrmMw(SDPSTM handle, Sint32 target_slot)
{
    (void)target_slot;
    return sdPstmResetPrm(handle);
}
