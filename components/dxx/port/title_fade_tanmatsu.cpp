// SPDX-FileCopyrightText: 2026 Anne Jan Brouwer
// SPDX-License-Identifier: GPL-3.0-or-later
//
// The fade of Descent 1's title cards (similar/main/titles.cpp), as a palette
// fade.
//
// Rebirth fades a title card by drawing a black rectangle with a fade level
// over it. In the software renderer that maps each pixel through
// gr_fade_table, an index-to-index table that is built for the game palette
// (palette.256). The Interplay and Parallax logos have palettes of their own,
// so every step of their fades showed wrong colours. (Upstream builds OpenGL,
// where the rectangle is a real alpha blend.)
//
// Here the copy of titles.cpp scales the palette instead. Every frame is
// converted through the palette anyway (port/sdl12_video.c), so the fade is
// exact and costs nothing. Built like the engine, for Rebirth's headers.

#include "dxx_title_fade.h"

#include <SDL.h>

#include <algorithm>
#include <array>

#include "gr.h"
#include "palette.h"

void dxx_title_palette_fade(unsigned level)
{
    using namespace dcx;
    SDL_Surface* const canvas = grd_curscreen ? grd_curscreen->sdl_surface.surface.get() : nullptr;
    if (canvas == nullptr || canvas->format->palette == nullptr) {
        return;
    }
    // Levels 31 and up are full brightness in the original fade table.
    const unsigned scale = std::min(level, 31u);
    std::array<SDL_Color, 256> colors{};
    for (unsigned i = 0; i < colors.size(); i++) {
        // As gr_palette_load() (similar/arch/sdl/gr.cpp), scaled
        colors[i].r = std::min(gr_current_pal[i].r + gr_palette_gamma, 63) * 4 * scale / 31;
        colors[i].g = std::min(gr_current_pal[i].g + gr_palette_gamma, 63) * 4 * scale / 31;
        colors[i].b = std::min(gr_current_pal[i].b + gr_palette_gamma, 63) * 4 * scale / 31;
    }
    SDL_SetColors(canvas, colors.data(), 0, colors.size());
}
