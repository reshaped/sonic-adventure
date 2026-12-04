/* the chances of Knuckles' digs a movie list takes away, src/progress/movie.c
 * on a host with a game of the test's own. it includes movie.c whole and
 * plays each list for each character through movie_play. on the console,
 * MOVIE.BIN's cast_load loads MILES.PRS for list 7 but for Knuckles and Big,
 * and that load zeroes three of the chances of a dig anywhere. the test
 * checks that movie_play calls knuckles_dig_lose_rings for those plays
 * alone, once each, after the list has played.
 * engine-test runs this, and tests/test_movie_dig.py builds it again for make
 * test. it returns 0, or prints the case and line of the first check that
 * fails and returns 1 */
#include <shinobi.h>
#include <stdio.h>

/* shinobi.h's syCacheICI calls through P2, which a host lacks. the test's
 * takes no call. shinobi.h's guard keeps its own from coming back */
#undef syCacheICI
#define syCacheICI()

#include "progress/movie.c"

/* what movie.c calls of the game: the list's play counts each entry, and
 * the dig's hook counts its calls and the entries before them */
static int character;
static int entries;
static int losses;
static int entries_at_loss;

int get_character(void)
{
    return character;
}
int movie_entry(int list)
{
    (void)list;
    entries++;
    return 0;
}
void knuckles_dig_lose_rings(void)
{
    losses++;
    entries_at_loss = entries;
}
void stream_destroy(void)
{
}
void njSetBorderColor(Uint32 color)
{
    (void)color;
}
void njSetBackColor(Uint32 a, Uint32 b, Uint32 c)
{
    (void)a, (void)b, (void)c;
}
void njWaitVSync(void)
{
}
void njSetVSyncFunction(void (*f)(void))
{
    (void)f;
}
void loader_poll_drive(void)
{
}
Sint32 loader_must_read_file(char *name, void *to)
{
    (void)name, (void)to;
    return 0;
}
void cache_ram_restore(void)
{
}
void draw_model_init(void)
{
}
void frame_vsync(void)
{
}

/* the first check that failed: its character, its list and its line */
static int failed_line;
static int failed_character;
static int failed_list;

#define CHECK(c)                                                               \
    do {                                                                       \
        if (!(c) && failed_line == 0) {                                        \
            failed_line = __LINE__;                                            \
            failed_character = character;                                      \
            failed_list = list;                                                \
        }                                                                      \
    } while (0)

int main(void)
{
    int list;
    Bool loses;

    for (character = 0; character < CHARACTER_COUNT; character++) {
        for (list = MOVIE_SA1; list <= MOVIE_SA8; list++) {
            loses = list == MOVIE_SA7 && character != CHARACTER_KNUCKLES &&
                    character != CHARACTER_BIG;
            entries = 0;
            losses = 0;
            entries_at_loss = 0;
            movie_play(list);
            CHECK(entries == 1);
            CHECK(losses == (loses ? 1 : 0));
            CHECK(!loses || entries_at_loss == 1);
        }
    }
    if (failed_line != 0) {
        printf("movie_dig: character %d, list %d, line %d\n", failed_character,
               failed_list, failed_line);
        return 1;
    }
    return 0;
}
