#include <assert.h>
#include "engine/dc/aicaflow/sfx.c"

static uint32_t now;
static int active, patches, stops, busy;
uint64_t afx_host_timer_ms_gettime64(void)
{
    return now;
}
int afx_instance_activate(afx_asset_t flow, afx_instance_t *id)
{
    if (busy) {
        return -AFX_BUSY;
    }
    *id = ++active;
    return 0;
}
int afx_instance_replace(afx_instance_t old, afx_asset_t flow,
                         afx_instance_t *id)
{
    assert(0);
    return 0;
}
int afx_instance_stop(afx_instance_t id)
{
    stops++;
    return 0;
}
int afx_instance_patch(afx_instance_t id, uint8_t ch, uint32_t mask,
                       const uint16_t *data)
{
    patches++;
    return 0;
}
int afx_instance_lanes_set(afx_instance_t id, uint32_t mod, uint8_t first,
                           uint32_t mask, const uint8_t values[32])
{
    return 0;
}

static void sequence(const uint8_t *data, uint32_t size)
{
    players[0] = (struct player){.data = data,
                                 .size = size,
                                 .rate = 1024,
                                 .unit = ONE,
                                 .playing = 1,
                                 .seen = now};
    afx_sfx_frame();
}

#include <format/src/codec.c>
static int refuse, releases;
int afx_asset_reserve(uint32_t count)
{
    return 0;
}
uint32_t afx_asset_size(afx_asset_t asset)
{
    return 10000;
}
int afx_asset_release(afx_asset_t asset)
{
    releases++;
    return 0;
}
int afx_bank_flow_upload(const afx_bank_t *bank, const void *data,
                         uint32_t size, afx_asset_t *flow)
{
    if (refuse) {
        return -AFX_NO_AICA_RAM;
    }
    *flow = 1;
    return 0;
}

static void banks(void)
{
    uint8_t bank[0x70 + 3 * SPLIT] = "SMPB";
    afx_write32(bank + BANK_PROGRAM_COUNT, 1);
    afx_write32(bank + BANK_PROGRAMS, 0x30);
    afx_write32(bank + 0x30, 0x40);
    afx_write32(bank + 0x40, 0x50);
    afx_write32(bank + 0x50, 1);
    afx_write32(bank + 0x50 + LAYER_SPLITS, 0x70);
    afx_write16(bank + 0x70 + 6, 4410);
    refuse = 1;
    assert(afx_sfx_programs_attach(1, bank, sizeof(bank), 42) != 0);
    assert(!programs_find(1) && afx_sfx_counts.flow_failures == 1);
    refuse = 0;
    afx_write32(bank + 0x50, 3);
    memcpy(bank + 0x70 + SPLIT, bank + 0x70, SPLIT);
    afx_write16(bank + 0x70 + 2 * SPLIT, CONTROL_NOISE);
    assert(!afx_sfx_programs_attach(1, bank, sizeof(bank), 42));
    assert(programs_find(1)->playable == 2 && afx_sfx_counts.partial == 1);
    afx_sfx_programs_detach(1);
    assert(releases == 1 && !flow_count);
}

