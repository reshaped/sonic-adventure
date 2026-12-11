#if REGION <= REGION_JAPAN
/* GD file system calls through the overlay library interface */
#else
/* GD file system calls through the library's interface */
#endif
#include <sg_ov.h>
#include <sg_xpt.h>
#include <shinobi.h>

#include "shinobi/gdfs.h"

#if REGION <= REGION_JAPAN
static const UUID gdfs_lid = GDFS_LID;
static OVLIB gdfs_ovl = NULL;
#else
/* the library's ID, which US 1.005's member keeps in its constants though
 * no call opens the library by it */
/* NOLINTNEXTLINE(clang-diagnostic-unused-const-variable) */
static const UUID gdfs_lid = GDFS_LID;
/* the interface the calls go through, or NULL before gdFsInitOvl and after
 * gdFsFinish */
#endif
static const struct gdfs_lif *gdfs_i = NULL;

Sint32 gdFsReadW(Sint32 fad, Sint32 nsct, void *buf)
{
    if (gdfs_i != NULL) {
        return gdfs_i->ReadW(fad, nsct, buf);
    }
    return 0;
}

Sint32 gdFsSetGlobalErr(Sint32 err)
{
    if (gdfs_i != NULL) {
        return gdfs_i->SetGlobalErr(err);
    }
    return 0;
}

Sint32 gdFsGetGlobalErr(void)
{
    if (gdfs_i != NULL) {
        return gdfs_i->GetGlobalErr();
    }
    return 0;
}

#if REGION <= REGION_JAPAN
Sint32 gdFsInitOvl(Sint32 max_open, void *gdfs_work, Sint32 max_dirent,
                   void *dirbuf)
{
    Sint32 err;

    if (gdfs_ovl == NULL) {
        /* @hack spelling: the open's result is assigned in the test. SHC tests
         * it in R0 (TST R0,R0 at 0x8c61aa22), and stores it in the branch's
         * delay slot. assigned first, it is copied to R2 to be tested, the
         * function is 2 bytes longer, and 26 of 40 words differ */
        if ((gdfs_ovl = ovLibOpen((UUID *)&gdfs_lid)) == NULL) {
            return GDD_ERR_LIBOV;
        }
        gdfs_i = (const struct gdfs_lif *)ovLibGetLibIf(gdfs_ovl);
    }
    /* @hack spelling: Init's result goes through err, which makes the call a
     * JSR (0x8c61aa48). returned straight, SHC jumps to Init, the function
     * is 6 bytes longer, and 12 of 40 words differ */
    err = gdfs_i->Init(max_open, gdfs_work, max_dirent, dirbuf);
    return err;
}
#else
Sint32 gdFsInitOvl(Sint32 max_open, void *gdfs_work, Sint32 max_dirent,
                   void *dirbuf)
{
    Sint32 err;

    gdfs_i = &gdg_fs_lif_tbl;
    /* @hack spelling: Init's result goes through err, where returning the
     * call would do (as SA2's source) */
    err = gdfs_i->Init(max_open, gdfs_work, max_dirent, dirbuf, gdfs_i);
    return err;
}
#endif

Sint32 gdFsReinit(void)
{
    if (gdfs_i != NULL) {
        return gdfs_i->Reinit();
    }
    return GDD_ERR_INIT;
}

#if REGION <= REGION_JAPAN
void gdFsFinish(void)
{
    if (gdfs_ovl != NULL) {
        gdfs_i->Finish();
        ovLibClose((UUID *)&gdfs_lid);
        gdfs_ovl = NULL;
        gdfs_i = NULL;
    }
}
#else
void gdFsFinish(void)
{
    if (gdfs_i != NULL) {
        gdfs_i->Finish();
        gdfs_i = NULL;
    }
}
#endif

GDFS gdFsCreateHn(GDFS gdfs, Sint32 fid, Sint32 fad, Sint32 fsize)
{
    if (gdfs_i != NULL) {
        return gdfs_i->CreateHn(gdfs, fid, fad, fsize);
    }
    return NULL;
}

