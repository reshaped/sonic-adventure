/* EV0107: the Egg Carrier announces that the emergency is over and its
 * monorail runs again */
#include "ev0107/script.h"
#include "event/play.h"
#if REGION > REGION_JAPAN
#include "system/language.h"
#endif
#include "system/texture.h"

#define TEXT_1_LENGTH 63
#if REGION > REGION_JAPAN
#define TEXT_2_LENGTH 65
#define TEXT_3_LENGTH 60
#define TEXT_4_LENGTH 63
#define TEXT_5_LENGTH 55
#endif
#include "ev0107/script/text.inc"

#if REGION > REGION_JAPAN
/* the event's messages in each language of text_language */
static const char *ev0107_japanese_messages[1] = {TEXT_1};
static const char *ev0107_english_messages[1] = {TEXT_2};
static const char *ev0107_french_messages[1] = {TEXT_3};
static const char *ev0107_spanish_messages[1] = {TEXT_4};
static const char *ev0107_german_messages[1] = {TEXT_5};
static const char **ev0107_messages[TEXT_LANGUAGES] = {
    ev0107_japanese_messages, ev0107_english_messages, ev0107_french_messages,
    ev0107_spanish_messages, ev0107_german_messages};

#endif
void ev0107_script(int phase)
{
    switch (phase) {
    case EVENT_LOAD:
        break;
    case EVENT_PLAY:
        event_camera_take();
        event_pads_off();
        event_take_control();
#if REGION <= REGION_JAPAN
        event_voice_play(562);
        event_message_show(TEXT_1);
#else
        event_voice_play(1703);
        event_message_wait(70, ev0107_messages[text_language][0]);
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

struct texture_pvm ev0107_textures[] = {{NULL, NULL}};
