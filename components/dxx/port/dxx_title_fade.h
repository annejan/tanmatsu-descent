// SPDX-FileCopyrightText: 2026 Anne Jan Brouwer
// SPDX-License-Identifier: GPL-3.0-or-later
//
// Included by the copy of similar/main/titles.cpp (see CMakeLists.txt).

#pragma once

/// Shows the title card at `level` (0 black to GR_FADE_LEVELS - 1 full) by
/// scaling the palette (port/title_fade_tanmatsu.cpp).
void dxx_title_palette_fade(unsigned level);
