/* VMS file system card reads and writes, with retries. each call reports one
 * progress step of its drive's command. each failed try adds a step to
 * progress_max, the command's total */
#include <sg_xpt.h>
#include <shinobi.h>
#include <vmsfs.h>

#if REGION <= REGION_JAPAN
/* the retries after a failed call; -1 retries until the call succeeds */
Sint32 _vmsfs_retryCount;
#else
/* what vmsio returns when the card in the drive changed */
#define VMSIO_CHANGED ((Sint32)0xffffff30)

/* the member exports these data, though no header of the SDK declares
 * them */
/* NOLINTBEGIN(misc-use-internal-linkage) */
/* where set, a try that finds the card changed ends its call with
 * BUD_ERR_NO_DISK */
const Sint32 _vmsfs_strictCheck = 1;
/* the retries after a failed call; -1 retries until the call succeeds */
Sint32 _vmsfs_retryCount;
/* NOLINTEND(misc-use-internal-linkage) */
#endif

Sint32 vmsfs_setretry(Sint32 count)
{
    return _vmsfs_retryCount = count;
}

#if REGION <= REGION_JAPAN
Sint32 vmsfs_mediainfo_retry(Sint32 drive, struct vmsfs_media *media)
{
    Sint32 left = _vmsfs_retryCount;
    Sint32 err;
    /* @hack spelling: the drive and its command through locals set after
     * the tries, which keeps the command's address at @R15 (MOV.L R2,@R15
     * at 0x8c11dd26); used in place, 19 of 76 words differ */
    struct vmsfs_drive *vms_drive;
    struct vmsfs_command *command;

    for (;;) {
        err = vmsio_get_media_info(drive, media);
        if (err == BUD_ERR_OK) {
            break;
        }
        /* @hack spelling: the sum spelled out, which keeps the drive's
         * address in R12 and vmsio_get_media_info's in R11 (0x8c11dcdc,
         * 0x8c11dce8); as ++, the two trade and 9 of 76 words differ */
        buVmsDrive[drive].progress_max = buVmsDrive[drive].progress_max + 1;
        if (left-- == 0 && _vmsfs_retryCount != -1) {
            break;
        }
    }
    vms_drive = &buVmsDrive[drive];
    command = &buVmsCmd[drive];
    vmsfs_c_progress(drive, command->op, vms_drive->progress++,
                     vms_drive->progress_max);
    switch (err) {
    case BUD_ERR_OK:
        return BUD_ERR_OK;
    case (Sint32)BUD_ERR_NO_DISK:
        return BUD_ERR_NO_DISK;
    default:
        return BUD_ERR_GENERIC;
    }
}
#else
Sint32 vmsfs_mediainfo_retry(Sint32 drive, struct vmsfs_media *media)
{
    Sint32 err;
    Sint32 left;
    struct vmsfs_drive *vms_drive;
    struct vmsfs_command *command;

    left = _vmsfs_retryCount;
    do {
        err = vmsio_get_media_info(drive, media);
        if (err == BUD_ERR_OK) {
            break;
        }
        /* @hack spelling: two ifs, which hoists VMSIO_CHANGED into R11
         * before the loop (MOV.W at 0x8c64755e); as one && test, the
         * constant is loaded in the loop and the registers shift */
        if (_vmsfs_strictCheck) {
            if (err == VMSIO_CHANGED) {
                return BUD_ERR_NO_DISK;
            }
        }
        vms_drive = &buVmsDrive[drive];
        vms_drive->progress_max++;
    } while (left-- != 0 || _vmsfs_retryCount == -1);
    vms_drive = &buVmsDrive[drive];
    command = &buVmsCmd[drive];
    vmsfs_c_progress(drive, command->op, vms_drive->progress++,
                     vms_drive->progress_max);
    switch (err) {
    case BUD_ERR_OK:
        return BUD_ERR_OK;
    case (Sint32)BUD_ERR_NO_DISK:
        return BUD_ERR_NO_DISK;
    default:
        return BUD_ERR_GENERIC;
    }
}
#endif

