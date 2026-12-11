/* the runtime's sdk/runtime/_in_pows.c, as an object of ADVERTISE's own
 * (config/dreamcast.mk's DC_ADDED), for the exp and pow of AICAflow's
 * splash (include/math.h): with its own, ADVERTISE imports none of the
 * runtime's exp and pow, and dc.mk's AICAFLOW builds leave them out of the
 * main executable, which calls them nowhere else */
#include <sdk/runtime/_in_pows.c>
