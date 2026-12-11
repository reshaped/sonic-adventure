/* reads from the disc: whole files, PRS files, a stage's programs and files,
 * and a queue of reads in the background */
#include <sg_xpt.h>
#include <shinobi.h>
#include <stdlib.h>
#include <string.h>

#include "main.h"
#include "player/player.h"
#include "progress/progress.h"
#include "save/card.h"
#include "stage/stage.h"
#if REGION > REGION_JAPAN
#include "system/language.h"
#endif
#include "system/loader.h"
#include "system/prs.h"
#include "system/sbinit.h"
#ifdef NONMATCHING
#include "system/frame.h"
#include "system/port.h"
#endif

/* where a stage's other programs load, beside its module in MODULE_AREA */
#define FIELD_AREA ((Uint8 *)0x0c920000) /* ADV0100 or ADV0130 */
#define TIKAL_AREA ((Uint8 *)0x0cb00000) /* TIKAL_PROG */
#define EXTRA_AREA ((Uint8 *)0x0cb80000) /* SHTPATH, AL_GARDEN or AL_RACE */

#define READ_QUEUE_SIZE 16

#if REGION > REGION_JAPAN
/* the gardens' screen pictures in Japanese. US gives Japanese a file of its
 * own and the other languages Japan's samp_lcd.PRS */
#define TEXT_1_LENGTH 14
#include "system/loader/text.inc"
#define SAMP_LCD_JAPANESE TEXT_1

#endif
enum read_state { READ_FREE = 0, READ_WAITING = 1, READ_READING = -1 };

struct read_request {
    enum read_state state;
    char name[32];
    void *dest;
};

static int loader_read(char *name, void *dest);
static void loader_read_set(char *name, void *dest);
static void loader_read_camera(char *name, void *dest);

static GDFS loader_file;
static GDFS read_queue_file;
static struct read_request read_queue[READ_QUEUE_SIZE];
static int read_queue_current; /* the selected slot plus one, or 0 */

/* each character's letters at the end of a set or camera file's name */
static char *loader_suffixes[CHARACTER_COUNT] = {"S",  "EG", "M", "K",
                                                 "TI", "A",  "E", "B"};
static char *loader_last_story_suffix = "L";

#ifdef NONMATCHING
void loader_failed(const char *what, const char *name, Sint32 error)
{
    loader_note_error(NULL, error);
    if (gdFsGetDrvStat() == GDD_DRVSTAT_OPEN) {
        loader_error_flag = TRUE;
    }
    if (!loader_error_flag) {
        port_stop(what, name, (Uint32)error);
    }
    /* the game is leaving. loader_poll_drive leaves once no card save holds
     * it, here or at a vsync. until then these are the main loop's frames
     * while a notice holds the game */
    for (;;) {
        loader_poll_drive();
        card_frame_update();
        frame_wait();
    }
}

/* end the request a failed read of file left running, so that the read's
 * destination and file are the caller's again. where gdFsStopRd can't end
 * it, the game stops with both still the drive's. gdFsStopRd's own result
 * doesn't say: a stop that ends the request can return an error too */
static void settle(GDFS file, const char *name, Sint32 error)
{
    Sint32 stat = gdFsGetStat(file);

    if (stat != GDD_STAT_READ && stat != GDD_STAT_BUSY) {
        return;
    }
    gdFsStopRd(file);
    stat = gdFsGetStat(file);
    if (stat == GDD_STAT_READ || stat == GDD_STAT_BUSY) {
        port_stop("READ RUNS ON", name, (Uint32)error);
    }
}

void loader_must_read_tries(GDFS file, const char *name, Sint32 sectors,
                            void *dest, int tries)
{
    Sint32 error = GDD_ERR_OK;

    for (; tries > 0; tries--) {
        error = gdFsRead(file, sectors, dest);
        if (error == GDD_ERR_OK) {
            return;
        }
        settle(file, name, error);
        /* an opened tray or a changed disc, which loader_note_error notes,
         * is loader_failed's to leave by: no other try reads the disc */
        if (loader_error_flag) {
            break;
        }
    }
    loader_failed("READ", name, error);
}

void loader_must_read(GDFS file, const char *name, Sint32 sectors, void *dest)
{
    loader_must_read_tries(file, name, sectors, dest, 1);
}

int loader_must_read_prs(char *name, void *dest)
{
    if (loader_read_prs(name, dest) == -1) {
        loader_failed("OPEN", name, 0);
    }
    return 0;
}

int loader_must_read_file(char *name, void *dest)
{
    if (loader_read_file(name, dest) == -1) {
        loader_failed("OPEN", name, 0);
    }
    return 0;
}
#endif

/* read the file name into dest, rounded up to whole sectors. it returns -1
 * when the open fails, and 0 otherwise: the size query and the read go
 * unchecked */
static int loader_read(char *name, void *dest)
{
    Sint32 size;
    int part;

    loader_file = gdFsOpen(name, NULL);
    if (loader_file == NULL) {
        return -1;
    }
#ifdef NONMATCHING
    /* checks the size query the comment names: this side returns -1 where it
     * fails */
    if (!gdFsGetFileSize(loader_file, &size)) {
        gdFsClose(loader_file);
        return -1;
    }
#else
    gdFsGetFileSize(loader_file, &size);
#endif
    if (size % SECTOR_SIZE != 0) {
        part = 1;
    } else {
        part = 0;
    }
    size = (size / SECTOR_SIZE) + part;
    LOADER_MUST_READ(loader_file, name, size, dest);
    gdFsClose(loader_file);
    return 0;
}

/* read set<name><letters>.bin into dest, the letters the character's, or
 * in the last story L. when that file won't open, it reads Sonic's */
static void loader_read_set(char *name, void *dest)
{
    char path[32];
    char *suffix;
    /* @hack type: file, a volatile copy of path, which SHC keeps in the
     * frame at @R15 (MOV.L R14,@R15 at 0x8c0a2810), below name's and dest's
     * slots; without volatile, 8 of 69 words differ */
    char *volatile file;
    int result;

    if (last_story) {
        suffix = loader_last_story_suffix;
    } else {
        suffix = loader_suffixes[get_character()];
    }
    strcpy(path, "set");
    strcat(path, name);
    strcat(path, suffix);
    strcat(path, ".bin");
    result = loader_read(file = path, dest);
    /* @hack spelling: the result tested by a switch of one case (CMP/EQ #-1,R0
     * at 0x8c0a2816); as an if, 5 of 69 words differ */
    switch (result) {
    case -1:
        suffix = loader_suffixes[CHARACTER_SONIC];
        strcpy(path, "set");
        strcat(path, name);
        strcat(path, suffix);
        strcat(path, ".bin");
        loader_read(file, dest);
        break;
    }
}

/* read cam<name><letters>.bin into dest, the letters the character's. when
 * that file won't open, it reads Sonic's */
