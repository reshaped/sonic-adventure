/* EV00C0, E-102's story: Eggman calls E-102 to the Egg Carrier's rear
 * deck */
#include <ninja.h>

#include "ev00c0/script.h"
#include "event/event.h"
#include "event/play.h"
#include "player/textures.h"
#include "sound/stream.h"
#if REGION > REGION_JAPAN
#include "system/language.h"
#endif
#include "system/texture.h"

#define TEXT_1_LENGTH 36
#define TEXT_2_LENGTH 46
#define TEXT_3_LENGTH 9
#if REGION > REGION_JAPAN
#define TEXT_4_LENGTH 34
#define TEXT_5_LENGTH 32
#define TEXT_6_LENGTH 7
#define TEXT_7_LENGTH 34
#define TEXT_8_LENGTH 37
#define TEXT_9_LENGTH 6
#define TEXT_10_LENGTH 38
#define TEXT_11_LENGTH 46
#define TEXT_12_LENGTH 13
#define TEXT_13_LENGTH 35
#define TEXT_14_LENGTH 36
#define TEXT_15_LENGTH 12
#endif
#include "ev00c0/script/text.inc"

extern NJS_ACTION e102_stand_action;

#if REGION > REGION_JAPAN
/* the event's messages in each language of text_language */
static const char *ev00c0_japanese_messages[3] = {TEXT_1, TEXT_2, TEXT_3};
static const char *ev00c0_english_messages[3] = {TEXT_4, TEXT_5, TEXT_6};
static const char *ev00c0_french_messages[3] = {TEXT_7, TEXT_8, TEXT_9};
static const char *ev00c0_spanish_messages[3] = {TEXT_10, TEXT_11, TEXT_12};
static const char *ev00c0_german_messages[3] = {TEXT_13, TEXT_14, TEXT_15};
static const char **ev00c0_messages[TEXT_LANGUAGES] = {
    ev00c0_japanese_messages, ev00c0_english_messages, ev00c0_french_messages,
    ev00c0_spanish_messages, ev00c0_german_messages};

#endif
void ev00c0_script(int phase)
{
    switch (phase) {
    case EVENT_LOAD:
        break;
    case EVENT_PLAY:
        event_camera_take();
        event_pads_off();
        event_take_control();
        event_wait(1);
        event_reset_player(0);
        stream_request_music(MUSIC_EGCARER1);
        event_reset_player(0);
        event_clear_motions(event_get_player(0));
        event_play_action(event_get_player(0), &e102_stand_action,
                          &e102_texlist, 0.4F, EVENT_REPEAT, 0);
        event_set_pos(event_get_player(0), 20.5F, 1.0F, -53.0F);
        event_set_ang(event_get_player(0), 0, 0x4000, 0);
        event_camera_set_pos(EVENT_EASE_SMOOTH, 0, 39.4F, 3.8F, -56.16F);
        event_camera_set_ang(EVENT_EASE_SMOOTH, 0, 0x03ab, 0x441b, 0x0100);
        event_camera_set_pos(EVENT_EASE_SMOOTH, 80, 40.05F, 10.8F, -56.06F);
        event_camera_set_ang(EVENT_EASE_LINEAR, 80, 0x14ab, 0x441b, 0x0100);
        event_wait(80);
        event_camera_set_pos(EVENT_EASE_SMOOTH, 0, 38.76F, 26.0F, -46.24F);
        event_camera_set_ang(EVENT_EASE_SMOOTH, 0, 0xe8ab, 0x2e1b, 0x0100);
        event_camera_set_pos(EVENT_EASE_SMOOTH, 180, 33.57F, 42.42F, -22.2F);
        event_camera_set_ang(EVENT_EASE_SMOOTH, 180, 0xe3ab, 0x0f1b, 0x0100);
#if REGION <= REGION_JAPAN
        event_message_show(TEXT_1);
        event_voice_play(1764);
        event_voice_wait();
        event_wait(60);
        event_message_show(TEXT_2);
        event_voice_play(1765);
#else
        event_message_show(ev00c0_messages[text_language][0]);
        event_voice_play(1273);
        event_voice_wait();
        event_wait(60);
        event_message_show(ev00c0_messages[text_language][1]);
        event_voice_play(1274);
#endif
        event_voice_wait();
        event_wait(130);
        event_camera_set_pos(EVENT_EASE_SMOOTH, 0, 40.4F, 9.8F, -66.1F);
        event_camera_set_ang(EVENT_EASE_SMOOTH, 0, 0x01ab, 0x571b, 0x0100);
        event_camera_set_ang(EVENT_EASE_SMOOTH, 20, 0x03ab, 0x571b, 0x0100);
#if REGION <= REGION_JAPAN
        event_message_show(TEXT_3);
        event_voice_play(1766);
#else
        event_message_show(ev00c0_messages[text_language][2]);
        event_voice_play(1275);
#endif
        event_voice_wait();
        event_wait(80);
        event_message_close();
        break;
    case EVENT_END:
        event_camera_release();
        event_pads_on();
        event_reset_player(0);
        event_voice_stop();
        break;
    case EVENT_UNLOAD:
        break;
    }
}

struct texture_pvm ev00c0_textures[] = {{NULL, NULL}};
