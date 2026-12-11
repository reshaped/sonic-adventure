/* EV0140: Eggman calls E-102 to battle stations over the speakers, and sends
 * him to the armory for the Booster */
#include "ev0140/script.h"
#include "event/play.h"
#include "sound/stream.h"
#if REGION > REGION_JAPAN
#include "system/language.h"
#endif
#include "system/texture.h"

#define TEXT_1_LENGTH 38
#define TEXT_2_LENGTH 29
#define TEXT_3_LENGTH 50
#if REGION > REGION_JAPAN
#define TEXT_4_LENGTH 27
#define TEXT_5_LENGTH 42
#define TEXT_6_LENGTH 48
#define TEXT_7_LENGTH 57
#define TEXT_8_LENGTH 17
#define TEXT_9_LENGTH 46
#define TEXT_10_LENGTH 47
#define TEXT_11_LENGTH 51
#define TEXT_12_LENGTH 30
#define TEXT_13_LENGTH 41
#define TEXT_14_LENGTH 45
#define TEXT_15_LENGTH 47
#define TEXT_16_LENGTH 20
#define TEXT_17_LENGTH 46
#define TEXT_18_LENGTH 44
#define TEXT_19_LENGTH 48
#endif
#include "ev0140/script/text.inc"

#if REGION > REGION_JAPAN
/* the event's messages in each language of text_language */
static const char *ev0140_japanese_messages[4] = {TEXT_1, TEXT_2, NULL, TEXT_3};
static const char *ev0140_english_messages[4] = {TEXT_4, TEXT_5, TEXT_6,
                                                 TEXT_7};
static const char *ev0140_french_messages[4] = {TEXT_8, TEXT_9, TEXT_10,
                                                TEXT_11};
static const char *ev0140_spanish_messages[4] = {TEXT_12, TEXT_13, TEXT_14,
                                                 TEXT_15};
static const char *ev0140_german_messages[4] = {TEXT_16, TEXT_17, TEXT_18,
                                                TEXT_19};
static const char **ev0140_messages[TEXT_LANGUAGES] = {
    ev0140_japanese_messages, ev0140_english_messages, ev0140_french_messages,
    ev0140_spanish_messages, ev0140_german_messages};

#endif
struct texture_pvm ev0140_textures[] = {{NULL, NULL}};

void ev0140_script(int phase)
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
        event_voice_play(1761);
        event_message_show(TEXT_1);
        event_voice_play(1762);
        event_message_show(TEXT_2);
        event_voice_play(1763);
        event_message_show(TEXT_3);
#else
        event_voice_play(1270);
        event_message_show(ev0140_messages[text_language][0]);
        event_voice_play(1271);
        event_message_show(ev0140_messages[text_language][1]);
        event_voice_play(1272);
        event_message_wait(70, ev0140_messages[text_language][2]);
        event_message_show(ev0140_messages[text_language][3]);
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
