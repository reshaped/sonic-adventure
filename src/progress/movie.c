/* MOVIE.BIN playback overlay */
#include <ninja.h>
#include <shinobi.h>

#include "draw/model.h"
#include "movie/movie.h"
#include "progress/movie.h"
#include "sound/stream.h"
#include "system/cache.h"
#include "system/frame.h"
#include "system/loader.h"
#ifdef NONMATCHING
#include "player/knuckles.h"
#include "player/player.h"
#include "stage/stage.h"
#endif
#include "system/must_load.h" /* NOLINT(misc-include-cleaner) */

/* MOVIE.BIN loads at its entry, movie_entry */
#define MOVIE_LOAD ((void *)movie_entry)

int movie_request;

/* the vsync function is loader_poll_drive while the movie plays. a failed
 * read of MOVIE.BIN goes unchecked: the call runs whatever is at
 * MOVIE_LOAD */
int movie_play(int list)
{
    int result;

    stream_destroy();
    njSetBorderColor(0);
    njSetBackColor(0, 0, 0);
    njWaitVSync();
    njSetVSyncFunction(loader_poll_drive);
    loader_read_file("MOVIE.BIN", MOVIE_LOAD);
    syCacheICI();
    result = movie_entry(list);
#ifdef NONMATCHING
    /* keeps the shipped play the tag in njSetTexListToPvmM names. for list
     * MOVIE_SA7, MOVIE.BIN's cast_load loads AMY.PRS and MILES.PRS but for
     * Knuckles and Big. on the console, the copy of MILES' last name,
     * mtx_ring2 at 0x8c16fc2c, zeroes 3 of knuckles_dig_chances_anywhere's
     * 7 chances, at 0x8c16fc3c to 0x8c16fc47, and they stay 0 until the
     * game boots again. this side zeroes them here, where both ports' list
     * 7 passes: the Dreamcast port's copy stops at a name's end, and the PC
     * game's movie player has no cast_load */
    if (list == MOVIE_SA7 && get_character() != CHARACTER_KNUCKLES &&
        get_character() != CHARACTER_BIG) {
        knuckles_dig_lose_rings();
    }
#endif
    cache_ram_restore();
    draw_model_init();
    njSetVSyncFunction(frame_vsync);
    movie_request = 0;
    return result;
}