static void loader_read_camera(char *name, void *dest)
{
    char path[32];
    char *suffix;
    /* @hack type: file, a volatile local that holds the suffix and
     * then the path in one frame slot, at @R15 (MOV.L R2,@R15 at 0x8c0a286c,
     * MOV.L R14,@R15 at 0x8c0a2888); without volatile, 4 of 59 words
     * differ */
    char *volatile file;
    int result;

    file = loader_suffixes[get_character()];
    strcpy(path, "cam");
    strcat(path, name);
    strcat(path, file);
    strcat(path, ".bin");
    result = loader_read(file = path, dest);
    /* @hack spelling: the result tested by a switch of one case (CMP/EQ #-1,R0
     * at 0x8c0a288e); as an if, 5 of 59 words differ */
    switch (result) {
    case -1:
        suffix = loader_suffixes[CHARACTER_SONIC];
        strcpy(path, "cam");
        strcat(path, name);
        strcat(path, suffix);
        strcat(path, ".bin");
        loader_read(file, dest);
        break;
    }
}

void loader_poll_drive(void)
{
    Sint32 status;

    if (loader_error_flag && card_saving == 0) {
        sbExitSystem();
        syBtExit();
    } else {
        status = gdFsGetDrvStat();
        if (status == GDD_DRVSTAT_OPEN || status == GDD_DRVSTAT_BUSY) {
            gdFsReqDrvStat();
        }
    }
}

void loader_note_error(void *obj, Sint32 err)
{
    if (err == GDD_ERR_TRAYOPEND || err == GDD_ERR_UNITATTENT) {
        loader_error_flag = TRUE;
    }
}

#ifdef NONMATCHING
/* a stage's programs and a character's motions are what the game can't go
 * on without, as must_load.h says of a source's loads. so is Mystic Ruins'
 * fog file, the one file loader_read_stage_files reads by loader_read:
 * adv02/fog.c reads its tables from CAMERA_AREA_5 whatever the read left
 * there. here it is these two functions' alone: a set or a camera file may
 * be missing, as the disc holds none of Sonic's for some acts */
#define loader_read_prs loader_must_read_prs
#define loader_read loader_must_read_file
#endif

