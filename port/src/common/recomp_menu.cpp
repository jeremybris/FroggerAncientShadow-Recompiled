// The recomp settings menu: opened with X on the game's Options screen (or F1 anywhere), driven by the controller
// or the keyboard, drawn over the game with Dear ImGui.
#include "recomp_menu.h"

#ifdef _WIN32
#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#include <windows.h>
#else
#include <unistd.h>
#endif

#include <algorithm>
#include <cstdio>
#include <mutex>
#include <string>
#include <vector>

#include "app/app.h"
#include "audio/audio.h"
#include "game_options.h"
#include "imgui.h"
#include "keyboard.h"
#include "language.h"

namespace {

enum Row { kDisplay, kResolution, kWidescreen, kScale, kVsync, kFps, kHdr, kPaper, kPeak, kAniso, kAudio, kLanguage, kSkipLogos, kSkipIntro, kRenderer, kDone, kQuit, kDefault, kRows };
const char* const kLabels[kRows] = {
    "Display mode", "Resolution", "Widescreen", "Render scale", "VSync", "FPS cap", "HDR", "HDR paper white", "HDR peak brightness",
    "Texture filtering", "Audio output", "Language", "Skip logos", "Skip opening cutscene", "Renderer", "Done", "Quit game", "Default",
};

std::mutex g_lock;
bool g_open = false;
int g_armed = -1;  // Quit game or Default was pressed once: the next press on that row does it
bool g_swallow = false;  // after closing: nothing reaches the game until every button is let go
int g_row = 0;
app::Settings g_edit, g_before;
bool g_skip_edit = false, g_intro_edit = false;
int g_lang_edit = 0, g_lang_before = 0;
bool g_drop = false;  // the Language row's list is open
int g_drop_row = 0;
std::vector<app::Mode> g_modes;  // {0, 0} is the desktop's
int g_mode = 0;
ImFont* g_font = nullptr;

const uint32_t kScales[] = {50, 75, 100, 150, 200};
const uint32_t kAnisos[] = {0, 2, 4, 8, 16};
const int kPaperMin = 80, kPaperMax = 500, kPeakMin = 400, kPeakMax = 4000;  // nits, as the runtime keeps them
const uint32_t kFpsCaps[] = {30, 60, app::kFpsCapRefresh, 120, 144, 240, 0};  // 0 is no cap

void ListModes() {
    g_modes.assign(1, app::Mode{0, 0});
    app::Mode desk = app::Desktop();
#ifdef _WIN32
    DEVMODEW dm{};
    dm.dmSize = sizeof(dm);
    for (DWORD i = 0; EnumDisplaySettingsW(nullptr, i, &dm); i++) {
        app::Mode m{dm.dmPelsWidth, dm.dmPelsHeight};
        if (m.width < 640 || m.height < 480 || m.width > desk.width || m.height > desk.height) continue;
        if (std::none_of(g_modes.begin(), g_modes.end(), [&](const app::Mode& o) { return o.width == m.width && o.height == m.height; }))
            g_modes.push_back(m);
    }
#endif  // Linux: the desktop's size and the common ones below
    for (app::Mode m : {app::Mode{640, 480}, app::Mode{1280, 720}, app::Mode{1280, 960}, app::Mode{1920, 1080}}) {
        if (m.width > desk.width || m.height > desk.height) continue;
        if (std::none_of(g_modes.begin(), g_modes.end(), [&](const app::Mode& o) { return o.width == m.width && o.height == m.height; }))
            g_modes.push_back(m);
    }
    app::Mode cur{g_edit.width, g_edit.height};
    if (cur.width && cur.height &&
        std::none_of(g_modes.begin(), g_modes.end(), [&](const app::Mode& o) { return o.width == cur.width && o.height == cur.height; }))
        g_modes.push_back(cur);
    std::sort(g_modes.begin() + 1, g_modes.end(), [](const app::Mode& a, const app::Mode& b) {
        return a.width != b.width ? a.width < b.width : a.height < b.height;
    });
    g_mode = 0;
    for (size_t i = 0; i < g_modes.size(); i++)
        if (g_modes[i].width == cur.width && g_modes[i].height == cur.height) g_mode = int(i);
}

void Open() {
    g_edit = g_before = app::Get();
    g_skip_edit = g_skip_logos;
    g_intro_edit = g_skip_intro;
    g_lang_edit = g_lang_before = std::clamp(g_language, 0, kLanguageCount - 1);
    g_drop = false;
    ListModes();
    g_row = 0;
    g_armed = -1;
    g_open = true;
}

// what can change under the player without a mode switch goes live at once; the window itself on closing
void ApplyLive() {
    app::Settings& s = app::Get();
    s.widescreen = g_edit.widescreen;
    s.render_percent = g_edit.render_percent;
    s.vsync = g_edit.vsync;
    s.fps_cap = g_edit.fps_cap;
    s.hdr = g_edit.hdr;
    s.hdr_paper_white = g_edit.hdr_paper_white;
    s.hdr_peak = g_edit.hdr_peak;
    s.aniso = g_edit.aniso;
    if (s.audio_output != g_edit.audio_output) audio::SetOutputMode(g_edit.audio_output);
    s.audio_output = g_edit.audio_output;
    g_skip_logos = g_skip_edit;
    g_skip_intro = g_intro_edit;
    g_language = g_lang_edit;  // the game asks the console at its start, so the next one has it
    LanguageApply();
}

void Close() {
    ApplyLive();
    app::Settings& s = app::Get();
    bool window = g_edit.display_mode != g_before.display_mode || g_edit.width != g_before.width || g_edit.height != g_before.height;
    s.display_mode = g_edit.display_mode;
    s.width = g_edit.width;
    s.height = g_edit.height;
    s.renderer = g_edit.renderer;
    app::Save();
    if (window) app::ApplyDisplay();
    g_open = false;
    g_swallow = true;
}

template <typename T, size_t N>
void Step(T& v, const T (&list)[N], int dir) {
    int i = 0;
    for (size_t k = 0; k < N; k++)
        if (list[k] == v) i = int(k);
    v = list[std::clamp(i + dir, 0, int(N) - 1)];
}

void Change(int dir) {
    switch (g_row) {
        case kDisplay: g_edit.display_mode = app::DisplayMode((uint32_t(g_edit.display_mode) + 3 + dir) % 3); break;
        case kResolution:
            g_mode = std::clamp(g_mode + dir, 0, int(g_modes.size()) - 1);
            g_edit.width = g_modes[g_mode].width;
            g_edit.height = g_modes[g_mode].height;
            break;
        case kWidescreen: g_edit.widescreen = !g_edit.widescreen; break;
        case kScale: Step(g_edit.render_percent, kScales, dir); break;
        case kVsync: g_edit.vsync = !g_edit.vsync; break;
        case kFps: Step(g_edit.fps_cap, kFpsCaps, dir); break;
        case kHdr: g_edit.hdr = !g_edit.hdr; break;
        case kPaper: g_edit.hdr_paper_white = uint32_t(std::clamp(int(g_edit.hdr_paper_white) + dir * 10, kPaperMin, kPaperMax)); break;
        case kPeak: g_edit.hdr_peak = uint32_t(std::clamp(int(g_edit.hdr_peak) + dir * 50, kPeakMin, kPeakMax)); break;
        case kAniso: Step(g_edit.aniso, kAnisos, dir); break;
        case kAudio: g_edit.audio_output = (g_edit.audio_output + 4 + dir) % 4; break;
        case kLanguage: g_lang_edit = (g_lang_edit + kLanguageCount + dir) % kLanguageCount; break;
        case kSkipLogos: g_skip_edit = !g_skip_edit; break;
        case kSkipIntro: g_intro_edit = !g_intro_edit; break;
#ifdef _WIN32
        case kRenderer: g_edit.renderer = app::Renderer((uint32_t(g_edit.renderer) + 3 + dir) % 3); break;
#endif  // Linux has Vulkan alone, so nothing to choose
    }
    ApplyLive();
}

// every setting this menu shows, as a new install has it; the window follows on closing, the renderer at the next start
void Defaults() {
    const app::Settings d;
    g_edit.display_mode = d.display_mode;
    g_edit.width = d.width;
    g_edit.height = d.height;
    g_edit.widescreen = d.widescreen;
    g_edit.render_percent = d.render_percent;
    g_edit.vsync = d.vsync;
    g_edit.fps_cap = d.fps_cap;
    g_edit.hdr = d.hdr;
    g_edit.hdr_paper_white = d.hdr_paper_white;
    g_edit.hdr_peak = d.hdr_peak;
    g_edit.aniso = d.aniso;
    g_edit.audio_output = d.audio_output;
    g_edit.renderer = d.renderer;
    g_skip_edit = kSkipLogosDefault;
    g_intro_edit = kSkipIntroDefault;
    g_lang_edit = DetectLanguage();  // a new install takes the PC's
    g_mode = 0;
    ApplyLive();
}

std::string Value(int row) {
    char b[64];
    switch (row) {
        case kDisplay: {
            static const char* const k[] = {"Fullscreen", "Borderless", "Windowed"};
            return k[uint32_t(g_edit.display_mode)];
        }
        case kResolution:
            if (!g_edit.width || !g_edit.height) {
                app::Mode d = app::Desktop();
                std::snprintf(b, sizeof(b), "Desktop (%u x %u)", d.width, d.height);
            } else {
                std::snprintf(b, sizeof(b), "%u x %u", g_edit.width, g_edit.height);
            }
            return b;
        case kWidescreen: return g_edit.widescreen ? "On (16:9)" : "Off (4:3)";
        case kScale: std::snprintf(b, sizeof(b), "%u%%", g_edit.render_percent); return b;
        case kVsync: return g_edit.vsync ? "On" : "Off";
        case kFps:
            if (!g_edit.fps_cap) return "Unlimited";
            if (g_edit.fps_cap == app::kFpsCapRefresh) return "Monitor refresh rate";
            std::snprintf(b, sizeof(b), "%u", g_edit.fps_cap);
            return b;
        case kHdr: return g_edit.hdr ? "On" : "Off";
        case kPaper: std::snprintf(b, sizeof(b), "%u nits", g_edit.hdr_paper_white); return b;
        case kPeak: std::snprintf(b, sizeof(b), "%u nits", g_edit.hdr_peak); return b;
        case kAniso:
            if (!g_edit.aniso) return "Game default";
            std::snprintf(b, sizeof(b), "Anisotropic %ux", g_edit.aniso);
            return b;
        case kAudio: {
            static const char* const k[] = {"Auto", "Stereo", "Surround", "Mono"};
            return k[g_edit.audio_output & 3];
        }
        case kLanguage: return kLanguages[g_lang_edit].name;
        case kSkipLogos: return g_skip_edit ? "On" : "Off";
        case kSkipIntro: return g_intro_edit ? "On" : "Off";
#ifdef _WIN32
        case kRenderer: return app::RendererName(g_edit.renderer);
#else
        case kRenderer: return "Vulkan";
#endif
    }
    return "";
}

const char* Note(int row) {
    switch (row) {
        case kDisplay:
        case kResolution: return "Applied when you close this menu.";
        case kWidescreen: return "Wider view of the world on a 16:9 or wider screen. Off shows the original 4:3 picture.";
        case kScale: return "Internal resolution, as a share of the output height.";
        case kFps: return "The game plays at normal speed at any frame rate. Above your monitor's rate, turn VSync off.";
        case kHdr:
#ifdef _WIN32
            if (!g_edit.hdr) return "HDR10 output. Needs HDR turned on for this display in Windows.";
            return app::HdrOutput() ? "HDR10 output is active." : "Not active: turn on HDR for this display in Windows settings.";
#else
            if (!g_edit.hdr) return "HDR10 output. Needs HDR turned on for this display in the desktop's settings.";
            return app::HdrOutput() ? "HDR10 output is active." : "Not active: turn on HDR for this display in the desktop's settings.";
#endif
        case kPaper: return "How bright the picture's white is. Raise it in a bright room.";
        case kPeak: return "How bright the brightest highlights get. Set it to your display's peak brightness.";
        case kLanguage:
            if (g_lang_edit == g_language && g_lang_edit == g_lang_before)
                return kLanguages[g_lang_edit].in_game ? "A opens the list. The game's text and menus use this language."
                                                       : "A opens the list. This game does not have this language: it plays in English.";
            return kLanguages[g_lang_edit].in_game ? "Takes effect the next time the game starts."
                                                   : "This game does not have this language: it plays in English.";
        case kSkipLogos: return "Goes straight to the title menu the next time the game starts.";
        case kSkipIntro: return "A new story starts without its opening cutscene.";
#ifdef _WIN32
        case kRenderer: return "Takes effect the next time the game starts.";
#else
        case kRenderer: return "Vulkan is the only renderer on Linux.";
#endif
        case kQuit: return "Closes the game. Anything since your last save is lost.";
        case kDefault: return "Puts every setting in this menu back to how a new install has it.";
    }
    return "";
}

// held buttons as bits, the same for a controller and the keyboard
enum : uint32_t { kUp = 1, kDown = 2, kLeft = 4, kRight = 8, kA = 16, kB = 32, kX = 64, kStart = 128, kF1 = 256 };

uint32_t Held(const input::Pad& pad) {
    uint32_t h = 0;
    if ((pad.buttons & 1) || pad.ly > 16000) h |= kUp;
    if ((pad.buttons & 2) || pad.ly < -16000) h |= kDown;
    if ((pad.buttons & 4) || pad.lx < -16000) h |= kLeft;
    if ((pad.buttons & 8) || pad.lx > 16000) h |= kRight;
    if (pad.buttons & 0x10) h |= kStart;
    if (pad.analog[0] > 64) h |= kA;
    if (pad.analog[1] > 64) h |= kB;
    if (pad.analog[2] > 64) h |= kX;
    if (KeyDown(VK_F1)) h |= kF1;
    return h;
}

void Clear(input::Pad& pad) {
    bool connected = pad.connected;
    pad = input::Pad{};
    pad.connected = connected;
}

// the game's picture inside the window: 16:9 or 4:3, centred
ImVec4 Picture() {
    ImVec2 d = ImGui::GetIO().DisplaySize;
    float aspect = app::Widescreen() ? 16.0f / 9.0f : 4.0f / 3.0f;
    float w = std::min(d.x, d.y * aspect), h = w / aspect;
    return ImVec4((d.x - w) / 2, (d.y - h) / 2, w, h);
}

// the menu is laid out for Windows' Segoe UI Bold; the fonts Linux has in its place run wider
#ifdef _WIN32
constexpr float kFontScale = 1.0f;
#else
constexpr float kFontScale = 0.9f;
#endif

void Text(ImDrawList* dl, float size, ImVec2 pos, ImU32 col, const char* text) {
    ImFont* f = g_font ? g_font : ImGui::GetFont();
    pos.y += size * (1 - kFontScale) * 0.5f;
    size *= kFontScale;
    dl->AddText(f, size, ImVec2(pos.x + size * 0.07f, pos.y + size * 0.07f), IM_COL32(0, 0, 0, 200), text);
    dl->AddText(f, size, pos, col, text);
}

float Width(float size, const char* text) {
    ImFont* f = g_font ? g_font : ImGui::GetFont();
    return f->CalcTextSizeA(size * kFontScale, 1e9f, 0, text).x;
}

}  // namespace

