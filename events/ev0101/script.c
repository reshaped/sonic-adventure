/* EV0101: Eggman sets the Egg Carrier changing into its true form */

#if REGION <= REGION_JAPAN
/* EV0111.PRS has EV0101.PRS's bytes. Tails' story plays it where Sonic's
 * story plays EV0101.PRS */
#else
/* Tails' story plays EV0111.PRS where Sonic's story plays EV0101.PRS. In
 * Japan 1.007 the two files held the same bytes; in US 1.005 EV0111 has a
 * script of its own (events/ev0111/script.c) */
#endif
#include "ev0101/script.h"
#include "event/play.h"
#include "sound/stream.h"
#if REGION > REGION_JAPAN
#include "system/language.h"
#endif
#include "system/texture.h"

#define TEXT_1_LENGTH 27
#define TEXT_2_LENGTH 57
#define TEXT_3_LENGTH 17
#if REGION > REGION_JAPAN
#define TEXT_4_LENGTH 38
#define TEXT_5_LENGTH 52
#define TEXT_6_LENGTH 20
#define TEXT_7_LENGTH 25
#define TEXT_8_LENGTH 50
#define TEXT_9_LENGTH 9
#define TEXT_10_LENGTH 39
#define TEXT_11_LENGTH 49
#define TEXT_12_LENGTH 20
#define TEXT_13_LENGTH 37
#define TEXT_14_LENGTH 60
#define TEXT_15_LENGTH 18
#endif
#include "ev0101/script/text.inc"

#if REGION > REGION_JAPAN
/* the event's messages in each language of text_language */
static const char *ev0101_japanese_messages[3] = {TEXT_1, TEXT_2, TEXT_3};
static const char *ev0101_english_messages[3] = {TEXT_4, TEXT_5, TEXT_6};
static const char *ev0101_french_messages[3] = {TEXT_7, TEXT_8, TEXT_9};
static const char *ev0101_spanish_messages[3] = {TEXT_10, TEXT_11, TEXT_12};
static const char *ev0101_german_messages[3] = {TEXT_13, TEXT_14, TEXT_15};
static const char **ev0101_messages[TEXT_LANGUAGES] = {
    ev0101_japanese_messages, ev0101_english_messages, ev0101_french_messages,
    ev0101_spanish_messages, ev0101_german_messages};

#endif
void ev0101_script(int phase)
{
    switch (phase) {
    case EVENT_LOAD:
        break;
    case EVENT_PLAY:
        event_camera_take();
        event_pads_off();
        event_take_control();
        stream_request_music(MUSIC_EGGMBL23);
        event_camera_set_pos(EVENT_EASE_LINEAR, 0, -537.96F, 623.22F,
                             -1462.91F);
        event_camera_set_ang(EVENT_EASE_LINEAR, 0, 0xfd80, 0x882d, 0xf400);
        event_camera_set_pos(EVENT_EASE_LINEAR, 300, -123.0F, 1000.0F, -706.0F);
        event_camera_set_ang(EVENT_EASE_LINEAR, 300, 0xfd80, 0x882d, 0xfc00);
#if REGION <= REGION_JAPAN
        event_voice_play(2060);
        event_message_wait(60, TEXT_1);
        event_voice_wait();
        event_wait(50);
        event_voice_play(2062);
        event_message_show(TEXT_2);
#else
        event_voice_play(1516);
        event_message_wait(60, ev0101_messages[text_language][0]);
        event_voice_wait();
        event_wait(50);
        event_voice_play(1517);
        event_message_show(ev0101_messages[text_language][1]);
#endif
        event_wait(90);
        event_camera_set_pos(EVENT_EASE_LINEAR, 0, -64.62F, 766.69F, -134.79F);
        event_camera_set_ang(EVENT_EASE_LINEAR, 0, 0x0480, 0x822d, 0xfc09);
        event_camera_set_pos(EVENT_EASE_LINEAR, 180, 68.62F, 780.69F, -143.79F);
        event_camera_set_ang(EVENT_EASE_LINEAR, 180, 0x0480, 0x822d, 0);
        event_wait(90);
#if REGION <= REGION_JAPAN
        event_voice_play(2064);
        event_message_wait(60, TEXT_3);
#else
        event_voice_play(1518);
        event_message_wait(60, ev0101_messages[text_language][2]);
#endif
        event_wait(120);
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

struct texture_pvm ev0101_textures[] = {{NULL, NULL}};
