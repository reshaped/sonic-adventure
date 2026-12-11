/* EV0150, Big's story: the Egg Carrier announces that the emergency is over and
 * its monorail runs again */
#include "ev0150/script.h"
#include "event/play.h"
#include "sound/stream.h"
#if REGION > REGION_JAPAN
#include "system/language.h"
#endif
#include "system/texture.h"

#define TEXT_1_LENGTH 63
#if REGION > REGION_JAPAN
#define TEXT_2_LENGTH 65
#define TEXT_3_LENGTH 60
#define TEXT_4_LENGTH 70
#define TEXT_5_LENGTH 55
#endif
#include "ev0150/script/text.inc"

#if REGION > REGION_JAPAN
/* the event's messages in each language of text_language */
static const char *ev0150_japanese_messages[1] = {TEXT_1};
static const char *ev0150_english_messages[1] = {TEXT_2};
static const char *ev0150_french_messages[1] = {TEXT_3};
static const char *ev0150_spanish_messages[1] = {TEXT_4};
static const char *ev0150_german_messages[1] = {TEXT_5};
static const char **ev0150_messages[TEXT_LANGUAGES] = {
    ev0150_japanese_messages, ev0150_english_messages, ev0150_french_messages,
    ev0150_spanish_messages, ev0150_german_messages};

#endif
struct texture_pvm ev0150_textures[] = {{NULL, NULL}};

void ev0150_script(int phase)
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
        event_voice_play(562);
        event_message_show(TEXT_1);
#else
        event_voice_play(1703);
        event_message_wait(70, ev0150_messages[text_language][0]);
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
