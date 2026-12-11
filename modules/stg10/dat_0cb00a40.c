#if REGION <= REGION_JAPAN
/* 16 bytes of the data section D, between hammer.c's data and
 * rotating_door.c's */
#else
/* 8 bytes of the data section D, between hammer.c's data and
 * rotating_door.c's (16 in Japan 1.007, where data starts on 8) */
#endif
#include <sg_xpt.h>

#if REGION <= REGION_JAPAN
static Uint8 dat_0cb00a40[16] = {
#include "stg10/dat_0cb00a40/dat_0cb00a40.inc"
};
#else
static Uint8 dat_0cb00a40[8] = {
#include "stg10/dat_0cb00a40/dat_0cb00a40.inc"
};
#endif
