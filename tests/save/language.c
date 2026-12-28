/* a save's languages beside its 16:9 and 60 fps bits, overseas */
#include <stdio.h>
#include <string.h>

#include "advertise/records.h"
#include "save/card.h"
#include "save/save.h"
#include "system/language.h"

int text_language = TEXT_ENGLISH;
int voice_language = VOICE_ENGLISH;
int save_slot;
struct save saves[SAVE_COUNT];

static int reads(int text, int voice)
{
    return record_text_language() == text && record_voice_language() == voice;
}

int main(void)
{
    Uint8 *flags = (Uint8 *)&saves[0].flags;
    int text;
    int voice;

    for (text = TEXT_JAPANESE; text < TEXT_LANGUAGES; text++) {
        for (voice = VOICE_JAPANESE; voice <= VOICE_ENGLISH; voice++) {
            *flags = SAVE_WIDE | SAVE_FAST | SAVE_NO_MESSAGES;
            record_set_text_language(text);
            record_set_voice_language(voice);
            if (*flags != (*flags | SAVE_WIDE | SAVE_FAST | SAVE_NO_MESSAGES)) {
                puts("a language clears another bit");
                return 1;
            }
            if (!reads(text, voice)) {
                puts("a toggle set changes a language");
                return 1;
            }
            *flags &= (Uint8) ~(SAVE_WIDE | SAVE_FAST);
            if (!reads(text, voice)) {
                puts("a toggle cleared changes a language");
                return 1;
            }
        }
    }
    return 0;
}
