/* the sound library's MIDI over AICAflow, as sfx.h says.
 *
 * a program bank's header holds the offset of its programs' table at 0x10
 * and their count at 0x14, and the offset of its curves at 0x18 and their
 * count at 0x1c. a curve maps 0 to 127 to a level of 0 to 127. a program
 * holds the offsets of its four layers, 0 for none. a layer holds its count
 * of splits, the offset of the first, and how far a full bend moves its
 * notes, up and down, in semitones. a split is 48 bytes: the registers, its
 * key and velocity ranges, its own note, its fine tune in cents and its
 * curve. offsets count from the bank's start. a sequence bank holds its
 * count of sequences at 12 and the offset of each from 16. a sequence holds
 * its events from 12.
 *
 * the levels and the pan are as the PC backend of the first game's port
 * reads its own driver's (sonic-adventure's engine/pc/sound.cpp). the splits
 * are as manatools reads them (github.com/dakrk/manatools,
 * src/manatools/mpb.cpp), and the sequences' events and their time as
 * AICAforge's afx_mlt does (src/afx_mlt_c.c) */
#include <engine/dc/aicaflow/aicaflow_sound.h>
#include <engine/dc/aicaflow/sfx.h>

#include <aicaflow/bank.h>
#include <aicaflow/codec.h>
#include <aicaflow/host.h>
#include <platform_shim.h>

#include <stddef.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>

/* the voices kept at once. AICAflow's channels and instances bound the
 * voices that sound */
#define VOICES 64
/* the most splits a program bank may hold, all programs together */
#define SPLITS_MOST 4096
#define LAYERS 4
#define CURVE 128

/* a program bank's header, a layer's head and a split */
#define BANK_HEADER 0x30
#define BANK_PROGRAMS 0x10
#define BANK_PROGRAM_COUNT 0x14
#define BANK_CURVES 0x18
#define BANK_CURVE_COUNT 0x1c
#define PROGRAMS_MOST 128
#define CURVES_MOST 128
#define LAYER_HEAD 0x10
#define LAYER_SPLITS 0x04
#define LAYER_BEND_UP 0x0c
#define LAYER_BEND_DOWN 0x0d
#define SPLIT 0x30
#define SPLITS_IN_LAYER_MOST 128
#define SPLIT_KEY_LOW 0x24
#define SPLIT_KEY_HIGH 0x25
#define SPLIT_BASE 0x26
#define SPLIT_FINE 0x27
#define SPLIT_CURVE 0x2a
#define SPLIT_VELOCITY_LOW 0x2b
#define SPLIT_VELOCITY_HIGH 0x2c
/* a bend range of 0 bends 2 semitones */
#define BEND_DEFAULT 2

/* the bits of a channel's CONTROL word: the sample address's high bits, its
 * format, its loop, a source of noise in place of a sample, and the key */
#define CONTROL_ADDRESS 0x007f
#define CONTROL_FORMAT_SHIFT 7
#define CONTROL_FORMAT 3
#define CONTROL_LOOP 0x0200
#define CONTROL_NOISE 0x0400
#define CONTROL_KEY 0xc000
#define FORMAT_PCM16 0
#define FORMAT_PCM8 1

/* ENV_DR: the release rate, and the key rate scaling. a KRS of 15 scales
 * nothing */
#define ENV_RATE 0x1f
#define ENV_KRS_SHIFT 10
#define ENV_KRS 15
#define KRS_NONE 15
/* PITCH: the octave, -8 to 7, over the fraction of an octave in 1024ths */
#define PITCH_OCTAVE_SHIFT 11
#define PITCH_OCTAVE 15
#define PITCH_FNS 0x3ff
/* DIRECT: the direct level over the pan. MIX: the total level, the
 * attenuation in 0.375 dB steps, over the filter's bits */
#define DIRECT_LEVEL 0xff00
#define MIX_TOTAL_SHIFT 8
#define MIX_LOW 0x00ff

/* a sequence bank's header and a sequence's. a sequence holds, at
 * SEQUENCE_RATE, 65536 over the steps of a quarter note, and at
 * SEQUENCE_TEMPO a quarter note's milliseconds: a step lasts their product
 * in 65536ths of a millisecond. its events follow, as AICAforge's afx_mlt
 * reads them. each ends in its step, the steps until the next: two bytes
 * where a note's first byte has NOTE_LONG_STEP, or another event's first
 * data byte DATA_LONG_STEP, else one. a note, below 0x80, holds its channel,
 * its key, its velocity and its gate, the steps it sounds, in one byte more
 * than NOTE_GATE_SHIFT leaves of its first. a controller, a program, a
 * channel's pressure and a bend are MIDI's, the bend with its high byte
 * alone. EVENT_REFERENCE plays so many events from an offset in the
 * sequence, EVENT_LOOP marks a loop's start and then its end, EVENT_TEMPO
 * sets the tempo, and any other byte ends the sequence. before an event,
 * EVENT_GATE_MORE to EVENT_MORE_LAST add to its gate or, from
 * EVENT_STEP_MORE, to its step */
#define SEQUENCE_BANK_HEADER 16
#define SEQUENCE_COUNT 12
#define SEQUENCE_HEADER 12
#define SEQUENCE_RATE 4
#define SEQUENCE_TEMPO 8
#define NOTE_GATE_SHIFT 5
#define NOTE_LONG_STEP 0x10
#define DATA_LONG_STEP 0x80
#define EVENT_REFERENCE 0x81
#define EVENT_LOOP 0x82
#define EVENT_TEMPO 0x84
#define EVENT_GATE_MORE 0x88
#define EVENT_STEP_MORE 0x8c
#define EVENT_MORE_LAST 0x8f
/* the events of a sequence one frame plays at most, and the most time a
 * frame counts: a sequence waits out a longer halt of the game's */
#define EVENTS_A_FRAME 64
#define STALL_MS 100

#define MIDI_NOTE_OFF 0x80
#define MIDI_NOTE_ON 0x90
#define MIDI_CONTROL 0xb0
#define MIDI_PROGRAM 0xc0
#define MIDI_BEND 0xe0
#define MIDI_KIND 0xf0
#define MIDI_CHANNEL 0x0f
#define MIDI_DATA 0x7f
#define MIDI_MAX 127
#define CONTROL_BANK 0
#define CONTROL_BANK_LOW 32
#define CONTROL_VOLUME 7
#define CONTROL_PAN 10
#define CONTROL_EXPRESSION 11
/* the pedal that holds a sequence's notes past their gates, down from
 * SUSTAIN_DOWN */
#define CONTROL_SUSTAIN 64
#define SUSTAIN_DOWN 64
#define CONTROL_SOUND_OFF 120
#define CONTROL_RESET 121
#define CONTROL_NOTES_OFF 123
#define BEND_MIDDLE 0x2000
#define BEND_BITS 7

/* the chip's rate, and Q16's one */
#define RATE 44100
#define ONE 65536
#define CENTS_OCTAVE 1200
#define CENTS_SEMITONE 100
/* a voice of a sample that doesn't loop stops this long after its end */
#define ONE_SHOT_SLACK_MS 50
/* the longest wait for a release to end */
#define RELEASE_MOST_MS 8000
/* how long a voice may wait for AICAflow to take its start */
#define START_WAIT_MS 100
/* the identity of a bank AICAflow holds for the effects, with its asset */
#define BANK_ID 0x58464653

