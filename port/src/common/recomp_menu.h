#pragma once
#include "core/input.h"

// GameInfo hooks: the settings menu over the game. X on the game's Options screen opens it, F1 anywhere.
void RecompMenuWindow(void* hwnd);            // loads its font
void RecompMenuPad(int port, input::Pad& pad);  // after KeyboardPad: drives the menu, keeps the game from seeing it
void RecompMenuUi(double fps);
