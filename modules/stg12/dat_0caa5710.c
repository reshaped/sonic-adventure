#if REGION <= REGION_JAPAN
/* 8 bytes of bss between crash_tv.c's and waterfall.c's. nothing in the image
 * or 1ST_READ.BIN reads them */
#else
/* 4 bytes of bss (8 in Japan 1.007, where bss starts on 8) between
 * crash_tv.c's and waterfall.c's. nothing in the image or 1ST_READ.BIN reads
 * them */
#endif
#include <sg_xpt.h>

#if REGION <= REGION_JAPAN
static Uint8 dat_0caa5710[8];
#else
static Uint8 dat_0caa5710[4];
#endif