/* a voice's state, and the patches it waits to send */
enum { VOICE_FREE, VOICE_START, VOICE_ON, VOICE_RELEASE };
#define SEND_RELEASE 0x01
#define SEND_PITCH 0x02
#define SEND_DIRECT 0x04
#define SEND_MIX 0x08
#define SEND_ALL (SEND_PITCH | SEND_DIRECT | SEND_MIX)

/* what a frame's call of AICAflow came to: go on, or wait for the next
 * frame, where AICAflow's queue is full */
enum { GO_ON, BLOCKED };

#define SPLIT_LOOPS 0x01
#define SPLIT_OWNS_FLOW 0x02

/* a split, as a note needs it, and the flow that plays it */
struct split {
    afx_asset_t flow; /* or AFX_ASSET_INVALID where it can't play */
    /* the pitch of key 0 in cents above the chip's rate: the split's own,
     * less its note's, and its fine tune */
    int32_t cents;
    uint16_t env_dr;
    uint16_t direct;
    uint16_t mix;
    uint16_t loop_end; /* the samples the split plays, without a loop */
    uint8_t key_low;
    uint8_t key_high;
    uint8_t velocity_low;
    uint8_t velocity_high; /* 0 takes any velocity */
    uint8_t curve;
    uint8_t flags; /* the SPLIT_ bits */
};

/* a layer: count splits from first in its bank's table */
struct layer {
    uint16_t first;
    uint8_t count;
    uint8_t bend_up;
    uint8_t bend_down;
};

/* a program bank, attached while layers isn't null */
struct programs {
    afx_bank_t bank;
    uint32_t program_count;
    struct layer *layers; /* LAYERS for each program */
    struct split *splits;
    uint32_t split_count;
    uint32_t playable;
    uint8_t *curves; /* CURVE for each */
    uint32_t curve_count;
};

/* a sequence bank, attached while data isn't null */
struct sequences {
    uint8_t *data;
    uint32_t size;
};

struct channel {
    uint8_t bank;
    uint8_t program;
    uint8_t volume;
    uint8_t expression;
    uint8_t pan;
    uint8_t sustain; /* whether the pedal holds its notes past their gates */
    uint16_t bend;
};

struct voice {
    afx_instance_t instance;
    uint32_t born; /* when the note came, in milliseconds */
    uint32_t end; /* when to stop it, or 0 for never */
    uint32_t gate; /* end step while playing, then time in milliseconds */
    uint32_t pitched;
    float remaining; /* fraction of a one-shot left at pitched */
    float duration; /* milliseconds for the whole sample at that pitch */
    struct programs *programs;
    uint16_t split;
    uint8_t state;
    uint8_t gated; /* sequence note, including a gate of zero steps */
    uint8_t send; /* the SEND_ bits */
    uint8_t port;
    uint8_t channel;
    uint8_t key;
    uint8_t velocity;
    uint8_t priority;
    uint8_t bend_up;
    uint8_t bend_down;
};

/* a port's sequence as it plays */
struct player {
    const uint8_t *data; /* the sequence, from its header */
    uint32_t size; /* the bytes from there to its bank's end */
    uint32_t at; /* the next event */
    uint32_t back; /* where a reference goes on once its events are played */
    uint32_t loop; /* the event after the loop's first mark, or 0 */
    uint32_t unit; /* a step's length, in 65536ths of a millisecond */
    uint32_t rest; /* the time that isn't a whole step yet, in those */
    uint32_t step; /* the steps that have passed */
    uint32_t next; /* the step the next event comes at */
    uint32_t seen; /* when the steps were last counted */
    uint16_t rate; /* SEQUENCE_RATE's */
    uint8_t left; /* the events a reference has yet to play */
    uint8_t playing;
    int8_t bank;
    uint8_t priority;
};

/* 2 to the power i/12, in 65536ths, for i from 0 to 12: a semitone's steps,
 * and straight between */
static const uint32_t semitones[13] = {65536,  69433,  73562, 77936,  82570,
                                       87480,  92682,  98193, 104032, 110218,
                                       116772, 123715, 131072};
/* the total level a velocity, volume or expression of 0 to 127 adds, for a
 * bank without curves: 46 for each halving below 127 */
static const uint8_t falls[128] = {
    255, 255, 255, 249, 229, 215, 203, 192, 183, 176, 169, 162, 157, 151, 146,
    142, 137, 133, 130, 126, 123, 119, 116, 113, 111, 108, 105, 103, 100, 98,
    96,  94,  91,  89,  87,  86,  84,  82,  80,  78,  77,  75,  73,  72,  70,
    69,  67,  66,  65,  63,  62,  61,  59,  58,  57,  56,  54,  53,  52,  51,
    50,  49,  48,  47,  45,  44,  43,  42,  41,  40,  40,  39,  38,  37,  36,
    35,  34,  33,  32,  32,  31,  30,  29,  28,  27,  27,  26,  25,  24,  24,
    23,  22,  21,  21,  20,  19,  19,  18,  17,  17,  16,  15,  15,  14,  13,
    13,  12,  11,  11,  10,  10,  9,   8,   8,   7,   7,   6,   5,   5,   4,
    4,   3,   3,   2,   2,   1,   1,   0};
/* the chip's pan for a MIDI pan of 0 to 127. the side away from the pan
 * falls as the MIDI pan's share of it does, in the chip's 3 dB steps, to
 * silence at 0 or 127. 0x10 lowers the right, for a pan to the left */
static const uint8_t pans[128] = {
    0x1f, 0x1c, 0x1a, 0x19, 0x18, 0x17, 0x17, 0x16, 0x16, 0x16, 0x15, 0x15,
    0x15, 0x15, 0x14, 0x14, 0x14, 0x14, 0x14, 0x14, 0x13, 0x13, 0x13, 0x13,
    0x13, 0x13, 0x13, 0x12, 0x12, 0x12, 0x12, 0x12, 0x12, 0x12, 0x12, 0x12,
    0x12, 0x12, 0x12, 0x11, 0x11, 0x11, 0x11, 0x11, 0x11, 0x11, 0x11, 0x11,
    0x11, 0x11, 0x11, 0x11, 0x11, 0x11, 0x10, 0x10, 0x10, 0x10, 0x10, 0x10,
    0x10, 0x10, 0x10, 0x10, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
    0x00, 0x00, 0x01, 0x01, 0x01, 0x01, 0x01, 0x01, 0x01, 0x01, 0x01, 0x01,
    0x01, 0x01, 0x01, 0x01, 0x01, 0x01, 0x02, 0x02, 0x02, 0x02, 0x02, 0x02,
    0x02, 0x02, 0x02, 0x02, 0x02, 0x03, 0x03, 0x03, 0x03, 0x03, 0x03, 0x03,
    0x03, 0x04, 0x04, 0x04, 0x04, 0x04, 0x05, 0x05, 0x05, 0x05, 0x06, 0x06,
    0x06, 0x07, 0x07, 0x08, 0x09, 0x0a, 0x0c, 0x0f};
/* the share of an octave that each quarter of the four rates in which a
 * decay's time halves leaves of it, in thousandths */
static const uint16_t rate_quarters[4] = {1000, 841, 707, 595};

