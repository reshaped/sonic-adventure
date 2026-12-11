/* US 1.005 adds this wrapper: its code is at 0x8c669260, after
 * sd_pstm_get_flg.c's */
#include <shinobi.h>

SDE_ERR sdPstmClosePortMw(SDPSTM handle)
{
    return sdPstmClosePort(handle);
}
