/* the copy of the garden's flags in the Chao file's data */
#include <sg_xpt.h>

#include "al_garden00/door.h"
#include "chao/chao.h"
#include "progress/progress.h"

/* how many of event_flags, from the first, are the garden's, and the
 * offset of their copy in chao_get_file_data's bytes */
#define GARDEN_FLAGS 10
#define GARDEN_FLAGS_AT 0x100

void garden_flags_clear(void)
{
    Uint8 *data = chao_get_file_data();
    Uint8 *start = &data[GARDEN_FLAGS_AT];
    Uint8 *saved;
    int i;

    /* @hack redundant: a never-run test of data, which keeps data in R4 and
     * builds start in R0 (0x0cb80d6a, 0x0cb80d70), as the image does; without
     * it, start is built in R4 and 5 of 25 words differ */
    if (0) {
        if (data) {
        }
    }
    saved = start;

    for (i = 0; i < GARDEN_FLAGS; i++, saved++) {
        event_flags[i] = 0;
        *saved = 0;
    }
}

void garden_flags_load(void)
{
    Uint8 *data = chao_get_file_data();
    Uint8 *saved = &data[GARDEN_FLAGS_AT];
    int i;

    for (i = 0; i < GARDEN_FLAGS; i++, saved++) {
        event_flags[i] = *saved;
    }
}

void garden_flags_save(void)
{
    Uint8 *data = chao_get_file_data();
    Uint8 *saved = &data[GARDEN_FLAGS_AT];
    int i;

    for (i = 0; i < GARDEN_FLAGS; i++, saved++) {
        *saved = event_flags[i];
    }
}
