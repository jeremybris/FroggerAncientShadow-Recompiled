// Keyboard as the controller on port 1, merged with a real pad when one is plugged in.
#include "keyboard.h"

#ifdef _WIN32
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#else
#include "app/app.h"
#endif

#include <cstdlib>
#include <cstring>
#include <vector>

namespace {

// Testing without the keyboard focus: FROGGER_KEYS="9000:DOWN,9600:SPACE,12000:X" presses each key for 200 ms at
// that many milliseconds after the game first polls a pad. Names: UP DOWN LEFT RIGHT ENTER BACK SPACE ESC F1 and
// single letters or digits.
struct Scripted {
    uint64_t at;
    int vk;
};
std::vector<Scripted> g_script;
uint64_t g_script_start = 0;

void LoadScript() {
    g_script_start = GetTickCount64();
    const char* v = std::getenv("FROGGER_KEYS");
    if (!v) return;
    static const struct { const char* name; int vk; } kNames[] = {
        {"UP", VK_UP}, {"DOWN", VK_DOWN}, {"LEFT", VK_LEFT}, {"RIGHT", VK_RIGHT}, {"ENTER", VK_RETURN},
        {"BACK", VK_BACK}, {"SPACE", VK_SPACE}, {"ESC", VK_ESCAPE}, {"F1", VK_F1},
    };
    for (const char* p = v; *p;) {
        char* end;
        uint64_t at = std::strtoull(p, &end, 10);
        if (*end != ':') break;
        const char* name = end + 1;
        size_t n = std::strcspn(name, ",");
        int vk = n == 1 ? name[0] : 0;
        for (auto& k : kNames)
            if (std::strlen(k.name) == n && !std::strncmp(k.name, name, n)) vk = k.vk;
        if (vk) g_script.push_back({at, vk});
        p = name + n + (name[n] ? 1 : 0);
    }
}

bool ScriptDown(int vk) {
    uint64_t t = GetTickCount64() - g_script_start;
    for (auto& s : g_script)
        if (s.vk == vk && t >= s.at && t < s.at + 200) return true;
    return false;
}

bool g_focused = false;

#ifdef _WIN32
// only while the game's own window has the focus
bool Focused() {
    HWND fg = GetForegroundWindow();
    DWORD pid = 0;
    if (fg) GetWindowThreadProcessId(fg, &pid);
    return pid == GetCurrentProcessId();
}

bool Held(int vk) { return (GetAsyncKeyState(vk) & 0x8000) != 0; }
#else
// Linux: the runtime's window holds no key without the keyboard focus
bool Focused() { return true; }

bool Held(int vk) { return app::KeyHeld(vk); }
#endif

bool Down(int vk) { return (g_focused && Held(vk)) || (!g_script.empty() && ScriptDown(vk)); }

}  // namespace

bool KeyDown(int vk) { return Down(vk); }

void KeyboardPad(int port, input::Pad& pad) {
    if (port != 0) return;
    pad.connected = true;  // the keyboard is always there
    if (!g_script_start) LoadScript();
    g_focused = Focused();
    if (!g_focused && g_script.empty()) return;

    // d-pad: arrow keys
    if (Down(VK_UP)) pad.buttons |= 0x0001;
    if (Down(VK_DOWN)) pad.buttons |= 0x0002;
    if (Down(VK_LEFT)) pad.buttons |= 0x0004;
    if (Down(VK_RIGHT)) pad.buttons |= 0x0008;
    if (Down(VK_RETURN)) pad.buttons |= 0x0010;  // Start
    if (Down(VK_BACK)) pad.buttons |= 0x0020;    // Back

    // left stick: W A S D
    int x = (Down('D') ? 1 : 0) - (Down('A') ? 1 : 0), y = (Down('W') ? 1 : 0) - (Down('S') ? 1 : 0);
    if (x) pad.lx = int16_t(x * 32767);
    if (y) pad.ly = int16_t(y * 32767);

    // face buttons and triggers: analog[] is A B X Y black white left-trigger right-trigger
    static const struct { int vk, index; } kKeys[] = {
        {VK_SPACE, 0}, {'Z', 0}, {'X', 1}, {VK_ESCAPE, 1}, {'C', 2}, {'V', 3},
        {'2', 4}, {'1', 5}, {'Q', 6}, {'E', 7},
    };
    for (auto& k : kKeys)
        if (Down(k.vk)) pad.analog[k.index] = 255;
}
