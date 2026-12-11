/* the middleware's sound ports over AICAflow's streams, where dc.mk's
 * AICAFLOW puts AICAflow in place of the SDK's sound library
 * (aicaflow_sound.h). these are mw_snd.h's calls, in place of
 * sdk/sofdec/mw_sdcs.c's, so ADX's music and voices play through afx_stream.
 *
 * the renderer (sdk/sofdec/mw_rna.c) treats a port as one ring per channel
 * of RING_BYTES, in sound memory under mw_sdcs.c. it writes blocks at
 * offsets of its choosing, never across the ring's end, and reads the play
 * position back. a play starts from the ring's offset 0, and the hardware
 * plays the ring round and round, whatever it holds.
 *
 * here each ring is kept in main memory. a play gives the stream what the
 * ring holds from offset 0 to where the renderer last wrote, and from then
 * on each range the renderer writes, once every channel has it. the stream
 * plays on with the sound processor's clock, through an underrun too, so its
 * frames played, modulo the ring, are the play position, as the hardware's
 * were.
 *
 * when the renderer runs dry, the play position passes what it wrote, and it
 * moves on to write at the play position. the hardware had played its ring's
 * old data meanwhile, as the stream has played its own, so what lies between
 * goes nowhere: the stream goes on with the renderer's next write, and the
 * movie's sound stays on its picture's time.
 *
 * the renderer runs in ADX's server, which the main loop calls once a frame
 * (src/main.c), and makes its calls with interrupts masked. the calls that
 * take AICAflow's lock (open, start, stop, close and the levels) may wait
 * for AICAflow's interrupt, so they run in afx_mw_server, from the main
 * loop with interrupts open, while live keeps the renderer off that
 * stream */
#include <engine/dc/aicaflow/aicaflow_sound.h>

#include <aicaflow/stream.h>

#include <machine.h>
#include <mw_snd.h>
#include <sg_xpt.h>
#include <shinobi.h>
#include <string.h>

/* as mw_sdcs.c's: eight ports of one or two channels, and rings of 0x4000
 * bytes of 16-bit samples */
#define PORTS 8
/* an underrun within this many of the server's passes after a stream's
 * start counts as early: the stream ran dry before the renderer had fed it,
 * not at its data's end */
#define EARLY_PASSES 20
#define CHANNELS 2
#define RING_BYTES 0x4000
#define RING_SAMPLES (RING_BYTES / 2)
/* the sound memory offset a channel's ring answers to: mwSndGetBufInfo gives
 * it, and mwSndTrns takes it back with the offset in the ring added */
#define RING_SPACING 0x8000
/* AICAflow's rings: twice the renderer's, so all it has unplayed fits with
 * room to spare */
#define STREAM_FRAMES (2 * RING_SAMPLES)
/* the renderer's volume: 0 is full, and VOL_SILENT, 99.9 dB down, silent */
#define VOL_SILENT 255
#define VOL_TENTHS 999
/* the gain of a volume, in steps of 60 tenths of a decibel */
#define GAIN_STEP 60
/* the renderer's pans run from -15 to 15, and AICAflow's from 0 to 31, with
 * 16 in the centre */
#define PAN_CENTRE 16
#define PAN_RIGHT 31
/* a pan no port has, so that the first pass sets the stream's */
#define PAN_UNSET 0x100

struct MwSnd {
    /* TRUE from mwSndOpenPort until afx_mw_server has cleaned up after
     * mwSndClosePort */
    Bool used;
    /* mwSndClosePort's, for afx_mw_server */
    volatile Bool closed;
    Sint32 max_chan;
    Sint32 num_chan;
    Sint32 sfreq;
    Sint32 vol;
    Sint32 pan[CHANNELS];
    /* each channel's ring, from syMalloc */
    Sint16 *ring[CHANNELS];
    /* where each channel's last write ended, from 1 to RING_SAMPLES, or 0
     * before any: the next play's data runs from 0 to there */
    Sint32 end[CHANNELS];
    /* while playing: the samples from the play's start that each channel
     * has, and that have gone to the stream */
    Sint32 written[CHANNELS];
    Sint32 sent;
    /* while playing: where the renderer's writes resume, from the play's
     * start, after it moved on past what the stream has played; -1 for
     * none */
    Sint32 resync;
    afx_stream_t *stream;
    /* the open stream's channels and rate */
    Sint32 stream_chan;
    Sint32 stream_rate;
    /* the stream's underruns counted so far, and the server's passes since
     * its start */
    Uint32 underruns_seen;
    Uint32 passes;
    /* the levels last given the stream */
    Sint32 stream_vol;
    Sint32 stream_pan[CHANNELS];
    /* the renderer's play switch */
    volatile Bool want_play;
    /* TRUE while the stream plays for the renderer: mwSndGetPlayPos reads
     * it */
    volatile Bool playing;
    /* TRUE while the renderer may write to the stream */
    volatile Bool live;
    /* afx_mw_server's: TRUE from afx_stream_start until afx_stream_stop */
    Bool started;
};

