/* 4 bytes of the data section D, between texture.c's data and elevator1.c's,
 * which nothing reads: US 1.005 starts elevator1.c's data 4 bytes past
 * texture.c's, off 8, so they are no linker's fill (in Japan 1.007, where
 * elevator1.c's data started on 8, they were) */
#include <sg_xpt.h>

static Uint8 dat_0cb04630[4] = {
#include "stg10/dat_0cb04630/dat_0cb04630.inc"
};
