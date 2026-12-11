/* SFA, the ADX library's streams for Sofdec: its banner and its init count.
 * sfa_gsc.c holds the streams themselves. the count is kept in a member of its
 * own, whose literal pool follows its two functions (0x8ced09f4) */
#include <sg_xpt.h>

/* the banner, from the disc */
#define TEXT_1_LENGTH 41
#include "movie/sdk/sfa_lib/text.inc"

void SFA_Init(void);
void SFA_Finish(void);

char *sfa_build = TEXT_1;
/* the SFA_Init calls less the SFA_Finish calls */
static Sint32 sfa_init_count = 0;

void SFA_Init(void)
{
    sfa_init_count++;
}

void SFA_Finish(void)
{
    sfa_init_count--;
}
