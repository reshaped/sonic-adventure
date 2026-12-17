#include <assert.h>
#include <stdlib.h>
#include <string.h>

typedef unsigned int Uint32;
typedef int Sint32;
typedef struct {
    char *filename;
    int texaddr, attr;
} NJS_TEXNAME;
typedef struct {
    NJS_TEXNAME *textures;
    unsigned int nbTexture;
} NJS_TEXLIST;
enum { PVM_TEXTURES = 4, CHARACTER_BIG, CHARACTER_KNUCKLES, FALSE = 0 };
static NJS_TEXNAME pvm_textures[PVM_TEXTURES], amy[2], tails[2];
static NJS_TEXLIST amy_texlist = {amy, 2}, tails_texlist = {tails, 2};
static NJS_TEXLIST cast_big_texlist, knuckles_texlist;
static unsigned char MODULE_AREA[12];
static int entries, available, status, reads, releases, second, no_room;

static int njLoadTexturePvmMemory(unsigned char *data, NJS_TEXLIST *list)
{
    reads++;
    list->nbTexture = second ? available : 2;
    for (int i = 0; i < list->nbTexture; i++) {
        assert(!list->textures[i].texaddr && !list->textures[i].attr);
        list->textures[i].texaddr = (second ? 20 : 10) + i;
        list->textures[i].attr = (second ? 40 : 30) + i;
    }
    return second ? status : 1;
}

static int texture_load_prs_file(char *name, NJS_TEXLIST *texlist)
{
    NJS_TEXLIST loaded;
    NJS_TEXNAME *textures;
    char names[32];
    int count, i;
    second = strcmp(name, "MILES.PRS") == 0;
    MODULE_AREA[10] = second ? entries : 2;
#include "archive.inc"
}

struct cast_state {
    int active;
    float path_frame, action_frame;
};
static struct cast {
    int count;
    void *members;
} cast_amy_tails = {2}, cast_big, cast_knuckles;
static void *cast_members;
#define get_character() 0
#define njReleaseTextureAll() releases++
#define heap_alloc(n) (no_room ? NULL : malloc(n))
#define heap_free free
#include "cast.inc"

int main(void)
{
    for (int error = 0; error < 5; error++) {
        memset(tails, 0, sizeof(tails));
        entries = error == 0 ? 1 : error == 1 ? PVM_TEXTURES + 1 : 2;
        available = error == 2 ? 1 : 2;
        status = error == 3 ? -1 : 1;
        no_room = error == 4;
        reads = 0;
        cast_load();
        assert(reads == (error < 2 ? 1 : 2));
        assert(!cast_states && !cast_count && releases == error + 1);
        if (!no_room) {
            assert(!tails[0].texaddr && !tails[1].attr);
        }
        cast_free();
        entries = available = 2;
        status = 1;
        no_room = 0;
        cast_load();
        assert(cast_states && cast_count == 2);
        assert(amy[1].texaddr == 11 && tails[1].texaddr == 21);
        assert(amy[0].attr == 30 && tails[0].attr == 40);
        cast_free();
    }
}
