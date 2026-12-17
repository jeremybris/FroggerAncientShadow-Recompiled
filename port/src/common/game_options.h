#pragma once

// settings.toml: skip_logos = true goes from the loading screen straight to the title's menu
extern bool g_skip_logos;
inline constexpr bool kSkipLogosDefault = true;

// settings.toml: skip_intro = true starts a new story without its opening cutscene
extern bool g_skip_intro;
inline constexpr bool kSkipIntroDefault = false;

// the console's language setting as the game is told it (src/common/language.cpp keeps it)
#include <cstdint>
extern uint32_t g_console_language;

// the game's own Options screen is on screen (src/game/hooks.cpp)
bool OptionsScreenUp();