#ifdef AICAFLOW_REPORT
struct afx_sfx_counts afx_sfx_counts;
#endif
static struct programs program_banks[SFX_BANKS];
static struct sequences sequence_banks[SFX_BANKS];
struct effect_work {
    struct channel channel[SFX_PORTS][SFX_CHANNELS];
    struct voice voice[VOICES];
    struct player player[SFX_PORTS];
};

static struct channel (*channels)[SFX_CHANNELS];
static struct voice *voices;
static struct player *players;
/* what each port's volume adds to its voices' total level */
static uint8_t port_falls[SFX_PORTS];
/* what the bytes EVENT_GATE_MORE and EVENT_STEP_MORE onward add */
static const uint16_t gate_more[4] = {0x200, 0x800, 0x1000, 0x2000};
static const uint16_t step_more[4] = {0x100, 0x200, 0x800, 0x1000};
static int mono;
/* the flows of the attached program banks */
static uint32_t flow_count;

static uint32_t now_ms(void)
{
    return (uint32_t)afx_host_timer_ms_gettime64();
}

/* A voice's end of 0 means it never stops. */
static uint32_t at(uint32_t t)
{
    return t != 0 ? t : 1;
}

/* whether the time when has come by now */
static int passed(uint32_t now, uint32_t when)
{
    return (int32_t)(now - when) >= 0;
}

uint32_t afx_sfx_work_size(void)
{
    return sizeof(struct effect_work);
}

void afx_sfx_init(void *work)
{
    struct effect_work *effects = work;
    int port;
    int i;

    memset(effects, 0, sizeof(*effects));
    voices = effects->voice;
    players = effects->player;
    channels = effects->channel;
    for (port = 0; port < SFX_PORTS; port++) {
        for (i = 0; i < SFX_CHANNELS; i++) {
            struct channel *channel = &channels[port][i];

            channel->bank = 0;
            channel->program = 0;
            channel->volume = 100;
            channel->expression = MIDI_MAX;
            channel->pan = 64;
            channel->sustain = 0;
            channel->bend = BEND_MIDDLE;
        }
    }
}

/* the cents of a PITCH word above the chip's rate */
static int32_t pitch_cents(uint16_t word)
{
    int32_t octave = (word >> PITCH_OCTAVE_SHIFT) & PITCH_OCTAVE;
    uint32_t ratio = ONE + ((uint32_t)(word & PITCH_FNS) << 6);
    int32_t i = 0;

    if (octave > 7) {
        octave -= 16;
    }
    while (i < 11 && semitones[i + 1] <= ratio) {
        i++;
    }
    return octave * CENTS_OCTAVE + i * CENTS_SEMITONE +
           (int32_t)((ratio - semitones[i]) * CENTS_SEMITONE /
                     (semitones[i + 1] - semitones[i]));
}

/* 2 to the power cents/1200: the ratio within its octave, in 65536ths, and
 * the octave */
static uint32_t cents_ratio(int32_t cents, int32_t *octave)
{
    int32_t whole = cents >= 0 ? cents / CENTS_OCTAVE
                               : -((CENTS_OCTAVE - 1 - cents) / CENTS_OCTAVE);
    int32_t rest = cents - whole * CENTS_OCTAVE;
    int32_t i = rest / CENTS_SEMITONE;
    int32_t part = rest % CENTS_SEMITONE;

    *octave = whole;
    return semitones[i] +
           (semitones[i + 1] - semitones[i]) * (uint32_t)part / CENTS_SEMITONE;
}

/* the PITCH word of cents above the chip's rate, held to the chip's range */
static uint16_t pitch_word(int32_t cents)
{
    int32_t octave;
    uint32_t ratio = cents_ratio(cents, &octave);
    uint32_t fns = (ratio - ONE + 32) >> 6;

    if (octave < -8) {
        return (uint16_t)(8 << PITCH_OCTAVE_SHIFT);
    }
    if (octave > 7) {
        return (uint16_t)(7 << PITCH_OCTAVE_SHIFT | PITCH_FNS);
    }
    if (fns > PITCH_FNS) {
        fns = PITCH_FNS;
    }
    return (uint16_t)(((uint32_t)octave & PITCH_OCTAVE) << PITCH_OCTAVE_SHIFT |
                      fns);
}

static const struct split *voice_split(const struct voice *voice)
{
    return &voice->programs->splits[voice->split];
}

/* the voice's pitch in cents above the chip's rate: the split's for its
 * key, and the channel's bend */
static int32_t voice_cents(const struct voice *voice)
{
    const struct channel *channel = &channels[voice->port][voice->channel];
    int32_t bend = (int32_t)channel->bend - BEND_MIDDLE;
    int32_t range = bend >= 0 ? voice->bend_up : voice->bend_down;

    return voice_split(voice)->cents + CENTS_SEMITONE * voice->key +
           bend * range * CENTS_SEMITONE / BEND_MIDDLE;
}

/* the total level x of 0 to 127 adds by the bank's curve, or by falls for
 * a bank without curves */
static int32_t level_fall(const struct programs *programs, uint32_t curve,
                          int32_t x)
{
    int32_t level;

    if (programs->curve_count == 0) {
        return falls[x];
    }
    if (curve >= programs->curve_count) {
        curve = 0;
    }
    level = programs->curves[curve * CURVE + (uint32_t)x];
    /* a level past 127 would take the gain past full scale */
    return 2 * (MIDI_MAX - (level > MIDI_MAX ? MIDI_MAX : level));
}

/* level once add, in 255ths of the room between level and 255, is added */
static int32_t level_add(int32_t level, int32_t add)
{
    return level + add * (255 - level) / 255;
}

/* the MIX word: the split's total level less the velocity by its curve, the
 * channel's volume and expression by the bank's first, and the port's
 * volume */
static uint16_t voice_mix(const struct voice *voice)
{
    const struct split *split = voice_split(voice);
    const struct channel *channel = &channels[voice->port][voice->channel];
    int32_t total = split->mix >> MIX_TOTAL_SHIFT;

    total = level_add(
        total, level_fall(voice->programs, split->curve, voice->velocity));
    total = level_add(total, level_fall(voice->programs, 0, channel->volume));
    total =
        level_add(total, level_fall(voice->programs, 0, channel->expression));
    total += port_falls[voice->port];
    if (total > 255) {
        total = 255;
    }
    return (uint16_t)((uint32_t)total << MIX_TOTAL_SHIFT |
                      (split->mix & MIX_LOW));
}

/* the DIRECT word: the split's direct level at the channel's pan, which
 * stands in for the split's own */
static uint16_t voice_direct(const struct voice *voice)
{
    const struct split *split = voice_split(voice);
    const struct channel *channel = &channels[voice->port][voice->channel];

    return (uint16_t)((split->direct & DIRECT_LEVEL) |
                      (mono ? 0 : pans[channel->pan]));
}

/* how long a release at the split's rate takes over the chip's whole range,
 * or at least that, at a pitch of cents. the chip doubles a rate and adds
 * the key's scaling to it. the time halves for each four of that, from
 * about 118 seconds at 2, and this adds half again. 0 is a release that
 * never ends */
