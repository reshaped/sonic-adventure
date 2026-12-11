/* the ADX file system's records, and the calls that clear them */
#include <sg_xpt.h>
#include <sj.h>
#include <sofdec.h>
#include <string.h>

#define ADXF_OBJ_MAX 16
#define ADXF_PART_MAX 256

/* adx_fs.c's open file and partition header, which it reads and writes */
typedef struct adxf_obj {
    Sint8 used;
    Sint8 stat;
    Sint8 sjflag;
    Sint8 rsv;
    ADXSTM stm;
    SJ sj;
    Sint32 fad;
    Sint32 fsize_sct;
    Sint32 fsize_byte;
    Sint32 skpos;
    Sint32 rdstpos;
    Sint32 rqnsct;
    Sint32 rdnsct;
} ADXF_OBJ;
typedef struct adxf_ptinfo ADXF_PTINFO;

ADXF_OBJ adxf_obj[ADXF_OBJ_MAX];
ADXF_PTINFO *adxf_ptinfo[ADXF_PART_MAX];

void ADXF_Init(void)
{
    memset(adxf_obj, 0, sizeof(adxf_obj));
    memset((void *)adxf_ptinfo, 0, sizeof(adxf_ptinfo));
}

void ADXF_Finish(void)
{
    memset((void *)adxf_ptinfo, 0, sizeof(adxf_ptinfo));
    memset(adxf_obj, 0, sizeof(adxf_obj));
}
