// SPDX-FileCopyrightText: 2026 Anne Jan Brouwer
// SPDX-License-Identifier: GPL-3.0-or-later
//
// Remap the colour fonts only when the game palette changed.
//
// gr_palette_load() of the SDL 1.2 backend (similar/arch/sdl/gr.cpp) ends
// with gr_remap_color_fonts(), which reads every colour font again from the
// HOG file to map its colours to gr_palette. The menus call
// gr_palette_load() on every frame (nm_draw_background1(), newmenu.cpp).
// With Descent II's high-resolution fonts (font1-1h.fnt is 112 KB) that was
// 790 ms a frame on the badge: 1.3 frames a second in the menus. (Upstream
// builds OpenGL, where gr_palette_load() does not touch the fonts.)
//
// The copy of gr.cpp calls this instead (CMakeLists.txt). The fonts depend
// on gr_palette and on which fonts are in use. Built like the engine, for Rebirth's headers.

#include <array>
#include <cstddef>
#include <cstring>

#include "gamefont.h"
#include "gr.h"
#include "palette.h"

void dxx_remap_color_fonts_if_changed()
{
    using namespace dcx;
    static palette_array_t                           last;
    static std::array<const void*, Gamefonts.size()> last_fonts;
    static bool                                      have;
    // The same palette and the same font objects as at the last remap:
    // nothing to do. A video mode change can choose other fonts
    // (gamefont_choose_game_font()), and those are then remapped.
    bool same = have && std::memcmp(&last, &gr_palette, sizeof(last)) == 0;
    std::size_t i = 0;
    for (auto& gf : Gamefonts) {
        same = same && last_fonts[i] == gf.font.get();
        i++;
    }
    if (same) {
        return;
    }
    last = gr_palette;
    have = true;
    gr_remap_color_fonts();
    i = 0;
    for (auto& gf : Gamefonts) {
        last_fonts[i++] = gf.font.get();
    }
}
