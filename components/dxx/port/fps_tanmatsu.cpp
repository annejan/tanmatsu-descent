// SPDX-FileCopyrightText: 2026 Anne Jan Brouwer
// SPDX-License-Identifier: GPL-3.0-or-later
//
// F6, the purple diamond (sdl12_events.c), shows or hides the game's frame
// rate counter, like F2 in tanmatsu-lara (F2 is Descent's options menu).
// Built like the engine, for Rebirth's config.h. Runs on the game task,
// which pumps the events.

#include "config.h"
#include "sdl12_tanmatsu.h"

extern "C" void dxx_tanmatsu_toggle_fps(void)
{
    dcx::CGameCfg.FPSIndicator = !dcx::CGameCfg.FPSIndicator;
}
