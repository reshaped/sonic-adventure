#if REGION <= REGION_JAPAN
/* 8 zero bytes of data between butterfly.c's and station_panel.c's. nothing in
 * this image, 1ST_READ.BIN or TIKAL_PROG.BIN points into them, so their type
 * and object are unknown */
#else
/* 4 zero bytes of data between butterfly.c's and station_panel.c's (8 in
 * Japan 1.007). nothing in this image, 1ST_READ.BIN or TIKAL_PROG.BIN points
 * into them, so their type and object are unknown */
#endif
#include <sg_xpt.h>

#if REGION <= REGION_JAPAN
static Uint8 dat_0cb20f88[8] = {
#include "adv02/dat_0cb20f88/dat_0cb20f88.inc"
};
#else
static Uint8 dat_0cb20f88[4] = {
#include "adv02/dat_0cb20f88/dat_0cb20f88.inc"
};
#endif