static MwSnd ports[PORTS];
struct afx_mw_counts afx_mw_counts;

static Sint32 ring_index(Sint32 position)
{
    position %= RING_SAMPLES;
    return position < 0 ? position + RING_SAMPLES : position;
}

/* mask every interrupt, and return the mask to restore */
static Sint32 held(void)
{
    Sint32 mask = get_imask();

    set_imask(15);
    return mask;
}

/* how many of the stream's frames have played, with interrupts masked */
static uint32_t played(MwSnd *snd)
{
    Sint32 mask = held();
    uint32_t frames = afx_stream_played(snd->stream);

    set_imask(mask);
    return frames;
}

/* send what every channel has, past what has gone, to the stream */
static void send(MwSnd *snd)
{
    Sint32 ready = snd->written[0];
    Sint32 i;

    for (i = 1; i < snd->num_chan; i++) {
        if (snd->written[i] < ready) {
            ready = snd->written[i];
        }
    }
    while (snd->sent < ready) {
        Sint32 at = ring_index(snd->sent);
        Sint32 count = ready - snd->sent;
        const void *data[CHANNELS];
        int taken;
        Sint32 mask;

        if (count > RING_SAMPLES - at) {
            count = RING_SAMPLES - at;
        }
        for (i = 0; i < snd->num_chan; i++) {
            data[i] = &snd->ring[i][at];
        }
        mask = held();
        taken = afx_stream_write(snd->stream, data, (uint32_t)count);
        set_imask(mask);
        if (taken <= 0) {
            if (taken < 0) {
                afx_mw_counts.refused++;
            }
            return;
        }
        snd->sent += taken;
    }
}

/* drop what the stream hasn't been given up to where the renderer's writes
 * resumed, where every channel has data from there */
static void resync(MwSnd *snd)
{
    Sint32 at = snd->resync;
    Sint32 i;

    snd->resync = -1;
    if (at <= snd->sent) {
        return;
    }
    for (i = 0; i < snd->num_chan; i++) {
        if (snd->written[i] < at) {
            return;
        }
    }
    afx_mw_counts.gap_frames += (Uint32)(at - snd->sent);
    snd->sent = at;
}

/* the streams close in afx_mw_server, after mwSndClosePort: a port still
 * open is dropped there too */
void mwSndInit(void)
{
    Sint32 i;

    for (i = 0; i < PORTS; i++) {
        if (ports[i].used) {
            mwSndClosePort(&ports[i]);
        }
    }
}

MwSnd *mwSndOpenPort(int nch)
{
    Sint32 i;
    Sint32 ch;

    if (nch < 1 || nch > CHANNELS) {
        return NULL;
    }
    for (i = 0; i < PORTS; i++) {
        MwSnd *snd = &ports[i];

        if (snd->used) {
            continue;
        }
        memset(snd, 0, sizeof(*snd));
        for (ch = 0; ch < nch; ch++) {
            snd->ring[ch] = syMalloc(RING_BYTES);
            if (snd->ring[ch] == NULL) {
                while (ch-- > 0) {
                    syFree(snd->ring[ch]);
                    snd->ring[ch] = NULL;
                }
                return NULL;
            }
            memset(snd->ring[ch], 0, RING_BYTES);
        }
        snd->used = TRUE;
        snd->max_chan = nch;
        snd->num_chan = nch;
        return snd;
    }
    return NULL;
}

