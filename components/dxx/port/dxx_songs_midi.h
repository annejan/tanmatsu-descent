// SPDX-FileCopyrightText: 2026 Anne Jan Brouwer
// SPDX-License-Identifier: GPL-3.0-or-later
//
// Included by the copy of similar/main/songs.cpp (see CMakeLists.txt).
//
// Without SDL_mixer, songs.cpp plays Descent's HMP music only on Windows,
// through the digi_win32_*_midi_song() functions. The copy takes those paths
// on the badge too, and port/music_tanmatsu.cpp implements the functions with
// libADLMIDI (components/adlmidi).

#pragma once

// songs.h gives songs_play_file() no arguments when there is neither
// SDL_mixer nor Windows. The Windows player needs the file name.
#undef songs_play_file
#define songs_play_file(filename, repeat, hook_finished_track) songs_play_file(filename, repeat)

namespace dcx {
void digi_win32_pause_midi_song();
void digi_win32_resume_midi_song();
void digi_win32_stop_midi_song();
void digi_win32_set_midi_volume(int mvolume);
int digi_win32_play_midi_song(const char* filename, int loop);
}
