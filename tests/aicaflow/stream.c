#include <assert.h>
#include <stdlib.h>
#include "engine/dc/aicaflow/mw_afx.c"

static int ready, fail_second;
static uint32_t now;
Bool aicaflow_sound_ready(void)
{
    return ready;
}
uint64_t afx_host_timer_ms_gettime64(void)
{
    return now;
}

static int gain_calls, refuse_gain, fatal_start, lost_stream, skip;
static MwSnd *music, *voice;
static int occupied;
static struct transfer {
    int accepted, completed;
} bgm, speech;
static MwSnd *port;
static int mask, rings, window, accepted, rejects, starts;
static Sint16 block[1024];

int get_imask(void)
{
    return mask;
}
void set_imask(int level)
{
    mask = level;
}
void *syMalloc(Uint32 size)
{
    if (fail_second && rings) {
        return NULL;
    }
    rings++;
    return malloc(size);
}
void syFree(void *ptr)
{
    rings--;
    free(ptr);
}
uint64_t afx_stream_played(afx_stream_t *s)
{
    return 0;
}
int afx_stream_poll(afx_stream_t *s)
{
    if (music && !occupied) {
        struct transfer *batch = s == (afx_stream_t *)music ? &bgm : &speech;

        batch->completed = batch->accepted;
    }
    return 0;
}
uint32_t afx_stream_underruns(afx_stream_t *s)
{
    return 0;
}
int afx_stream_open(const afx_stream_config_t *c, afx_stream_t **out)
{
    assert(!mask);
    *out = (afx_stream_t *)port;
    return 0;
}
int afx_stream_stop(afx_stream_t *s)
{
    assert(!mask);
    accepted = 0;
    return 0;
}
int afx_stream_close(afx_stream_t *s)
{
    return afx_stream_stop(s);
}

static void produce(int start)
{
    for (int ch = port->num_chan - 1; ch >= 0; ch--) {
        for (int i = 0; i < 1024; i++) {
            block[i] = start + i + ch;
        }
        mwSndTrns(port, ch, ch * RING_SPACING + 2 * ring_index(start), block,
                  sizeof(block));
    }
}

int afx_stream_write(afx_stream_t *s, const void *const data[], uint32_t frames)
{
    assert(mask == 15);
    int count = frames > 333 ? 333 : frames;
    if (music) {
        struct transfer *batch = s == (afx_stream_t *)music ? &bgm : &speech;

        if (batch == &speech && occupied) {
            return 0;
        }
        batch->accepted += count;
        return count;
    }
    for (int ch = 0; ch < port->num_chan; ch++) {
        for (int i = 0; i < count; i++) {
            assert(((Sint16 *)data[ch])[i] == accepted + skip + i + ch);
        }
    }
    accepted += count;
    return count;
}

int afx_stream_start(afx_stream_t *s)
{
    assert(!mask);
    starts++;
    if (fatal_start) {
        return -AFX_BAD_COMMAND;
    }
    if (window == 1) {
        produce(1024);
    }
    if (window == 3) {
        mwSndStop(port);
        produce(0);
        mwSndPlay(port, 16, 44100);
    }
    if (rejects) {
        rejects--;
        return -AFX_BUSY;
    }
    return 0;
}

int afx_stream_gain(afx_stream_t *s, uint8_t gain)
{
    assert(!mask);
    gain_calls++;
    if (lost_stream) {
        return -AFX_INVALID_HANDLE;
    }
    if (refuse_gain && port->playing) {
        refuse_gain--;
        return -AFX_IPC_FULL;
    }
    if (window == 2 && port->playing) {
        produce(1024);
    }
    return 0;
}

static void delayed_music_transfer(void)
{
    /* A pending music batch keeps the voice stream from accepting
     * frames. Neither producer writes again when the channel frees. */
    occupied = 1;
    port = music = mwSndOpenPort(2);
    produce(0);
    mwSndPlay(music, 16, 44100);
    afx_mw_server();
    assert(bgm.accepted == 1024 && !bgm.completed);
    port = voice = mwSndOpenPort(1);
    produce(0);
    mwSndPlay(voice, 16, 22050);
    afx_mw_server();
    assert(!speech.accepted && !speech.completed);
    occupied = 0;
    afx_mw_server();
    assert(bgm.completed == 1024);
    assert(speech.accepted == 1024 && speech.completed == 1024);
    mwSndClosePort(voice);
    mwSndClosePort(music);
    afx_mw_server();
    assert(!rings);
    music = voice = NULL;
}