int mwSndClosePort(MwSnd *snd)
{
    if (snd == NULL) {
        return SDE_ERR_HANDLE_ILLEGAL_VALUE;
    }
    snd->want_play = FALSE;
    snd->playing = FALSE;
    snd->live = FALSE;
    snd->closed = TRUE;
    return 0;
}

int mwSndSetHdInfo(MwSnd *snd)
{
    (void)snd;
    return 0;
}

/* the renderer gives 16 bits only, which is all this plays */
int mwSndPlay(MwSnd *snd, int bps, Uint16 freq)
{
    if (bps != 16) {
        return SDE_ERR_PRM_OVER_RANGE;
    }
    snd->sfreq = freq;
    snd->want_play = TRUE;
    return 0;
}

/* the position goes to 0, as the hardware's did, and the renderer writes to
 * the stream no more. afx_mw_server stops the stream */
int mwSndStop(MwSnd *snd)
{
    snd->want_play = FALSE;
    snd->playing = FALSE;
    snd->live = FALSE;
    return 0;
}

int mwSndStopAll(void)
{
    Sint32 i;

    for (i = 0; i < PORTS; i++) {
        if (ports[i].used && !ports[i].closed) {
            mwSndStop(&ports[i]);
        }
    }
    return 0;
}

int mwSndGetSfreq(MwSnd *snd, int *sfreq)
{
    (void)snd;
    *sfreq = 0;
    return 0;
}

int mwSndGetBitPerSmpl(MwSnd *snd, int *bps)
{
    (void)snd;
    *bps = 0;
    return 0;
}

/* twice what mw_sdcs.c's mwSndSetVol sent the driver for the port's volume */
int mwSndGetVol(MwSnd *snd, int *vol)
{
    *vol = snd->vol == 0 ? 2 * 127 : -2 * (snd->vol * 10 / 18);
    return 0;
}

int mwSndGetPan(MwSnd *snd, Sint8 ch, int *pan)
{
    *pan = snd->pan[ch];
    return 0;
}

/* 0 while the stream doesn't play, as mw_sdcs.c's */
int mwSndGetPlayPos(MwSnd *snd, Sint8 ch, int *pos)
{
    (void)ch;
    *pos = snd->playing ? ring_index((Sint32)played(snd)) : 0;
    return 0;
}

int mwSndSetVol(MwSnd *snd, int vol)
{
    if (vol < 0) {
        vol = 0;
    }
    snd->vol = vol > VOL_SILENT ? VOL_SILENT : vol;
    return 0;
}

/* the direct level, the effect send, the pitch and the filter play no part:
 * the streams play dry, at their own pitch */
int mwSndSetDrctLev(MwSnd *snd, Sint8 lev)
{
    (void)snd;
    (void)lev;
    return 0;
}

int mwSndSetFx(MwSnd *snd, Sint8 ch, Sint8 lev)
{
    (void)snd;
    (void)ch;
    (void)lev;
    return 0;
}

int mwSndSetPan(MwSnd *snd, Sint8 ch, int pan)
{
    snd->pan[ch] = pan;
    return 0;
}

int mwSndSetPitch(MwSnd *snd, Sint16 semi, Sint16 fine)
{
    (void)snd;
    (void)semi;
    (void)fine;
    return 0;
}

int mwSndSetUseCh(MwSnd *snd, Sint8 usech)
{
    if (usech < 1 || usech > snd->max_chan) {
        return SDE_ERR_PRM_OVER_RANGE;
    }
    snd->num_chan = usech;
    return 0;
}

int mwSndSetFilter(MwSnd *snd, Sint16 coff, Sint16 q)
{
    (void)snd;
    (void)coff;
    (void)q;
    return 0;
}

int mwSndFlushCmd(MwSnd *snd, Sint32 sw)
{
    (void)snd;
    (void)sw;
    return 0;
}

int mwSndSetTrnsMode(MwSnd *snd, Sint32 mode)
{
    (void)snd;
    (void)mode;
    return 0;
}

/* copy size bytes at src to channel ch's ring, at the offset dst names.
 * while playing, a range that doesn't start where the channel's last one
 * ended moves the channel's count on to it, so what the ring held between
 * plays too, as the hardware's would, unless the play position has passed
 * it: then the stream has played it already. the renderer's copies past a
 * ring's end, of the ring's first 4 bytes, have no place here */
