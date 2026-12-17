#include "language.h"

#ifdef _WIN32
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#endif

#include <cstdlib>
#include <cstring>
#include <string>

#include <toml++/toml.hpp>

#include "app/app.h"
#include "core/log.h"
#include "game_options.h"

// Console values: 1 English, 2 Japanese, 3 German, 4 French, 5 Spanish, 6 Italian, 7 Korean, 8 Chinese,
// 9 Portuguese. This game (USA) has English and Spanish: its boot code asks the console and takes Spanish on 5,
// English on anything else (0x166329).
const Language kLanguages[kLanguageCount] = {
    {"en", "English", 1, true},     {"zh", "Chinese", 8, false},    {"hi", "Hindi", 0, false},
    {"es", "Spanish", 5, true},     {"ar", "Arabic", 0, false},     {"fr", "French", 4, false},
    {"bn", "Bengali", 0, false},    {"pt", "Portuguese", 9, false}, {"ru", "Russian", 0, false},
    {"id", "Indonesian", 0, false},
};

int g_language = -1;  // not settled yet

namespace {

bool g_fresh = false;  // settled from the PC at this start: goes into the settings file

int Find(const std::string& code) {
    for (int i = 0; i < kLanguageCount; i++)
        if (code == kLanguages[i].code) return i;
    return -1;
}

// "es-MX", "es_ES.UTF-8", "es:en" -> "es"
std::string Short(const char* locale) {
    std::string s;
    for (const char* p = locale; *p && *p != '-' && *p != '_' && *p != '.' && *p != ':' && *p != '@'; p++)
        s += char(*p >= 'A' && *p <= 'Z' ? *p + 32 : *p);
    return s;
}

std::string PcLocale() {
    // FROGGER_LOCALE: another locale than the PC's, for testing
    if (const char* v = std::getenv("FROGGER_LOCALE"); v && *v) return v;
#ifdef _WIN32
    wchar_t name[LOCALE_NAME_MAX_LENGTH] = {};
    ULONG count = 0, size = 0;
    // the language Windows itself is shown in, the first of the user's list
    if (GetUserPreferredUILanguages(MUI_LANGUAGE_NAME, &count, nullptr, &size) && size) {
        std::wstring list(size, L'\0');
        if (GetUserPreferredUILanguages(MUI_LANGUAGE_NAME, &count, list.data(), &size) && count) {
            std::string s;
            for (const wchar_t* p = list.c_str(); *p; p++) s += char(*p);
            return s;
        }
    }
    if (GetUserDefaultLocaleName(name, LOCALE_NAME_MAX_LENGTH)) {
        std::string s;
        for (const wchar_t* p = name; *p; p++) s += char(*p);
        return s;
    }
    return {};
#else
    for (const char* key : {"LANGUAGE", "LC_ALL", "LC_MESSAGES", "LANG"}) {
        const char* v = std::getenv(key);
        if (v && *v && std::strcmp(v, "C") != 0 && std::strcmp(v, "POSIX") != 0) return v;
    }
    return {};
#endif
}

}  // namespace

int DetectLanguage() {
    int found = Find(Short(PcLocale().c_str()));
    return found < 0 ? 0 : found;
}

uint32_t ConsoleLanguage() {
    if (g_language < 0) return 1;
    uint32_t console = kLanguages[g_language].console;
    return console ? console : 1;
}

void LanguageApply() { g_console_language = ConsoleLanguage(); }

void LanguageLoad(const void* table) {
    const toml::table& t = *static_cast<const toml::table*>(table);
    g_language = Find(t["language"].value_or(std::string()));
}

void LanguageSave(void* table) {
    toml::table& t = *static_cast<toml::table*>(table);
    t.insert_or_assign("language", std::string(g_language < 0 ? "auto" : kLanguages[g_language].code));
}

void LanguageInit() {
    if (g_language < 0) {
        g_language = DetectLanguage();
        g_fresh = true;
    }
    LanguageApply();
    const Language& l = kLanguages[g_language];
    LOGR("Language: %s (%s), console language %u%s", l.name, g_fresh ? "taken from this PC" : "from the settings",
         ConsoleLanguage(), l.in_game ? "" : ", not in this game: it plays in English");
    if (g_fresh && !app::PrepareOnly()) app::Save();
}
