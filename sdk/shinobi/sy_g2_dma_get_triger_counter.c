#include <sg_syg2.h>
#include <sg_xpt.h>

SYE_G2_ERR syG2DmaGetTriggerCounter(SYE_G2_DMA_TYPE type, Uint32 *counter)
{
#if REGION <= REGION_JAPAN
    /* @bug logic: the trigger counter reads end_counts[type], not
     * trigger_counts[type]. the pool word at 0x8c11c3f0 is 0xfc, end_counts'
     * offset, as is syG2DmaGetEndCounter's at 0x8c11c3d4 */
    *counter = sygG2WrkPtr->end_counts[type];
#else
    /* US 1.005's member reads trigger_counts[type] (pool word 0xdc at
     * 0x8c10d458), where Japan 1.007's read end_counts[type] */
    *counter = sygG2WrkPtr->trigger_counts[type];
#endif
    return SYE_G2_ERR_NOTHING;
}
