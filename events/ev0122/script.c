/* EV0122: Knuckles senses the Master Emerald ahead */
#include "ev0122/script.h"
#include "event/play.h"
#include "sound/stream.h"
#if REGION > REGION_JAPAN
#include "system/language.h"
#endif
#include "system/texture.h"

#define TEXT_1_LENGTH 9
#define TEXT_2_LENGTH 32
#define TEXT_3_LENGTH 2
#define TEXT_4_LENGTH 7
#if REGION > REGION_JAPAN
#define TEXT_5_LENGTH 28
#define TEXT_6_LENGTH 27
#define TEXT_7_LENGTH 43
#define TEXT_8_LENGTH 28
#define TEXT_9_LENGTH 44
#define TEXT_10_LENGTH 27
#define TEXT_11_LENGTH 30
#define TEXT_12_LENGTH 25
#endif
#include "ev0122/script/text.inc"

#if REGION > REGION_JAPAN
/* the event's messages in each language of text_language */
static const char *ev0122_japanese_messages[2] = {TEXT_1, TEXT_2};
static const char *ev0122_english_messages[2] = {TEXT_5, TEXT_6};
static const char *ev0122_french_messages[2] = {TEXT_7, TEXT_8};
static const char *ev0122_spanish_messages[2] = {TEXT_9, TEXT_10};
static const char *ev0122_german_messages[2] = {TEXT_11, TEXT_12};
static const char **ev0122_messages[TEXT_LANGUAGES] = {
    ev0122_japanese_messages, ev0122_english_messages, ev0122_french_messages,
    ev0122_spanish_messages, ev0122_german_messages};

#endif
struct texture_pvm ev0122_textures[] = {{NULL, NULL}};

void ev0122_script(int phase)
{
    switch (phase) {
    case EVENT_LOAD:
        break;
    case EVENT_PLAY:
        event_camera_take();
        event_pads_off();
        event_take_control();
        stream_request_music(MUSIC_EGCARER1);
#if REGION <= REGION_JAPAN
        event_voice_play(1633);
        event_talk_start(event_get_player(0), TEXT_3);
        event_message_wait(60, TEXT_1);
        event_look_at(event_get_player(0), -80.0F, -67.0F, 0.0F);
        event_voice_play(1634);
        event_talk_start(event_get_player(0), TEXT_4);
        event_message_wait(120, TEXT_2);
#else
        event_voice_play(1130);
        event_talk_start(event_get_player(0), TEXT_3);
        event_message_wait(60, ev0122_messages[text_language][0]);
        event_look_at(event_get_player(0), -80.0F, -67.0F, 0.0F);
        event_voice_play(1131);
        event_talk_start(event_get_player(0), TEXT_4);
        event_message_wait(120, ev0122_messages[text_language][1]);
#endif
        event_message_clear();
        event_voice_wait();
        event_talk_stop(event_get_player(0));
        event_look_clear(event_get_player(0));
        break;
    case EVENT_END:
        event_reset_player(0);
        event_camera_release();
        event_pads_on();
        break;
    case EVENT_UNLOAD:
        break;
    }
}
