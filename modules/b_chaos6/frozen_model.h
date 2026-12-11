/* Chaos 6's frozen overlay, which boss.c draws over him while he's frozen:
 * chaos6_frozen_object and its model */
#ifndef B_CHAOS6_FROZEN_MODEL_H
#define B_CHAOS6_FROZEN_MODEL_H

#include <ninja.h>

#if REGION <= REGION_JAPAN
extern NJS_OBJECT chaos6_frozen_object;
#else
extern NJS_OBJECT chaos6_frozen_object[];
#endif

#endif