static void gates(void)
{
    static const uint8_t control[] = {0, 60,  100, 200, 50, MIDI_PROGRAM,
                                      0, 200, 0x80};
    static const uint8_t same[] = {0,           60, 100, 200, 50,
                                   EVENT_TEMPO, 0,  64,  200, 0x80};
    static const uint8_t truncated[] = {0, 60,          100, 10,
                                        1, EVENT_TEMPO, 255, 255};
    static const uint8_t zero[] = {0, 60, 100, 0, 0, 0x80};
    static const uint8_t pedal[] = {MIDI_CONTROL, 64,  127, 0,   0,
                                    60,           100, 5,   10,  MIDI_CONTROL,
                                    64,           0,   10,  0x80};
    uint8_t many[5 + 3 * EVENTS_A_FRAME + 5] = {0, 60, 100, 15, 10};
    uint8_t *tempo = many + 5 + 3 * EVENTS_A_FRAME;

    /* A stalled frame advances both sequences by just 100 steps. */
    for (int i = 0; i < 2; i++) {
        sequence(i ? same : control, i ? sizeof(same) : sizeof(control));
        now += 250;
        afx_sfx_frame();
        assert(players[0].step == 100 && voices[0].state == VOICE_ON);
        now += 100;
        afx_sfx_frame();
        assert(voices[0].state == VOICE_FREE);
    }

    /* Time left at the event limit belongs to the new tempo. */
    for (int i = 0; i < EVENTS_A_FRAME; i++) {
        many[5 + 3 * i] = MIDI_PROGRAM;
    }
    memcpy(tempo, (uint8_t[]){EVENT_TEMPO, 1, 64, 20, 0x80}, 5);
    for (int dt = 1; dt <= 17; dt += 16) {
        sequence(many, sizeof(many));
        for (int t = 0; t < 17; t += dt) {
            now += dt;
            afx_sfx_frame();
        }
        afx_sfx_frame();
        assert(players[0].step == 11 && voices[0].state == VOICE_ON);
        now += 18;
        afx_sfx_frame();
        assert(voices[0].state == VOICE_FREE);
    }

    sequence(truncated, sizeof(truncated));
    now += 9;
    afx_sfx_frame();
    assert(!players[0].playing && players[0].unit == ONE);
    assert(voices[0].state == VOICE_ON);
    now++;
    afx_sfx_frame();
    assert(voices[0].state == VOICE_FREE);

    /* Even a zero gate sounds for one frame. */
    sequence(zero, sizeof(zero));
    assert(!players[0].playing && voices[0].state == VOICE_ON);
    afx_sfx_frame();
    assert(voices[0].state == VOICE_FREE);

    /* The pedal holds a gated note. A direct MIDI note on the same
     * port has no gate and only ends when the port is stopped. */
    sequence(pedal, sizeof(pedal));
    afx_sfx_midi(0, MIDI_NOTE_ON, 61, 127, 1);
    now += 7;
    afx_sfx_frame();
    assert(voices[0].state == VOICE_ON && voices[1].state == VOICE_ON);
    now += 3;
    afx_sfx_frame();
    assert(voices[0].state == VOICE_FREE && voices[1].state == VOICE_ON);
    afx_sfx_port_stop(0);
    sequence(zero, sizeof(zero));
    assert(voices[0].state == VOICE_ON && voices[1].state == VOICE_FREE);
}

int main(void)
{
    static struct split split = {
        .flow = 1, .loop_end = 4410, .key_high = 127, .cents = -6000};
    static struct layer layers[LAYERS] = {
        {.count = 1, .bend_up = 2, .bend_down = 2}};
    static const uint8_t tempo[] = {
        MIDI_CONTROL, 7, 100, 10, EVENT_TEMPO, 1, 64, 10,
        MIDI_CONTROL, 7, 10,  0,  0x80};
    static const uint8_t sustain[] = {MIDI_CONTROL, 64,  127, 0, 0,
                                      60,           100, 10,  1, 0x80};
    static struct effect_work effects;
    afx_sfx_init(&effects);
    banks();
    program_banks[0] = (struct programs){.layers = layers,
                                         .program_count = 1,
                                         .splits = &split,
                                         .split_count = 1};
    for (int dt = 1; dt <= 20; dt += 19) {
        sequence(tempo, sizeof(tempo));
        for (int t = 0; t < 20; t += dt) {
            now += dt;
            afx_sfx_frame();
        }
        assert(players[0].step == 12 && channels[0][0].volume == 100);
        now += 40;
        afx_sfx_frame();
        assert(channels[0][0].volume == 10 && !players[0].playing);
    }
    now = 1000;
    afx_sfx_midi(0, MIDI_NOTE_ON, 60, 127, 1);
    afx_sfx_frame();
    assert(voices[0].end == 1150);
    for (int i = 0; i < 100; i++) {
        now += 20;
        afx_sfx_midi(0, MIDI_BEND, 0, 64, 1);
        afx_sfx_frame();
    }
    assert(patches == 1 && stops == 1);
    split.flags = SPLIT_LOOPS;
    for (int eof = 0; eof < 2; eof++) {
        sequence(sustain, sizeof(sustain) - eof);
        now += 17;
        afx_sfx_frame();
        assert(!channels[0][0].sustain && !players[0].playing);
        now += 10000;
        afx_sfx_frame();
        assert(stops == 2 + eof);
    }
    now = UINT32_MAX - 50;
    busy = 1;
    afx_sfx_midi(0, MIDI_NOTE_ON, 61, 127, 1);
    afx_sfx_midi(0, MIDI_NOTE_ON, 60, 127, 1);
    afx_sfx_frame();
    now += 99;
    afx_sfx_frame();
    assert(voices[1].state == VOICE_START);
    busy = 0;
    now++;
    afx_sfx_frame();
    assert(afx_sfx_counts.dropped == 2 && active == 3);
    gates();
    return 0;
}