static uint32_t release_ms(const struct split *split, int32_t cents)
{
    int32_t rate = split->env_dr & ENV_RATE;
    int32_t krs = (split->env_dr >> ENV_KRS_SHIFT) & ENV_KRS;
    int32_t octave;
    uint32_t ms;

    if (rate == 0) {
        return 0;
    }
    (void)cents_ratio(cents, &octave);
    rate = 2 * rate + (krs != KRS_NONE ? 2 * (octave + krs) : 0);
    if (rate < 2) {
        return RELEASE_MOST_MS;
    }
    if (rate > 63) {
        rate = 63;
    }
    ms = (118200U >> ((rate - 2) / 4)) * rate_quarters[(rate - 2) % 4] / 1000;
    ms = ms * 3 / 2 + 1;
    return ms < RELEASE_MOST_MS ? ms : RELEASE_MOST_MS;
}

/* how long the split's sample plays at a pitch of cents, without slack.
 * the pitch holds to the chip's eight octaves either way, as pitch_word's.
 * in float, whose division the SH-4 does itself, where 64-bit integers
 * took libgcc's __udivdi3, half a kilobyte of the main image; it may come
 * out 1 ms short or long of the exact time, which the slack covers. every
 * conversion goes through int32_t, which the FPU converts itself */
static float sample_ms(const struct split *split, int32_t cents)
{
    int32_t octave;
    float ms;
    uint32_t ratio = cents_ratio(cents, &octave);

    if (octave < -8) {
        ratio = ONE;
        octave = -8;
    } else if (octave > 7) {
        ratio = 2 * ONE;
        octave = 7;
    }
    ms = (float)(int32_t)split->loop_end * (65536000.0F / RATE) /
         (float)(int32_t)ratio;
    ms = octave >= 0 ? ms / (float)(1 << octave) : ms * (float)(1 << -octave);
    return ms;
}

static void voice_free(struct voice *voice)
{
    memset(voice, 0, sizeof(*voice));
}

/* stop the voice's instance at once, and free it */
static void voice_stop(struct voice *voice)
{
    if (voice->instance != 0) {
        (void)afx_instance_stop(voice->instance);
    }
    voice_free(voice);
}

/* release the voice, as a note-off does. a voice that hasn't started never
 * sounds. a release that never ends stops it at once */
static void voice_release(struct voice *voice, uint32_t now)
{
    uint32_t ms;
    uint32_t end;

    if (voice->state == VOICE_START) {
        voice_free(voice);
        return;
    }
    if (voice->state != VOICE_ON) {
        return;
    }
    voice->state = VOICE_RELEASE;
    voice->send |= SEND_RELEASE;
    ms = release_ms(voice_split(voice), voice_cents(voice));
    end = at(now + ms);
    if (voice->end == 0 || (int32_t)(end - voice->end) < 0) {
        voice->end = end;
    }
}

/* whether voice gives up its channel before other: one of lower priority
 * first, then one released, then the older */
static int voice_sooner(const struct voice *voice, const struct voice *other)
{
    int released = voice->state == VOICE_RELEASE;
    int other_released = other->state == VOICE_RELEASE;

    if (voice->priority != other->priority) {
        return voice->priority < other->priority;
    }
    if (released != other_released) {
        return released;
    }
    return (int32_t)(voice->born - other->born) < 0;
}

/* the voice whose channel a note of priority may take, of those of no
 * higher priority, or null for none. where started isn't 0, it takes only a
 * voice that has started, and so holds a channel */
static struct voice *voice_victim(uint8_t priority, int started)
{
    struct voice *found = NULL;
    int i;

    for (i = 0; i < VOICES; i++) {
        struct voice *voice = &voices[i];

        if (voice->state == VOICE_FREE || voice->priority > priority ||
            (started && voice->instance == 0)) {
            continue;
        }
        if (found == NULL || voice_sooner(voice, found)) {
            found = voice;
        }
    }
    return found;
}

/* At 100 ms the cue is stale, including when the timer has wrapped. */
static int expire_start(struct voice *voice, uint32_t now)
{
    if (voice->state == VOICE_START &&
        passed(now, voice->born + START_WAIT_MS)) {
        AFX_COUNT(afx_sfx_counts.dropped++);
        voice_free(voice);
        return 1;
    }
    return 0;
}

/* a free voice, or one taken from a voice the note of priority outranks */
static struct voice *voice_take(uint8_t priority, uint32_t now)
{
    struct voice *victim;
    int i;

    for (i = 0; i < VOICES; i++) {
        if (voices[i].state == VOICE_FREE || expire_start(&voices[i], now)) {
            return &voices[i];
        }
    }
    victim = voice_victim(priority, 0);
    if (victim == NULL) {
        return NULL;
    }
    AFX_COUNT(afx_sfx_counts.steals++);
    voice_stop(victim);
    return victim;
}

/* program bank number, or null where none is attached */
static struct programs *programs_find(int number)
{
    return number >= 0 && number < SFX_BANKS &&
                   program_banks[number].layers != NULL
               ? &program_banks[number]
               : NULL;
}

/* whether the voice sounds for port, channel and key, each of which -1
 * takes in full */
static int voice_of(const struct voice *voice, int port, int channel, int key)
{
    return voice->state != VOICE_FREE && (port < 0 || voice->port == port) &&
           (channel < 0 || voice->channel == channel) &&
           (key < 0 || voice->key == key);
}

/* release the voices of port, channel and key, as voice_of takes them */
static void voices_release(int port, int channel, int key)
{
    uint32_t now = now_ms();
    int i;

    for (i = 0; i < VOICES; i++) {
        if (voice_of(&voices[i], port, channel, key)) {
            voice_release(&voices[i], now);
        }
    }
}

/* start a voice for each layer of the channel's program whose splits take
 * the key and velocity. Only sequence notes have a gate. */
static void note_on(int port, int channel_number, uint8_t key, uint8_t velocity,
                    uint8_t priority, int gated, uint32_t gate)
{
    const struct channel *channel = &channels[port][channel_number];
    struct programs *programs = programs_find(channel->bank);
    const struct layer *layers;
    uint32_t now = now_ms();
    int played = 0;
    int i;

    /* a key that sounds already on the channel is released first */
    voices_release(port, channel_number, key);
    if (programs == NULL || channel->program >= programs->program_count) {
        AFX_COUNT(afx_sfx_counts.unplayed++);
        return;
    }
    layers = &programs->layers[channel->program * LAYERS];
    for (i = 0; i < LAYERS; i++) {
        const struct layer *layer = &layers[i];
        uint32_t s;

        for (s = layer->first; s < (uint32_t)layer->first + layer->count; s++) {
            const struct split *split = &programs->splits[s];
            struct voice *voice;

            if (key < split->key_low || key > split->key_high ||
                (split->velocity_high != 0 &&
                 (velocity < split->velocity_low ||
                  velocity > split->velocity_high))) {
                continue;
            }
            if (split->flow == AFX_ASSET_INVALID) {
                break;
            }
            voice = voice_take(priority, now);
            if (voice == NULL) {
                AFX_COUNT(afx_sfx_counts.dropped++);
                break;
            }
            voice->state = VOICE_START;
            voice->born = now;
            voice->gated = gated;
            voice->gate = gate;
            voice->programs = programs;
            voice->split = (uint16_t)s;
            voice->port = (uint8_t)port;
            voice->channel = (uint8_t)channel_number;
            voice->key = key;
            voice->velocity = velocity;
            voice->priority = priority;
            voice->bend_up = layer->bend_up;
            voice->bend_down = layer->bend_down;
            played = 1;
            break;
        }
    }
#ifdef AICAFLOW_REPORT
    if (played) {
        afx_sfx_counts.notes++;
    } else {
        afx_sfx_counts.unplayed++;
    }
#else
    (void)played;
#endif
}

