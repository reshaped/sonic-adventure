/* EV0044, Tails' story: Tails finds himself in the past */
#include "ev0044/script.h"
#include "ev0044/tails_action.h"
#include "event/event.h"
#include "event/play.h"
#include "player/textures.h"
#include "shared/sound.h"
#include "shared/white.h"
#include "sound/sound.h"
#include "sound/stream.h"
#if REGION > REGION_JAPAN
#include "system/language.h"
#endif
#include "system/texture.h"

#define TEXT_1_LENGTH 42
#define TEXT_2_LENGTH 15
#define TEXT_3_LENGTH 6
#if REGION > REGION_JAPAN
#define TEXT_4_LENGTH 39
#define TEXT_5_LENGTH 21
#define TEXT_6_LENGTH 38
#define TEXT_7_LENGTH 26
#define TEXT_8_LENGTH 39
#define TEXT_9_LENGTH 25
#define TEXT_10_LENGTH 57
#define TEXT_11_LENGTH 32
#endif
#include "ev0044/script/text.inc"

#if REGION > REGION_JAPAN
/* the event's messages in each language of text_language */
static const char *ev0044_japanese_messages[2] = {TEXT_1, TEXT_2};
static const char *ev0044_english_messages[2] = {TEXT_4, TEXT_5};
static const char *ev0044_french_messages[2] = {TEXT_6, TEXT_7};
static const char *ev0044_spanish_messages[2] = {TEXT_8, TEXT_9};
static const char *ev0044_german_messages[2] = {TEXT_10, TEXT_11};
static const char **ev0044_messages[TEXT_LANGUAGES] = {
    ev0044_japanese_messages, ev0044_english_messages, ev0044_french_messages,
    ev0044_spanish_messages, ev0044_german_messages};

#endif
void ev0044_script(int phase)
{
    switch (phase) {
    case EVENT_LOAD:
        break;
    case EVENT_PLAY:
        sound_load_file("e_000d.mlt");
        event_sound_init(1);
        event_camera_take();
        event_pads_off();
        event_take_control();
        event_reset_player(0);
        stream_request_music(MUSIC_TICAL);
        event_set_pos(event_get_player(0), -11.58F, 9.99F, 1354.12F);
        event_set_ang(event_get_player(0), 0, 0x8020, 0);
        event_wait(1);
        event_camera_set_pos(EVENT_EASE_SMOOTH, 0, -13.38F, 14.09F, 1345.51F);
        event_camera_set_ang(EVENT_EASE_SMOOTH, 0, 0x0700, 0x91dc, 0);
        event_camera_set_pos(EVENT_EASE_SMOOTH, 250, -15.19F, 14.09F, 1346.36F);
        event_camera_set_ang(EVENT_EASE_SMOOTH, 250, 0x0700, 0x91dc, 0);
        event_white_start_hold(0, 30, 60);
        event_sound_start(0, SE_TIKAL_CHIME, 1800);
        event_sound_fade_volume(0, -120, 120);
        event_wait(50);
        event_talk_stop(event_get_player(0));
        event_talk_start(event_get_player(0), TEXT_3);
        event_wait(7);
#if REGION <= REGION_JAPAN
        event_voice_play(1253);
        event_message_wait(1, TEXT_1);
#else
        event_voice_play(729);
        event_message_wait(1, ev0044_messages[text_language][0]);
#endif
        event_wait(140);
        event_sound_stop(0);
        event_message_close();
        event_camera_set_pos(EVENT_EASE_SMOOTH, 0, -1.63F, 24.15F, 1318.76F);
        event_camera_set_ang(EVENT_EASE_SMOOTH, 0, 0x0700, 0xffdc, 0);
        event_camera_set_pos(EVENT_EASE_SMOOTH, 100, -1.85F, 13.04F, 1382.74F);
        event_camera_set_ang(EVENT_EASE_SMOOTH, 100, 0x0700, 0xffdc, 0);
        event_wait(30);
        event_clear_motions(event_get_player(0));
        event_play_action(event_get_player(0), &ev0044_tails_action,
                          &tails_texlist, 0.2F, EVENT_REPEAT, 0);
#if REGION <= REGION_JAPAN
        event_voice_play(1254);
        event_message_wait(0, TEXT_2);
        event_wait(90);
#else
        event_voice_play(730);
        event_message_wait(0, ev0044_messages[text_language][1]);
        event_wait(90);
        event_message_close();
#endif
        event_message_close();
        break;
    case EVENT_END:
        event_sound_stop_all();
        event_reset_player(0);
        event_white_kill();
        event_camera_release();
        event_pads_on();
        break;
    case EVENT_UNLOAD:
        break;
    }
}

struct texture_pvm ev0044_textures[] = {{NULL, NULL}};
