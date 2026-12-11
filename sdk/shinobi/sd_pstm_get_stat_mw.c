/* US 1.005 adds this wrapper: its code is at 0x8c669278, before
 * sd_pstm_open_port_mw.c's */
#include <sg_xpt.h>
#include <shinobi.h>

SDE_ERR sdPstmGetStatMw(SDPSTM handle, const Sint8 target_ch,
                        SDS_PSTM_STAT *pstm_stat)
{
    return sdPstmGetStat(handle, target_ch, pstm_stat);
}