/* mark the patches send for each voice of port and channel, as voice_of
 * takes them */
static void channel_send(int port, int channel, uint8_t send)
{
    int i;

    for (i = 0; i < VOICES; i++) {
        if (voice_of(&voices[i], port, channel, -1)) {
            voices[i].send |= send;
        }
    }
}

static void controller(int port, int channel_number, uint8_t number,
                       uint8_t value)
{
    struct channel *channel = &channels[port][channel_number];

    switch (number) {
    case CONTROL_BANK:
    case CONTROL_BANK_LOW:
        channel->bank = value;
        break;
    case CONTROL_VOLUME:
        channel->volume = value;
        channel_send(port, channel_number, SEND_MIX);
        break;
    case CONTROL_PAN:
        channel->pan = value;
        channel_send(port, channel_number, SEND_DIRECT);
        break;
    case CONTROL_EXPRESSION:
        channel->expression = value;
        channel_send(port, channel_number, SEND_MIX);
        break;
    case CONTROL_SUSTAIN:
        channel->sustain = value >= SUSTAIN_DOWN;
        break;
    case CONTROL_SOUND_OFF:
    case CONTROL_NOTES_OFF:
        voices_release(port, channel_number, -1);
        break;
    case CONTROL_RESET:
        channel->expression = MIDI_MAX;
        channel->sustain = 0;
        channel->bend = BEND_MIDDLE;
        channel_send(port, channel_number, SEND_MIX | SEND_PITCH);
        break;
    default:
        break;
    }
}

void afx_sfx_midi(int port, uint8_t status, uint8_t first, uint8_t second,
                  uint8_t priority)
{
    int channel = status & MIDI_CHANNEL;

    if (port < 0 || port >= SFX_PORTS) {
        return;
    }
    first &= MIDI_DATA;
    second &= MIDI_DATA;
    switch (status & MIDI_KIND) {
    case MIDI_NOTE_OFF:
        voices_release(port, channel, first);
        break;
    case MIDI_NOTE_ON:
        if (second == 0) {
            voices_release(port, channel, first);
        } else {
            note_on(port, channel, first, second, priority, 0, 0);
        }
        break;
    case MIDI_CONTROL:
        controller(port, channel, first, second);
        break;
    case MIDI_PROGRAM:
        channels[port][channel].program = first;
        break;
    case MIDI_BEND: {
        uint16_t bend = (uint16_t)(first | second << BEND_BITS);

        if (channels[port][channel].bend != bend) {
            channels[port][channel].bend = bend;
            channel_send(port, channel, SEND_PITCH);
        }
        break;
    }
    default:
        break;
    }
}

/* the port's sequence ends where it is, and no pedal of its channels holds
 * a note past its gate */
static void port_end(int port)
{
    struct player *player = &players[port];
    int i;

    /* Notes can outlast their sequence. Only then turn their remaining
     * steps into deadlines, measured from the last step we processed. */
    if (player->playing) {
        uint32_t when = player->seen - (player->rest >> 16);

        for (i = 0; i < VOICES; i++) {
            struct voice *voice = &voices[i];

            if (voice->port == port && voice->gated) {
                int32_t left = (int32_t)(voice->gate - player->step);

                voice->gate = when;
                if (left > 0) {
                    voice->gate +=
                        (uint32_t)((uint64_t)left * player->unit >> 16);
                }
            }
        }
        player->playing = 0;
    }
    for (i = 0; i < SFX_CHANNELS; i++) {
        channels[port][i].sustain = 0;
    }
}

/* port_end, and the port's voices are released */
static void port_quiet(int port)
{
    port_end(port);
    voices_release(port, -1, -1);
}

void afx_sfx_port_stop(int port)
{
    port_quiet(port);
}

void afx_sfx_port_volume(int port, int volume)
{
    port_falls[port] = (uint8_t)(volume < 0 ? -volume : 0);
    channel_send(port, -1, SEND_MIX);
}

void afx_sfx_mono(int on)
{
    if (mono != (on != 0)) {
        mono = on != 0;
        channel_send(-1, -1, SEND_DIRECT);
    }
}

/* what a call of AICAflow for a voice came to: the voice goes on, its
 * instance has ended, or AICAflow's queue is full */
static int voice_result(struct voice *voice, int result)
{
    if (result == -AFX_IPC_FULL || result == -AFX_BUSY) {
        return BLOCKED;
    }
    if (result != 0) {
        voice_free(voice);
    }
    return GO_ON;
}

/* send the voice's waiting release, and its patches in one */
static int voice_patch(struct voice *voice)
{
    static const uint8_t muted[32] = {1};
    const struct split *split = voice_split(voice);
    int32_t cents = voice_cents(voice);
    uint16_t values[3];
    uint32_t mask = 0;
    int count = 0;
    int result;

    /* the flow's one lane muted keys its channel off, so that it sounds its
     * release */
    if (voice->send & SEND_RELEASE) {
        result =
            afx_instance_lanes_set(voice->instance, AFX_LANE_MUTE, 0, 1, muted);
        if (result != 0) {
            return voice_result(voice, result);
        }
        voice->send &= ~SEND_RELEASE;
    }
    /* in the fields' order, as afx_instance_patch takes them */
    if (voice->send & SEND_PITCH) {
        mask |= 1U << AFX_FIELD_PITCH;
        values[count++] = pitch_word(cents);
    }
    if (voice->send & SEND_DIRECT) {
        mask |= 1U << AFX_FIELD_DIRECT;
        values[count++] = voice_direct(voice);
    }
    if (voice->send & SEND_MIX) {
        mask |= 1U << AFX_FIELD_MIX;
        values[count++] = voice_mix(voice);
    }
    if (mask == 0) {
        return GO_ON;
    }
    result = afx_instance_patch(voice->instance, 0, mask, values);
    if (result != 0) {
        return voice_result(voice, result);
    }
    /* Only an accepted patch changes consumption. Keep the original
     * deadline during the final slack, even if bends keep arriving. */
    if ((voice->send & SEND_PITCH) && voice->state == VOICE_ON &&
        !(split->flags & SPLIT_LOOPS)) {
        uint32_t now = now_ms();

        if (voice->end == 0) {
            voice->remaining = 1.0F;
        } else if (voice->duration > 0) {
            voice->remaining -=
                (float)(int32_t)(now - voice->pitched) / voice->duration;
        } else {
            voice->remaining = 0;
        }
        if (voice->remaining > 0) {
            voice->pitched = now;
            voice->duration = sample_ms(split, cents);
            voice->end = at(
                now + (uint32_t)(int32_t)(voice->remaining * voice->duration) +
                ONE_SHOT_SLACK_MS);
        }
    }
    voice->send = 0;
    return GO_ON;
}

/* start the voice's flow, from a voice it outranks where AICAflow has no
 * channel or instance for it, and patch its pitch, level and pan in */
