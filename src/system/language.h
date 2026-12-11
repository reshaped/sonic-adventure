/* the game's two language settings: the text's and the voices' */
#ifndef SYSTEM_LANGUAGE_H
#define SYSTEM_LANGUAGE_H

/* the languages the game holds its text in, as text_language counts them */
enum {
    TEXT_JAPANESE,
    TEXT_ENGLISH,
    TEXT_FRENCH,
    TEXT_SPANISH,
    TEXT_GERMAN,
    TEXT_LANGUAGES
};

/* the languages the voices come in, as voice_language counts them */
enum { VOICE_JAPANESE, VOICE_ENGLISH };

/* the boot sets both from the system's language, and the options screen
 * changes them */
extern int text_language;
extern int voice_language;

#endif