int mwSndTrns(MwSnd *snd, Sint8 ch, int dst, void *src, int size)
{
    Sint32 ofs = (dst - ch * RING_SPACING) / (Sint32)sizeof(Sint16);
    Sint32 nsmpl = size / (Sint32)sizeof(Sint16);
    Sint32 expected;

    if (ch < 0 || ch >= snd->num_chan || nsmpl <= 0 || ofs < 0 ||
        ofs + nsmpl > RING_SAMPLES) {
        return 0;
    }
    memcpy(&snd->ring[ch][ofs], src, (size_t)nsmpl * sizeof(Sint16));
    snd->end[ch] = ofs + nsmpl;
    if (!snd->live) {
        return 0;
    }
    expected = ring_index(snd->written[ch]);
    if (ofs != expected) {
        afx_mw_counts.skips++;
        snd->written[ch] += ring_index(ofs - expected);
        /* the renderer ran dry and moved on to the play position: the
         * stream goes on from this write */
        if (snd->written[ch] <= (Sint32)played(snd) &&
            (snd->resync < 0 || snd->written[ch] < snd->resync)) {
            snd->resync = snd->written[ch];
        }
    }
    snd->written[ch] += nsmpl;
    if (ch == snd->num_chan - 1) {
        resync(snd);
        send(snd);
    }
    return 0;
}

/* a copy to main memory ends at once */
int mwSndGetMblkStat(MwSnd *snd, Sint8 ch, SDE_MEMBLK_STAT *stat)
{
    (void)snd;
    (void)ch;
    *stat = SDE_MEMBLK_STAT_TRANSFER_FINISHED;
    return 0;
}

int mwSndGetBufInfo(MwSnd *snd, Sint8 ch, Sint32 *ptr, Sint32 *size)
{
    (void)snd;
    *ptr = ch * RING_SPACING;
    *size = RING_BYTES;
    return 0;
}

int mwSndGetFx(MwSnd *snd, int *ch, int *lev)
{
    (void)snd;
    *ch = 0;
    *lev = 0;
    return 0;
}

int mwSndGetFilter(MwSnd *snd, int *coff, int *q)
{
    (void)snd;
    *coff = 0;
    *q = 0;
    return 0;
}

int mwSndGetHdPrm(void *obj, Sint32 arg1, Sint16 arg2)
{
    (void)obj;
    (void)arg1;
    (void)arg2;
    return 0;
}

/* a volume from 0, full, to VOL_SILENT, as AICAflow's linear gain from 0 to
 * 255. the renderer's volume is the decibels down, scaled so that
 * VOL_SILENT is VOL_TENTHS tenths of one */
static uint8_t gain_of(Sint32 vol)
{
    /* 255 * 10^(-x/200), for x from 0 in steps of GAIN_STEP */
    static const uint8_t steps[] = {255, 180, 128, 90, 64, 45, 32, 23,
                                    16,  11,  8,   6,  4,  3,  2,  1};
    Sint32 down = vol * VOL_TENTHS / VOL_SILENT;
    Sint32 step;
    Sint32 rest;
    Sint32 high;
    Sint32 low;

#ifdef AICAFLOW_SFX_ONLY
    /* dc.mk's AICAFLOW_SFX_ONLY: every stream plays, at no gain */
    if (vol >= 0) {
        return 0;
    }
#endif
    if (down <= 0) {
        return 255;
    }
    if (vol >= VOL_SILENT) {
        return 0;
    }
    step = down / GAIN_STEP;
    rest = down % GAIN_STEP;
    if (step >= (Sint32)sizeof(steps) - 1) {
        return 1;
    }
    high = steps[step];
    low = steps[step + 1];
    return (uint8_t)(high - (high - low) * rest / GAIN_STEP);
}

static uint8_t pan_of(Sint32 pan)
{
    Sint32 value = pan + PAN_CENTRE;

    if (value < 0) {
        return 0;
    }
    return (uint8_t)(value > PAN_RIGHT ? PAN_RIGHT : value);
}

static void close_stream(MwSnd *snd)
{
    if (snd->stream != NULL) {
        afx_stream_close(snd->stream);
        snd->stream = NULL;
    }
    snd->started = FALSE;
}