static int voice_start(struct voice *voice, uint32_t now)
{
    const struct split *split = voice_split(voice);
    afx_instance_t instance = 0;
    int result;

    if (expire_start(voice, now)) {
        return GO_ON;
    }
    result = afx_instance_activate(split->flow, &instance);

    if (result == -AFX_NO_CHANNELS || result == -AFX_NO_FLOW_SLOTS) {
        struct voice *victim = voice_victim(voice->priority, 1);

        if (expire_start(voice, now_ms())) {
            return GO_ON;
        }
        if (victim != NULL) {
            result =
                afx_instance_replace(victim->instance, split->flow, &instance);
            if (result == 0) {
                AFX_COUNT(afx_sfx_counts.steals++);
                voice_free(victim);
            }
        }
    }
    if (result == -AFX_IPC_FULL || result == -AFX_BUSY) {
        return BLOCKED;
    }
    if (result != 0) {
        AFX_COUNT(afx_sfx_counts.dropped++);
        voice_free(voice);
        return GO_ON;
    }
    voice->instance = instance;
    voice->state = VOICE_ON;
    voice->send |= SEND_ALL;
    return voice_patch(voice);
}

static void sequence_frame(int port, uint32_t now);

void afx_sfx_frame(void)
{
    uint32_t now = now_ms();
    int blocked = 0;
    int i;

    for (i = 0; i < SFX_PORTS; i++) {
        sequence_frame(i, now);
    }
    /* the sequences' notes whose gates are over, but those a pedal holds. a
     * note that waits to start sounds first, for a frame at least */
    for (i = 0; i < VOICES; i++) {
        struct voice *voice = &voices[i];

        expire_start(voice, now);
        if (voice->state == VOICE_ON && voice->gated &&
            !channels[voice->port][voice->channel].sustain) {
            const struct player *player = &players[voice->port];

            if (passed(player->playing ? player->step : now, voice->gate)) {
                voice_release(voice, now);
            }
        }
    }
    /* first the voices whose time is up, whose channels the starts may take */
    for (i = 0; i < VOICES; i++) {
        struct voice *voice = &voices[i];

        if (voice->state != VOICE_FREE && voice->state != VOICE_START &&
            voice->end != 0 && passed(now, voice->end)) {
            voice_stop(voice);
        }
    }
    for (i = 0; i < VOICES && !blocked; i++) {
        struct voice *voice = &voices[i];

        if (voice->state == VOICE_START) {
            blocked = voice_start(voice, now_ms()) == BLOCKED;
        } else if (voice->state != VOICE_FREE && voice->send != 0) {
            blocked = voice_patch(voice) == BLOCKED;
        }
    }
#ifdef AICAFLOW_REPORT
    afx_sfx_counts.voices = 0;
    for (i = 0; i < VOICES; i++) {
        afx_sfx_counts.voices += voices[i].state != VOICE_FREE;
    }
    if (afx_sfx_counts.voices > afx_sfx_counts.voices_most) {
        afx_sfx_counts.voices_most = afx_sfx_counts.voices;
    }
#endif
}

/* the bytes of sample a split's registers name: its loop's end, in its
 * format */
static uint32_t split_sample_bytes(uint16_t control, uint16_t loop_end)
{
    uint32_t format = (control >> CONTROL_FORMAT_SHIFT) & CONTROL_FORMAT;
    uint32_t bytes = format == FORMAT_PCM16  ? 2U * loop_end
                     : format == FORMAT_PCM8 ? loop_end
                                             : (loop_end + 1U) / 2;

    return bytes != 0 ? bytes : 1;
}

/* the flow that plays the split's registers on one channel, and parks. the
 * activation's patches take the place of its pitch, level and pan, and its
 * one lane, muted, releases it. AICAflow plays no noise: a flow relocates
 * each setup's sample */
static int split_flow(const afx_bank_t *bank, const uint8_t *registers,
                      afx_asset_t *out)
{
    enum {
        RELOCATIONS = AFX_FILE_HEADER_BYTES,
        IMAGE = 96,
        LANE_MAP = 4,
        STREAM = AFX_SETUP_BYTES + LANE_MAP,
        STREAM_ROOM = 16,
        FILE_BYTES = IMAGE + STREAM + STREAM_ROOM
    };
    uint8_t file[FILE_BYTES];
    uint8_t *image = file + IMAGE;
    uint8_t *stream = image + STREAM;
    uint16_t control = afx_read16(registers);
    uint32_t address =
        (uint32_t)(control & CONTROL_ADDRESS) << 16 | afx_read16(registers + 2);
    uint32_t sample = split_sample_bytes(control, afx_read16(registers + 6));
    uint32_t stream_bytes = 0;
    uint32_t written;
    afx_event_t event = {0};
    afx_file_header_t header = {0};
    afx_file_header_t checked;
    afx_validation_profile_t profile;
    uint32_t total;

    if ((control & CONTROL_NOISE) || !afx_range(address, sample, bank->bytes)) {
        return -AFX_BAD_SAMPLE;
    }
    /* the lane map, after the setup, puts the channel on lane 0 */
    memset(file, 0, sizeof(file));
    memcpy(image, registers, AFX_SETUP_BYTES);
    afx_write16(image, (uint16_t)(control & ~CONTROL_KEY));
    afx_write32(file + RELOCATIONS, 0);
    afx_write32(file + RELOCATIONS + 4, address);
    afx_write32(file + RELOCATIONS + 8, sample);
    event.opcode = AFX_OP_NOTE;
    if (afx_encode_event(stream, STREAM_ROOM, &event, NULL, &written) != 0) {
        return -AFX_BAD_FORMAT;
    }
    stream_bytes += written;
    event.opcode = AFX_OP_PARK;
    if (afx_encode_event(stream + stream_bytes, STREAM_ROOM - stream_bytes,
                         &event, NULL, &written) != 0) {
        return -AFX_BAD_FORMAT;
    }
    stream_bytes += written;
    total = IMAGE + STREAM + stream_bytes;
    header.magic = AFX_FILE_MAGIC;
    header.abi = AFX_FILE_VERSION;
    header.total_size = total;
    header.flags = AFX_FLAG_CONTROLLED | AFX_FLAG_LANES;
    header.image_offset = IMAGE;
    header.image_size = STREAM + stream_bytes;
    header.stream_offset = STREAM;
    header.stream_size = stream_bytes;
    header.control_id = afx_control_id(image, header.image_size);
    header.setup_count = 1;
    header.bank_id_low = bank->id.low;
    header.bank_id_high = bank->id.high;
    header.relocations_offset = RELOCATIONS;
    header.relocation_count = 1;
    header.required_channels = 1;
    header.tick_rate_num = 1000;
    header.tick_rate_den = 1;
    afx_encode_header(file, &header);
    /* a library built without AFX_VALIDATE_ASSETS trusts the work profile */
    if (afx_file_validate_profile(file, total, &checked, &profile) != 0) {
        return -AFX_BAD_FORMAT;
    }
    header.work_profile =
        AFX_WORK_PROFILE(profile.peak_commands, profile.peak_register_writes);
    afx_encode_header(file, &header);
    return afx_bank_flow_upload(bank, file, total, out);
}

/* free the bank's tables and the flows it owns */
static void programs_free(struct programs *programs)
{
    uint32_t i;

    for (i = 0; programs->splits != NULL && i < programs->split_count; i++) {
        const struct split *split = &programs->splits[i];

        if (!(split->flags & SPLIT_OWNS_FLOW)) {
            continue;
        }
        /* a flow an instance still holds goes once AICAflow recycles it */
        (void)afx_asset_release(split->flow);
        flow_count--;
    }
    free(programs->layers);
    free(programs->splits);
    free(programs->curves);
    memset(programs, 0, sizeof(*programs));
}

