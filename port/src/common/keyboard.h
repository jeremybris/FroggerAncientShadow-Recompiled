#pragma once
#include "core/input.h"

// GameInfo::pad hook: arrows = d-pad, WASD = left stick, Enter = Start, Backspace = Back,
// Space/Z = A, X/Esc = B, C = X, V = Y, Q/E = triggers, 1 = white, 2 = black
void KeyboardPad(int port, input::Pad& pad);
bool KeyDown(int vk);  // a key held: the real one while the game has the focus, or a scripted one
