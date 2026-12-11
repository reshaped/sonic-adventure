/* EV0104: Sonic is through the Sky Deck, and Tails points him up to the
 * bridge */
#include <ninja.h>

#include "ev0104/script.h"
#include "ev0104/sonic_action.h"
#include "event/event.h"
#include "event/play.h"
#include "player/tails.h"
#include "player/textures.h"
#include "shared/floor.h"
#if REGION > REGION_JAPAN
#include "system/language.h"
#endif
#include "system/task.h"
#include "system/texture.h"

#define TEXT_1_LENGTH 27
#define TEXT_2_LENGTH 54
#define TEXT_3_LENGTH 3
#if REGION <= REGION_JAPAN
#define TEXT_4_LENGTH 3
#define TEXT_5_LENGTH 1
#else
#define TEXT_4_LENGTH 12
#define TEXT_5_LENGTH 1
#define TEXT_6_LENGTH 3
#define TEXT_7_LENGTH 47
#define TEXT_8_LENGTH 10
#define TEXT_9_LENGTH 39
#define TEXT_10_LENGTH 14
#define TEXT_11_LENGTH 44
#define TEXT_12_LENGTH 6
#define TEXT_13_LENGTH 52
#endif
#include "ev0104/script/text.inc"

extern NJS_ACTION sonic_stand_action;

#if REGION > REGION_JAPAN
/* the event's messages in each language of text_language */
static const char *ev0104_japanese_messages[2] = {TEXT_1, TEXT_2};
static const char *ev0104_english_messages[2] = {TEXT_4, TEXT_7};
static const char *ev0104_french_messages[2] = {TEXT_8, TEXT_9};
static const char *ev0104_spanish_messages[2] = {TEXT_10, TEXT_11};
static const char *ev0104_german_messages[2] = {TEXT_12, TEXT_13};
static const char **ev0104_messages[TEXT_LANGUAGES] = {
    ev0104_japanese_messages, ev0104_english_messages, ev0104_french_messages,
    ev0104_spanish_messages, ev0104_german_messages};

#endif
/* the floor under Tails, until Sonic speaks */
static struct task *ev0104_floor = NULL;

void ev0104_script(int phase)
{
    switch (phase) {
    case EVENT_LOAD:
        break;
    case EVENT_PLAY:
        event_reset_player(0);
        event_camera_take();
        event_pads_off();
        event_take_control();
        event_create_player(2, tails_step, -151.22F, 175.0F, -173.36F, 0,
                            0x4000, 0);
        event_wait(1);
        event_set_pos(event_get_player(2), -151.22F, 175.0F, -173.36F);
        event_set_ang(event_get_player(2), 0, 0x4000, 0);
        ev0104_floor = event_floor_create(event_get_player(2), 174.8F);
        event_camera_look_at_task(EVENT_EASE_LINEAR, 0, event_get_player(0),
                                  0.0F, 3.0F, 0.0F, 0);
        event_camera_set_pos(EVENT_EASE_LINEAR, 0, -125.0F, 95.67F, -142.71F);
        event_set_pos(event_get_player(0), -137.79F, 160.0F, -163.36F);
        event_set_ang(event_get_player(0), 0, 0x4000, 0);
        event_wait(80);
        event_look_at(event_get_player(0), -170.22F, 175.0F, -143.36F);
        event_wait(20);
        event_look_at(event_get_player(0), -136.22F, 80.0F, -191.36F);
        EVENT_KILL(ev0104_floor);
#if REGION <= REGION_JAPAN
        event_voice_play(2076);
        event_message_show(TEXT_1);
#else
        event_voice_play(1528);
        event_talk_start(event_get_player(0), TEXT_3);
        event_message_show(ev0104_messages[text_language][0]);
#endif
        event_play_action(event_get_player(0), &ev0104_sonic_action,
                          &sonic_texlist, 0.75F, 0, 30);
        event_look_clear(event_get_player(0));
        event_play_action(event_get_player(0), &sonic_stand_action,
                          &sonic_texlist, 1.0F, EVENT_REPEAT, 20);
#if REGION <= REGION_JAPAN
        event_talk_start(event_get_player(0), TEXT_3);
#endif
        event_voice_wait();
        event_talk_stop(event_get_player(0));
        event_camera_look_clear();
        event_camera_set_pos(EVENT_EASE_LINEAR, 0, -137.13F, 86.78F, -176.18F);
        event_camera_set_ang(EVENT_EASE_LINEAR, 0, 0xf6b9, 0x4ac5, 0);
        event_camera_set_pos(EVENT_EASE_LINEAR, 40, -126.66F, 89.49F, -180.33F);
        event_camera_set_ang(EVENT_EASE_LINEAR, 40, 0xf6b9, 0x4ec5, 0);
#if REGION <= REGION_JAPAN
        event_voice_play(2077);
        event_talk_start(event_get_player(2), TEXT_4);
        event_message_show(TEXT_2);
#else
        event_voice_play(1529);
        event_talk_start(event_get_player(2), TEXT_6);
        event_message_show(ev0104_messages[text_language][1]);
#endif
        event_wait(30);
        event_look_at_task(event_get_player(0), event_get_player(2), 0.0F, 4.0F,
                           0.0F);
        event_wait(30);
        event_talk_start(event_get_player(0), TEXT_5);
        event_look_clear(event_get_player(0));
        event_camera_set_pos(EVENT_EASE_LINEAR, 40, -142.2F, 95.24F, -154.23F);
        event_camera_set_ang(EVENT_EASE_LINEAR, 40, 0xeab9, 0xeac5, 0);
        event_voice_wait();
        event_talk_stop(event_get_player(2));
        event_message_close();
        event_wait(20);
        break;
    case EVENT_END:
        EVENT_KILL(ev0104_floor);
        event_reset_player(0);
        event_kill_player(2);
        event_camera_release();
        event_pads_on();
        break;
    case EVENT_UNLOAD:
        break;
    }
}

struct texture_pvm ev0104_textures[] = {{NULL, NULL}};
