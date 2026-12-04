/* the game's texture lists, src/system/texture.c, on a host. Ice Cap loads
 * its stage's lists by texture_load_stage from a table of the test's own.
 * texture_release_stage_within then releases those a load would write over,
 * and texture_release_stage the rest as the stage ends. the walks of the
 * acts' lists then read Chaos 7's record only while its stage is current.
 * the test's njLoadTexture and njReleaseTexture keep the lists loaded, so a
 * list never loaded, released twice or never released fails a check.
 * engine-test runs this on x86-64 Linux. it returns 0, or prints the line of
 * the first check that fails and returns 1 */
#include <stdio.h>

#include <ninja.h>

#include "b_chaos7/act_textures.h"
#include "stage/stage.h"
#include "stg08/pvms.h"
#include "system/texture.h"

/* two ranges of bytes a load could write over. the first runs from the end
 * of before to the start of after. inside lies within it, and so do the
 * names of named. the second runs from the end of the names of under to the
 * start of those of over. before, inside and after keep their names in
 * elsewhere. named, under and over keep their records outside memory, and
 * so does slot, the stage's first slot's list */
static NJS_TEXNAME elsewhere[1];
static struct {
    NJS_TEXLIST before;
    NJS_TEXLIST inside;
    NJS_TEXNAME named_names[1];
    NJS_TEXLIST after;
    NJS_TEXNAME under_names[1];
    NJS_TEXNAME gap[1];
    NJS_TEXNAME over_names[1];
} memory = {
    .before = {elsewhere, 1},
    .inside = {elsewhere, 1},
    .after = {elsewhere, 1},
};
static NJS_TEXLIST named = {memory.named_names, 1};
static NJS_TEXLIST under = {memory.under_names, 1};
static NJS_TEXLIST over = {memory.over_names, 1};
static NJS_TEXLIST slot = {elsewhere, 1};

struct texture_pvm icecap_pvms[] = {
    /* the stage's slots: a list, and three empty */
    {NULL, &slot},
    {NULL, NULL},
    {NULL, NULL},
    {NULL, NULL},
    /* its lists after them, and the null that ends them */
    {NULL, &memory.before},
    {NULL, &memory.inside},
    {NULL, &named},
    {NULL, &under},
    {NULL, &over},
    {NULL, &memory.after},
    {NULL, NULL},
};

/* Chaos 7's act's record, which lies in B_CHAOS7. while another module is
 * loaded, its address holds that module's bytes: here a record of Station
 * Square's first act with a user, and a list never loaded */
static NJS_TEXLIST chaos7_list = {elsewhere, 1};
static struct texture_pvm chaos7_pvms[] = {{NULL, &chaos7_list}};
struct act_textures chaos7_act_textures = {STAGE_ACT(STAGE_STATION_SQUARE, 0),
                                           1, 1, chaos7_pvms};

/* the current stage and act */
static Uint16 stage_act = STAGE_ACT(STAGE_ICECAP, 0);

Uint16 stage_get_stage_act(void)
{
    return stage_act;
}

/* the lists loaded and not released since, in no order. strays counts the
 * loads of a list loaded already and the releases of one that isn't */
#define LIVE 8
static NJS_TEXLIST *live[LIVE];
static int live_count;
static int strays;

/* texlist's index in live, or -1 */
static int live_index(const NJS_TEXLIST *texlist)
{
    int i;

    for (i = 0; i < live_count; i++) {
        if (live[i] == texlist) {
            return i;
        }
    }
    return -1;
}

Sint32 njLoadTexture(NJS_TEXLIST *texlist)
{
    if (live_index(texlist) >= 0 || live_count == LIVE) {
        strays++;
    } else {
        live[live_count++] = texlist;
    }
    return 1;
}

/* the lists released, in the order of their releases */
#define RELEASES 16
static NJS_TEXLIST *released[RELEASES];
static int releases;

Sint32 njReleaseTexture(NJS_TEXLIST *texlist)
{
    int i = live_index(texlist);

    if (releases < RELEASES) {
        released[releases] = texlist;
    }
    releases++;
    if (i < 0) {
        strays++;
    } else {
        live[i] = live[--live_count];
    }
    return 1;
}

#define CHECK(test)                                                            \
    do {                                                                       \
        if (!(test)) {                                                         \
            return __LINE__;                                                   \
        }                                                                      \
    } while (0)

static int check(void)
{
    const Uint8 *start = (const Uint8 *)(&memory.before + 1);
    const Uint8 *end = (const Uint8 *)&memory.after;

    texture_load_stage();
    CHECK(live_count == 7 && strays == 0);
    texture_release_stage_within(start, end);
    CHECK(releases == 2 && strays == 0);
    CHECK(released[0] == &memory.inside && released[1] == &named);
    /* a second release finds none of the lists that stay among the bytes */
    texture_release_stage_within(start, end);
    CHECK(releases == 2);
    /* the names of under and over meet the second range at its ends alone */
    texture_release_stage_within((const Uint8 *)(memory.under_names + 1),
                                 (const Uint8 *)memory.over_names);
    CHECK(releases == 2);
    /* a range of before's last byte alone reaches into its record */
    texture_release_stage_within(start - 1, start);
    CHECK(releases == 3 && released[2] == &memory.before);
    /* the stage's own release takes its slot's list, then the three that
     * stay, in their order, and stops at the null after them */
    texture_release_stage();
    CHECK(releases == 7 && released[3] == &slot);
    CHECK(released[4] == &under && released[5] == &over);
    CHECK(released[6] == &memory.after);
    CHECK(live_count == 0 && strays == 0);
    /* with Ice Cap the stage, the act walks don't read Chaos 7's record:
     * Station Square's first act has no user, and the release of every act
     * leaves the record and its list as they were */
    CHECK(!texture_act_in_use(STAGE_ACT(STAGE_STATION_SQUARE, 0)));
    texture_release_acts();
    CHECK(chaos7_act_textures.users == 1 && releases == 7 && strays == 0);
    /* with Chaos 7 the stage, B_CHAOS7 holds the record, and the release of
     * every act releases its list */
    stage_act = STAGE_ACT(STAGE_CHAOS7, 0);
    chaos7_act_textures.stage_act = stage_act;
    njLoadTexture(&chaos7_list);
    CHECK(texture_act_in_use(stage_act));
    texture_release_acts();
    CHECK(chaos7_act_textures.users == 0 && releases == 8);
    CHECK(released[7] == &chaos7_list && live_count == 0 && strays == 0);
    return 0;
}

int main(void)
{
    int line = check();

    if (line != 0) {
        fprintf(stderr, "texture: line %d\n", line);
    }
    return line != 0;
}
