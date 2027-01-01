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
//            A gamepad's: pad1 to pad32, padstart, padup paddown padleft
//            padright.
//            <ms> pad... quick: the pad's button or d-pad goes down and up
//            again before the game looks, in the way of the USB reports. Quick
//            lines with 0 ms after it: all of them before that look.
//            <ms> shot: save the picture on the panel as shot<n>.raw
//            (tools/shot2png.py).
//            <ms> cardtest: write and read a file with the internal RAM full
//            (cardtest.c); the log has the result.

#pragma once

#include <stdbool.h>

// Unattended runs are a debugging aid: not in a release build. RELEASE=1
// RELEASE_TEST=1 builds the release with them (and nothing else of the
// debug build), to measure the build that players get.
#if !defined(DXX_RELEASE) || defined(DXX_RELEASE_TEST)
#define DXX_AUTORUN 1
#endif

#ifdef __cplusplus
extern "C" {
#endif

/// autorun_next_key() gives these for a gamepad's buttons (from 0) and d-pad
/// (SDL_HAT_* bits): above every SDL 1.2 key symbol.
#define AUTORUN_PAD_BUTTON 0x1000
#define AUTORUN_PAD_HAT    0x2000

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
