// SPDX-FileCopyrightText: 2026 Anne Jan Brouwer
// SPDX-License-Identifier: GPL-3.0-or-later

#pragma once

#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

/// Adds the music to `frames` interleaved stereo frames at AUDIO_SAMPLE_RATE.
/// Called from the audio task (sdl12_audio.c).
void music_tanmatsu_mix(int16_t* out, int frames);

#ifdef __cplusplus
}
#endif
