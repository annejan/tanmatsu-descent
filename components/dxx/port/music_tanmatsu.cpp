// SPDX-FileCopyrightText: 2026 Anne Jan Brouwer
// SPDX-License-Identifier: GPL-3.0-or-later
//
// Descent's music on an emulated OPL3, as on a Sound Blaster.
//
// songs.cpp calls the Windows MIDI player functions (port/dxx_songs_midi.h).
// They convert the HMP song to a MIDI file with Rebirth's hmp2mid() and
// play it with libADLMIDI (components/adlmidi), which renders the OPL3 with
// the DOSBox emulator. The audio task mixes the music into the game's sound
// (sdl12_audio.c).
//
// descent.sng names the FM instrument banks of each song, as the DOS game
// loaded them. libADLMIDI has these banks built in.

#include "music_tanmatsu.h"

#include <adlmidi.h>
#include <physfs.h>
#include <stdio.h>
#include <string.h>
#include <strings.h>

#include <algorithm>
#include <string>

#include "audio.h"
#include "esp_heap_caps.h"
#include "esp_log.h"
#include "esp_timer.h"
#include "freertos/FreeRTOS.h"
#include "freertos/semphr.h"
#include "hmp.h"

namespace {

constexpr char TAG[] = "music";

// One OPL3, as on the Sound Blaster 16 that Descent was written for.
constexpr int chips = 1;

// libADLMIDI's embedded banks made from Descent's .bnk files
constexpr int bank_melodic = 2;  // melodic.bnk, drum.bnk
constexpr int bank_int     = 3;  // intmelo.bnk, intdrum.bnk
constexpr int bank_ham     = 4;  // hammelo.bnk, hamdrum.bnk
constexpr int bank_rick    = 5;  // rickmelo.bnk, rickdrum.bnk

constexpr int buf_frames = 256;

SemaphoreHandle_t lock;           // guards player
ADL_MIDIPlayer* player;           // the song that plays, or nullptr
volatile bool paused;
volatile int gain = 8 * 32;       // 0 to 256: the music volume 0 to 8
int16_t* buf;                     // buf_frames stereo frames, in internal RAM

bool init()
{
    if (lock != nullptr) {
        return true;
    }
    buf = static_cast<int16_t*>(
        heap_caps_malloc(buf_frames * 2 * sizeof(int16_t), MALLOC_CAP_INTERNAL | MALLOC_CAP_8BIT));
    if (buf == nullptr) {
        return false;
    }
    lock = xSemaphoreCreateMutex();
    return lock != nullptr;
}

// The bank of a song, from the melodic bank that descent.sng gives for it.
int bank_for(const char* filename)
{
    int bank = bank_melodic;
    PHYSFS_File* f = PHYSFS_openRead("descent.sng");
    if (f == nullptr) {
        return bank;
    }
    const PHYSFS_sint64 len = PHYSFS_fileLength(f);
    if (len > 0 && len < 65536) {
        std::string text(static_cast<size_t>(len), '\0');
        if (PHYSFS_readBytes(f, text.data(), len) == len) {
            size_t start = 0;
            while (start < text.size()) {
                size_t end = text.find('\n', start);
                if (end == std::string::npos) {
                    end = text.size();
                }
                const std::string line = text.substr(start, end - start);
                start = end + 1;
                char song[64], melodic[64];
                if (sscanf(line.c_str(), "%63s %63s", song, melodic) == 2 && strcasecmp(song, filename) == 0) {
                    if (strncasecmp(melodic, "int", 3) == 0) {
                        bank = bank_int;
                    } else if (strncasecmp(melodic, "ham", 3) == 0) {
                        bank = bank_ham;
                    } else if (strncasecmp(melodic, "rick", 4) == 0) {
                        bank = bank_rick;
                    }
                    break;
                }
            }
        }
    }
    PHYSFS_close(f);
    return bank;
}

#ifndef DXX_RELEASE
// How long the synthesizer takes, in the log every 10 s.
int64_t stat_us;
int     stat_frames;
#endif

}  // namespace

namespace dcx {

void digi_win32_stop_midi_song()
{
    if (lock == nullptr) {
        return;
    }
    xSemaphoreTake(lock, portMAX_DELAY);
    ADL_MIDIPlayer* old = player;
    player = nullptr;
    xSemaphoreGive(lock);
    if (old != nullptr) {
        adl_close(old);
    }
}

int digi_win32_play_midi_song(const char* filename, int loop)
{
    if (!init()) {
        return 0;
    }
    digi_win32_stop_midi_song();

    auto&& [mid, error] = hmp2mid(filename);
    if (error != hmp_open_error::None) {
        return 0;  // hmp2mid() wrote why
    }
    ADL_MIDIPlayer* p = adl_init(AUDIO_SAMPLE_RATE);
    if (p == nullptr) {
        ESP_LOGE(TAG, "adl_init failed");
        return 0;
    }
    const int bank = bank_for(filename);
    adl_setNumChips(p, chips);
    if (adl_setBank(p, bank) < 0 || adl_openData(p, mid.data(), mid.size()) < 0) {
        ESP_LOGE(TAG, "%s: %s", filename, adl_errorInfo(p));
        adl_close(p);
        return 0;
    }
    adl_setSoftPanEnabled(p, 1);
    adl_setLoopEnabled(p, loop);
    ESP_LOGI(TAG, "Playing %s with bank %d%s", filename, bank, loop ? ", repeating" : "");

    xSemaphoreTake(lock, portMAX_DELAY);
    player = p;
    xSemaphoreGive(lock);
    return 1;
}

void digi_win32_pause_midi_song()
{
    paused = true;
}

void digi_win32_resume_midi_song()
{
    paused = false;
}

void digi_win32_set_midi_volume(int mvolume)
{
    gain = std::clamp(mvolume, 0, 8) * 32;
}

}  // namespace dcx

extern "C" void music_tanmatsu_mix(int16_t* out, int frames)
{
    if (lock == nullptr || paused) {
        return;
    }
    const int g = gain;
    xSemaphoreTake(lock, portMAX_DELAY);
    if (player != nullptr) {
#ifndef DXX_RELEASE
        const int64_t t0 = esp_timer_get_time();
        stat_frames += frames;
#endif
        while (frames > 0) {
            const int n   = std::min(frames, buf_frames);
            const int got = adl_play(player, n * 2, buf);
            if (got <= 0) {
                break;  // the song has ended
            }
            for (int i = 0; i < got; i++) {
                const int v = out[i] + ((buf[i] * g) >> 8);
                out[i]      = static_cast<int16_t>(std::clamp(v, -32768, 32767));
            }
            out += got;
            frames -= got / 2;
        }
#ifndef DXX_RELEASE
        stat_us += esp_timer_get_time() - t0;
        if (stat_frames >= 10 * AUDIO_SAMPLE_RATE) {
            // Real time for these frames is stat_frames / AUDIO_SAMPLE_RATE s.
            ESP_LOGI(TAG, "OPL3 synthesis: %d%% of core 1",
                     static_cast<int>(stat_us * AUDIO_SAMPLE_RATE / 10000 / stat_frames));
            stat_us     = 0;
            stat_frames = 0;
        }
#endif
    }
    xSemaphoreGive(lock);
}
