#include "shinobi/sd_work.h"
#include <shinobi.h>

/* US 1.005 adds the member, between sd_memblk_end_transfer_handller.c and
 * sd_move_snd_mem_to_wrk_mem.c, where SA2's library also links it */
SDE_ERR sdMemBlkGetTransferMode(SDE_MEMBLK_TRANSFER_MODE *transfer_mode)
{
    /* @hack spelling: a goto past the store, where if (sdgWrkPtr != NULL)
     * around it would do */
    if (sdgWrkPtr == NULL) {
        goto exit;
    }
    *transfer_mode = sdgWrkPtr->transfer_mode;
exit:
    return SDE_ERR_NOTHING;
}
