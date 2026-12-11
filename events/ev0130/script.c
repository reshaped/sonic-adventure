/* EV0130: Eggman mocks Amy for trying to escape and dares her to clear his
 * torture game */
#include "ev0130/script.h"
#include "event/play.h"
#include "sound/stream.h"
#if REGION > REGION_JAPAN
#include "system/language.h"
#endif
#include "system/texture.h"

#define TEXT_1_LENGTH 60
#define TEXT_2_LENGTH 47
#if REGION > REGION_JAPAN
#define TEXT_3_LENGTH 54
#define TEXT_4_LENGTH 47
#define TEXT_5_LENGTH 47
#define TEXT_6_LENGTH 55
#define TEXT_7_LENGTH 48
#define TEXT_8_LENGTH 54
#define TEXT_9_LENGTH 41
#define TEXT_10_LENGTH 41
#endif
#include "ev0130/script/text.inc"

#if REGION > REGION_JAPAN
/* the event's messages in each language of text_language */
static const char *ev0130_japanese_messages[2] = {TEXT_1, TEXT_2};
static const char *ev0130_english_messages[2] = {TEXT_3, TEXT_4};
static const char *ev0130_french_messages[2] = {TEXT_5, TEXT_6};
static const char *ev0130_spanish_messages[2] = {TEXT_7, TEXT_8};
static const char *ev0130_german_messages[2] = {TEXT_9, TEXT_10};
static const char **ev0130_messages[TEXT_LANGUAGES] = {
    ev0130_japanese_messages, ev0130_english_messages, ev0130_french_messages,
    ev0130_spanish_messages, ev0130_german_messages};

#endif
struct texture_pvm ev0130_textures[] = {{NULL, NULL}};

void ev0130_script(int phase)
{
    switch (phase) {
    case EVENT_LOAD:
        break;
    case EVENT_PLAY:
        event_camera_take();
        event_pads_off();
        event_take_control();
        event_camera_set_pos(EVENT_EASE_SMOOTH, 0, -69.0F, 20.0F, 31.0F);
        event_camera_set_ang(EVENT_EASE_SMOOTH, 0, 0x0900, 0xe600, 0);
        event_camera_set_pos(EVENT_EASE_LINEAR, 180, -6.8F, 20.0F, 78.0F);
        stream_request_music(MUSIC_EGCARER1);
#if REGION <= REGION_JAPAN
        event_voice_play(568);
        event_message_show(TEXT_1);
#else
        event_voice_play(1708);
        event_message_show(ev0130_messages[text_language][0]);
#endif
        event_wait(5);
        event_voice_wait();
        event_camera_set_pos(EVENT_EASE_SMOOTH, 0, 27.6F, 31.6F, 21.0F);
        event_camera_set_ang(EVENT_EASE_SMOOTH, 0, 0xf700, 0x1a00, 0);
        event_camera_set_pos(EVENT_EASE_LINEAR, 140, -23.0F, 31.6F, 58.7F);
#if REGION <= REGION_JAPAN
        event_voice_play(570);
        event_message_show(TEXT_2);
#else
        event_voice_play(1709);
        event_message_show(ev0130_messages[text_language][1]);
#endif
        event_voice_wait();
        event_message_clear();
        break;
    case EVENT_END:
        event_camera_release();
        event_pads_on();
        break;
    case EVENT_UNLOAD:
        break;
    }
}