/* read split s of the bank at registers into the tables, sharing the flow of
 * an earlier split of the same registers */
static void split_read(struct programs *programs, const uint8_t *data,
                       const uint32_t *offsets, uint32_t s)
{
    const uint8_t *registers = data + offsets[s];
    struct split *split = &programs->splits[s];
    uint32_t earlier;
    uint16_t control = afx_read16(registers);

    split->cents = pitch_cents(afx_read16(registers + 2 * AFX_FIELD_PITCH)) -
                   CENTS_SEMITONE * registers[SPLIT_BASE] +
                   (int8_t)registers[SPLIT_FINE];
    split->env_dr = afx_read16(registers + 2 * AFX_FIELD_ENV_DR);
    split->direct = afx_read16(registers + 2 * AFX_FIELD_DIRECT);
    split->mix = afx_read16(registers + 2 * AFX_FIELD_MIX);
    split->loop_end = afx_read16(registers + 2 * AFX_FIELD_LOOP_END);
    split->key_low = registers[SPLIT_KEY_LOW];
    split->key_high = registers[SPLIT_KEY_HIGH];
    split->velocity_low = registers[SPLIT_VELOCITY_LOW];
    split->velocity_high = registers[SPLIT_VELOCITY_HIGH];
    split->curve = registers[SPLIT_CURVE];
    split->flags = (control & CONTROL_LOOP) ? SPLIT_LOOPS : 0;
    split->flow = AFX_ASSET_INVALID;
    for (earlier = 0; earlier < s; earlier++) {
        const uint8_t *other = data + offsets[earlier];

        if (afx_read16(other + 2) == afx_read16(registers + 2) &&
            ((afx_read16(other) ^ control) & ~CONTROL_KEY) == 0 &&
            memcmp(other + 4, registers + 4, AFX_SETUP_BYTES - 4) == 0) {
            split->flow = programs->splits[earlier].flow;
            break;
        }
    }
    if (split->flow == AFX_ASSET_INVALID && earlier == s) {
        int result = split_flow(&programs->bank, registers, &split->flow);

        if (!result) {
            split->flags |= SPLIT_OWNS_FLOW;
            flow_count++;
        } else {
            if (result == -AFX_BAD_SAMPLE || result == -AFX_BAD_FORMAT) {
                AFX_COUNT(afx_sfx_counts.unsupported++);
            } else {
                AFX_COUNT(afx_sfx_counts.flow_failures++);
            }
            split->flow = AFX_ASSET_INVALID;
        }
    }
    if (split->flow == AFX_ASSET_INVALID) {
        AFX_COUNT(afx_sfx_counts.bad_splits++);
    } else {
        programs->playable++;
    }
}

/* the splits of the program bank's layers, all together, or -1 where its
 * tables don't lie within its size bytes or hold more than SPLITS_MOST.
 * where programs isn't null, it reads each layer and split into its tables,
 * with offsets for split_read */
static int32_t programs_walk(const uint8_t *data, uint32_t size,
                             struct programs *programs, uint32_t *offsets)
{
    uint32_t count;
    uint32_t table;
    uint32_t curves;
    uint32_t splits = 0;
    uint32_t p;

    if (size < BANK_HEADER || memcmp(data, "SMPB", 4) != 0) {
        return -1;
    }
    count = afx_read32(data + BANK_PROGRAM_COUNT);
    table = afx_read32(data + BANK_PROGRAMS);
    curves = afx_read32(data + BANK_CURVE_COUNT);
    if (count > PROGRAMS_MOST || !afx_range(table, count * 4, size) ||
        curves > CURVES_MOST ||
        (curves != 0 &&
         !afx_range(afx_read32(data + BANK_CURVES), curves * CURVE, size))) {
        return -1;
    }
    for (p = 0; p < count; p++) {
        uint32_t program = afx_read32(data + table + 4 * p);
        uint32_t layer;

        if (program == 0) {
            continue;
        }
        if (!afx_range(program, LAYERS * 4, size)) {
            return -1;
        }
        for (layer = 0; layer < LAYERS; layer++) {
            uint32_t head = afx_read32(data + program + 4 * layer);
            struct layer *to;
            uint32_t first;
            uint32_t n;
            uint32_t i;

            if (head == 0) {
                continue;
            }
            if (!afx_range(head, LAYER_HEAD, size)) {
                return -1;
            }
            n = afx_read32(data + head);
            first = afx_read32(data + head + LAYER_SPLITS);
            if (n > SPLITS_IN_LAYER_MOST || splits + n > SPLITS_MOST ||
                !afx_range(first, n * SPLIT, size)) {
                return -1;
            }
            if (programs != NULL) {
                to = &programs->layers[p * LAYERS + layer];
                to->first = (uint16_t)splits;
                to->count = (uint8_t)n;
                to->bend_up = data[head + LAYER_BEND_UP] != 0
                                  ? data[head + LAYER_BEND_UP]
                                  : BEND_DEFAULT;
                to->bend_down = data[head + LAYER_BEND_DOWN] != 0
                                    ? data[head + LAYER_BEND_DOWN]
                                    : BEND_DEFAULT;
                for (i = 0; i < n; i++) {
                    offsets[splits + i] = first + i * SPLIT;
                    split_read(programs, data, offsets, splits + i);
                }
            }
            splits += n;
        }
    }
    return (int32_t)splits;
}

int afx_sfx_programs_attach(int number, const void *data, uint32_t size,
                            afx_asset_t asset)
{
    const uint8_t *bank = data;
    struct programs *programs = &program_banks[number];
    uint32_t *offsets;
    int32_t splits = programs_walk(bank, size, NULL, NULL);

    if (splits < 0) {
        return -1;
    }
    programs->program_count = afx_read32(bank + BANK_PROGRAM_COUNT);
    programs->curve_count = afx_read32(bank + BANK_CURVE_COUNT);
    programs->layers =
        calloc(programs->program_count * LAYERS + 1, sizeof(struct layer));
    programs->splits = calloc((uint32_t)splits + 1, sizeof(struct split));
    programs->curves = malloc(programs->curve_count * CURVE + 1);
    /* where each split lies, for split_read's look at the earlier ones */
    offsets = malloc((uint32_t)splits * sizeof(uint32_t) + 1);
    if (programs->layers == NULL || programs->splits == NULL ||
        programs->curves == NULL || offsets == NULL) {
        free(offsets);
        programs_free(programs);
        return -1;
    }
    if (programs->curve_count != 0) {
        memcpy(programs->curves, bank + afx_read32(bank + BANK_CURVES),
               programs->curve_count * CURVE);
    }
    programs->bank.asset = asset;
    programs->bank.id.low = BANK_ID;
    programs->bank.id.high = asset;
    programs->bank.bytes = afx_asset_size(asset);
    /* the asset table holds every flow at once, so it doesn't move in the
     * heap while they upload */
    (void)afx_asset_reserve(flow_count + (uint32_t)splits + 32);
    programs->split_count =
        (uint32_t)programs_walk(bank, size, programs, offsets);
    free(offsets);
    if (!programs->playable) {
        programs_free(programs);
        return -1;
    }
    if (programs->playable < programs->split_count) {
        AFX_COUNT(afx_sfx_counts.partial++);
    }
    return 0;
}