#ifndef _WIN32
// a bold sans-serif font of the system: what fontconfig names, else where the common distributions keep one; empty
// when there is none, and the menu is drawn in Dear ImGui's own small font
std::string SystemFont() {
    std::string found;
    if (FILE* p = popen("fc-match -f '%{file}' 'sans-serif:bold' 2>/dev/null", "r")) {
        char line[1024];
        if (std::fgets(line, sizeof(line), p)) found = line;
        pclose(p);
    }
    while (!found.empty() && (found.back() == '\n' || found.back() == '\r')) found.pop_back();
    auto usable = [](const std::string& f) {
        return f.size() > 4 && (f.compare(f.size() - 4, 4, ".ttf") == 0 || f.compare(f.size() - 4, 4, ".otf") == 0) &&
               access(f.c_str(), R_OK) == 0;
    };
    if (usable(found)) return found;
    for (const char* f : {"/usr/share/fonts/truetype/dejavu/DejaVuSans-Bold.ttf", "/usr/share/fonts/dejavu/DejaVuSans-Bold.ttf",
                          "/usr/share/fonts/TTF/DejaVuSans-Bold.ttf", "/usr/share/fonts/dejavu-sans-fonts/DejaVuSans-Bold.ttf",
                          "/usr/share/fonts/truetype/liberation/LiberationSans-Bold.ttf",
                          "/usr/share/fonts/liberation/LiberationSans-Bold.ttf", "/usr/share/fonts/TTF/LiberationSans-Bold.ttf",
                          "/usr/share/fonts/noto/NotoSans-Bold.ttf", "/usr/share/fonts/truetype/noto/NotoSans-Bold.ttf"})
        if (usable(f)) return f;
    return {};
}