/* open a stream for snd's channels and rate, unless the open one has them */
static Bool open_stream(MwSnd *snd)
{
    afx_stream_config_t config;
    Sint32 i;

    if (snd->stream != NULL && snd->stream_chan == snd->num_chan &&
        snd->stream_rate == snd->sfreq) {
        return TRUE;
    }
    close_stream(snd);
    memset(&config, 0, sizeof(config));
    config.channels = (uint32_t)snd->num_chan;
    config.rate_hz = (uint32_t)snd->sfreq;
    config.format = AFX_STREAM_PCM16;
    config.ring_frames = STREAM_FRAMES;
    if (afx_stream_open(&config, &snd->stream) != 0) {
        snd->stream = NULL;
        afx_mw_counts.refused++;
        return FALSE;
    }
    afx_mw_counts.opens++;
    snd->stream_chan = snd->num_chan;
    snd->stream_rate = snd->sfreq;
    snd->underruns_seen = 0;
    snd->passes = 0;
    /* levels no port has, so the first pass sets the stream's */
    snd->stream_vol = -1;
    for (i = 0; i < CHANNELS; i++) {
        snd->stream_pan[i] = PAN_UNSET;
    }
    return TRUE;
}

/* give the stream snd's levels, where they changed. the renderer writes
 * nothing meanwhile */
static void set_levels(MwSnd *snd)
{
    Sint32 i;

    if (snd->stream_vol != snd->vol) {
        snd->stream_vol = snd->vol;
        afx_stream_gain(snd->stream, gain_of(snd->vol));
    }
    for (i = 0; i < snd->num_chan; i++) {
        if (snd->stream_pan[i] != snd->pan[i]) {
            snd->stream_pan[i] = snd->pan[i];
            afx_stream_pan(snd->stream, (uint32_t)i, pan_of(snd->pan[i]));
        }
    }
}

/* start the stream with what the rings hold from offset 0, as a play of the
 * hardware's ring did */
static void start(MwSnd *snd)
{
    Sint32 mask;
    Sint32 i;

    if (snd->sfreq <= 0 || !open_stream(snd)) {
        return;
    }
    set_levels(snd);
    mask = held();
    for (i = 0; i < snd->num_chan; i++) {
        snd->written[i] = snd->end[i];
    }
    snd->sent = 0;
    snd->resync = -1;
    send(snd);
    set_imask(mask);
    if (afx_stream_start(snd->stream) != 0) {
        afx_mw_counts.refused++;
        return;
    }
    snd->started = TRUE;
    afx_mw_counts.starts++;
    snd->passes = 0;
    mask = held();
    if (snd->want_play) {
        snd->playing = TRUE;
        snd->live = TRUE;
        send(snd);
    }
    set_imask(mask);
}

/* the main loop's part, once a frame: close the streams of closed ports,
 * start and stop the streams as the renderer asked, keep their levels, and
 * move staged data on */
void afx_mw_server(void)
{
    Uint32 underruns;
    Sint32 mask;
    Sint32 i;
    Sint32 ch;

    for (i = 0; i < PORTS; i++) {
        MwSnd *snd = &ports[i];

        if (!snd->used) {
            continue;
        }
        if (snd->closed) {
            close_stream(snd);
            for (ch = 0; ch < CHANNELS; ch++) {
                if (snd->ring[ch] != NULL) {
                    syFree(snd->ring[ch]);
                }
            }
            memset(snd, 0, sizeof(*snd));
            continue;
        }
        if (snd->started && !snd->want_play) {
            afx_stream_stop(snd->stream);
            snd->started = FALSE;
        }
        if (!snd->started && snd->want_play) {
            start(snd);
        }
        if (!snd->started) {
            continue;
        }
        mask = held();
        snd->live = FALSE;
        set_imask(mask);
        set_levels(snd);
        mask = held();
        if (snd->want_play) {
            snd->live = TRUE;
            send(snd);
            afx_stream_poll(snd->stream);
            underruns = afx_stream_underruns(snd->stream);
            afx_mw_counts.underruns += underruns - snd->underruns_seen;
            if (snd->passes++ < EARLY_PASSES) {
                afx_mw_counts.underruns_early +=
                    underruns - snd->underruns_seen;
            }
            snd->underruns_seen = underruns;
        }
        set_imask(mask);
    }
}
