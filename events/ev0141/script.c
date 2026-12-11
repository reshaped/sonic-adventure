/* EV0141: E-102 learns that an E-Series robot is in the Hot Shelter, and
 * unlocks the shelter */
#include "ev0141/script.h"
#include "event/play.h"
#include "sound/stream.h"
#if REGION > REGION_JAPAN
#include "system/language.h"
#endif
#include "system/task.h"
#include "system/texture.h"

#define TEXT_1_LENGTH 32
#define TEXT_2_LENGTH 7
#define TEXT_3_LENGTH 11
#define TEXT_4_LENGTH 54
#define TEXT_5_LENGTH 47
#if REGION > REGION_JAPAN
#define TEXT_6_LENGTH 35
#define TEXT_7_LENGTH 7
#define TEXT_8_LENGTH 17
#define TEXT_9_LENGTH 43
#define TEXT_10_LENGTH 35
#define TEXT_11_LENGTH 43
#define TEXT_12_LENGTH 21
#define TEXT_13_LENGTH 37
#define TEXT_14_LENGTH 44
#define TEXT_15_LENGTH 41
#define TEXT_16_LENGTH 20
#define TEXT_17_LENGTH 54
#define TEXT_18_LENGTH 32
#define TEXT_19_LENGTH 34
#define TEXT_20_LENGTH 16
#define TEXT_21_LENGTH 43
#define TEXT_22_LENGTH 35
#endif
#include "ev0141/script/text.inc"

#if REGION > REGION_JAPAN
/* the event's messages in each language of text_language */
static const char *ev0141_japanese_messages[5] = {TEXT_1, TEXT_2, TEXT_3,
                                                  TEXT_4, TEXT_5};
static const char *ev0141_english_messages[5] = {TEXT_6, TEXT_7, TEXT_8, TEXT_9,
                                                 TEXT_10};
static const char *ev0141_french_messages[5] = {TEXT_11, TEXT_7, TEXT_12,
                                                TEXT_13, TEXT_14};
static const char *ev0141_spanish_messages[5] = {TEXT_15, TEXT_7, TEXT_16,
                                                 TEXT_17, TEXT_18};
static const char *ev0141_german_messages[5] = {TEXT_19, TEXT_7, TEXT_20,
                                                TEXT_21, TEXT_22};
static const char **ev0141_messages[TEXT_LANGUAGES] = {
    ev0141_japanese_messages, ev0141_english_messages, ev0141_french_messages,
    ev0141_spanish_messages, ev0141_german_messages};

#endif
struct texture_pvm ev0141_textures[] = {{NULL, NULL}};

void ev0141_script(int phase)
{
    switch (phase) {
    case EVENT_LOAD:
        break;
    case EVENT_PLAY:
        event_camera_take();
        event_pads_off();
        event_take_control();
        stream_request_music(MUSIC_EGCARER2);
        event_camera_set_pos_heading(EVENT_EASE_LINEAR, 0, event_get_player(0),
                                     -10.0F, 3.0F, 15.0F);
        event_camera_look_at_task(EVENT_EASE_LINEAR, 0, event_get_player(0),
                                  0.0F, 15.0F, 0.0F, 0);
        event_camera_set_pos_heading(EVENT_EASE_LINEAR, 960,
                                     event_get_player(0), 10.0F, 3.0F, 15.0F);
#if REGION <= REGION_JAPAN
        event_voice_play(1783);
        event_message_show(TEXT_1);
        event_voice_wait();
        event_message_show(TEXT_2);
        event_wait(120);
        event_voice_play(1784);
        event_message_show(TEXT_3);
        event_voice_play(1785);
        event_message_show(TEXT_4);
        event_voice_play(1786);
        event_message_show(TEXT_5);
#else
        event_voice_play(1307);
        event_message_show(ev0141_messages[text_language][0]);
        event_voice_wait();
        event_message_show(ev0141_messages[text_language][1]);
        event_wait(120);
        event_voice_play(1308);
        event_message_show(ev0141_messages[text_language][2]);
        event_voice_play(1309);
        event_message_show(ev0141_messages[text_language][3]);
        event_voice_play(1310);
        event_message_show(ev0141_messages[text_language][4]);
#endif
        event_camera_set_pos(EVENT_EASE_LINEAR, 60,
                             event_get_player(0)->work->pos.x,
                             event_get_player(0)->work->pos.y + 20.0F,
                             event_get_player(0)->work->pos.z - 40.0F);
        event_camera_look_at(EVENT_EASE_SMOOTH, 1, 0.0F, 733.0F, 536.0F, 0);
        event_wait(1);
        event_voice_wait();
        event_message_close();
        break;
    case EVENT_END:
        /* the view EVENT_PLAY ends on, set again so that a skipped event
         * ends on it too */
        event_camera_set_pos(EVENT_EASE_LINEAR, 1,
                             event_get_player(0)->work->pos.x,
                             event_get_player(0)->work->pos.y + 20.0F,
                             event_get_player(0)->work->pos.z - 40.0F);
        event_camera_look_at(EVENT_EASE_SMOOTH, 1, 0.0F, 733.0F, 536.0F, 0);
        event_wait(1);
        event_camera_release();
        event_pads_on();
        break;
    case EVENT_UNLOAD:
        break;
    }
}