void RecompMenuWindow(void*) {
    ImGuiIO& io = ImGui::GetIO();
    io.Fonts->AddFontDefault();
    if (std::string font = SystemFont(); !font.empty()) g_font = io.Fonts->AddFontFromFileTTF(font.c_str(), 40.0f);
}
#else
void RecompMenuWindow(void*) {
    ImGuiIO& io = ImGui::GetIO();
    wchar_t win[MAX_PATH];
    GetWindowsDirectoryW(win, MAX_PATH);
    char path[MAX_PATH * 3];
    WideCharToMultiByte(CP_UTF8, 0, (std::wstring(win) + L"\\Fonts\\segoeuib.ttf").c_str(), -1, path, sizeof(path), nullptr, nullptr);
    io.Fonts->AddFontDefault();
    if (GetFileAttributesW((std::wstring(win) + L"\\Fonts\\segoeuib.ttf").c_str()) != INVALID_FILE_ATTRIBUTES)
        g_font = io.Fonts->AddFontFromFileTTF(path, 40.0f);
}
#endif

void RecompMenuPad(int port, input::Pad& pad) {
    std::lock_guard<std::mutex> guard(g_lock);
    if (port != 0) {
        if (g_open || g_swallow) Clear(pad);
        return;
    }
    static uint32_t before = 0;
    static uint64_t repeat_at = 0;
    uint32_t held = Held(pad), pressed = held & ~before;
    uint64_t now = GetTickCount64();
    // a held direction repeats
    uint32_t dirs = held & (kUp | kDown | kLeft | kRight);
    if (pressed & dirs) repeat_at = now + 380;
    else if (dirs && now >= repeat_at) pressed |= dirs, repeat_at = now + 110;
    before = held;

    if (g_swallow) {
        if (!(held & ~kF1)) g_swallow = false;
        Clear(pad);
        return;
    }
    if (!g_open) {
        if ((pressed & kF1) || ((pressed & kX) && OptionsScreenUp())) {
            Open();
            Clear(pad);
        }
        return;
    }
    if (g_drop) {
        // the language list: up and down move, A takes the one marked, anything else shuts it unchanged
        if (pressed & kUp) g_drop_row = (g_drop_row + kLanguageCount - 1) % kLanguageCount;
        if (pressed & kDown) g_drop_row = (g_drop_row + 1) % kLanguageCount;
        if (pressed & kA) {
            g_lang_edit = g_drop_row;
            ApplyLive();
            g_drop = false;
        } else if (pressed & (kB | kLeft | kStart | kF1)) {
            g_drop = false;
        }
        Clear(pad);
        return;
    }
    if (pressed & (kUp | kDown | kLeft | kRight)) g_armed = -1;
    if (pressed & kUp) g_row = (g_row + kRows - 1) % kRows;
    if (pressed & kDown) g_row = (g_row + 1) % kRows;
    if (pressed & kLeft) Change(-1);
    if (pressed & kRight) Change(1);
    if (pressed & kA) {
        if (g_row == kDone) {
            Close();
        } else if (g_row == kQuit) {
            // asked twice, so a stray press never ends the game; the settings are kept as Done keeps them
            if (g_armed == kQuit) {
                Close();
#ifdef _WIN32
                PostMessageW(static_cast<HWND>(app::Window()), WM_CLOSE, 0, 0);
#else
                app::RequestClose();
#endif
            } else {
                g_armed = kQuit;
            }
        } else if (g_row == kDefault) {
            // asked twice as well; the menu stays open, showing the values it put back
            if (g_armed == kDefault) {
                Defaults();
                g_armed = -1;
            } else {
                g_armed = kDefault;
            }
        } else if (g_row == kLanguage) {
            g_drop = true;
            g_drop_row = g_lang_edit;
        } else {
            Change(1);
        }
    }
    if (pressed & (kB | kStart | kF1)) Close();
    Clear(pad);
}

