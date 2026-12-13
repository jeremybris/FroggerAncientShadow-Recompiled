#pragma once
#include "core/input.h"

#ifndef _WIN32
// Linux: the runtime keeps the keys by their Windows virtual-key codes (app::KeyHeld), so the names used here are
// the same on both; letters and digits are their upper case ASCII
#include <chrono>
#include <cstdint>
enum { VK_BACK = 0x08, VK_RETURN = 0x0D, VK_ESCAPE = 0x1B, VK_SPACE = 0x20, VK_LEFT = 0x25, VK_UP = 0x26, VK_RIGHT = 0x27,
       VK_DOWN = 0x28, VK_F1 = 0x70 };
// milliseconds on a clock that only goes forward
inline uint64_t GetTickCount64() {
    using namespace std::chrono;
    return uint64_t(duration_cast<milliseconds>(steady_clock::now().time_since_epoch()).count());
}
#endif

// GameInfo::pad hook: arrows = d-pad, WASD = left stick, Enter = Start, Backspace = Back,
// Space/Z = A, X/Esc = B, C = X, V = Y, Q/E = triggers, 1 = white, 2 = black
void KeyboardPad(int port, input::Pad& pad);
bool KeyDown(int vk);  // a key held: the real one while the game has the focus, or a scripted one
