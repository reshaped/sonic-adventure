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
 * (src/main.c), or a movie's vertical blank (modules/movie/movie.c), and
 * makes its calls with interrupts masked. the calls that take AICAflow's
 * lock (open, start, stop, close and the levels) may wait for AICAflow's
 * interrupt, so they run in afx_mw_server, from the main loop or the
 * movie's with interrupts open, while live keeps the renderer off that
 * stream.
 *
 * a later region's renderer (mwRna 1.18) pauses a stream by rotating its
 * rings so that they start at the play position, rounded up to a block
 * (mwSndAdjustBuf), and a play then starts from there, as it does here from
 * the rotated rings. its copies of a ring's first bytes past the ring's end
 * (mwSndTrnsEx) have no place here either, and its volume is in tenths of a
 * decibel down */
#include <engine/dc/aicaflow/aicaflow_sound.h>

#include <aicaflow/stream.h>
#include <platform_shim.h>

#include <machine.h>
#include <mw_snd.h>
#include <sg_xpt.h>
#include <shinobi.h>
#include <string.h>

/* as mw_sdcs.c's: eight ports of one or two channels, and rings of 0x4000
 * bytes of 16-bit samples */
#define PORTS 8
#define CHANNELS 2
#define RING_BYTES 0x4000
#define RING_SAMPLES (RING_BYTES / 2)
/* the sound memory offset a channel's ring answers to: mwSndGetBufInfo gives
 * it, and mwSndTrns takes it back with the offset in the ring added */
#define RING_SPACING 0x8000
/* AICAflow's rings: twice the renderer's, so all it has unplayed fits with
 * room to spare */
#define STREAM_FRAMES (2 * RING_SAMPLES)
#if REGION <= REGION_JAPAN
/* the renderer's volume: 0 is full, and VOL_SILENT, 99.9 dB down, silent */
#define VOL_SILENT 255
#endif
/* the tenths of a decibel of the renderer's quietest volume */
#define VOL_TENTHS 999
/* the tenths of a decibel that halve a stream's gain */
#define GAIN_STEP 60
/* an underrun within this many of the server's passes after a stream's
 * start counts as early: the stream ran dry before the renderer had fed it,
 * not at its data's end */
#define EARLY_PASSES 20
#define RETRY_PASSES 8
#if REGION > REGION_JAPAN
/* the bytes of the blocks a ring rotates by, as mw_sdcs.c's */
#define BLOCK_BYTES 0x100
#endif

struct MwSnd {
    /* TRUE from mwSndOpenPort until afx_mw_server has cleaned up after
     * mwSndClosePort */
    Bool used;
    /* mwSndClosePort's, for afx_mw_server */
    volatile Bool closed;
    Sint32 max_chan;
    Sint32 num_chan;
    Sint32 sfreq;
    /* the volume, in tenths of a decibel down, from 0 to VOL_TENTHS */
    volatile Sint32 vol;
#if REGION > REGION_JAPAN
    Sint32 discard; /* samples skipped up to the next block */
#endif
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
#ifdef AICAFLOW_REPORT
    /* the stream's underruns counted so far, and the server's passes since
     * its start */
    Uint32 underruns_seen;
    Uint32 passes;
#endif
    /* the volume last given the stream */
    Sint32 stream_vol;
    /* the renderer's play switch */
    volatile Bool want_play;
    volatile Uint32 generation;
    /* A failed driver still gives Sofdec a clock, without staging PCM. */
    Bool silent;
    int failures;
    Uint32 clock_ms;
    Uint32 clock_frames;
    Uint32 fraction;
    /* TRUE while the stream plays for the renderer: mwSndGetPlayPos reads
     * it */
    volatile Bool playing;
    /* TRUE while the renderer may write to the stream */
    volatile Bool live;
    /* afx_mw_server's: TRUE from afx_stream_start until afx_stream_stop */
    Bool started;
};

static MwSnd ports[PORTS];
#ifdef AICAFLOW_REPORT
struct afx_mw_counts afx_mw_counts;
#endif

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

/* drop what the stream hasn't been given up to where the renderer's writes
 * resumed, where every channel has data from there */