Sint32 gdFsLoadDir(const char *dirname, GDFS_DIRREC gf_dirrec)
{
    if (gdfs_i != NULL) {
        return gdfs_i->LoadDir(dirname, gf_dirrec);
    }
    return 0;
}

Sint32 gdFsLoadDirFast(const char *dirname, GDFS_DIRREC gf_dirrec)
{
    if (gdfs_i != NULL) {
        return gdfs_i->LoadDirFast(dirname, gf_dirrec);
    }
    return 0;
}

Sint32 gdFsSetDir(GDFS_DIRREC gf_dirrec)
{
    if (gdfs_i != NULL) {
        return gdfs_i->SetDir(gf_dirrec);
    }
    return 0;
}

Sint32 gdFsGetDirInfo(const char *name, GDFS_DIRINFO *dirinfo)
{
    if (gdfs_i != NULL) {
        return gdfs_i->GetDirInfo(name, dirinfo);
    }
    return 0;
}

GDFS gdFsOpen(const char *fname, GDFS_DIRREC gf_dirrec)
{
    if (gdfs_i != NULL) {
        return gdfs_i->Open(fname, gf_dirrec);
    }
    return NULL;
}

GDFS gdFsOpenFast(const char *fname, GDFS_DIRREC gf_dirrec)
{
    if (gdfs_i != NULL) {
        return gdfs_i->OpenFast(fname, gf_dirrec);
    }
    return NULL;
}

GDFS gdFsOpenRange(Sint32 stsct, Sint32 nsct)
{
    if (gdfs_i != NULL) {
        return gdfs_i->OpenRange(stsct, nsct);
    }
    return NULL;
}

GDFS gdFsGetWorkHn(void)
{
    if (gdfs_i != NULL) {
        return gdfs_i->GetWorkHn();
    }
    return NULL;
}

GDFS gdFsGetSysHn(void)
{
    if (gdfs_i != NULL) {
        return gdfs_i->GetSysHn();
    }
    return NULL;
}

void gdFsExecServer(void)
{
    if (gdfs_i != NULL) {
        gdfs_i->ExecServer();
    }
}

void gdFsEntryErrFuncAll(GDFS_ERRFUNC erfunc, void *obj)
{
    if (gdfs_i != NULL) {
        gdfs_i->EntryErrFuncAll(erfunc, obj);
    }
}

Sint32 gdFsGetToc(Sint32 type, void *buf)
{
    if (gdfs_i != NULL) {
        return gdfs_i->GetToc(type, buf);
    }
    return 0;
}

Sint32 gdFsGetDrvStat(void)
{
    if (gdfs_i != NULL) {
        return gdfs_i->GetDrvStat();
    }
    return 0;
}

Sint32 gdFsReqDrvStat(void)
{
    if (gdfs_i != NULL) {
        return gdfs_i->ReqDrvStat();
    }
    return 0;
}

Sint32 gdFsDaPlay(Sint32 st_track, Sint32 end_track, Sint32 reptime)
{
    if (gdfs_i != NULL) {
        return gdfs_i->DaPlay(st_track, end_track, reptime);
    }
    return 0;
}

Sint32 gdFsDaPlaySct(Sint32 st_sct, Sint32 end_sct, Sint32 reptime)
{
    if (gdfs_i != NULL) {
        return gdfs_i->DaPlaySct(st_sct, end_sct, reptime);
    }
    return 0;
}

Sint32 gdFsDaStop(void)
{
    if (gdfs_i != NULL) {
        return gdfs_i->DaStop();
    }
    return 0;
}

Sint32 gdFsDaPause(void)
{
    if (gdfs_i != NULL) {
        return gdfs_i->DaPause();
    }
    return 0;
}

Sint32 gdFsDaRelease(Sint32 reptime)
{
    if (gdfs_i != NULL) {
        return gdfs_i->DaRelease(reptime);
    }
    return 0;
}

Sint32 gdFsDaGetInfo(GDFS_DAINFO *dainfo)
{
    if (gdfs_i != NULL) {
        return gdfs_i->DaGetInfo(dainfo);
    }
    return 0;
}

Bool gdFsIsTrayOpen(void)
{
    if (gdfs_i != NULL) {
        return gdfs_i->IsTrayOpen();
    }
    return FALSE;
}
