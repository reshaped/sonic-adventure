/* EV0103: Sonic nears the Sky Deck that Eggman spoke of */
#include "ev0103/script.h"
#include "event/play.h"
#if REGION > REGION_JAPAN
#include "system/language.h"
#endif
#include "system/texture.h"

#define TEXT_1_LENGTH 42
#define TEXT_2_LENGTH 4
#if REGION > REGION_JAPAN
#define TEXT_3_LENGTH 38
#define TEXT_4_LENGTH 29
#define TEXT_5_LENGTH 42
#define TEXT_6_LENGTH 37
#endif
#include "ev0103/script/text.inc"

#if REGION > REGION_JAPAN
/* the event's messages in each language of text_language */
static const char *ev0103_japanese_messages[1] = {TEXT_1};
static const char *ev0103_english_messages[1] = {TEXT_3};
static const char *ev0103_french_messages[1] = {TEXT_4};
static const char *ev0103_spanish_messages[1] = {TEXT_5};
static const char *ev0103_german_messages[1] = {TEXT_6};
static const char **ev0103_messages[TEXT_LANGUAGES] = {
    ev0103_japanese_messages, ev0103_english_messages, ev0103_french_messages,
    ev0103_spanish_messages, ev0103_german_messages};

#endif
void ev0103_script(int phase)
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
        event_voice_play(2075);
        event_message_show(TEXT_1);
#else
        event_voice_play(1527);
        event_message_show(ev0103_messages[text_language][0]);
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

struct texture_pvm ev0103_textures[] = {{NULL, NULL}};
