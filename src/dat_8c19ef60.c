/* 4 bytes of the data section D, between main.c's data and helpers.c's,
 * which nothing reads: US 1.005 starts helpers.c's data 4 bytes past
 * main.c's, off 8, so they are no linker's fill (in Japan 1.007, where
 * helpers.c's data started on 8, they were) */
#include <sg_xpt.h>

static Uint8 dat_8c19ef60[4] = {
#include "dat_8c19ef60/dat_8c19ef60.inc"
};