void afx_sfx_programs_detach(int number)
{
    struct programs *programs = programs_find(number);
    uint32_t i;

    if (programs == NULL) {
        return;
    }
    for (i = 0; i < VOICES; i++) {
        if (voices[i].state != VOICE_FREE && voices[i].programs == programs) {
            voice_stop(&voices[i]);
        }
    }
    programs_free(programs);
}

int afx_sfx_sequences_attach(int number, const void *data, uint32_t size)
{
    struct sequences *sequences;
    int i;

    if (number < 0 || number >= SFX_BANKS) {
        return -1;
    }
    sequences = &sequence_banks[number];
    if (sequences->data != NULL) {
        /* the ports that play from it end: their notes sound to their
         * gates */
        for (i = 0; i < SFX_PORTS; i++) {
            if (players[i].bank == number) {
                port_end(i);
            }
        }
        free(sequences->data);
        sequences->data = NULL;
    }
    if (data == NULL || size < SEQUENCE_BANK_HEADER ||
        memcmp(data, "SMSB", 4) != 0) {
        return -1;
    }
    sequences->data = malloc(size);
    if (sequences->data == NULL) {
        return -1;
    }
    memcpy(sequences->data, data, size);
    sequences->size = size;
    return 0;
}

/* the sequence's next bytes as a number, the first the highest. past its
 * bank's end the sequence ends, and the number is 0 */
static uint32_t sequence_take(struct player *player, uint32_t bytes)
{
    uint32_t value = 0;

    while (bytes-- != 0) {
        if (player->at >= player->size) {
            port_end((int)(player - players));
            return 0;
        }
        value = value << 8 | player->data[player->at++];
    }
    return value;
}

/* the port's next event, as the head of this file reads them, and the step
 * the one after it comes at */
static void sequence_event(int port, struct player *player)
{
    uint32_t gate = 0;
    uint32_t step = 0;
    uint32_t c = sequence_take(player, 1);
    uint32_t kind;
    uint32_t first;
    uint32_t second = 0;

    for (; c >= EVENT_GATE_MORE && c <= EVENT_MORE_LAST;
         c = sequence_take(player, 1)) {
        if (c < EVENT_STEP_MORE) {
            gate += gate_more[c & 3];
        } else {
            step += step_more[c & 3];
        }
    }
    kind = c & MIDI_KIND;
    if (c < MIDI_NOTE_OFF) {
        first = sequence_take(player, 1) & MIDI_DATA;
        second = sequence_take(player, 1) & MIDI_DATA;
        gate += sequence_take(player, (c >> NOTE_GATE_SHIFT) + 1);
        step += sequence_take(player, c & NOTE_LONG_STEP ? 2 : 1);
        if (player->playing && second != 0) {
            AFX_COUNT(afx_sfx_counts.sequence_notes++);
            note_on(port, (int)(c & MIDI_CHANNEL), (uint8_t)first,
                    (uint8_t)second, player->priority, 1, player->step + gate);
        }
    } else if (kind >= MIDI_CONTROL && kind <= MIDI_BEND) {
        first = sequence_take(player, 1);
        if (kind == MIDI_CONTROL) {
            second = sequence_take(player, 1);
        }
        step += sequence_take(player, first & DATA_LONG_STEP ? 2 : 1);
        if (player->playing) {
            /* a bend's one byte is its high one */
            afx_sfx_midi(port, (uint8_t)c,
                         (uint8_t)(kind == MIDI_BEND ? 0 : first),
                         (uint8_t)(kind == MIDI_BEND ? first : second), 0);
        }
    } else if (c == EVENT_REFERENCE) {
        first = sequence_take(player, 2);
        second = sequence_take(player, 1);
        /* a reference within a reference plays nothing: no sequence of the
         * game's holds one */
        if (player->left == 0 && second != 0) {
            player->back = player->at;
            player->at = first;
            player->left = (uint8_t)second;
        }
        return;
    } else if (c == EVENT_LOOP) {
        first = sequence_take(player, 1);
        step += sequence_take(player, first & DATA_LONG_STEP ? 2 : 1);
        if (player->loop == 0) {
            player->loop = player->at;
        } else {
            player->at = player->loop;
        }
    } else if (c == EVENT_TEMPO) {
        first = sequence_take(player, 2);
        step += sequence_take(player, 1);
        if (player->playing && first != 0) {
            player->unit = first * player->rate;
        }
    } else if (player->left != 0) {
        /* the end within a reference ends the reference */
        player->left = 1;
    } else {
        port_end(port);
    }
    player->next += step;
    if (player->left != 0 && --player->left == 0) {
        player->at = player->back;
    }
}

/* count the steps since the port's sequence was last here, and play the
 * events that are due */
static void sequence_frame(int port, uint32_t now)
{
    struct player *player = &players[port];
    uint32_t elapsed = now - player->seen;
    int events;

    if (!player->playing) {
        return;
    }
    player->seen = now;
    player->rest += (elapsed < STALL_MS ? elapsed : STALL_MS) << 16;
    /* Spend time only up to the next event. It can change the length
     * of the very next step. Keep unspent time across the event cap. */
    for (events = 0; player->playing && events < EVENTS_A_FRAME; events++) {
        uint32_t steps = player->next - player->step;
        uint32_t available = player->rest / player->unit;

        if (steps > available) {
            player->step += available;
            player->rest -= available * player->unit;
            break;
        }
        player->step = player->next;
        player->rest -= steps * player->unit;
        sequence_event(port, player);
    }
}

void afx_sfx_sequence_start(int port, int bank, int number, uint8_t priority)
{
    const struct sequences *sequences;
    struct player *player;
    const uint8_t *data;
    uint32_t size;
    uint32_t at;
    uint32_t rate;
    uint32_t tempo;

    port_quiet(port);
    if (bank < 0 || bank >= SFX_BANKS || sequence_banks[bank].data == NULL ||
        number < 0) {
        return;
    }
    sequences = &sequence_banks[bank];
    data = sequences->data;
    size = sequences->size;
    if ((uint32_t)number >= afx_read32(data + SEQUENCE_COUNT) ||
        !afx_range(SEQUENCE_BANK_HEADER + 4 * (uint32_t)number, 4, size)) {
        return;
    }
    at = afx_read32(data + SEQUENCE_BANK_HEADER + 4 * number);
    if (!afx_range(at, SEQUENCE_HEADER, size) ||
        memcmp(data + at, "SMSD", 4) != 0) {
        return;
    }
    rate = afx_read32(data + at + SEQUENCE_RATE);
    tempo = afx_read32(data + at + SEQUENCE_TEMPO);
    if (rate == 0 || rate > UINT16_MAX || tempo == 0 || tempo > UINT16_MAX) {
        return;
    }
    player = &players[port];
    memset(player, 0, sizeof(*player));
    player->data = data + at;
    player->size = size - at;
    player->at = SEQUENCE_HEADER;
    player->rate = (uint16_t)rate;
    player->unit = tempo * rate;
    player->seen = now_ms();
    player->bank = (int8_t)bank;
    player->priority = priority;
    player->playing = 1;
    AFX_COUNT(afx_sfx_counts.sequences++);
    /* the events of its first step, which set its channels, at once */
    sequence_frame(port, player->seen);
}
