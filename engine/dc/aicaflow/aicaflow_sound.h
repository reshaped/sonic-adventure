/* AICAflow in place of the SDK's sound library, where dc.mk's AICAFLOW
 * builds the game with AICAFLOW_SOUND.
 *
 * AICAflow owns the sound processor: the SDK's driver never starts. ADX's
 * music and voices go out through AICAflow's streams, by the sound ports in
 * mw_afx.c, which stand in for sdk/sofdec/mw_sdcs.c's. the game's calls of
 * the SDK's sound library go to the stand-ins in aicaflow_sound.c, by the
 * names below, in each file that includes this header after shinobi.h */
#ifndef AICAFLOW_SOUND_H
#define AICAFLOW_SOUND_H

#include <sg_xpt.h>
#include <shinobi.h>

/* what the replacement has counted */
struct afx_mw_counts {
    Sint32 init; /* afx_init's result, or the layer's */
    Uint32 init_ms; /* how long AICAflow took to start */
    Uint32 opens; /* streams opened */
    Uint32 starts; /* streams started */
    Uint32 refused; /* stream calls that failed */
    Uint32 skips; /* writes not where the renderer's last one ended */
    /* frames of the renderer's rings the streams went past: what lay
     * between its last write and the play position it moved on to */
    Uint32 gap_frames;
    Uint32 underruns; /* times a stream played past its data */
    Uint32 underruns_early; /* those of them soon after the stream's start */
    Uint32 uploads; /* program banks uploaded to sound memory */
    Uint32 upload_failures; /* program banks that found no room or failed */
};
extern struct afx_mw_counts afx_mw_counts;

/* the sound ports' part of aicaflow_sound_frame */
void afx_mw_server(void);
/* the main loop's part, once a frame, outside any interrupt: AICAflow's
 * reports, and the streams' starts, stops, levels and staged data */
void aicaflow_sound_frame(void);
/* the main loop's part after the game has sent its sound queue: the
 * effects' starts, patches and stops (sfx.h) */
void aicaflow_sound_effects(void);

SDE_ERR afx_sdLibInit(void *wrk_ptr, Sint32 mem_blk_handle_max,
                      Sint32 second_host_cmd_max);
SDE_ERR afx_sdDrvInit(SDMEMBLK handle);
SDE_ERR afx_sdSysServer(void);
SDE_ERR afx_sdSysFlushHostCmd(void);
SDE_ERR afx_sdMemBlkCreate(SDMEMBLK *handle);
SDE_ERR afx_sdMemBlkDestroy(SDMEMBLK handle);
SDE_ERR afx_sdMemBlkSetPrm(SDMEMBLK handle, const void *src_blk_ptr,
                           const Sint32 src_blk_sz,
                           const SD_MEMBLK_CALLBACK_FUNC callback_func,
                           const void *callback_first_arg);
SDE_ERR afx_sdMemBlkSetTransferMode(SDE_MEMBLK_TRANSFER_MODE transfer_mode);
SDE_ERR afx_sdMultiUnitDownload(SDMEMBLK handle);
SDE_ERR afx_sdBankDownload(SDMEMBLK handle, const SDE_DATA_TYPE bank_type,
                           const Sint8 bank_num);
SDE_ERR afx_sdSndMemAllocateBank(const SDE_DATA_TYPE data_type, int bank_num,
                                 Sint32 allocate_ptr, Sint32 allocate_size);
SDE_ERR afx_sdSndSetSpace(const SDE_SPACE space);
SDE_ERR afx_sdSndSetFxPrg(const Sint8 new_fx_prg_num,
                          const Sint8 new_fx_out_num);
SDE_ERR afx_sdSndSetFxOutPrm(const Sint8 out_num, const Sint8 out_pan,
                             const Sint8 out_lev);
SDE_ERR afx_sdQsndSetPos(const Sint8 *pos);
SDE_ERR afx_sdMidiOpenPort(SDMIDI *handle);
SDE_ERR afx_sdMidiPlay(SDMIDI handle, const Sint8 bank_num,
                       const Sint8 data_num, const Sint8 priority);
SDE_ERR afx_sdMidiStop(SDMIDI handle);
SDE_ERR afx_sdMidiSetMes(SDMIDI handle, SDS_MIDI_MES *midi_mes_ptr,
                         const Uint8 midi_mes, ...);
SDE_ERR afx_sdMidiSendMes(SDMIDI handle, const SDS_MIDI_MES *midi_mes_ptr,
                          const Sint8 priority);
SDE_ERR afx_sdMidiSetVol(SDMIDI handle, const Sint8 vol,
                         const Sint32 fade_time);

#define sdLibInit afx_sdLibInit
#define sdDrvInit afx_sdDrvInit
#define sdSysServer afx_sdSysServer
#define sdSysFlushHostCmd afx_sdSysFlushHostCmd
#define sdMemBlkCreate afx_sdMemBlkCreate
#define sdMemBlkDestroy afx_sdMemBlkDestroy
#define sdMemBlkSetPrm afx_sdMemBlkSetPrm
#define sdMemBlkSetTransferMode afx_sdMemBlkSetTransferMode
#define sdMultiUnitDownload afx_sdMultiUnitDownload
#define sdBankDownload afx_sdBankDownload
#define sdSndMemAllocateBank afx_sdSndMemAllocateBank
#define sdSndSetSpace afx_sdSndSetSpace
#define sdSndSetFxPrg afx_sdSndSetFxPrg
#define sdSndSetFxOutPrm afx_sdSndSetFxOutPrm
#define sdQsndSetPos afx_sdQsndSetPos
#define sdMidiOpenPort afx_sdMidiOpenPort
#define sdMidiPlay afx_sdMidiPlay
#define sdMidiStop afx_sdMidiStop
#define sdMidiSetMes afx_sdMidiSetMes
#define sdMidiSendMes afx_sdMidiSendMes
#define sdMidiSetVol afx_sdMidiSetVol

#endif
