#pragma once

// settings.toml: skip_logos = true goes from the loading screen straight to the title's menu
extern bool g_skip_logos;
inline constexpr bool kSkipLogosDefault = true;

// settings.toml: skip_intro = true starts a new story without its opening cutscene
extern bool g_skip_intro;
inline constexpr bool kSkipIntroDefault = false;

// the game's own Options screen is on screen (src/game/hooks.cpp)
bool OptionsScreenUp();