#if REGION <= REGION_JAPAN
void loader_read_stage_files(void)
{
    Uint16 stage;
    char *camera;
    void *dest;
    /* NOLINTNEXTLINE(clang-diagnostic-unused-but-set-variable) */
    int result;

    stage = stage_get_stage_act() >> 8;
    /* @hack spelling: a case that ends in a camera read sets camera and dest
     * and jumps to another case's read, as the image's cases branch to two
     * shared tails (0x8c0a333e, 0x8c0a3374); with a call in each case, 164
     * of 827 words differ */
    switch (stage) {
    case STAGE_PRACTICE:
        loader_read_prs("stg00.PRS", MODULE_AREA);
        loader_read_set("0000", SET_AREA_0);
        loader_read_set("0001", SET_AREA_1);
        camera = "0000";
        dest = CAMERA_AREA_0;
        goto e101_r_camera;
    case STAGE_BEACH:
        loader_read_prs("stg01.PRS", MODULE_AREA);
        loader_read_set("0100", SET_AREA_0);
        loader_read_set("0101", SET_AREA_1);
        loader_read_set("0102", SET_AREA_2);
        loader_read_camera("0100", CAMERA_AREA_0);
        loader_read_camera("0101", CAMERA_AREA_1);
        dest = CAMERA_AREA_2;
        camera = "0102";
        goto alife_race_camera;
    case STAGE_WINDY:
        loader_read_prs("stg02.PRS", MODULE_AREA);
        loader_read_set("0200", SET_AREA_0);
        loader_read_set("0201", SET_AREA_1);
        loader_read_set("0202", SET_AREA_2);
        loader_read_camera("0200", CAMERA_AREA_0);
        loader_read_camera("0201", CAMERA_AREA_1);
        loader_read_camera("0202", CAMERA_AREA_2);
        return;
    case STAGE_TWINKLE:
        loader_read_prs("stg03.PRS", MODULE_AREA);
        loader_read_set("0300", SET_AREA_0);
        loader_read_set("0301", SET_AREA_1);
        loader_read_set("0302", SET_AREA_2);
        loader_read_camera("0300", CAMERA_AREA_0);
        loader_read_camera("0301", CAMERA_AREA_1);
        dest = CAMERA_AREA_2;
        camera = "0302";
        goto alife_race_camera;
    case STAGE_HIGHWAY:
        loader_read_prs("stg04.PRS", MODULE_AREA);
        loader_read_set("0400", SET_AREA_0);
        loader_read_set("0401", SET_AREA_1);
        loader_read_set("0402", SET_AREA_2);
        loader_read_camera("0400", CAMERA_AREA_0);
        loader_read_camera("0401", CAMERA_AREA_1);
        loader_read_camera("0402", CAMERA_AREA_2);
        return;
    case STAGE_MOUNTAIN:
        loader_read_prs("stg05.PRS", MODULE_AREA);
        loader_read_set("0500", SET_AREA_0);
        loader_read_set("0501", SET_AREA_1);
        loader_read_set("0502", SET_AREA_2);
        loader_read_camera("0500", CAMERA_AREA_0);
        loader_read_camera("0501", CAMERA_AREA_1);
        dest = CAMERA_AREA_2;
        camera = "0502";
        goto alife_race_camera;
    case STAGE_SKY_DECK:
        loader_read_prs("stg06.PRS", MODULE_AREA);
        loader_read_set("0600", SET_AREA_0);
        loader_read_set("0601", SET_AREA_1);
        loader_read_set("0602", SET_AREA_2);
        loader_read_camera("0600", CAMERA_AREA_0);
        loader_read_camera("0601", CAMERA_AREA_1);
        dest = CAMERA_AREA_2;
        camera = "0602";
    sky_deck_camera:
        loader_read_camera(camera, dest);
        return;
    case STAGE_RUIN:
        loader_read_prs("stg07.PRS", MODULE_AREA);
        loader_read_set("0700", SET_AREA_0);
        loader_read_set("0701", SET_AREA_1);
        loader_read_set("0702", SET_AREA_2);
        loader_read_camera("0700", CAMERA_AREA_0);
        loader_read_camera("0701", CAMERA_AREA_1);
        dest = CAMERA_AREA_2;
        camera = "0702";
        goto alife_race_camera;
    case STAGE_ICECAP:
        loader_read_prs("stg08.PRS", MODULE_AREA);
        loader_read_set("0800", SET_AREA_0);
        loader_read_set("0801", SET_AREA_1);
        loader_read_set("0802", SET_AREA_2);
        loader_read_set("0803", SET_AREA_3);
        loader_read_camera("0800", CAMERA_AREA_0);
        loader_read_camera("0801", CAMERA_AREA_1);
        loader_read_camera("0802", CAMERA_AREA_2);
        loader_read_camera("0803", CAMERA_AREA_3);
        return;
    case STAGE_CASINO:
        loader_read_prs("stg09.PRS", MODULE_AREA);
        loader_read_set("0900", SET_AREA_0);
        loader_read_set("0901", SET_AREA_1);
        loader_read_set("0902", SET_AREA_2);
        loader_read_set("0903", SET_AREA_3);
        loader_read_camera("0900", CAMERA_AREA_0);
        loader_read_camera("0901", CAMERA_AREA_1);
        loader_read_camera("0902", CAMERA_AREA_2);
        dest = CAMERA_AREA_3;
        camera = "0903";
        goto alife_race_camera;
    case STAGE_FINAL:
        loader_read_prs("stg10.PRS", MODULE_AREA);
        loader_read_set("1000", SET_AREA_0);
        loader_read_set("1001", SET_AREA_1);
        loader_read_set("1002", SET_AREA_2);
        loader_read_set("1003", SET_AREA_3);
        loader_read_camera("1000", CAMERA_AREA_0);
        loader_read_camera("1001", CAMERA_AREA_1);
        loader_read_camera("1002", CAMERA_AREA_2);
        dest = CAMERA_AREA_3;
        camera = "1003";
        loader_read_camera(camera, dest);
        return;
    case STAGE_SHELTER:
        loader_read_prs("stg12.PRS", MODULE_AREA);
        loader_read_set("1200", SET_AREA_0);
        loader_read_set("1201", SET_AREA_1);
        loader_read_set("1202", SET_AREA_2);
        loader_read_set("1203", SET_AREA_3);
        loader_read_camera("1200", CAMERA_AREA_0);
        loader_read_camera("1201", CAMERA_AREA_1);
        loader_read_camera("1202", CAMERA_AREA_2);
        dest = CAMERA_AREA_3;
        camera = "1203";
        goto alife_race_camera;
    case STAGE_CHAOS0:
        loader_read_prs("b_chaos0.PRS", MODULE_AREA);
        loader_read_set("1500", SET_AREA_0);
        dest = CAMERA_AREA_0;
        camera = "b000";
        loader_read_camera(camera, dest);
        return;
    case STAGE_CHAOS2:
        loader_read_prs("b_chaos2.PRS", MODULE_AREA);
        loader_read_set("1600", SET_AREA_0);
        camera = "0000";
        dest = CAMERA_AREA_0;
        goto e101_r_camera;
    case STAGE_CHAOS4:
        loader_read_prs("b_chaos4.PRS", MODULE_AREA);
        loader_read_set("1700", SET_AREA_0);
        dest = CAMERA_AREA_0;
        camera = "0000";
    /* @hack redundant: a label nothing jumps to, which keeps EGGMOBILE1's case
     * ending in its own copy of this case's last three instructions (0x8c0a2dbc
     * to 0x8c0a2dc0). without it, SHC has that case branch to this one's, and
     * 501 of 827 words differ */
    /* NOLINTNEXTLINE(clang-diagnostic-unused-label) */
    chaos4_camera:
        loader_read_camera(camera, dest);
        return;
    case STAGE_CHAOS6:
        loader_read_prs("b_chaos6.PRS", MODULE_AREA);
        loader_read_set("1800", SET_AREA_0);
        loader_read_set("1801", SET_AREA_1);
        dest = CAMERA_AREA_0;
        camera = "0000";
        goto alife_mr_camera;
    case STAGE_CHAOS7:
        loader_read_prs("b_chaos7.PRS", MODULE_AREA);
        loader_read_set("1900", SET_AREA_0);
        loader_read_camera("1900", CAMERA_AREA_0);
        loader_read_prs("TIKAL_PROG.PRS", TIKAL_AREA);
        return;
    case STAGE_EGGMOBILE1:
        loader_read_prs("b_egm1.PRS", MODULE_AREA);
        loader_read_set("egm1", SET_AREA_0);
        dest = CAMERA_AREA_0;
        camera = "0000";
        goto sky_deck_camera;
    case STAGE_EGGMOBILE2:
        loader_read_prs("b_egm2.PRS", MODULE_AREA);
        loader_read_set("egm2", SET_AREA_0);
        dest = CAMERA_AREA_0;
        camera = "0000";
    /* @hack redundant: a label nothing jumps to, which keeps EGGMOBILE1's case
     * ending in its own copy of this case's last three instructions (0x8c0a2dbc
     * to 0x8c0a2dc0). without it, SHC has that case branch to this one's, and
     * 501 of 827 words differ */
    /* NOLINTNEXTLINE(clang-diagnostic-unused-label) */
    eggmobile2_camera:
        loader_read_camera(camera, dest);
        return;
    case STAGE_EGGMOBILE3:
        loader_read_prs("b_egm3.PRS", MODULE_AREA);
        loader_read_set("egm3", SET_AREA_0);
        camera = "0000";
        dest = CAMERA_AREA_0;
        goto alife_race_camera;
    case STAGE_EGGMANROBO:
        loader_read_prs("b_robo.PRS", MODULE_AREA);
        loader_read_set("zero", SET_AREA_0);
        dest = CAMERA_AREA_0;
        camera = "0000";
    /* @hack redundant: a label nothing jumps to, which keeps EGGMOBILE1's case
     * ending in its own copy of this case's last three instructions (0x8c0a2dbc
     * to 0x8c0a2dc0). without it, SHC has that case branch to this one's, and
     * 478 of 827 words differ */
    /* NOLINTNEXTLINE(clang-diagnostic-unused-label) */
    eggmanrobo_camera:
        loader_read_camera(camera, dest);
        return;
    case STAGE_E101:
        loader_read_prs("b_e101.PRS", MODULE_AREA);
        loader_read_set("e101", SET_AREA_0);
        dest = CAMERA_AREA_0;
        camera = "0000";
        goto alife_race_camera;
    case STAGE_E101_R:
        loader_read_prs("b_e101_r.PRS", MODULE_AREA);
        loader_read_set("e101r", SET_AREA_0);
        dest = CAMERA_AREA_0;
        camera = "0000";
    e101_r_camera:
        loader_read_camera(camera, dest);
        return;
    case STAGE_STATION_SQUARE:
    case STAGE_STATION_SQUARE_2:
    case STAGE_STATION_SQUARE_3:
        loader_read_prs("adv00.PRS", MODULE_AREA);
        loader_read_set("SS00", SET_AREA_0);
        loader_read_set("SS01", SET_AREA_1);
        loader_read_set("SS02", SET_AREA_2);
        loader_read_set("SS03", SET_AREA_3);
        loader_read_set("SS04", SET_AREA_4);
        loader_read_set("SS05", SET_AREA_5);
        loader_read_camera("SS00", CAMERA_AREA_0);
        loader_read_camera("SS01", CAMERA_AREA_1);
        loader_read_camera("SS02", CAMERA_AREA_2);
        loader_read_camera("SS03", CAMERA_AREA_3);
        loader_read_camera("SS04", CAMERA_AREA_4);
        dest = CAMERA_AREA_5;
        camera = "SS05";
        goto alife_race_camera;
    case STAGE_EGG_CARRIER:
        loader_read_prs("adv01obj.PRS", MODULE_AREA);
        loader_read_prs("adv0100.PRS", FIELD_AREA);
        loader_read_set("EC00", SET_AREA_0);
        loader_read_set("EC01", SET_AREA_1);
        loader_read_set("EC02", SET_AREA_2);
        loader_read_set("EC03", SET_AREA_3);
        loader_read_set("EC04", SET_AREA_4);
        loader_read_set("EC05", SET_AREA_5);
        loader_read_camera("EC00", CAMERA_AREA_0);
        loader_read_camera("EC01", CAMERA_AREA_1);
        loader_read_camera("EC02", CAMERA_AREA_2);
        loader_read_camera("EC03", CAMERA_AREA_3);
        loader_read_camera("EC04", CAMERA_AREA_4);
        loader_read_camera("EC05", CAMERA_AREA_5);
        return;
    case STAGE_EGG_CARRIER_INSIDE:
        loader_read_prs("adv01obj.PRS", MODULE_AREA);
        loader_read_prs("adv0130.PRS", FIELD_AREA);
        loader_read_set("EC30", SET_AREA_0);
        loader_read_set("EC31", SET_AREA_1);
        loader_read_set("EC32", SET_AREA_2);
        loader_read_set("EC33", SET_AREA_3);
        loader_read_set("EC34", SET_AREA_4);
        loader_read_set("EC35", SET_AREA_5);
        loader_read_camera("EC30", CAMERA_AREA_0);
        loader_read_camera("EC31", CAMERA_AREA_1);
        loader_read_camera("EC32", CAMERA_AREA_2);
        loader_read_camera("EC33", CAMERA_AREA_3);
        loader_read_camera("EC34", CAMERA_AREA_4);
        dest = CAMERA_AREA_5;
        camera = "EC35";
        goto alife_race_camera;
    case STAGE_MYSTIC_RUINS:
        loader_read_prs("adv02.PRS", MODULE_AREA);
        loader_read_set("MR00", SET_AREA_0);
        loader_read_set("MR01", SET_AREA_1);
        loader_read_set("MR02", SET_AREA_2);
        loader_read_set("MR03", SET_AREA_3);
        loader_read_camera("MR00", CAMERA_AREA_0);
        loader_read_camera("MR01", CAMERA_AREA_1);
        loader_read_camera("MR02", CAMERA_AREA_2);
        loader_read_camera("MR03", CAMERA_AREA_3);
        /* @hack redundant: result, set to the fog read's result and never
         * read, which keeps the read a BSR that returns here (0x8c0a3062).
         * with the result dropped, SHC makes the read a jump, the code runs
         * 32 bytes short, and 96 of 827 words differ */
        result = loader_read("FOG_MR02.bin", CAMERA_AREA_5);
        return;
    case STAGE_PAST:
        loader_read_prs("adv03.PRS", MODULE_AREA);
        loader_read_set("Past00", SET_AREA_0);
        loader_read_set("Past01", SET_AREA_1);
        loader_read_set("Past02", SET_AREA_2);
        loader_read_camera("Past00", CAMERA_AREA_0);
        loader_read_camera("Past01", CAMERA_AREA_1);
        loader_read_camera("Past02", CAMERA_AREA_2);
        loader_read_prs("TIKAL_PROG.PRS", TIKAL_AREA);
        return;
    case STAGE_CART:
        loader_read_prs("minicart.PRS", MODULE_AREA);
        loader_read_set("MCart00", SET_AREA_0);
        loader_read_set("MCart01", SET_AREA_1);
        loader_read_set("MCart02", SET_AREA_2);
        loader_read_set("MCart03", SET_AREA_3);
        loader_read_set("MCart04", SET_AREA_4);
        loader_read_set("MCart05", SET_AREA_5);
        loader_read_camera("MCart00", CAMERA_AREA_0);
        loader_read_camera("MCart01", CAMERA_AREA_1);
        loader_read_camera("MCart02", CAMERA_AREA_2);
        loader_read_camera("MCart03", CAMERA_AREA_3);
        loader_read_camera("MCart04", CAMERA_AREA_4);
        dest = CAMERA_AREA_5;
        camera = "MCart05";
        goto alife_mr_camera;
    case STAGE_SHOOTING1:
        loader_read_prs("shooting.PRS", MODULE_AREA);
        loader_read_prs("shtpath1.PRS", EXTRA_AREA);
        loader_read_set("Sht1", SET_AREA_0);
        loader_read_camera("Sht1", CAMERA_AREA_0);
        return;
    case STAGE_SHOOTING2:
        loader_read_prs("shooting.PRS", MODULE_AREA);
        loader_read_prs("shtpath2.PRS", EXTRA_AREA);
        loader_read_set("Sht2", SET_AREA_0);
        dest = CAMERA_AREA_0;
        camera = "Sht2";
        goto alife_mr_camera;
    case STAGE_SUNABOARD:
        loader_read_prs("sboard.PRS", MODULE_AREA);
        if (get_character() == CHARACTER_SONIC ||
            get_character() == CHARACTER_TAILS) {
            loader_read_prs("s_sbmot.PRS", SONIC_BOARD_AREA);
            loader_read_prs("m_sbmot.PRS", TAILS_BOARD_AREA);
        }
        loader_read_set("SBoard00", SET_AREA_0);
        loader_read_set("SBoard01", SET_AREA_1);
        loader_read_camera("SBoard00", CAMERA_AREA_0);
        loader_read_camera("SBoard01", CAMERA_AREA_1);
        break;
    case STAGE_ALIFE_SS:
        loader_read_prs("al_main.PRS", MODULE_AREA);
        loader_read_prs("samp_lcd.PRS", SET_AREA_1);
        loader_read_prs("al_garden00.PRS", EXTRA_AREA);
        loader_read_set("Garden00", SET_AREA_0);
        loader_read_camera("Garden00", CAMERA_AREA_0);
        break;
    case STAGE_ALIFE_EG:
        loader_read_prs("al_main.PRS", MODULE_AREA);
        loader_read_prs("samp_lcd.PRS", SET_AREA_1);
        loader_read_prs("al_garden01.PRS", EXTRA_AREA);
        loader_read_set("Garden01", SET_AREA_0);
        loader_read_camera("Garden01", CAMERA_AREA_0);
        break;
    case STAGE_ALIFE_MR:
        loader_read_prs("al_main.PRS", MODULE_AREA);
        loader_read_prs("samp_lcd.PRS", SET_AREA_1);
        loader_read_prs("al_garden02.PRS", EXTRA_AREA);
        loader_read_set("Garden02", SET_AREA_0);
        dest = CAMERA_AREA_0;
        camera = "Garden02";
    alife_mr_camera:
        loader_read_camera(camera, dest);
        break;
    case STAGE_ALIFE_RACE:
        loader_read_prs("al_main.PRS", MODULE_AREA);
        loader_read_prs("al_race.PRS", EXTRA_AREA);
        loader_read_set("AL_Race00", SET_AREA_0);
        loader_read_set("AL_Race01", SET_AREA_1);
        loader_read_camera("AL_Race00", CAMERA_AREA_0);
        dest = CAMERA_AREA_1;
        camera = "AL_Race01";
    alife_race_camera:
        loader_read_camera(camera, dest);
        return;
    default:
        for (;;) {
        }
    }
}
#else
void loader_read_stage_files(void)
{
    Uint16 stage;
    char *camera;
    void *dest;
    /* NOLINTNEXTLINE(clang-diagnostic-unused-but-set-variable) */
    int result;

    stage = stage_get_stage_act() >> 8;
    /* @hack spelling: a case that ends in a camera read sets camera and dest
     * and jumps to another case's read, as the image's cases branch to two
     * shared tails (0x8c0a333e, 0x8c0a3374); with a call in each case, 164
     * of 827 words differ */
    switch (stage) {
    case STAGE_PRACTICE:
        loader_read_prs("stg00.PRS", MODULE_AREA);
        loader_read_set("0000", SET_AREA_0);
        loader_read_set("0001", SET_AREA_1);
        /* @hack spelling: CHAOS0's camera and dest, which the image's case
         * branches to (BRA at 0x8c09cf90); setting them here and jumping to
         * e101_r_camera, SHC's common-code pass merges this case's tail with
         * CHAOS2's copy instead, and the branch lands there */
        goto chaos0_camera;
    case STAGE_BEACH:
        loader_read_prs("stg01.PRS", MODULE_AREA);
        loader_read_set("0100", SET_AREA_0);
        loader_read_set("0101", SET_AREA_1);
        loader_read_set("0102", SET_AREA_2);
        loader_read_camera("0100", CAMERA_AREA_0);
        loader_read_camera("0101", CAMERA_AREA_1);
        dest = CAMERA_AREA_2;
        camera = "0102";
        goto alife_race_camera;
    case STAGE_WINDY:
        loader_read_prs("stg02.PRS", MODULE_AREA);
        loader_read_set("0200", SET_AREA_0);
        loader_read_set("0201", SET_AREA_1);
        loader_read_set("0202", SET_AREA_2);
        loader_read_camera("0200", CAMERA_AREA_0);
        loader_read_camera("0201", CAMERA_AREA_1);
        loader_read_camera("0202", CAMERA_AREA_2);
        return;
    case STAGE_TWINKLE:
        loader_read_prs("stg03.PRS", MODULE_AREA);
        loader_read_set("0300", SET_AREA_0);
        loader_read_set("0301", SET_AREA_1);
        loader_read_set("0302", SET_AREA_2);
        loader_read_camera("0300", CAMERA_AREA_0);
        loader_read_camera("0301", CAMERA_AREA_1);
        dest = CAMERA_AREA_2;
        camera = "0302";
        goto alife_race_camera;
    case STAGE_HIGHWAY:
        loader_read_prs("stg04.PRS", MODULE_AREA);
        loader_read_set("0400", SET_AREA_0);
        loader_read_set("0401", SET_AREA_1);
        loader_read_set("0402", SET_AREA_2);
        loader_read_camera("0400", CAMERA_AREA_0);
        loader_read_camera("0401", CAMERA_AREA_1);
        loader_read_camera("0402", CAMERA_AREA_2);
        return;
    case STAGE_MOUNTAIN:
        loader_read_prs("stg05.PRS", MODULE_AREA);
        loader_read_set("0500", SET_AREA_0);
        loader_read_set("0501", SET_AREA_1);
        loader_read_set("0502", SET_AREA_2);
        loader_read_camera("0500", CAMERA_AREA_0);
        loader_read_camera("0501", CAMERA_AREA_1);
        dest = CAMERA_AREA_2;
        camera = "0502";
        goto alife_race_camera;
    case STAGE_SKY_DECK:
        loader_read_prs("stg06.PRS", MODULE_AREA);
        loader_read_set("0600", SET_AREA_0);
        loader_read_set("0601", SET_AREA_1);
        loader_read_set("0602", SET_AREA_2);
        loader_read_camera("0600", CAMERA_AREA_0);
        loader_read_camera("0601", CAMERA_AREA_1);
        dest = CAMERA_AREA_2;
        camera = "0602";
        loader_read_camera(camera, dest);
        return;
    case STAGE_RUIN:
        loader_read_prs("stg07.PRS", MODULE_AREA);
        loader_read_set("0700", SET_AREA_0);
        loader_read_set("0701", SET_AREA_1);
        loader_read_set("0702", SET_AREA_2);
        loader_read_camera("0700", CAMERA_AREA_0);
        loader_read_camera("0701", CAMERA_AREA_1);
        dest = CAMERA_AREA_2;
        camera = "0702";
        goto alife_race_camera;
    case STAGE_ICECAP:
        loader_read_prs("stg08.PRS", MODULE_AREA);
        loader_read_set("0800", SET_AREA_0);
        loader_read_set("0801", SET_AREA_1);
        loader_read_set("0802", SET_AREA_2);
        loader_read_set("0803", SET_AREA_3);
        loader_read_camera("0800", CAMERA_AREA_0);
        loader_read_camera("0801", CAMERA_AREA_1);
        loader_read_camera("0802", CAMERA_AREA_2);
        loader_read_camera("0803", CAMERA_AREA_3);
        return;
    case STAGE_CASINO:
        loader_read_prs("stg09.PRS", MODULE_AREA);
        loader_read_set("0900", SET_AREA_0);
        loader_read_set("0901", SET_AREA_1);
        loader_read_set("0902", SET_AREA_2);
        loader_read_set("0903", SET_AREA_3);
        loader_read_camera("0900", CAMERA_AREA_0);
        loader_read_camera("0901", CAMERA_AREA_1);
        loader_read_camera("0902", CAMERA_AREA_2);
        dest = CAMERA_AREA_3;
        camera = "0903";
        goto alife_race_camera;
    case STAGE_FINAL:
        loader_read_prs("stg10.PRS", MODULE_AREA);
        loader_read_set("1000", SET_AREA_0);
        loader_read_set("1001", SET_AREA_1);
        loader_read_set("1002", SET_AREA_2);
        loader_read_set("1003", SET_AREA_3);
        loader_read_camera("1000", CAMERA_AREA_0);
        loader_read_camera("1001", CAMERA_AREA_1);
        loader_read_camera("1002", CAMERA_AREA_2);
        dest = CAMERA_AREA_3;
        camera = "1003";
        loader_read_camera(camera, dest);
        return;
    case STAGE_SHELTER:
        loader_read_prs("stg12.PRS", MODULE_AREA);
        loader_read_set("1200", SET_AREA_0);
        loader_read_set("1201", SET_AREA_1);
        loader_read_set("1202", SET_AREA_2);
        loader_read_set("1203", SET_AREA_3);
        loader_read_camera("1200", CAMERA_AREA_0);
        loader_read_camera("1201", CAMERA_AREA_1);
        loader_read_camera("1202", CAMERA_AREA_2);
        dest = CAMERA_AREA_3;
        camera = "1203";
        goto alife_race_camera;
    case STAGE_CHAOS0:
        loader_read_prs("b_chaos0.PRS", MODULE_AREA);
        loader_read_set("1500", SET_AREA_0);
        /* @hack redundant: an empty block between the set read and
         * chaos0_camera, so the block that falls into the label ends without
         * a call. without it, SHC's common-code pass finds PRACTICE's
         * loader_read_set call equal to this one and merges it too: 853 of
         * 858 words the same and 3 instructions short */
        if (0U) {
        }
    chaos0_camera:
        dest = CAMERA_AREA_0;
        camera = "0000";
        loader_read_camera(camera, dest);
        return;
    case STAGE_CHAOS2:
        loader_read_prs("b_chaos2.PRS", MODULE_AREA);
        loader_read_set("1600", SET_AREA_0);
        camera = "0000";
        dest = CAMERA_AREA_0;
        goto e101_r_camera;
    case STAGE_CHAOS4:
        loader_read_prs("b_chaos4.PRS", MODULE_AREA);
        loader_read_set("1700", SET_AREA_0);
        dest = CAMERA_AREA_0;
        camera = "0000";
    /* @hack redundant: a label nothing jumps to, which keeps EGGMOBILE1's case
     * ending in its own copy of this case's last three instructions (0x8c0a2dbc
     * to 0x8c0a2dc0). without it, SHC has that case branch to this one's, and
     * 501 of 827 words differ */
    /* NOLINTNEXTLINE(clang-diagnostic-unused-label) */
    chaos4_camera:
        loader_read_camera(camera, dest);
        return;
    case STAGE_CHAOS6:
        loader_read_prs("b_chaos6.PRS", MODULE_AREA);
        loader_read_set("1800", SET_AREA_0);
        loader_read_set("1801", SET_AREA_1);
        dest = CAMERA_AREA_0;
        camera = "0000";
        goto alife_mr_camera;
    case STAGE_CHAOS7:
        loader_read_prs("b_chaos7.PRS", MODULE_AREA);
        loader_read_set("1900", SET_AREA_0);
        loader_read_camera("1900", CAMERA_AREA_0);
        loader_read_prs("TIKAL_PROG.PRS", TIKAL_AREA);
        return;
    case STAGE_EGGMOBILE1:
        /* @hack redundant: a never-run block that, with the one at the head
         * of EGGMOBILE2, shifts SHC's call-address temp one step for this
         * case's calls only. the common-code pass merges a tail call only
         * with tails whose call used the same temp, so this case's read
         * joins alife_race_camera's tail (BRA at 0x8c09d33e to 0x8c09d914),
         * not alife_mr_camera's (0x8c09d8de); without the pair, 1 of 858
         * words differs */
        if (0U) {
        }
        loader_read_prs("b_egm1.PRS", MODULE_AREA);
        loader_read_set("egm1", SET_AREA_0);
        loader_read_camera("0000", CAMERA_AREA_0);
        return;
    case STAGE_EGGMOBILE2:
        /* @hack redundant: shifts the call-address temp back for the cases
         * that follow (see EGGMOBILE1); without it, they move to the other
         * tail and 22 of 858 words differ */
        if (0U) {
        }
        loader_read_prs("b_egm2.PRS", MODULE_AREA);
        loader_read_set("egm2", SET_AREA_0);
        dest = CAMERA_AREA_0;
        camera = "0000";
    /* @hack redundant: a label nothing jumps to, which keeps EGGMOBILE1's case
     * ending in its own copy of this case's last three instructions (0x8c0a2dbc
     * to 0x8c0a2dc0). without it, SHC has that case branch to this one's, and
     * 501 of 827 words differ */
    /* NOLINTNEXTLINE(clang-diagnostic-unused-label) */
    eggmobile2_camera:
        loader_read_camera(camera, dest);
        return;
    case STAGE_EGGMOBILE3:
        loader_read_prs("b_egm3.PRS", MODULE_AREA);
        loader_read_set("egm3", SET_AREA_0);
        camera = "0000";
        dest = CAMERA_AREA_0;
        goto alife_race_camera;
    case STAGE_EGGMANROBO:
        loader_read_prs("b_robo.PRS", MODULE_AREA);
        loader_read_set("zero", SET_AREA_0);
        dest = CAMERA_AREA_0;
        camera = "0000";
    /* @hack redundant: a label nothing jumps to, which keeps EGGMOBILE1's case
     * ending in its own copy of this case's last three instructions (0x8c0a2dbc
     * to 0x8c0a2dc0). without it, SHC has that case branch to this one's, and
     * 478 of 827 words differ */
    /* NOLINTNEXTLINE(clang-diagnostic-unused-label) */
    eggmanrobo_camera:
        loader_read_camera(camera, dest);
        return;
    case STAGE_E101:
        loader_read_prs("b_e101.PRS", MODULE_AREA);
        loader_read_set("e101", SET_AREA_0);
        dest = CAMERA_AREA_0;
        camera = "0000";
        goto alife_race_camera;
    case STAGE_E101_R:
        loader_read_prs("b_e101_r.PRS", MODULE_AREA);
        loader_read_set("e101r", SET_AREA_0);
        dest = CAMERA_AREA_0;
        camera = "0000";
    e101_r_camera:
        loader_read_camera(camera, dest);
        return;
    case STAGE_STATION_SQUARE:
    case STAGE_STATION_SQUARE_2:
    case STAGE_STATION_SQUARE_3:
        loader_read_prs("adv00.PRS", MODULE_AREA);
        loader_read_set("SS00", SET_AREA_0);
        loader_read_set("SS01", SET_AREA_1);
        loader_read_set("SS02", SET_AREA_2);
        loader_read_set("SS03", SET_AREA_3);
        loader_read_set("SS04", SET_AREA_4);
        loader_read_set("SS05", SET_AREA_5);
        loader_read_camera("SS00", CAMERA_AREA_0);
        loader_read_camera("SS01", CAMERA_AREA_1);
        loader_read_camera("SS02", CAMERA_AREA_2);
        loader_read_camera("SS03", CAMERA_AREA_3);
        loader_read_camera("SS04", CAMERA_AREA_4);
        dest = CAMERA_AREA_5;
        camera = "SS05";
        goto alife_race_camera;
    case STAGE_EGG_CARRIER:
        loader_read_prs("adv01obj.PRS", MODULE_AREA);
        loader_read_prs("adv0100.PRS", FIELD_AREA);
        loader_read_set("EC00", SET_AREA_0);
        loader_read_set("EC01", SET_AREA_1);
        loader_read_set("EC02", SET_AREA_2);
        loader_read_set("EC03", SET_AREA_3);
        loader_read_set("EC04", SET_AREA_4);
        loader_read_set("EC05", SET_AREA_5);
        loader_read_camera("EC00", CAMERA_AREA_0);
        loader_read_camera("EC01", CAMERA_AREA_1);
        loader_read_camera("EC02", CAMERA_AREA_2);
        loader_read_camera("EC03", CAMERA_AREA_3);
        loader_read_camera("EC04", CAMERA_AREA_4);
        loader_read_camera("EC05", CAMERA_AREA_5);
        return;
    case STAGE_EGG_CARRIER_INSIDE:
        loader_read_prs("adv01obj.PRS", MODULE_AREA);
        loader_read_prs("adv0130.PRS", FIELD_AREA);
        loader_read_set("EC30", SET_AREA_0);
        loader_read_set("EC31", SET_AREA_1);
        loader_read_set("EC32", SET_AREA_2);
        loader_read_set("EC33", SET_AREA_3);
        loader_read_set("EC34", SET_AREA_4);
        loader_read_set("EC35", SET_AREA_5);
        loader_read_camera("EC30", CAMERA_AREA_0);
        loader_read_camera("EC31", CAMERA_AREA_1);
        loader_read_camera("EC32", CAMERA_AREA_2);
        loader_read_camera("EC33", CAMERA_AREA_3);
        loader_read_camera("EC34", CAMERA_AREA_4);
        dest = CAMERA_AREA_5;
        camera = "EC35";
        goto alife_race_camera;
    case STAGE_MYSTIC_RUINS:
        loader_read_prs("adv02.PRS", MODULE_AREA);
        loader_read_set("MR00", SET_AREA_0);
        loader_read_set("MR01", SET_AREA_1);
        loader_read_set("MR02", SET_AREA_2);
        loader_read_set("MR03", SET_AREA_3);
        loader_read_camera("MR00", CAMERA_AREA_0);
        loader_read_camera("MR01", CAMERA_AREA_1);
        loader_read_camera("MR02", CAMERA_AREA_2);
        loader_read_camera("MR03", CAMERA_AREA_3);
        /* @hack redundant: result, set to the fog read's result and never
         * read, which keeps the read a BSR that returns here (0x8c0a3062).
         * with the result dropped, SHC makes the read a jump, the code runs
         * 32 bytes short, and 96 of 827 words differ */
        result = loader_read("FOG_MR02.bin", CAMERA_AREA_5);
        return;
    case STAGE_PAST:
        loader_read_prs("adv03.PRS", MODULE_AREA);
        loader_read_set("Past00", SET_AREA_0);
        loader_read_set("Past01", SET_AREA_1);
        loader_read_set("Past02", SET_AREA_2);
        loader_read_camera("Past00", CAMERA_AREA_0);
        loader_read_camera("Past01", CAMERA_AREA_1);
        loader_read_camera("Past02", CAMERA_AREA_2);
        loader_read_prs("TIKAL_PROG.PRS", TIKAL_AREA);
        return;
    case STAGE_CART:
        loader_read_prs("minicart.PRS", MODULE_AREA);
        loader_read_set("MCart00", SET_AREA_0);
        loader_read_set("MCart01", SET_AREA_1);
        loader_read_set("MCart02", SET_AREA_2);
        loader_read_set("MCart03", SET_AREA_3);
        loader_read_set("MCart04", SET_AREA_4);
        loader_read_set("MCart05", SET_AREA_5);
        loader_read_camera("MCart00", CAMERA_AREA_0);
        loader_read_camera("MCart01", CAMERA_AREA_1);
        loader_read_camera("MCart02", CAMERA_AREA_2);
        loader_read_camera("MCart03", CAMERA_AREA_3);
        loader_read_camera("MCart04", CAMERA_AREA_4);
        dest = CAMERA_AREA_5;
        camera = "MCart05";
        goto alife_mr_camera;
    case STAGE_SHOOTING1:
        loader_read_prs("shooting.PRS", MODULE_AREA);
        loader_read_prs("shtpath1.PRS", EXTRA_AREA);
        loader_read_set("Sht1", SET_AREA_0);
        loader_read_camera("Sht1", CAMERA_AREA_0);
        return;
    case STAGE_SHOOTING2:
        loader_read_prs("shooting.PRS", MODULE_AREA);
        loader_read_prs("shtpath2.PRS", EXTRA_AREA);
        loader_read_set("Sht2", SET_AREA_0);
        dest = CAMERA_AREA_0;
        camera = "Sht2";
        goto alife_mr_camera;
    case STAGE_SUNABOARD:
        loader_read_prs("sboard.PRS", MODULE_AREA);
        if (get_character() == CHARACTER_SONIC ||
            get_character() == CHARACTER_TAILS) {
            loader_read_prs("s_sbmot.PRS", SONIC_BOARD_AREA);
            loader_read_prs("m_sbmot.PRS", TAILS_BOARD_AREA);
        }
        loader_read_set("SBoard00", SET_AREA_0);
        loader_read_set("SBoard01", SET_AREA_1);
        loader_read_camera("SBoard00", CAMERA_AREA_0);
        loader_read_camera("SBoard01", CAMERA_AREA_1);
        break;
    case STAGE_ALIFE_SS:
        loader_read_prs("al_main.PRS", MODULE_AREA);
        if (text_language == TEXT_JAPANESE) {
            loader_read_prs(SAMP_LCD_JAPANESE, SET_AREA_1);
        } else {
            loader_read_prs("samp_lcd.PRS", SET_AREA_1);
        }
        loader_read_prs("al_garden00.PRS", EXTRA_AREA);
        loader_read_set("Garden00", SET_AREA_0);
        loader_read_camera("Garden00", CAMERA_AREA_0);
        break;
    case STAGE_ALIFE_EG:
        loader_read_prs("al_main.PRS", MODULE_AREA);
        if (text_language == TEXT_JAPANESE) {
            loader_read_prs(SAMP_LCD_JAPANESE, SET_AREA_1);
        } else {
            loader_read_prs("samp_lcd.PRS", SET_AREA_1);
        }
        loader_read_prs("al_garden01.PRS", EXTRA_AREA);
        loader_read_set("Garden01", SET_AREA_0);
        loader_read_camera("Garden01", CAMERA_AREA_0);
        break;
    case STAGE_ALIFE_MR:
        loader_read_prs("al_main.PRS", MODULE_AREA);
        if (text_language == TEXT_JAPANESE) {
            loader_read_prs(SAMP_LCD_JAPANESE, SET_AREA_1);
        } else {
            loader_read_prs("samp_lcd.PRS", SET_AREA_1);
        }
        loader_read_prs("al_garden02.PRS", EXTRA_AREA);
        loader_read_set("Garden02", SET_AREA_0);
        dest = CAMERA_AREA_0;
        camera = "Garden02";
    alife_mr_camera:
        loader_read_camera(camera, dest);
        break;
    case STAGE_ALIFE_RACE:
        loader_read_prs("al_main.PRS", MODULE_AREA);
        loader_read_prs("al_race.PRS", EXTRA_AREA);
        loader_read_set("AL_Race00", SET_AREA_0);
        loader_read_set("AL_Race01", SET_AREA_1);
        loader_read_camera("AL_Race00", CAMERA_AREA_0);
        dest = CAMERA_AREA_1;
        camera = "AL_Race01";
    alife_race_camera:
        loader_read_camera(camera, dest);
        return;
    default:
        for (;;) {
        }
    }
}
#endif

