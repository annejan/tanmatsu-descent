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

/// F6: show or hide the game's frame rate counter (fps_tanmatsu.cpp).
void dxx_tanmatsu_toggle_fps(void);

#ifdef __cplusplus
}
#endif
