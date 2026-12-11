/* EV0106: Sonic sees the Egg Carrier has to change again, and guesses its
 * switch is on the bridge */
#include "ev0106/script.h"
#include "event/play.h"
#if REGION > REGION_JAPAN
#include "system/language.h"
#endif
#include "system/texture.h"

#define TEXT_1_LENGTH 54
#define TEXT_2_LENGTH 30
#if REGION <= REGION_JAPAN
#define TEXT_3_LENGTH 11
#define TEXT_4_LENGTH 6
#else
#define TEXT_3_LENGTH 76
#define TEXT_4_LENGTH 74
#define TEXT_5_LENGTH 3
#define TEXT_6_LENGTH 4
#define TEXT_7_LENGTH 4
#define TEXT_8_LENGTH 6
#define TEXT_9_LENGTH 67
#define TEXT_10_LENGTH 66
#define TEXT_11_LENGTH 66
#define TEXT_12_LENGTH 74
#define TEXT_13_LENGTH 69
#define TEXT_14_LENGTH 58
#endif
#include "ev0106/script/text.inc"

#if REGION <= REGION_JAPAN
void ev0106_script(int phase)
{
    switch (phase) {
    case EVENT_LOAD:
        break;
    case EVENT_PLAY:
        event_reset_player(0);
        event_camera_take();
        event_pads_off();
        event_take_control();
        event_set_pos(event_get_player(0), 137.95F, 1519.77F, 2887.85F);
        event_set_ang(event_get_player(0), 0, 0x8000, 0);
        event_camera_set_pos(EVENT_EASE_LINEAR, 0, 259.0F, 2036.0F, 3712.0F);
        event_camera_set_ang(EVENT_EASE_LINEAR, 0, 0xf200, 0xff45, 0xf400);
        event_camera_set_pos(EVENT_EASE_LINEAR, 150, 151.44F, 1530.22F,
                             2864.57F);
        event_camera_look_at_task(EVENT_EASE_SMOOTH, 240, event_get_player(0),
                                  0.0F, 10.0F, 0.0F, 0xf400);
        event_wait(200);
        event_camera_set_pos(EVENT_EASE_LINEAR, 400, 151.44F, 1520.22F,
                             2864.57F);
        event_voice_play(2079);
        event_talk_start(event_get_player(0), TEXT_3);
        event_message_show(TEXT_1);
        event_wait(180);
        event_talk_stop(event_get_player(0));
        event_look_at(event_get_player(0), 102.0F, 1711.0F, 2870.0F);
        event_voice_play(2080);
        event_talk_start(event_get_player(0), TEXT_4);
        event_message_show(TEXT_2);
        event_wait(150);
        event_talk_stop(event_get_player(0));
        event_look_clear(event_get_player(0));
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
#else
/* the event's messages in each language of text_language */
static const char *ev0106_japanese_messages[2] = {TEXT_1, TEXT_2};
static const char *ev0106_english_messages[2] = {TEXT_3, TEXT_4};
static const char *ev0106_french_messages[2] = {TEXT_9, TEXT_10};
static const char *ev0106_spanish_messages[2] = {TEXT_11, TEXT_12};
static const char *ev0106_german_messages[2] = {TEXT_13, TEXT_14};
static const char **ev0106_messages[TEXT_LANGUAGES] = {
    ev0106_japanese_messages, ev0106_english_messages, ev0106_french_messages,
    ev0106_spanish_messages, ev0106_german_messages};

void ev0106_script(int phase)
{
    switch (phase) {
    case EVENT_LOAD:
        break;
    case EVENT_PLAY:
        event_reset_player(0);
        event_camera_take();
        event_pads_off();
        event_take_control();
        event_set_pos(event_get_player(0), 137.95F, 1519.77F, 2887.85F);
        event_set_ang(event_get_player(0), 0, 0x8000, 0);
        event_camera_set_pos(EVENT_EASE_LINEAR, 0, 259.0F, 2036.0F, 3712.0F);
        event_camera_set_ang(EVENT_EASE_LINEAR, 0, 0xf200, 0xff45, 0xf400);
        event_camera_set_pos(EVENT_EASE_LINEAR, 100, 151.44F, 1530.22F,
                             2864.57F);
        event_camera_look_at_task(EVENT_EASE_SMOOTH, 120, event_get_player(0),
                                  0.0F, 10.0F, 0.0F, 0xf400);
        event_wait(130);
        event_camera_set_pos(EVENT_EASE_LINEAR, 300, 151.44F, 1520.22F,
                             2864.57F);
        event_voice_play(1531);
        if (voice_language == VOICE_JAPANESE) {
            event_talk_start(event_get_player(0), TEXT_5);
        }
        if (voice_language == VOICE_ENGLISH) {
            event_talk_start(event_get_player(0), TEXT_6);
        }
        event_message_wait(100, ev0106_messages[text_language][0]);
        event_wait(100);
        if (voice_language == VOICE_JAPANESE) {
            event_talk_stop(event_get_player(0));
        }
        if (voice_language == VOICE_ENGLISH) {
            event_talk_stop(event_get_player(0));
        }
        event_look_at(event_get_player(0), 102.0F, 1711.0F, 2870.0F);
        event_voice_play(1532);
        if (voice_language == VOICE_JAPANESE) {
            event_talk_start(event_get_player(0), TEXT_7);
        }
        if (voice_language == VOICE_ENGLISH) {
            event_talk_start(event_get_player(0), TEXT_8);
        }
        event_message_show(ev0106_messages[text_language][1]);
        event_wait(150);
        if (voice_language == VOICE_JAPANESE) {
            event_talk_stop(event_get_player(0));
        }
        if (voice_language == VOICE_ENGLISH) {
            event_talk_stop(event_get_player(0));
        }
        event_look_clear(event_get_player(0));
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
#endif

struct texture_pvm ev0106_textures[] = {{NULL, NULL}};
