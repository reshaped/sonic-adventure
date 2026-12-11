/* EV00D1, Big's story: Big walks into Station Square after Froggy */
#include "ev00d1/script.h"
#include "event/play.h"
#include "sound/stream.h"
#if REGION > REGION_JAPAN
#include "system/language.h"
#endif
#include "system/texture.h"

#define TEXT_1_LENGTH 7
#define TEXT_2_LENGTH 48
#define TEXT_3_LENGTH 26
#if REGION > REGION_JAPAN
#define TEXT_4_LENGTH 21
#define TEXT_5_LENGTH 39
#define TEXT_6_LENGTH 49
#define TEXT_7_LENGTH 21
#define TEXT_8_LENGTH 26
#define TEXT_9_LENGTH 42
#define TEXT_10_LENGTH 20
#define TEXT_11_LENGTH 46
#define TEXT_12_LENGTH 47
#define TEXT_13_LENGTH 19
#define TEXT_14_LENGTH 47
#define TEXT_15_LENGTH 46
#endif
#include "ev00d1/script/text.inc"

/* Big's walk, by the stick alone. he walks from keys 0, 77 and 211, and stops
 * after each. the stick's direction holds near a quarter turn through the first
 * walk. it sweeps round through the second and third, so they curve */
/* clang-format off */
static const struct event_pad_key ev00d1_walk_keys[336] = {
    {0, 69, 235}, {0, 68, 232}, {0, 68, 232}, {0, 68, 232}, {0, 68, 232},
    {0, 68, 232}, {0, 68, 232}, {0, 68, 232}, {0, 68, 232}, {0, 68, 232},
    {0, 68, 232}, {0, 68, 232}, {0, 68, 232}, {0, 68, 232}, {0, 69, 235},
    {0, 68, 232}, {0, 68, 232}, {0, 68, 232}, {0, 68, 232}, {0, 68, 232},
    {0, 68, 232}, {0, 68, 232}, {0, 68, 232}, {0, 68, 232}, {0, 68, 232},
    {0, 68, 232}, {0, 68, 232}, {0, 68, 232}, {0, 68, 232}, {0, 68, 232},
    {0, 68, 232}, {0, 68, 232}, {0, 68, 232}, {0, 69, 234}, {0, 70, 233},
    {0, 71, 232}, {0, 71, 232}, {0, 71, 232}, {0, 71, 232}, {0, 71, 232},
    {0, 71, 232}, {0, 71, 232}, {0, 71, 232}, {0, 71, 232}, {0, 71, 232},
    {0, 71, 232}, {0, 71, 232}, {0, 71, 232}, {0, 71, 232}, {0, 71, 232},
    {0, 71, 232}, {0, 71, 232}, {0, 71, 232}, {0, 71, 232}, {0, 71, 232},
    {0, 71, 232}, {0, 71, 232}, {0, 71, 235}, {0, 69, 234}, {0, 69, 234},
    {0, 69, 231}, {0, 69, 229}, {0, 59, 27}, {0, 0, 0}, {0, 0, 0}, {0, 0, 0},
    {0, 0, 0}, {0, 0, 0}, {0, 0, 0}, {0, 0, 0}, {0, 0, 0}, {0, 0, 0}, {0, 0, 0},
    {0, 0, 0}, {0, 0, 0}, {0, 0, 0}, {0, 0, 0}, {0, 30, 17}, {0, 49, 69},
    {0, 30, 229}, {0, 23, 231}, {0, 23, 231}, {0, 23, 231}, {0, 23, 231},
    {0, 23, 233}, {0, 23, 233}, {0, 23, 233}, {0, 22, 229}, {0, 22, 233},
    {0, 22, 229}, {0, 21, 228}, {0, 20, 232}, {0, 20, 232}, {0, 20, 231},
    {0, 19, 229}, {0, 19, 229}, {0, 19, 232}, {0, 19, 228}, {0, 18, 229},
    {0, 18, 232}, {0, 17, 230}, {0, 16, 228}, {0, 15, 230}, {0, 15, 230},
    {0, 14, 229}, {0, 14, 229}, {0, 14, 226}, {0, 13, 228}, {0, 12, 227},
    {0, 9, 227}, {0, 8, 228}, {0, 6, 227}, {0, 4, 226}, {0, 4, 230},
    {0, 4, 230}, {0, 4, 227}, {0, 4, 227}, {0, 3, 229}, {0, 2, 229},
    {0, 0, 231}, {0, -2, 231}, {0, -3, 233}, {0, -5, 232}, {0, -9, 234},
    {0, -11, 240}, {0, -12, 238}, {0, -11, 240}, {0, -12, 237}, {0, -12, 241},
    {0, -14, 241}, {0, -16, 241}, {0, -18, 244}, {0, -18, 247}, {0, -20, 246},
    {0, -23, 250}, {0, -25, 252}, {0, -25, 252}, {0, -25, 252}, {0, -26, 253},
    {0, -26, 253}, {0, -26, 253}, {0, -26, 253}, {0, -26, 253}, {0, -26, 253},
    {0, -18, 252}, {0, -19, 251}, {0, -20, 250}, {0, -21, 250}, {0, -21, 250},
    {0, -22, 250}, {0, -23, 246}, {0, -25, 244}, {0, -27, 246}, {0, -30, 243},
    {0, -31, 243}, {0, -32, 242}, {0, -33, 239}, {0, -33, 239}, {0, -33, 239},
    {0, -33, 239}, {0, -36, 236}, {0, -38, 237}, {0, -41, 233}, {0, -48, 234},
    {0, -53, 233}, {0, -53, 233}, {0, -53, 233}, {0, -53, 233}, {0, -53, 233},
    {0, -53, 233}, {0, -54, 233}, {0, -53, 233}, {0, -53, 233}, {0, -54, 233},
    {0, -54, 233}, {0, -54, 233}, {0, -54, 233}, {0, -54, 233}, {0, -54, 233},
    {0, -54, 233}, {0, -53, 233}, {0, -54, 233}, {0, -54, 233}, {0, -54, 233},
    {0, -54, 216}, {0, -55, 138}, {0, -54, 45}, {0, -51, 2}, {0, 0, 0},
    {0, 0, 0}, {0, 0, 0}, {0, 0, 0}, {0, 0, 0}, {0, 0, 0}, {0, 0, 0}, {0, 0, 0},
    {0, 0, 0}, {0, 0, 0}, {0, 0, 0}, {0, 0, 0}, {0, 0, 0}, {0, 0, 0}, {0, 0, 0},
    {0, 0, 0}, {0, 0, 0}, {0, 0, 0}, {0, 0, 0}, {0, 0, 0}, {0, 0, 0}, {0, 0, 0},
    {0, 0, 0}, {0, -124, 219}, {0, -123, 238}, {0, -124, 236}, {0, -124, 239},
    {0, -125, 238}, {0, -126, 240}, {0, -126, 241}, {0, -126, 237},
    {0, -126, 240}, {0, -126, 236}, {0, -126, 236}, {0, -126, 240},
    {0, -126, 236}, {0, -126, 240}, {0, -126, 240}, {0, -126, 240},
    {0, -126, 236}, {0, -126, 240}, {0, -126, 240}, {0, -126, 236},
    {0, -126, 236}, {0, -126, 236}, {0, -126, 236}, {0, -126, 236},
    {0, -126, 240}, {0, -126, 236}, {0, -126, 236}, {0, -126, 240},
    {0, -126, 236}, {0, -126, 236}, {0, -126, 236}, {0, -126, 236},
    {0, -126, 240}, {0, -126, 236}, {0, -126, 240}, {0, -126, 236},
    {0, -126, 236}, {0, -126, 236}, {0, -126, 236}, {0, -126, 240},
    {0, -126, 240}, {0, -126, 236}, {0, -126, 236}, {0, -126, 236},
    {0, -126, 240}, {0, -126, 236}, {0, -126, 236}, {0, -126, 236},
    {0, -126, 236}, {0, -126, 236}, {0, -126, 236}, {0, -126, 240},
    {0, -126, 241}, {0, -127, 239}, {0, -127, 239}, {0, -126, 241},
    {0, -127, 239}, {0, -127, 239}, {0, -128, 242}, {0, -128, 237},
    {0, -128, 241}, {0, 126, 240}, {0, 125, 240}, {0, 124, 242}, {0, 120, 245},
    {0, 116, 250}, {0, 111, 249}, {0, 104, 255}, {0, 111, 1}, {0, 107, 255},
    {0, 104, 251}, {0, 103, 252}, {0, 103, 252}, {0, 102, 249}, {0, 97, 246},
    {0, 93, 241}, {0, 82, 178}, {0, 68, 86}, {0, 61, 73}, {0, 56, 49},
    {0, 50, 41}, {0, 43, 40}, {0, 42, 36}, {0, 34, 22}, {0, 67, 4}, {0, 0, 0},
    {0, 0, 0}, {0, 0, 0}, {0, 0, 0}, {0, 0, 0}, {0, 0, 0}, {0, 0, 0}, {0, 0, 0},
    {0, 0, 0}, {0, 0, 0}, {0, 0, 0}, {0, 0, 0}, {0, 0, 0}, {0, 0, 0}, {0, 0, 0},
    {0, 0, 0}, {0, 0, 0}, {0, 0, 0}, {0, 0, 0}, {0, 0, 0}, {0, 0, 0}, {0, 0, 0},
    {0, 0, 0}, {0, 0, 0}, {0, 0, 0}, {0, 0, 0}, {0, 0, 0}, {0, 0, 0}, {0, 0, 0},
    {0, 0, 0}, {0, 0, 0}, {0, 0, 0}, {0, 0, 0}, {0, 0, 0}, {0, 0, 0}, {0, 0, 0},
    {0, 0, 0}, {0, 0, 0}, {0, 0, 0}, {0, 0, 0},
};
/* clang-format on */

