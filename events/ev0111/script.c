/* EV0111: Eggman sets the Egg Carrier changing into its true form. Tails'
 * story plays it where Sonic's story plays EV0101: the script is EV0101's
 * (events/ev0101/script.c), with voices of its own and messages that speak
 * to Sonic alone, where EV0101's speak to more than one. In Japan 1.007
 * EV0111.PRS held EV0101.PRS's bytes */
#include "ev0111/script.h"
#include "event/play.h"
#include "sound/stream.h"
#include "system/language.h"
#include "system/texture.h"

#define TEXT_1_LENGTH 27
#define TEXT_2_LENGTH 57
#define TEXT_3_LENGTH 17
#define TEXT_4_LENGTH 28
#define TEXT_5_LENGTH 43
#define TEXT_6_LENGTH 50
#define TEXT_7_LENGTH 29
#define TEXT_8_LENGTH 55
#define TEXT_9_LENGTH 38
#define TEXT_10_LENGTH 31
#define TEXT_11_LENGTH 53
#define TEXT_12_LENGTH 62
#define TEXT_13_LENGTH 26
#define TEXT_14_LENGTH 52
#define TEXT_15_LENGTH 53
#include "ev0111/script/text.inc"

/* the event's messages in each language of text_language */
static const char *ev0111_japanese_messages[3] = {TEXT_1, TEXT_2, TEXT_3};
static const char *ev0111_english_messages[3] = {TEXT_4, TEXT_5, TEXT_6};
static const char *ev0111_french_messages[3] = {TEXT_7, TEXT_8, TEXT_9};
static const char *ev0111_spanish_messages[3] = {TEXT_10, TEXT_11, TEXT_12};
static const char *ev0111_german_messages[3] = {TEXT_13, TEXT_14, TEXT_15};
static const char **ev0111_messages[TEXT_LANGUAGES] = {
    ev0111_japanese_messages, ev0111_english_messages, ev0111_french_messages,
    ev0111_spanish_messages, ev0111_german_messages};

void ev0111_script(int phase)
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
        event_voice_play(1536);
        event_message_wait(60, ev0111_messages[text_language][0]);
        event_voice_wait();
        event_wait(50);
        event_voice_play(1537);
        event_message_show(ev0111_messages[text_language][1]);
        event_wait(90);
        event_camera_set_pos(EVENT_EASE_LINEAR, 0, -64.62F, 766.69F, -134.79F);
        event_camera_set_ang(EVENT_EASE_LINEAR, 0, 0x0480, 0x822d, 0xfc09);
        event_camera_set_pos(EVENT_EASE_LINEAR, 180, 68.62F, 780.69F, -143.79F);
        event_camera_set_ang(EVENT_EASE_LINEAR, 180, 0x0480, 0x822d, 0);
        event_wait(90);
        event_voice_play(1538);
        event_message_wait(60, ev0111_messages[text_language][2]);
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

struct texture_pvm ev0111_textures[] = {{NULL, NULL}};
