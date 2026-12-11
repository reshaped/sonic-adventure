/* US 1.005 adds this wrapper: its code is at 0x8c66926c, after
 * sd_pstm_close_port_mw.c's */
#include <sg_xpt.h>
#include <shinobi.h>

SDE_ERR sdPstmGetCurAdrMw(SDPSTM handle, const Sint8 target_ch,
                          Sint32 *cur_smp_adr)
{
    return sdPstmGetCurAdr(handle, target_ch, cur_smp_adr);
}
