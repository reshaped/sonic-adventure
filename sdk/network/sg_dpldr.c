/* ntLDBrowser, the Network SDK's way out of the game to the Dream Passport
 * browser's loader, as US 1.005 links it: the loader is read from the disc's
 * root and run whether it was read or not. SA2's (ntLD 1.04) adds a banner and
 * leaves through syBtExit where the file doesn't open or read */
#include <sg_xpt.h>
#include <shinobi.h>

/* where the loader is read and run, just past the ntUtl record */
#define LD_ADDRESS ((void *)0x8c008300)

/* the root directory's name, then the loader's file name */
#define TEXT_1_LENGTH 1
#define TEXT_2_LENGTH 12
#include "network/sg_dpldr/text.inc"

/* the game's own exit, which no header in sdk/include declares */
void sbExitSystem(void);

void ntLDBrowser(void);

/* load fname from the disc's root to address, stop the game with
 * sbExitSystem, and run the code at address */
/* @hack redundant: unused, a parameter it never reads */
static Sint32 ld_load_and_run(const char *fname, void *address, Sint32 unused)
{
    GDFS gdfs;
    Sint32 nsct;

    gdFsChangeDir(TEXT_1);
    gdfs = gdFsOpen(fname, NULL);
    if (gdfs != NULL) {
        gdFsGetFileSctSize(gdfs, &nsct);
        gdFsRead(gdfs, nsct, address);
        gdFsClose(gdfs);
    }
    sbExitSystem();
    ((void (*)(void))address)();
    /* @hack redundant: a result, 1, that no caller reads, where a void
     * function would do */
    return 1;
}

void ntLDBrowser(void)
{
    ld_load_and_run(TEXT_2, LD_ADDRESS, 1);
}
