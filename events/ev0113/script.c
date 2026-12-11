/* EV0113: Tails sees the Sky Deck ahead */
#include "ev0113/script.h"
#include "event/play.h"
#if REGION > REGION_JAPAN
#include "system/language.h"
#endif
#include "system/texture.h"

#define TEXT_1_LENGTH 31
#define TEXT_2_LENGTH 4
#if REGION > REGION_JAPAN
#define TEXT_3_LENGTH 35
#define TEXT_4_LENGTH 39
#define TEXT_5_LENGTH 35
#define TEXT_6_LENGTH 39
#endif
#include "ev0113/script/text.inc"

#if REGION > REGION_JAPAN
/* the event's messages in each language of text_language */
static const char *ev0113_japanese_messages[1] = {TEXT_1};
static const char *ev0113_english_messages[1] = {TEXT_3};
static const char *ev0113_french_messages[1] = {TEXT_4};
static const char *ev0113_spanish_messages[1] = {TEXT_5};
static const char *ev0113_german_messages[1] = {TEXT_6};
static const char **ev0113_messages[TEXT_LANGUAGES] = {
    ev0113_japanese_messages, ev0113_english_messages, ev0113_french_messages,
    ev0113_spanish_messages, ev0113_german_messages};

#endif
struct texture_pvm ev0113_textures[] = {{NULL, NULL}};

void ev0113_script(int phase)
{
    switch (phase) {
    case EVENT_LOAD:
        break;
    case EVENT_PLAY:
        event_camera_take();
        event_pads_off();
        event_take_control();
        event_reset_player(0);
        event_look_at(event_get_player(0), 0.0F, 747.0F, 420.0F);
        event_talk_start(event_get_player(0), TEXT_2);
#if REGION <= REGION_JAPAN
        event_voice_play(2078);
        event_message_wait(60, TEXT_1);
#else
        event_voice_play(1547);
        event_message_wait(60, ev0113_messages[text_language][0]);
#endif
        event_voice_wait();
        event_message_clear();
        event_look_clear(event_get_player(0));
        break;
    case EVENT_END:
        event_camera_release();
        event_pads_on();
        break;
    case EVENT_UNLOAD:
        break;
    }
}
