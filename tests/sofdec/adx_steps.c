/* Feed encoded blocks through the decoder and its stream adapter.
 * The test joints record the bytes each side releases and returns. */
#include <assert.h>
#include <string.h>
#include "sdk/sofdec/adx_sjd.c"
#include "sdk/sofdec/adx_bsc.c"
#include "sdk/sofdec/adx_xpnd.c"

static struct adxb_obj decoder;
static ADXSJD_OBJ stream;
static ADXPD_OBJ expander;

enum { SAMPLES = 32, BYTES = 18, RING = 256, STRIDE = RING + SAMPLES };
static Sint16 pcm[2 * STRIDE];
static char encoded[2 * 8 * BYTES];
static SJ_OBJ joints[3];
static int position, calls;
static int put[3], returned[3];

char *SJRBF_GetBufPtr(SJ sj)
{
    assert(sj == &joints[1]);
    return (char *)pcm;
}

static void get_chunk(SJ sj, Sint32 line, Sint32 bytes, SJCK *chunk)
{
    int channel = sj - joints - 1;
    assert(line == SJ_LIN_FREE);
    chunk->data = (char *)&pcm[channel * STRIDE + position];
    chunk->len = decoder.pcmbsize * sizeof(Sint16);
    assert(chunk->len <= bytes);
}

static void put_chunk(SJ sj, Sint32 line, SJCK *chunk)
{
    assert(line == (sj == joints ? SJ_LIN_FREE : SJ_LIN_DATA));
    put[sj - joints] = chunk->len;
}

static void unget_chunk(SJ sj, Sint32 line, SJCK *chunk)
{
    assert(line == (sj == joints ? SJ_LIN_DATA : SJ_LIN_FREE));
    returned[sj - joints] = chunk->len;
}

static void trap(void *obj)
{
    assert(obj == &stream);
    assert(stream.trapcnt == stream.trapnsmpl);
    calls++;
}

static SJ_IF methods = {
    .GetChunk = get_chunk, .PutChunk = put_chunk, .UngetChunk = unget_chunk};

static void start(int channels, int left, int size)
{
    int i;
    memset(&decoder, 0, sizeof(decoder));
    memset(&expander, 0, sizeof(expander));
    memset(&stream, 0, sizeof(stream));
    memset(pcm, 0, sizeof(pcm));
    memset(encoded, 0, sizeof(encoded));
    for (i = 0; i < 8 * channels; i++) {
        memset(encoded + BYTES * i + 2, 0x11 * (1 + i % channels), BYTES - 2);
    }
    for (i = 0; i <= channels; i++) {
        joints[i].vtbl = &methods;
    }
    calls = 0;
    stream.adxb = &decoder;
    stream.sji = joints;
    stream.sjo[0] = &joints[1];
    stream.sjo[1] = &joints[2];
    stream.maxdecsmpl = size;
    stream.trapnsmpl = left;
    stream.trapfunc = trap;
    stream.trapobj = &stream;
    decoder.xpd = &expander;
    decoder.pcmbuf = decoder.dec.obuf = pcm;
    decoder.pcmbsize = decoder.dec.obufsize = size;
    decoder.pcmbdist = decoder.dec.obufdist = STRIDE;
    decoder.nch = decoder.dec.nch = channels;
    decoder.blklen = decoder.dec.blklen = BYTES;
    decoder.blksmpl = decoder.dec.blksmpl = SAMPLES;
    decoder.format = ADXB_FORMAT_ADX;
    decoder.total = 4096;
    decoder.get_wr = adxsjd_get_wr;
    decoder.get_obj = &stream;
    decoder.add_wr = adxb_DefAddWr;
    decoder.add_obj = &decoder;
}

static void step(int offset, int blocks, int consumed, int samples)
{
    int i, j;
    int before = stream.decpos;
    int bytes = stream.decdtlen;
    position = offset;
    memset(put, -1, sizeof(put));
    memset(returned, -1, sizeof(returned));
    stream.ick.data = encoded;
    stream.ick.len = blocks * BYTES;
    ADXB_EntryData(&decoder, (Sint8 *)encoded, stream.ick.len);
    ADXB_Start(&decoder);
    ADXB_ExecOneAdx(&decoder);
    adxsjd_decexec_end(&stream);
    assert(put[0] == consumed * BYTES);
    assert(returned[0] == (blocks - consumed) * BYTES);
    for (i = 0; i < decoder.nch; i++) {
        assert(put[i + 1] == 2 * samples);
        assert(returned[i + 1] == 2 * (decoder.pcmbsize - samples));
        for (j = 0; j < samples; j++) {
            assert(pcm[i * STRIDE + (offset + j) % decoder.pcmbsize] == i + 1);
        }
    }
    assert(stream.decdtlen == bytes + consumed * BYTES);
    assert(stream.trapdtlen == stream.decdtlen);
    assert(stream.decpos == before + samples);
    assert(stream.decnsmpl == stream.decpos);
    assert(stream.trapcnt == stream.decpos);
    assert(calls == (stream.decpos == stream.trapnsmpl));
}

int main(void)
{
    int channels, left, offered;
    for (channels = 1; channels <= 2; channels++) {
        for (left = 1; left <= RING; left++) {
            for (offered = 1; offered <= 8; offered++) {
                int samples =
                    offered * SAMPLES < left ? offered * SAMPLES : left;
                int used = (samples + SAMPLES - 1) / SAMPLES;
                start(channels, left, RING);
                step(0, channels * offered, channels * used, samples);
            }
        }
    }
    /* Without a trap, a partial pair stays on the input joint. */
    start(2, -1, RING);
    step(0, 5, 4, 64);

    /* Two pairs cross the ring boundary with 33 samples still to go.
     * The trap belongs to the next step, after four pairs in all. */
    start(2, 97, 128);
    step(80, 4, 4, 64);
    step(16, 4, 4, 33);
    assert(stream.trapdtlen == 144);

    /* An end marker in the right block leaves an unmatched left block.
     * Release its bytes and report the error. Neither ring gets it. */
    assert(!adxpd_internal_error);
    start(2, 97, RING);
    encoded[3 * BYTES] = (char)0x80;
    step(0, 4, 3, 32);
    assert(adxpd_internal_error);
    return 0;
}
