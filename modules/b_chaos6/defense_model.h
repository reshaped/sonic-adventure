/* the guard flash's model: chaos6_defense_object and its one child */
#ifndef B_CHAOS6_DEFENSE_MODEL_H
#define B_CHAOS6_DEFENSE_MODEL_H

#include <ninja.h>

#if REGION <= REGION_JAPAN
extern NJS_OBJECT chaos6_defense_object;
#else
extern NJS_OBJECT chaos6_defense_object[];
#endif

#endif
