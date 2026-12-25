// SPDX-FileCopyrightText: 2026 Anne Jan Brouwer
// SPDX-License-Identifier: GPL-3.0-or-later
//
// Unattended test runs (debug builds only): a trigger file on the card
// starts a run with scripted keys and a timed return to the launcher.
//
// /sd/descent/autorun.txt:
//   line 1   a name for the run, for the log
//   line 2   seconds until the app leaves
//   more     <ms> <key> [tap|down|up]: wait <ms> of input polling after the
//            line before, then send the key. Keys: enter esc up down left
//            right space ctrl alt tab, or one character (a to z, 0 to 9).
//            <ms> shot: save the picture on the panel as shot<n>.raw
//            (tools/shot2png.py).

#pragma once

#include <stdbool.h>

// Unattended runs are a debugging aid: not in a release build.
#ifndef DXX_RELEASE
#define DXX_AUTORUN 1
#endif

#ifdef __cplusplus
extern "C" {
#endif

/// Reads the trigger file and starts the timer. Call once, with the SD log
/// running, before the game starts. Does not return when the run before did
/// not finish: it goes back to the launcher.
void autorun_begin(void);

/// This start only reports a crash: the unattended run that crashed is over.
void autorun_clear(void);

/// The app leaves for the launcher: an unattended run is over.
void autorun_end(void);


/// From SDL_PumpEvents(): the next scripted key that is due, as an SDL 1.2
/// key symbol. False when there is none.
bool autorun_next_key(int* sym, bool* down);

/// One picture went to the panel. The run's frame rates, in windows of 5 s,
/// are written to autorun-result.txt on the card when the time is up.
void autorun_frame(void);

#ifdef __cplusplus
}
#endif
