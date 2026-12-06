// SPDX-FileCopyrightText: 2026 Anne Jan Brouwer
// SPDX-License-Identifier: GPL-3.0-or-later
//
// Starts DXX-Rebirth on the badge.

#pragma once

#ifdef __cplusplus
extern "C" {
#endif

#define DXX_SD_MOUNT "/sd"
#define DXX_DATA_DIR "/sd/descent"

/// Start the game on its own task. Returns at once.
void dxx_tanmatsu_start(void);

/// Leave the game and return to the launcher. Does not return.
void dxx_tanmatsu_quit(void);

#ifdef __cplusplus
}
#endif