static void resync(MwSnd *snd)
{
    Sint32 at = snd->resync;
    Sint32 i;

    if (at <= snd->sent) {
        return;
    }
    for (i = 0; i < snd->num_chan; i++) {
        if (snd->written[i] < at) {
            return;
        }
    }
    AFX_COUNT(afx_mw_counts.gap_frames += (Uint32)(at - snd->sent));
    snd->sent = at;
    snd->resync = -1;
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
    if (snd->resync >= 0) {
        resync(snd);
        if (snd->resync > snd->sent) {
            return;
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
            return;
        }
        snd->sent += taken;
    }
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
        for (ch = 0; aicaflow_sound_ready() && ch < nch; ch++) {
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
#if REGION <= REGION_JAPAN
int mwSndPlay(MwSnd *snd, int bps, Uint16 freq)
#else
int mwSndPlay(MwSnd *snd, int bps, int freq)
#endif
{
#if REGION > REGION_JAPAN
    if (freq > 88200) {
        return SDE_ERR_PRM_OVER_RANGE;
    }
#endif
    if (!snd || !snd->used || snd->closed || bps != 16 || freq < 2000) {
        return SDE_ERR_PRM_OVER_RANGE;
    }
    /* Producer accounting starts here, before any unlocked backend
     * call. Retries rewind the consumer only. */
    snd->generation++;
    snd->failures = 0;
    snd->live = snd->playing = FALSE;
    snd->sent = 0;
    snd->resync = -1;
    for (int ch = 0; ch < snd->num_chan; ch++) {
        snd->written[ch] = snd->end[ch];
    }
    snd->sfreq = freq;
    snd->want_play = TRUE;
    snd->silent = snd->ring[0] == NULL;
    if (snd->silent) {
        snd->clock_ms = (Uint32)afx_host_timer_ms_gettime64();
        snd->clock_frames = snd->fraction = 0;
    }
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

int mwSndGetSfreq(MwSnd *snd, int *sfreq)
{
    (void)snd;
    *sfreq = 0;
    return 0;
}

/* 0, as mw_sdcs.c's: mwRnaSetStmHdInfo, which alone asks for the port's
 * rate, volume and pans, then goes no further */
int mwSndGetBitPerSmpl(MwSnd *snd, int *bps)
{
    (void)snd;
    *bps = 0;
    return 0;
}

int mwSndGetVol(MwSnd *snd, int *vol)
{
    (void)snd;
    *vol = 0;
    return 0;
}

int mwSndGetPan(MwSnd *snd, Sint8 ch, int *pan)
{
    (void)snd;
    (void)ch;
    *pan = 0;
    return 0;
}

/* 0 while the stream doesn't play, as mw_sdcs.c's */
int mwSndGetPlayPos(MwSnd *snd, Sint8 ch, int *pos)
{
    (void)ch;
    if (snd->silent && snd->want_play) {
        Uint32 now = (Uint32)afx_host_timer_ms_gettime64();
        Uint32 ticks = (now - snd->clock_ms) * snd->sfreq + snd->fraction;

        snd->clock_ms = now;
        snd->fraction = ticks % 1000;
        snd->clock_frames = (snd->clock_frames + ticks / 1000) % RING_SAMPLES;
        *pos = snd->clock_frames;
    } else {
        *pos = snd->playing ? ring_index((Sint32)played(snd)) : 0;
    }
    return 0;
}

#if REGION <= REGION_JAPAN
/* vol from 0, full, to VOL_SILENT, VOL_TENTHS tenths down */
int mwSndSetVol(MwSnd *snd, int vol)
{
    if (vol < 0) {
        vol = 0;
    }
    snd->vol = (vol > VOL_SILENT ? VOL_SILENT : vol) * VOL_TENTHS / VOL_SILENT;
    return 0;
}
#else
/* vol in tenths of a decibel, from -VOL_TENTHS to 0, full */
int mwSndSetVol(MwSnd *snd, int vol)
{
    if (vol > 0) {
        vol = 0;
    }
    snd->vol = vol < -VOL_TENTHS ? VOL_TENTHS : -vol;
    return 0;
}
#endif

/* the effect send, the pitch and the filter play no part: the streams play
 * dry, at their own pitch */
#if REGION <= REGION_JAPAN
int mwSndSetFx(MwSnd *snd, Sint8 ch, Sint8 lev)
#else
int mwSndSetFx(MwSnd *snd, int ch, int lev)
#endif
{
    (void)snd;
    (void)ch;
    (void)lev;
    return 0;
}

/* a stream keeps AICAflow's pans, mono in the centre and stereo hard left
 * and right: the renderer sets 0, or -15 and 15, as it starts a port, and
 * nothing changes them */
int mwSndSetPan(MwSnd *snd, Sint8 ch, int pan)
{
    (void)snd;
    (void)ch;
    (void)pan;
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
    if (!snd->ring[ch]) {
        return 0;
    }
    memcpy(&snd->ring[ch][ofs], src, (size_t)nsmpl * sizeof(Sint16));
    snd->end[ch] = ofs + nsmpl;
    if (!snd->want_play) {
        return 0;
    }
    expected = ring_index(snd->written[ch]);
    if (ofs != expected) {
        snd->written[ch] += ring_index(ofs - expected);
        /* the renderer ran dry and moved on to the play position: the
         * stream goes on from this write */
        if (snd->written[ch] > snd->resync) {
            snd->resync = snd->written[ch];
        }
    }
    snd->written[ch] += nsmpl;
    if (snd->live) {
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
#if REGION > REGION_JAPAN

int mwSndTrnsEx(MwSnd *snd, Sint8 ch, int dst, void *src)
{
    (void)snd;
    (void)ch;
    (void)dst;
    (void)src;
    return 0;
}

int mwSndGetMblkStatEx(MwSnd *snd, Sint8 ch, SDE_MEMBLK_STAT *stat)
{
    (void)snd;
    (void)ch;
    *stat = SDE_MEMBLK_STAT_TRANSFER_FINISHED;
    return 0;
}

void mwSndSetupDsound(void *dsound)
{
    (void)dsound;
}

static void reverse(Sint16 *first, Sint16 *last)
{
    while (first < last && first < --last) {
        Sint16 sample = *first;

        *first++ = *last;
        *last = sample;
    }
}

/* rotate the rings to start at byte rdbyte, rounded up to a block, as
 * mw_sdcs.c's do. nbyte, the bytes from rdbyte that the renderer wrote,
 * less the rounding, is where the next play's data ends. wkbuf is unused:
 * the rings rotate in place */
void mwSndAdjustBuf(MwSnd *snd, Sint32 rdbyte, void *wkbuf, Sint32 nbyte)
{
    Sint32 shift;
    Sint32 end;
    Sint32 i;

    (void)wkbuf;
    snd->discard = (BLOCK_BYTES - rdbyte % BLOCK_BYTES) % BLOCK_BYTES / 2;
    shift = ring_index(rdbyte / 2 + snd->discard);
    end = nbyte / 2;
    if (snd->discard > end) {
        snd->discard = end;
    }
    end -= snd->discard;
    for (i = 0; i < snd->num_chan; i++) {
        Sint16 *ring = snd->ring[i];

        if (ring && shift) {
            reverse(ring, ring + shift);
            reverse(ring + shift, ring + RING_SAMPLES);
            reverse(ring, ring + RING_SAMPLES);
        }
        snd->end[i] = end > RING_SAMPLES ? RING_SAMPLES : end;
    }
}

/* take the rounding off *ndata, and store *ndata within the ring in *wrpos
 * and 0 in *rdpos */
void mwSndAdjustPos(MwSnd *snd, Sint32 *wrpos, Sint32 *rdpos, Sint32 *ndata)
{
    *ndata -= *ndata < snd->discard ? *ndata : snd->discard;
    *wrpos = *ndata % RING_SAMPLES;
    *rdpos = 0;
}

void mwSndAdjustFlshPos(MwSnd *snd, Sint32 nflsh, Sint32 ndata, Sint32 *flshpos)
{
    *flshpos = (nflsh + ndata - snd->discard) % RING_SAMPLES;
}
#endif

/* a volume of down tenths of a decibel down as AICAflow's linear gain from
 * 0 to 255: 255 * 10^(-down/200), halved every GAIN_STEP, and straight
 * between. 48 dB down and more is silent */
static uint8_t gain_of(Sint32 down)
{
    Sint32 high;

#ifdef AICAFLOW_SFX_ONLY
    /* dc.mk's AICAFLOW_SFX_ONLY: every stream plays, at no gain */
    if (down >= 0) {
        return 0;
    }
#endif
    if (down <= 0) {
        return 255;
    }
    high = 255 >> (down / GAIN_STEP);
    return (uint8_t)(high -
                     (high - (high >> 1)) * (down % GAIN_STEP) / GAIN_STEP);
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
static int open_stream(MwSnd *snd)
{
    afx_stream_config_t config;
    int result;

    if (snd->stream != NULL && snd->stream_chan == snd->num_chan &&
        snd->stream_rate == snd->sfreq) {
        return 0;
    }
    close_stream(snd);
    memset(&config, 0, sizeof(config));
    config.channels = (uint32_t)snd->num_chan;
    config.rate_hz = (uint32_t)snd->sfreq;
    config.format = AFX_STREAM_PCM16;
    config.ring_frames = STREAM_FRAMES;
    result = afx_stream_open(&config, &snd->stream);
    if (result != 0) {
        snd->stream = NULL;
        return result;
    }
    snd->stream_chan = config.channels;
    snd->stream_rate = config.rate_hz;
    AFX_COUNT(snd->underruns_seen = 0);
    /* a volume no port has, so the first pass sets the stream's */
    snd->stream_vol = -1;
    return 0;
}

/* Backend calls can let a blank change the request. Only cache the
 * level the backend accepted, and only charge failures to this play. */
static int set_levels(MwSnd *snd)
{
    Sint32 vol = snd->vol;
    int result = 0;

    if (snd->stream_vol != vol) {
        result = afx_stream_gain(snd->stream, gain_of(vol));
        if (!result) {
            snd->stream_vol = vol;
        }
    }
    return result;
}

/* Called masked. Exhaustion and command pressure can clear on the next
 * pass. On a permanent failure let the movie finish on the silent clock. */
static void stream_failure(MwSnd *snd, Uint32 generation, int result)
{
    if (generation != snd->generation || !snd->want_play) {
        return;
    }
    switch (-result) {
    case AFX_BUSY:
    case AFX_IPC_FULL:
    case AFX_NO_CHANNELS:
    case AFX_NO_FLOW_SLOTS:
    case AFX_NO_AICA_RAM:
    case AFX_NO_HOST_RAM:
    case AFX_TIMEOUT:
        /* Only startup needs a deadline. A live stream keeps mixing at
         * its last accepted gain, and set_levels retries the latest one. */
        if (snd->playing || ++snd->failures < RETRY_PASSES) {
            return;
        }
    }
    snd->clock_frames = snd->playing ? (Uint32)played(snd) % RING_SAMPLES : 0;
    snd->clock_ms = (Uint32)afx_host_timer_ms_gettime64();
    snd->fraction = 0;
    snd->silent = TRUE;
    snd->playing = snd->live = FALSE;
}

/* start the stream with what the rings hold from offset 0, as a play of the
 * hardware's ring did */
static void start(MwSnd *snd)
{
    Sint32 mask;
    Uint32 generation = snd->generation;
    int result = open_stream(snd);

    if (!result) {
        result = set_levels(snd);
    }
    mask = held();
    if (result) {
        stream_failure(snd, generation, result);
        set_imask(mask);
        return;
    }
    if (!snd->want_play || snd->generation != generation) {
        set_imask(mask);
        return;
    }
    snd->sent = 0;
    send(snd);
    set_imask(mask);
    result = afx_stream_start(snd->stream);
    if (result != 0) {
        /* drop what was sent: the next pass sends it again */
        (void)afx_stream_stop(snd->stream);
        mask = held();
        stream_failure(snd, generation, result);
        set_imask(mask);
        return;
    }
    /* Start applies a non-default gain without reporting command failure.
     * Confirm it once against the active instance. */
    if (gain_of(snd->stream_vol) != 255) {
        snd->stream_vol = -1;
    }
    snd->started = TRUE;
    AFX_COUNT(afx_mw_counts.starts++);
    AFX_COUNT(snd->passes = 0);
    mask = held();
    if (snd->want_play && snd->generation == generation) {
        snd->failures = 0;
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
        /* playing, not want_play: a stop and a play since the last pass
         * leave want_play set, and the stream must start over */
        if (snd->started && !snd->playing) {
            afx_stream_stop(snd->stream);
            snd->started = FALSE;
        }
        if (!snd->started && snd->want_play && !snd->silent) {
            start(snd);
        }
        if (!snd->started || !snd->playing) {
            continue;
        }
        mask = held();
        Uint32 generation = snd->generation;
        snd->live = FALSE;
        set_imask(mask);
        int result = set_levels(snd);
        mask = held();
        if (result) {
            stream_failure(snd, generation, result);
        }
        if (snd->playing) {
            snd->live = TRUE;
            send(snd);
            afx_stream_poll(snd->stream);
#ifdef AICAFLOW_REPORT
            {
                Uint32 underruns = afx_stream_underruns(snd->stream);

                afx_mw_counts.underruns += underruns - snd->underruns_seen;
                if (snd->passes++ < EARLY_PASSES) {
                    afx_mw_counts.underruns_early +=
                        underruns - snd->underruns_seen;
                }
                snd->underruns_seen = underruns;
            }
#endif
        }
        set_imask(mask);
    }
}