#if REGION <= REGION_JAPAN
Sint32 vmsfs_read_retry(Sint32 drive, Sint32 block, void *buf)
{
    Sint32 left = _vmsfs_retryCount;
    Sint32 err;
    /* @hack spelling: the drive and its command through locals set after
     * the tries, which keeps the command's address at @R15 (MOV.L R2,@R15
     * at 0x8c11ddde); used in place, 19 of 78 words differ */
    struct vmsfs_drive *vms_drive;
    struct vmsfs_command *command;

    for (;;) {
        err = vmsio_block_read(drive, block, buf);
        if (err == BUD_ERR_OK) {
            break;
        }
        /* @hack spelling: the sum spelled out, which keeps the drive's
         * address in R12 (MOV.W at 0x8c11dd90); as ++, it takes R10, and 16
         * of 78 words differ */
        buVmsDrive[drive].progress_max = buVmsDrive[drive].progress_max + 1;
        if (left-- == 0 && _vmsfs_retryCount != -1) {
            break;
        }
    }
    vms_drive = &buVmsDrive[drive];
    command = &buVmsCmd[drive];
    vmsfs_c_progress(drive, command->op, vms_drive->progress++,
                     vms_drive->progress_max);
    switch (err) {
    case BUD_ERR_OK:
        return BUD_ERR_OK;
    case (Sint32)BUD_ERR_NO_DISK:
        return BUD_ERR_NO_DISK;
    default:
        return BUD_ERR_GENERIC;
    }
}
#else
Sint32 vmsfs_read_retry(Sint32 drive, Sint32 block, void *buf)
{
    Sint32 err;
    Sint32 left;
    struct vmsfs_drive *vms_drive;
    struct vmsfs_command *command;

    left = _vmsfs_retryCount;
    do {
        err = vmsio_block_read(drive, block, buf);
        if (err == BUD_ERR_OK) {
            break;
        }
        if (_vmsfs_strictCheck) {
            if (err == VMSIO_CHANGED) {
                return BUD_ERR_NO_DISK;
            }
        }
        vms_drive = &buVmsDrive[drive];
        vms_drive->progress_max++;
    } while (left-- != 0 || _vmsfs_retryCount == -1);
    vms_drive = &buVmsDrive[drive];
    command = &buVmsCmd[drive];
    vmsfs_c_progress(drive, command->op, vms_drive->progress++,
                     vms_drive->progress_max);
    switch (err) {
    case BUD_ERR_OK:
        return BUD_ERR_OK;
    case (Sint32)BUD_ERR_NO_DISK:
        return BUD_ERR_NO_DISK;
    default:
        return BUD_ERR_GENERIC;
    }
}
#endif

Sint32 vmsfs_write_retry(Sint32 drive, Sint32 block, const void *buf)
{
#if REGION <= REGION_JAPAN
    Sint32 left = _vmsfs_retryCount;
    Sint32 err;
    /* @hack spelling: the drive and its command through locals set after
     * the tries, which keeps the command's address at @R15 (MOV.L R2,@R15
     * at 0x8c11de96); used in place, 19 of 84 words differ */
#else
    Sint32 err;
    Sint32 left;
#endif
    struct vmsfs_drive *vms_drive;
    struct vmsfs_command *command;

#if REGION <= REGION_JAPAN
    for (;;) {
        err = vmsio_block_write(drive, block, buf);
        if (err == BUD_ERR_OK) {
            break;
        }
        /* @hack spelling: the sum spelled out, which keeps the drive's
         * address in R12 (MOV.W at 0x8c11de48); as ++, it takes R10, and 16
         * of 84 words differ */
        buVmsDrive[drive].progress_max = buVmsDrive[drive].progress_max + 1;
        if (left-- == 0 && _vmsfs_retryCount != -1) {
            break;
        }
    }
#else
    left = _vmsfs_retryCount;
    do {
        err = vmsio_block_write(drive, block, buf);
        if (err == BUD_ERR_OK) {
            break;
        }
        if (_vmsfs_strictCheck) {
            if (err == VMSIO_CHANGED) {
                return BUD_ERR_NO_DISK;
            }
        }
        vms_drive = &buVmsDrive[drive];
        vms_drive->progress_max++;
    } while (left-- != 0 || _vmsfs_retryCount == -1);
#endif
    vms_drive = &buVmsDrive[drive];
    command = &buVmsCmd[drive];
    vmsfs_c_progress(drive, command->op, vms_drive->progress++,
                     vms_drive->progress_max);
    switch (err) {
    case BUD_ERR_OK:
        return BUD_ERR_OK;
    case (Sint32)BUD_ERR_NO_DISK:
        return BUD_ERR_NO_DISK;
    case (Sint32)BUD_ERR_WRITE_ERROR:
        return BUD_ERR_WRITE_ERROR;
    default:
        return BUD_ERR_GENERIC;
    }
}
