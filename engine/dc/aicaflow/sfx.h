/* the sound library's MIDI, played by AICAflow: what the stand-ins in
 * aicaflow_sound.c give the game's effects.
 *
 * a program bank (SMPB) holds up to 128 programs, each of up to four layers
 * of splits. a split begins with the sound chip's channel registers 0x00 to
 * 0x44, which are an AICAflow setup as they stand, and its sample address
 * counts from the bank's start. attaching a bank that is in sound memory
 * keeps its tables here and builds a flow for each split: one note that
 * parks. a note-on starts the flow of each layer's split for the key, and
 * patches its pitch, level and pan in before the note sounds. a note-off
 * mutes the flow's lane, which keys its channel off: the split's release
 * sounds, as the chip plays it.
 *
 * the calls only record what the game asks for. afx_sfx_frame, once a frame
 * from the main loop, starts and patches the voices, and stops those whose
 * sample or release has ended. a start that finds no channel takes one from
 * a voice of no higher priority. a sequence bank (SMSB) stays here: a
 * sequence's start plays its events on its port, each at its step, as the
 * frames come: a note sounds for its gate, or for as long as its channel's
 * pedal holds it, and a loop's marks play what lies between them over and
 * over, until the port stops. so a note starts up to a frame late.
 *
 * none of these calls may be made from an interrupt handler */
#ifndef AICAFLOW_SFX_H
#define AICAFLOW_SFX_H

#include <aicaflow/host.h>
#include <stdint.h>

/* the sound library's MIDI ports, and the channels of each */
#define SFX_PORTS 8
#define SFX_CHANNELS 16

/* what the effects have counted since boot, but voices, which is now */
struct afx_sfx_counts {
    uint32_t notes; /* note-ons that started a voice */
    /* note-ons no split took: no bank, program or split for the key */
    uint32_t unplayed;
    uint32_t steals; /* voices stopped to give their channel to a note */
    /* voices that never sounded: AICAflow refused them, and no voice of
     * no higher priority had a channel to give */
    uint32_t dropped;
    uint32_t voices; /* voices that hold a channel or wait for one */
    uint32_t voices_most;
    uint32_t flows; /* the flows of the attached program banks */
    /* splits that can't play: a sample outside its bank, or no flow */
    uint32_t bad_splits;
    uint32_t sequences; /* sequences started */
    uint32_t sequence_notes; /* the notes they came to */
};
extern struct afx_sfx_counts afx_sfx_counts;

/* program bank number, size bytes at data, which asset holds in sound
 * memory, in place of the one there was. asset must stay until the bank is
 * detached. it returns 0, or -1 for a bank whose tables don't lie within
 * size or that finds no room here: then no program of number plays */
int afx_sfx_programs_attach(int number, const void *data, uint32_t size,
                            afx_asset_t asset);
/* stop the voices of program bank number and free its flows, so its asset
 * may go. it waits for AICAflow to give their channels back, up to a tenth
 * of a second */
void afx_sfx_programs_detach(int number);
/* keep a copy of sequence bank number, in place of the one there was. it
 * returns 0, or -1 for one that isn't a sequence bank or finds no room */
int afx_sfx_sequences_attach(int number, const void *data, uint32_t size);
/* a MIDI message to port: status, with its channel, and its data bytes.
 * priority, 0 to 31, ranks a note-on's voices for a channel's taking */
void afx_sfx_midi(int port, uint8_t status, uint8_t first, uint8_t second,
                  uint8_t priority);
/* play sequence number of sequence bank bank on port, in place of what the
 * port plays, its notes at priority. the events of its first step, which
 * set its channels, come at once */
void afx_sfx_sequence_start(int port, int bank, int number, uint8_t priority);
/* end port's sequence, and release every voice of port */
void afx_sfx_port_stop(int port);
/* the port's volume, as sdMidiSetVol gives it: 0 is full, and each step
 * below it takes the port's voices 0.375 dB lower */
void afx_sfx_port_volume(int port, int volume);
/* pan every voice centred while mono isn't 0 */
void afx_sfx_mono(int mono);
/* the frame's work, as the head of this file says */
void afx_sfx_frame(void);
/* stop every voice, and drop every bank. call it before afx_shutdown() */
void afx_sfx_shutdown(void);

#endif