static const struct event_pad_recording ev00d1_walk = {
    ev00d1_walk_keys, sizeof(ev00d1_walk_keys) / sizeof(ev00d1_walk_keys[0])};

#if REGION > REGION_JAPAN
/* the event's messages in each language of text_language */
static const char *ev00d1_japanese_messages[3] = {TEXT_1, TEXT_2, TEXT_3};
static const char *ev00d1_english_messages[3] = {TEXT_4, TEXT_5, TEXT_6};
static const char *ev00d1_french_messages[3] = {TEXT_7, TEXT_8, TEXT_9};
static const char *ev00d1_spanish_messages[3] = {TEXT_10, TEXT_11, TEXT_12};
static const char *ev00d1_german_messages[3] = {TEXT_13, TEXT_14, TEXT_15};
static const char **ev00d1_messages[TEXT_LANGUAGES] = {
    ev00d1_japanese_messages, ev00d1_english_messages, ev00d1_french_messages,
    ev00d1_spanish_messages, ev00d1_german_messages};

#endif
void ev00d1_script(int phase)
{
    switch (phase) {
    case EVENT_LOAD:
        break;
    case EVENT_PLAY:
        event_reset_player(0);
        event_camera_take();
        event_pads_off();
        event_take_control();
        stream_request_music(MUSIC_S_SQUARE);
        event_set_pos(event_get_player(0), 67.0F, 0.8F, 1452.13F);
        event_set_ang(event_get_player(0), 0, 0x1400, 0);
        event_camera_set_pos(EVENT_EASE_SMOOTH, 0, 91.0F, 40.03F, 1490.67F);
        event_camera_set_ang(EVENT_EASE_SMOOTH, 0, 0x0800, 0x1500, 0);
        event_camera_set_pos(EVENT_EASE_LINEAR, 60, 117.93F, 33.71F, 1538.2F);
        event_wait(60);
        event_camera_set_pos(EVENT_EASE_LINEAR, 120, 114.48F, 33.19F, 1532.12F);
        event_camera_set_ang(EVENT_EASE_SMOOTH, 120, 0xf900, 0x1500, 0);
        event_clear_motions(event_get_player(0));
        event_play_pad(0, &ev00d1_walk);
        event_camera_follow(event_get_player(0));
        event_talk_stop(event_get_player(0));
#if REGION <= REGION_JAPAN
        event_voice_play(1816);
        event_message_show(TEXT_1);
#else
        event_voice_play(1323);
        event_message_show(ev00d1_messages[text_language][0]);
#endif
        event_wait(30);
        event_message_clear();
        event_voice_wait();
        event_wait(20);
#if REGION <= REGION_JAPAN
        event_voice_play(1817);
        event_message_show(TEXT_2);
#else
        event_voice_play(1324);
        event_message_show(ev00d1_messages[text_language][1]);
#endif
        event_wait(90);
        event_voice_wait();
        event_message_clear();
        event_wait(80);
        event_camera_follow_clear();
        event_camera_set_ang(EVENT_EASE_SMOOTH, 120, 0xf800, 0x1800, 0);
        event_camera_set_pos(EVENT_EASE_SMOOTH, 120, 99.194F, 22.656F,
                             1513.755F);
        event_talk_stop(event_get_player(0));
#if REGION <= REGION_JAPAN
        event_voice_play(1818);
        event_message_show(TEXT_3);
#else
        event_voice_play(1325);
        event_message_show(ev00d1_messages[text_language][2]);
#endif
        event_wait(240);
        event_message_clear();
        event_message_close();
        break;
    case EVENT_END:
        event_camera_release();
        event_pads_on();
        event_set_pos(event_get_player(0), 78.388F, 0.0F, 1467.228F);
        event_set_ang(event_get_player(0), 0, 0x0adc, 0);
        event_reset_player(0);
        break;
    case EVENT_UNLOAD:
        break;
    }
}

struct texture_pvm ev00d1_textures[] = {{NULL, NULL}};
