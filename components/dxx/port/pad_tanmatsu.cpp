// SPDX-FileCopyrightText: 2026 Anne Jan Brouwer
// SPDX-License-Identifier: GPL-3.0-or-later
//
// The gamepad's Start button opens the game's menu in flight.
//
// The menus take a pad already (joy_translate_menu_key(), joy.cpp), but in
// flight every button is a control of the ship, so with a pad alone there
// was no way into the menu. Upstream has the same rule for its SDL 2 build
// (ReadControls(), gamecntl.cpp): only when the player gave the button no
// other job in Customize joystick. Built like the engine, for Rebirth's
// headers.

#include <algorithm>

#include "game.h"
#include "playsave.h"
#include "window.h"

#include "sdl12_tanmatsu.h"

bool dxx_pad_opens_menu(unsigned button)
{
    using namespace dsx;
    if (Game_wind == nullptr || dcx::window_get_front() != static_cast<dcx::window*>(Game_wind)) {
        return false;
    }
    const auto& bound = PlayerCfg.KeySettings.Joystick;
    return std::find(bound.begin(), bound.end(), button) == bound.end();
}
