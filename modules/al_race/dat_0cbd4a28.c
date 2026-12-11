#if REGION <= REGION_JAPAN
/* 8 zero bytes in section D, the image's data, between race_paths and
 * race_object_kinds */
#else
/* 4 zero bytes (8 in Japan 1.007, where data starts on 8) in section D, the
 * image's data, between race_paths and race_object_kinds */
#endif
#include <sg_xpt.h>

#if REGION <= REGION_JAPAN
static Uint8 dat_0cbd4a28[8] = {
#include "al_race/dat_0cbd4a28/dat_0cbd4a28.inc"
};
#else
static Uint8 dat_0cbd4a28[4] = {
#include "al_race/dat_0cbd4a28/dat_0cbd4a28.inc"
};
#endif
