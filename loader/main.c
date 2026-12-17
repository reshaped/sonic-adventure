/* LOADER.BIN's main: the hand-off to Dream Passport */
#include <ninja.h>
#include <sg_ov.h>
#include <sg_xpt.h>
#include <shinobi.h>

#include "loader/main.h"
#include "loader/sbinit.h"
#include "loader/sdk/gdfs.h"

/* the overlay library's handle and the GD file system's, in the first two
 * entries of the OVS_LIBTBL at OVD_DEF_LIBTBL_ADR. each entry takes 8
 * bytes, after the table's 8-byte head */
/* @hack type: volatile on both. it keeps the load of entry[1]'s
 * address (0x8ce00332) after the read of entry[0], and the loads of
 * sbInitSystem's frame and count (0x8ce00344, 0x8ce00346) after the two
 * stores; without it, those loads move earlier and 23 of 78 words differ */
#define OVERLAY_LIBRARY (*(OVLIB volatile *)(OVD_DEF_LIBTBL_ADR + 8))
#define GD_LIBRARY (*(OVLIB volatile *)(OVD_DEF_LIBTBL_ADR + 16))

/* where main reads sp.bin and jumps to it: 1ST_READ.BIN's load address */
#define PASSPORT_AREA 0x8c010000

void main(void)
{
    /* @hack spelling: file declared ahead of name, so that its MOV #0,R14
     * (0x8ce0031e) falls inside the copy of name's initializer; declared
     * after name, the MOV comes earlier and 5 of 78 words differ */
    GDFS file = NULL;
    char name[20] = "sp.bin";
    OVLIB overlay;
    OVLIB gd;
    Sint32 size;
    Sint32 sectors;

    /* the loader's own two libraries hold those entries from before the
     * system starts until after it ends. the handles they displace go back
     * before the jump */
    overlay = OVERLAY_LIBRARY;
    gd = GD_LIBRARY;
    OVERLAY_LIBRARY = &ovg_libhdl;
    GD_LIBRARY = &gdg_fs_libhdl;
    sbInitSystem(NJD_RESOLUTION_640x480_NTSCI, NJD_FRAMEBUFFER_MODE_RGB565, 1);
    /* @bug logic: the jump waits on no load that worked. on a disc without
     * sp.bin the open's loop never ends, as each try searches the directory
     * gdFsInit read (the BT at 0x8ce00358). the size query's and the read's
     * results go unread (the JSRs at 0x8ce0035e and 0x8ce00370), so a read
     * that fails jumps into what it left at PASSPORT_AREA, over
     * 1ST_READ.BIN's code */
#ifdef NONMATCHING
    /* repairs the jump the tag names: this side tries the open once, and
     * jumps only once a read of one sector or more has worked. otherwise
     * the system ends and the console returns to the boot ROM, as
     * sbInitSystem leaves where the file system won't start. nothing of the
     * game's can report it: sp.bin loads over 1ST_READ.BIN */
    file = gdFsOpen(name, NULL);
    sectors = 0;
    if (file != NULL && gdFsGetFileSize(file, &size)) {
        sectors = (size + GDD_FS_SCTSIZE - 1) >> 11;
    }
    if (sectors <= 0 ||
        gdFsRead(file, sectors, (void *)PASSPORT_AREA) != GDD_ERR_OK) {
        port_stop("READ FAILED", name, 0);
    }
#else
    while (file == NULL) {
        file = gdFsOpen(name, NULL);
    }
    gdFsGetFileSize(file, &size);
    sectors = (size + GDD_FS_SCTSIZE - 1) >> 11;
    gdFsRead(file, sectors, (void *)PASSPORT_AREA);
#endif
    gdFsClose(file);
    sbExitSystem();
    OVERLAY_LIBRARY = overlay;
    GD_LIBRARY = gd;
    ((void (*)(void))PASSPORT_AREA)();
}

#ifdef NONMATCHING
/* The loader links Ninja too. It can't use the game's crash screen
 * because sp.bin replaces the game, so return to the boot ROM. */
void port_stop(const char *what, const char *name, Uint32 number)
{
    (void)what;
    (void)name;
    (void)number;
    sbExitSystem();
    for (;;) {
        syBtExit();
    }
}

/* LOADER.BIN's present_sprite, which port.h declares, keeps no sprite for
 * a picture to come. each draws at its call */
Int present_sprite(enum present_kind kind, const void *what, Int count, Int a,
                   Float pri, Uint32 attr)
{
    (void)kind;
    (void)what;
    (void)count;
    (void)a;
    (void)pri;
    (void)attr;
    return TRUE;
}
#endif