void loader_read_character_motions(int character)
{
    switch (character) {
    case CHARACTER_SONIC:
    case CHARACTER_TAILS:
        loader_read_prs("s_mot.PRS", MOTION_AREA);
        break;
    case CHARACTER_BIG:
        loader_read_prs("b_mot.PRS", MOTION_AREA);
        break;
    case CHARACTER_AMY:
        loader_read_prs("a_mot.PRS", MOTION_AREA);
        break;
    case CHARACTER_KNUCKLES:
        loader_read_prs("k_mot.PRS", MOTION_AREA);
        break;
    case CHARACTER_E102:
        loader_read_prs("e_mot.PRS", MOTION_AREA);
        break;
    default:
        for (;;) {
        }
    }
}

#ifdef NONMATCHING
#undef loader_read_prs
#undef loader_read
#endif

void *loader_read_alloc(char *name, int result)
{
    int size;
    void *memory;
    char *file;

    if ((size = loader_file_size(name)) == -1) {
        return NULL;
    }
    /* @bug memory: memory holds size bytes, rounded up to the heap's 32-byte
     * unit, but loader_read reads whole sectors into it. where size isn't a
     * multiple of SECTOR_SIZE, the read writes up to 2016 bytes past the
     * block. the malloc is the JSR at 0x8c0a343e */
#ifdef NONMATCHING
    /* repairs the overrun the tag names: this side's block holds the whole
     * sectors */
    if ((memory = malloc(SECTORS(size) * SECTOR_SIZE)) == NULL) {
#else
    if ((memory = malloc(size)) == NULL) {
#endif
        return NULL;
    }
    /* @hack spelling: name passed through file, a copy, which SHC loads
     * ahead of the BSR (MOV.L @R15,R4 at 0x8c0a3448); passed straight, it
     * loads in the slot, and 2 of 33 words differ */
    file = name;
    result = loader_read(file, memory);
    /* @hack spelling: the result tested by a switch of one case and a default
     * (CMP/EQ #-1,R0 at 0x8c0a344e); as an if, 2 of 33 words differ */
    switch (result) {
    case -1:
#if REGION <= REGION_JAPAN
        free(memory);
#else
        syFree(memory);
#endif
        return NULL;
    default:
        return memory;
    }
}

void loader_free(void *memory)
{
#if REGION <= REGION_JAPAN
    free(memory);
#else
    syFree(memory);
#endif
}

int loader_read_file(char *name, void *dest)
{
    return loader_read(name, dest);
}

int loader_read_prs(char *name, void *dest)
{
    int result;

    result = loader_read(name, WORK_AREA);
    if (result >= 0) {
#ifdef NONMATCHING
        /* the instruction cache fills from RAM, but the operand cache copies
         * back, holding the decoder's stores until their lines are written
         * back. so the decoded bytes go back to RAM before syCacheICI, and
         * code in dest runs as decoded */
        syCacheOCWB(dest, prs_decompress(WORK_AREA, dest));
#else
        prs_decompress(WORK_AREA, dest);
#endif
    }
    syCacheICI();
    return result;
}

int loader_file_size(char *name)
{
    Sint32 size;

    loader_file = gdFsOpen(name, NULL);
    if (loader_file == NULL) {
        return -1;
    }
    if (!gdFsGetFileSize(loader_file, &size)) {
        size = -1;
    }
    gdFsClose(loader_file);
    return size;
}

void read_queue_init(void)
{
    int i;

    read_queue_current = 0;
    for (i = 0; i < READ_QUEUE_SIZE; i++) {
        read_queue[i].state = READ_FREE;
    }
}

int read_queue_selected_slot(void)
{
    return read_queue_current;
}

Bool read_queue_add(char *name, void *dest)
{
    Bool added = FALSE;
    int i;

    for (i = 0; i < READ_QUEUE_SIZE; i++) {
        if (read_queue[i].state == READ_FREE) {
            added = TRUE;
            read_queue[i].state = READ_WAITING;
            read_queue[i].dest = dest;
            strcpy(read_queue[i].name, name);
            break;
        }
    }
    return added;
}

void read_queue_cancel(void)
{
    int i;

    for (i = 0; i < READ_QUEUE_SIZE; i++) {
        read_queue[i].state = READ_FREE;
    }
    if (read_queue_current != 0) {
        gdFsClose(read_queue_file);
    }
    read_queue_current = 0;
}

void read_queue_serve(void)
{
    Sint32 status;
    int i;
    Sint32 size;
    /* @hack redundant: 32 bytes of frame that no code reads, of a type unknown,
     * declared as a char[32]. the image's ADD #-36,R15 reserves them
     * (0x8c0a3670); without them, 2 of 175 words differ */
    char unused[32];
    int part;

    if (read_queue_current != 0) {
        status = gdFsGetStat(read_queue_file);
        if (status == GDD_STAT_READ) {
            return;
        }
        if (status == GDD_STAT_ERR) {
            gdFsClose(read_queue_file);
            read_queue_file =
                gdFsOpen(read_queue[read_queue_current - 1].name, NULL);
            if (read_queue_file == NULL) {
                return;
            }
            gdFsGetFileSize(read_queue_file, &size);
            if (size % SECTOR_SIZE != 0) {
                part = 1;
            } else {
                part = 0;
            }
            size = part + (size / SECTOR_SIZE);
            gdFsReqRd32(read_queue_file, size,
                        read_queue[read_queue_current - 1].dest);
            read_queue[read_queue_current - 1].state = READ_READING;
            return;
        } else {
            gdFsClose(read_queue_file);
            read_queue[read_queue_current - 1].state = READ_FREE;
            read_queue_current = 0;
        }
    }
    for (i = 0; i < READ_QUEUE_SIZE; i++) {
        if (read_queue[i].state == READ_WAITING) {
            read_queue_current = i + 1;
            read_queue_file =
                gdFsOpen(read_queue[read_queue_current - 1].name, NULL);
            if (read_queue_file == NULL) {
                return;
            }
            gdFsGetFileSize(read_queue_file, &size);
            if (size % SECTOR_SIZE != 0) {
                part = 1;
            } else {
                part = 0;
            }
            size = part + (size / SECTOR_SIZE);
            gdFsReqRd32(read_queue_file, size,
                        read_queue[read_queue_current - 1].dest);
            read_queue[read_queue_current - 1].state = READ_READING;
            break;
        }
    }
}
