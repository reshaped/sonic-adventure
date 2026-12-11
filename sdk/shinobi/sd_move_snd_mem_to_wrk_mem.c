#include "shinobi/sd_work.h"
#include <sg_syg2.h>
#include <sg_xpt.h>
#include <shinobi.h>

SDE_ERR sdMoveSndMemToWrkMem(Sint32 src_ptr, void *dst_ptr, Sint32 size)
{
    SDE_ERR err = SDE_ERR_NOTHING;

    if (((Uint32)dst_ptr & 3) != 0 || (size & 3) != 0) {
        err = SDE_ERR_UNKNOW_NUM;
    } else {
        sdgG2LibResult = syG2Read((void *)(SD_SND_MEM + src_ptr), dst_ptr,
                                  SYE_G2_DATA_WIDTH_32BIT, (size + 3) / 4,
                                  SYE_G2_ADR_MODE_ADD, SYE_G2_ADR_MODE_ADD);
    }
    if (err != SDE_ERR_NOTHING) {
        sdSysErrTrap((void *)sdMoveSndMemToWrkMem, err);
    }
    return err;
}
