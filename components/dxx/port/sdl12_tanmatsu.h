// SPDX-FileCopyrightText: 2026 Anne Jan Brouwer
// SPDX-License-Identifier: GPL-3.0-or-later
//
// What the SDL 1.2 shim files (sdl12_*.c) share with each other and with the
// rest of the port.

#pragma once

#include <stdbool.h>

#ifdef __cplusplus
extern "C" {
#endif

/// Size of the video mode the game set, or 320x200 before it set one.
void sdl12_video_size(int* w, int* h);

/// Called when the power button is pressed: leave the game.
void dxx_tanmatsu_quit(void);

/// Debug and test builds: write the picture on the panel to a file (sdl12_video.c).
void sdl12_video_dump(const char* path);

/// F6: show or hide the game's frame rate counter (fps_tanmatsu.cpp).
void dxx_tanmatsu_toggle_fps(void);

/// A press of this gamepad button is a press of Esc: Start in flight, when the
/// player gave it no other job (pad_tanmatsu.cpp).
bool dxx_pad_opens_menu(unsigned button);

/// Where to draw the mouse cursor (sdl12_events.c): false when there is no
/// mouse, the game hid the cursor or the input is grabbed.
bool sdl12_mouse_cursor(int* x, int* y);

#ifdef __cplusplus
}
#endif
