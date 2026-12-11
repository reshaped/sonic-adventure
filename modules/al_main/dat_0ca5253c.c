/* 4 bytes of the data section D, between status.c's data and the generated
 * models after it, which nothing reads: no word of AL_MAIN, AL_RACE, the
 * gardens or 1ST_READ.BIN points at them, and US 1.005 links its data on 4,
 * so they are no linker's fill (in Japan 1.007, where the models started on
 * 8 straight after status.c's data, they weren't there) */
#include <sg_xpt.h>

static Uint8 dat_0ca5253c[4] = {
#include "al_main/dat_0ca5253c/dat_0ca5253c.inc"
};