int main(void)
{
    for (int i = 0; i < 12; i++) {
        int pos;
        port = mwSndOpenPort(2);
        assert(port && !rings);
        mwSndPlay(port, 16, 44100);
        now += 10;
        mwSndGetPlayPos(port, 0, &pos);
        assert(pos == 441);
        mwSndClosePort(port);
        afx_mw_server();
        assert(!port->used);
    }
#if REGION > REGION_JAPAN
    ready = 1;
    port = mwSndOpenPort(2);
    for (int offset = 0; offset < RING_SAMPLES; offset += 16) {
        for (int n = 16; n <= 144; n += 16) {
            Sint32 rd = offset, wr, count = n, flush;
            int skip = (128 - offset % 128) % 128;
            mwSndAdjustBuf(port, 2 * offset, NULL, 2 * (n + 16));
            mwSndAdjustFlshPos(port, 16, n, &flush);
            mwSndAdjustPos(port, &wr, &rd, &count);
            assert(rd == 0 && count == (n > skip ? n - skip : 0) &&
                   wr == count);
            assert(flush == (n + 16 > skip ? n + 16 - skip : 0));
            assert(port->end[0] == flush && port->end[1] == flush);
        }
    }
    mwSndClosePort(port);
    afx_mw_server();
#endif
    ready = fail_second = 1;
    assert(!mwSndOpenPort(2) && !rings);
    fail_second = 0;
    for (int nch = 1; nch <= 2; nch++) {
        for (window = 0; window <= 3; window++) {
            int which = window;
            port = mwSndOpenPort(nch);
            produce(0);
            mwSndPlay(port, 16, 44100);
            rejects = which == 0;
            afx_mw_server();
            if (which == 3) {
                assert(!port->live);
            }
            if (which == 2) {
                mwSndSetVol(port, REGION == REGION_JAPAN ? 127 : -127);
            }
            window = which == 2 ? 2 : 0;
            afx_mw_server();
            if (which == 0 || which == 3) {
                produce(1024);
            }
            afx_mw_server();
            assert(accepted == 2048);
            for (int i = 2; i < 10; i++) {
                produce(i * 1024);
            }
            assert(accepted == 10240);
            mwSndClosePort(port);
            afx_mw_server();
            assert(!rings);
            window = which;
        }
    }
    window = 0;
    delayed_music_transfer();
    port = mwSndOpenPort(2);
    produce(0);
    mwSndPlay(port, 16, 44100);
    afx_mw_server();
    skip = 1024;
    produce(2048);
    assert(accepted == 2048 && port->sent == 3072);
    skip = 0;
    mwSndClosePort(port);
    afx_mw_server();
    gain_calls = starts = 0;
    port = mwSndOpenPort(1);
    assert(mwSndPlay(port, 16, 0) != 0);
    mwSndPlay(port, 16, 44100);
    afx_mw_server();
    refuse_gain = RETRY_PASSES;
    mwSndSetVol(port, REGION == REGION_JAPAN ? 255 : -999);
    for (int i = 0; i < RETRY_PASSES; i++) {
        if (i == RETRY_PASSES / 2) {
            mwSndSetVol(port, REGION == REGION_JAPAN ? 127 : -127);
        }
        produce(i * 1024);
        afx_mw_server();
        assert(port->playing && port->live && !port->silent);
        assert(gain_calls == i + 2 && port->stream_vol != port->vol);
        assert(accepted == (i + 1) * 1024);
    }
    afx_mw_server();
    afx_mw_server();
    assert(starts == 1 && gain_calls == RETRY_PASSES + 2);
    assert(port->stream_vol == port->vol);
    lost_stream = 1;
    mwSndSetVol(port, 0);
    afx_mw_server();
    assert(port->silent && !port->playing);
    lost_stream = 0;
    mwSndStop(port);
    mwSndPlay(port, 16, 44100);
    rejects = 100;
    for (int i = 0; i < 100; i++) {
        afx_mw_server();
    }
    assert(port->silent && starts == 1 + RETRY_PASSES);
    mwSndStop(port);
    rejects = 0;
    mwSndPlay(port, 16, 44100);
    afx_mw_server();
    assert(port->playing && !port->silent);
    mwSndStop(port);
    mwSndPlay(port, 16, 44100);
    fatal_start = 1;
    starts = 0;
    afx_mw_server();
    afx_mw_server();
    assert(port->silent && starts == 1);
    fatal_start = 0;
    mwSndStop(port);
    mwSndPlay(port, 16, 44100);
    rejects = 1;
    afx_mw_server();
    mwSndClosePort(port);
    afx_mw_server();
    assert(!rings);
}
