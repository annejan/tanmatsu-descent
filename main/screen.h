// SPDX-FileCopyrightText: 2026 Anne Jan Brouwer
// SPDX-License-Identifier: GPL-3.0-or-later

#pragma once

/// A screen with the game's name, a message (long lines are broken) and one
/// line at the bottom.
void screen_show(const char* message, const char* footer);
