#pragma once
#include <cstdint>

// The game's language. An Xbox game reads the language the console is set to and uses it when it has it; here the
// player picks from the ten most spoken languages (Ethnologue 2025, by total speakers) and the console the game
// sees is set to match. settings.toml: language = 'es'. A file without it, or with 'auto', takes the language of
// the PC once, at that start, and keeps it from then on.
struct Language {
    const char* code;     // in the settings file, and what the PC's locale starts with
    const char* name;
    uint32_t console;     // the console's XC_LANGUAGE value; 0 where the console had no such language
    bool in_game;         // this game has it; the others are placeholders and play in English
};
inline constexpr int kLanguageCount = 10;
extern const Language kLanguages[kLanguageCount];
extern int g_language;  // into kLanguages

int DetectLanguage();        // the PC's language, English when it is none of the ten
uint32_t ConsoleLanguage();  // what the kernel tells the game
void LanguageApply();        // after g_language changed
void LanguageLoad(const void* table);
void LanguageSave(void* table);
void LanguageInit();         // after the settings load: settles a first start's language and saves it
