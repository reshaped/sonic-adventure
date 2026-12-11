#if REGION <= REGION_JAPAN
/* 8 bytes of storage in section B, the image's bss, between fade.c's and
 * deal.c's */
#else
/* 4 bytes (8 in Japan 1.007, where bss starts on 8) of storage in section B,
 * the image's bss, between fade.c's and deal.c's */
#endif
#include <sg_xpt.h>

#if REGION <= REGION_JAPAN
static Uint8 dat_0cb99a18[8];
#else
static Uint8 dat_0cb99a18[4];
#endif
