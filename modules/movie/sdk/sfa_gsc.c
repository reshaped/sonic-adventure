/* SFA, the ADX library's streams for Sofdec, in two members: here, the
 * middleware's GSC calls, by which the player reads its file into its joint,
 * served by ADX's own disc streams (ADXSTM); sfa_lib.c holds SFA's banner and
 * its init count. US 1.005 links them where Japan 1.007 links GSC (gsc_gl.c
 * and the rest). the calls that set up, tune or end GSC do nothing here */
#include <sg_xpt.h>
#include <sj.h>
#include <sofdec.h>

#include "movie/sdk/gsc.h"

/* adx_stms.c's, which sofdec.h doesn't declare */
ADXSTM ADXSTM_OpenFname(char *fname, SJ sj);
Sint32 ADXSTM_SetReqRdSize(ADXSTM stm, Sint32 maxsct);

/* mwsfd.c's, which gsc.h doesn't declare */
Sint32 mwGscInitStatic(void);
Bool mwGscIsFsStatErr(struct gsc_stream *hn);

Sint32 mwGscInit(Sint32 nhn, void *work)
{
    return 0;
}

Sint32 mwGscInitStatic(void)
{
    return 0;
}

Sint32 mwGscReset(void)
{
    return 0;
}

Sint32 mwGscFinish(void)
{
    return 0;
}

struct gsc_stream *mwGscOpenFname(char *fname, SJ sj)
{
    return ADXSTM_OpenFname(fname, sj);
}

Sint32 mwGscClose(struct gsc_stream *hn)
{
    ADXSTM_Close(hn);
    return 0;
}

Sint32 mwGscSetRdSct(struct gsc_stream *hn, Sint32 nsct)
{
    ADXSTM stm;

    /* the stream in a local of its own, which SHC stores to the frame and
     * never reads (0x8ced0968) */
    stm = hn;
    ADXSTM_SetReqRdSize(stm, nsct);
    return 0;
}

Sint32 mwGscSetTrSct(struct gsc_stream *hn, Sint32 nsct)
{
    return 0;
}

Sint32 mwGscStart(struct gsc_stream *hn)
{
    ADXSTM_Start(hn);
    return 0;
}

Sint32 mwGscStop(struct gsc_stream *hn)
{
    ADXSTM_Stop(hn);
    return 0;
}

Sint32 mwGscGetStat(struct gsc_stream *hn, Sint32 *stat)
{
    *stat = ADXSTM_GetStat(hn);
    return 0;
}

Bool mwGscIsFsStatErr(struct gsc_stream *hn)
{
    if (ADXSTM_GetStat(hn) == ADXSTM_STAT_ERROR) {
        return TRUE;
    }
    return FALSE;
}

void mwGscExecServer(void)
{
    ADXSTM_ExecServer();
}
