#include "app/app.h"
#include "game_options.h"
#include "keyboard.h"
#include "language.h"
#include "recomp_menu.h"

static void GamePad(int port, input::Pad& pad) {
    KeyboardPad(port, pad);
    RecompMenuPad(port, pad);
}

// what the runtime asks of the game; strings must be set, hooks may stay null
const app::GameInfo app::kGame = {
    .title = L"Frogger: Ancient Shadow",               // window and splash
    .short_title = L"Frogger",               // message boxes
    .name = L"Frogger",                      // window classes, crash dumps, handover event
    .log = "frogger",                        // log file prefix
    .settings = "settings.toml",          // settings file beside the exe
    .splash = L"splash",                  // optional splash.png or splash.bmp beside the exe
    .missing = L"Put the game in the assets folder: its disc image (.iso), or default.xbe with its folders beside it.",
    .images = {{"default.xbe", "Frogger"}},  // each recompiled xbe and its exe, for title launches
    .options = {{"skip_logos", &g_skip_logos, nullptr}, {"skip_intro", &g_skip_intro, nullptr}},                        // game settings kept in the settings file
    .load = LanguageLoad,                      // reads more from the settings file's toml::table
    .save = LanguageSave,                      // writes more into it
    .init = LanguageInit,                      // after the settings load, before the window and boot
    .loaded = nullptr,                    // image in memory, before its entry point runs
    .window = RecompMenuWindow,                    // the game window is up
    .message = nullptr,                   // window messages first; true takes one
    .ui = RecompMenuUi,                        // ImGui drawing each frame
    .pad = GamePad,                        // changes a polled pad
    .rumble = nullptr,                    // changes a rumble before it is set
    .language = ConsoleLanguage,          // the console's language setting, as the game reads it
};