void RecompMenuUi(double) {
    std::lock_guard<std::mutex> guard(g_lock);
    ImDrawList* dl = ImGui::GetForegroundDrawList();
    ImVec4 pic = Picture();
    float u = pic.w / 480.0f;  // one console line

    if (!g_open) {
        if (!OptionsScreenUp()) return;
        // beside the screen's own "Y DEFAULT", in its style
        float size = 21 * u, r = 10.5f * u;
        ImVec2 c(pic.x + pic.z * 0.105f, pic.y + pic.w * 0.895f);
        dl->AddCircleFilled(c, r + 1.5f * u, IM_COL32(255, 255, 255, 255), 32);
        dl->AddCircleFilled(c, r, IM_COL32(30, 90, 220, 255), 32);
        float xw = Width(size * 0.8f, "X");
        Text(dl, size * 0.8f, ImVec2(c.x - xw / 2, c.y - size * 0.52f), IM_COL32(255, 255, 255, 255), "X");
        Text(dl, size, ImVec2(c.x + r + 5 * u, c.y - size * 0.62f), IM_COL32(255, 255, 255, 255), "RECOMP SETTINGS");
        return;
    }

    ImVec2 d = ImGui::GetIO().DisplaySize;
    dl->AddRectFilled(ImVec2(0, 0), d, IM_COL32(0, 0, 0, 150));
    float w = std::min(pic.z * 0.86f, 400 * u), row = 19.3f * u, pad = 14 * u;
    float h = pad * 2 + 40 * u + row * kRows + 50 * u;
    ImVec2 p0((d.x - w) / 2, (d.y - h) / 2), p1(p0.x + w, p0.y + h);
    dl->AddRectFilled(p0, p1, IM_COL32(18, 44, 28, 240), 10 * u);
    dl->AddRect(p0, p1, IM_COL32(140, 220, 90, 255), 10 * u, 0, 2.5f * u);

    const char* title = "RECOMP SETTINGS";
    Text(dl, 26 * u, ImVec2(d.x / 2 - Width(26 * u, title) / 2, p0.y + pad * 0.7f), IM_COL32(170, 240, 100, 255), title);

    float y = p0.y + pad + 40 * u, size = 16 * u, lang_y = 0;
    for (int i = 0; i < kRows; i++, y += row) {
        bool sel = i == g_row;
        if (i == kLanguage) lang_y = y;
        if (sel) dl->AddRectFilled(ImVec2(p0.x + pad * 0.5f, y), ImVec2(p1.x - pad * 0.5f, y + row - 2 * u), IM_COL32(70, 150, 60, 230), 5 * u);
        ImU32 col = sel ? IM_COL32(255, 255, 255, 255) : IM_COL32(205, 225, 200, 255);
        if (i == kDone || i == kQuit || i == kDefault) {
            const char* label = i != g_armed ? kLabels[i] : i == kQuit ? "Press again to quit" : "Press again to reset";
            Text(dl, size, ImVec2(d.x / 2 - Width(size, label) / 2, y + 2 * u), col, label);
            continue;
        }
        Text(dl, size, ImVec2(p0.x + pad, y + 2 * u), col, kLabels[i]);
        std::string v = Value(i);
        if (sel) v = "<  " + v + "  >";
        float vx = p1.x - pad - Width(size, v.c_str());
        if (i == kLanguage) {
            // a dropdown: its arrow at the row's end, the value left of it
            float ax = p1.x - pad - 5 * u, ay = y + row * 0.5f - u;
            dl->AddTriangleFilled(ImVec2(ax - 5 * u, ay - 3 * u), ImVec2(ax + 5 * u, ay - 3 * u), ImVec2(ax, ay + 4 * u), col);
            vx -= 16 * u;
        }
        Text(dl, size, ImVec2(vx, y + 2 * u), col, v.c_str());
        if (i == kPaper || i == kPeak) {
            // a slider left of the number: track, filled part, knob
            float t = i == kPaper ? float(int(g_edit.hdr_paper_white) - kPaperMin) / (kPaperMax - kPaperMin)
                                  : float(int(g_edit.hdr_peak) - kPeakMin) / (kPeakMax - kPeakMin);
            float x1 = p1.x - pad - 118 * u, x0 = x1 - 90 * u, cy = y + row * 0.5f - u, kx = x0 + (x1 - x0) * t;
            ImU32 dim = g_edit.hdr ? col : IM_COL32(130, 150, 130, 255);
            dl->AddRectFilled(ImVec2(x0, cy - 1.5f * u), ImVec2(x1, cy + 1.5f * u), IM_COL32(20, 30, 20, 255), 2 * u);
            dl->AddRectFilled(ImVec2(x0, cy - 1.5f * u), ImVec2(kx, cy + 1.5f * u), IM_COL32(170, 240, 100, 255), 2 * u);
            dl->AddCircleFilled(ImVec2(kx, cy), 5 * u, dim, 16);
        }
    }
    const char* note = Note(g_row);
    float ns = 13 * u;
    Text(dl, ns, ImVec2(d.x / 2 - Width(ns, note) / 2, y + 6 * u), IM_COL32(255, 235, 150, 255), note);
    const char* legend = g_drop ? "Up / Down: select      A: choose      B: back"
                                : "Up / Down: select      Left / Right: change      B: save and close";
    Text(dl, ns, ImVec2(d.x / 2 - Width(ns, legend) / 2, p1.y - pad - ns), IM_COL32(190, 205, 190, 255), legend);
    if (g_drop) {
        // the list hangs from the Language row's right end, kept inside the menu's panel
        float lrow = 18 * u, lw = 200 * u, lh = lrow * kLanguageCount + 8 * u;
        float lx = p1.x - pad * 0.5f - lw, ly = std::min(lang_y + row, p1.y - pad * 0.5f - lh);
        dl->AddRectFilled(ImVec2(lx, ly), ImVec2(lx + lw, ly + lh), IM_COL32(10, 28, 18, 252), 6 * u);
        dl->AddRect(ImVec2(lx, ly), ImVec2(lx + lw, ly + lh), IM_COL32(140, 220, 90, 255), 6 * u, 0, 1.5f * u);
        float ty = ly + 4 * u, ls = 14.5f * u;
        for (int i = 0; i < kLanguageCount; i++, ty += lrow) {
            const Language& l = kLanguages[i];
            bool sel = i == g_drop_row;
            if (sel) dl->AddRectFilled(ImVec2(lx + 4 * u, ty), ImVec2(lx + lw - 4 * u, ty + lrow - 1.5f * u), IM_COL32(70, 150, 60, 230), 4 * u);
            // the ones this game has in full colour, the placeholders dimmed
            ImU32 col = l.in_game ? (sel ? IM_COL32(255, 255, 255, 255) : IM_COL32(205, 225, 200, 255))
                                  : (sel ? IM_COL32(200, 210, 200, 255) : IM_COL32(125, 145, 125, 255));
            Text(dl, ls, ImVec2(lx + 22 * u, ty + 1.5f * u), col, l.name);
            if (i == g_lang_edit) dl->AddCircleFilled(ImVec2(lx + 12 * u, ty + lrow * 0.5f - u), 3 * u, col, 12);
            if (!l.in_game) {
                const char* tag = "not in this game";
                Text(dl, 11 * u, ImVec2(lx + lw - 10 * u - Width(11 * u, tag), ty + 4 * u), col, tag);
            }
        }
    }
}
