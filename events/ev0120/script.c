/* EV0120: the Egg Carrier shakes under Knuckles */
#include "ev0120/script.h"
#include "event/play.h"
#include "sound/stream.h"
#if REGION > REGION_JAPAN
#include "system/language.h"
#endif
#include "system/texture.h"

#define TEXT_1_LENGTH 23
#define TEXT_2_LENGTH 5
#if REGION > REGION_JAPAN
#define TEXT_3_LENGTH 5
#define TEXT_4_LENGTH 23
#define TEXT_5_LENGTH 24
#define TEXT_6_LENGTH 26
#define TEXT_7_LENGTH 19
#endif
#include "ev0120/script/text.inc"

#if REGION > REGION_JAPAN
/* the event's messages in each language of text_language */
static const char *ev0120_japanese_messages[1] = {TEXT_1};
static const char *ev0120_english_messages[1] = {TEXT_4};
static const char *ev0120_french_messages[1] = {TEXT_5};
static const char *ev0120_spanish_messages[1] = {TEXT_6};
static const char *ev0120_german_messages[1] = {TEXT_7};
static const char **ev0120_messages[TEXT_LANGUAGES] = {
    ev0120_japanese_messages, ev0120_english_messages, ev0120_french_messages,
    ev0120_spanish_messages, ev0120_german_messages};

#endif
void ev0120_script(int phase)
{
    switch (phase) {
    case EVENT_LOAD:
        break;
    case EVENT_PLAY:
        event_reset_player(0);
        event_camera_take();
        event_pads_off();
        event_take_control();
        stream_request_music(MUSIC_EGCARER1);
        event_camera_set_pos_heading(EVENT_EASE_LINEAR, 0, event_get_player(0),
                                     20.0F, 4.0F, 20.0F);
        /* the camera's aim jumps between 4 and 2 above Knuckles every 4
         * steps, which shakes the view */
        event_camera_look_at_task(EVENT_EASE_LINEAR, 0, event_get_player(0),
                                  0.0F, 4.0F, 0.0F, 0);
        event_wait(4);
        event_camera_look_at_task(EVENT_EASE_LINEAR, 0, event_get_player(0),
                                  0.0F, 2.0F, 0.0F, 0);
        event_wait(4);
        event_camera_look_at_task(EVENT_EASE_LINEAR, 0, event_get_player(0),
                                  0.0F, 4.0F, 0.0F, 0);
        event_wait(4);
        event_camera_look_at_task(EVENT_EASE_LINEAR, 0, event_get_player(0),
                                  0.0F, 2.0F, 0.0F, 0);
        event_wait(4);
        event_camera_look_at_task(EVENT_EASE_LINEAR, 0, event_get_player(0),
                                  0.0F, 4.0F, 0.0F, 0);
        event_wait(4);
#if REGION <= REGION_JAPAN
        event_voice_play(1631);
        event_talk_start(event_get_player(0), TEXT_2);
        event_message_show(TEXT_1);
#else
        event_voice_play(1128);
        if (voice_language == VOICE_JAPANESE) {
            event_talk_start(event_get_player(0), TEXT_2);
        }
        if (voice_language == VOICE_ENGLISH) {
            event_talk_start(event_get_player(0), TEXT_3);
        }
        event_message_show(ev0120_messages[text_language][0]);
#endif
        event_camera_set_pos_heading(EVENT_EASE_LINEAR, 120,
                                     event_get_player(0), 20.0F, 4.0F, 6.0F);
        event_voice_wait();
#if REGION <= REGION_JAPAN
        event_talk_stop(event_get_player(0));
#else
        if (voice_language == VOICE_JAPANESE) {
            event_talk_stop(event_get_player(0));
        }
        if (voice_language == VOICE_ENGLISH) {
            event_talk_stop(event_get_player(0));
        }
#endif
        event_message_clear();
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

struct texture_pvm ev0120_textures[] = {{NULL, NULL}};
