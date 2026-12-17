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

#ifdef AICAFLOW_REPORT
/* dc.mk's AICAFLOW_REPORT: what the sound has counted since boot, which a
 * line on kos-tool's console gives every few seconds (aicaflow_sound.c).
 * AFX_COUNT(statement) runs the statement in such a build alone */
#define AFX_COUNT(statement) statement
struct afx_mw_counts {
    Uint32 starts; /* streams started */
    /* frames of the renderer's rings the streams went past: what lay
     * between its last write and the play position it moved on to */
    Uint32 gap_frames;
    Uint32 underruns; /* times a stream played past its data */
    Uint32 underruns_early; /* those of them soon after the stream's start */
    Uint32 attached;
    Uint32 attachment_failures;
    Uint32 retries;
    Uint32 uploads; /* program banks uploaded to sound memory */
    Uint32 upload_failures; /* program banks that found no room or failed */
};
struct afx_sfx_counts {
    Uint32 notes; /* note-ons that started a voice */
    /* note-ons no split took: no bank, program or split for the key */
    Uint32 unplayed;
    Uint32 steals; /* voices stopped to give their channel to a note */
    /* voices that never sounded: AICAflow refused them, and no voice of
     * no higher priority had a channel to give */
    Uint32 dropped;
    Uint32 voices; /* voices that hold a channel or wait for one, now */
    Uint32 voices_most;
    /* splits that can't play: a sample outside its bank, or no flow */
    Uint32 unsupported;
    Uint32 flow_failures;
    Uint32 partial;
    Uint32 bad_splits;
    Uint32 sequences; /* sequences started */
    Uint32 sequence_notes; /* the notes they came to */
};
struct afx_fx_counts {
    Uint32 installs; /* the times AICAflow took the program */
    /* the times it refused it, as where sound memory has no room for the
     * program's delay: the effect is off then, and the next frame that
     * changes a level or a place tries again */
    Uint32 refused;
    Uint32 ms_most; /* the longest an install has held the game */
};
extern struct afx_mw_counts afx_mw_counts;
extern struct afx_sfx_counts afx_sfx_counts;
extern struct afx_fx_counts afx_fx_counts;
#else
#define AFX_COUNT(statement)
#endif

/* the sound ports' part of aicaflow_sound_frame */
void afx_mw_server(void);
Bool aicaflow_sound_ready(void);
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
                         int midi_mes, ...);
SDE_ERR afx_sdMidiSendMes(SDMIDI handle, const SDS_MIDI_MES *midi_mes_ptr,
                          const Sint8 priority);
SDE_ERR afx_sdMidiSetVol(SDMIDI handle, const Sint8 vol,
                         const Sint32 fade_time);

#define sdLibInit afx_sdLibInit
#define sdDrvInit afx_sdDrvInit
#define sdSysServer afx_sdSysServer
#define sdMemBlkCreate afx_sdMemBlkCreate
#define sdMemBlkDestroy afx_sdMemBlkDestroy
#define sdMemBlkSetPrm afx_sdMemBlkSetPrm
#define sdMemBlkSetTransferMode afx_sdMemBlkSetTransferMode
#define sdMultiUnitDownload afx_sdMultiUnitDownload
#define sdBankDownload afx_sdBankDownload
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
