#if REGION <= REGION_JAPAN
/* 8 zero bytes of DHEAD that nothing points at, between boss.c's head
 * data and chandelier.c's. their type is unknown */
#else
/* 4 zero bytes of DHEAD (8 in Japan 1.007) that nothing points at, between
 * boss.c's head data and chandelier.c's. their type is unknown */
#endif
#include <sg_xpt.h>

#pragma section HEAD
#if REGION <= REGION_JAPAN
static Uint8 dat_0c900290[8] = {
#include "b_chaos2/dat_0c900290/dat_0c900290.inc"
};
#else
static Uint8 dat_0c900290[4] = {
#include "b_chaos2/dat_0c900290/dat_0c900290.inc"
};
#endif
#pragma section
