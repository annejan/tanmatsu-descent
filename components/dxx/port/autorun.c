// SPDX-FileCopyrightText: 2026 Anne Jan Brouwer
// SPDX-License-Identifier: GPL-3.0-or-later
//
// Unattended test runs: see autorun.h.

#include "autorun.h"
#include "refresh_watch.h"

#ifdef DXX_AUTORUN


#include <SDL.h>

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <unistd.h>

#include "audio.h"
#include "bsp/device.h"
#include "cardtest.h"
#include "dxx_tanmatsu.h"
#include "esp_heap_caps.h"
#include "esp_log.h"
#include "esp_timer.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "sdl12_tanmatsu.h"
#include "sdlog.h"
#include "usb_hid.h"

static char const TAG[] = "autorun";

// The script's own files. A test of an installed game can keep them out of
// the game's folder: make build AUTORUN_DIR=/sd/<folder>.
#ifndef DXX_AUTORUN_DIR
#define DXX_AUTORUN_DIR DXX_DATA_DIR
#endif
#define TRIGGER DXX_AUTORUN_DIR "/autorun.txt"
#define DONE    DXX_AUTORUN_DIR "/autorun-done.txt"
#define MARKER  DXX_AUTORUN_DIR "/autorun-running.txt"

#define MAX_STEPS 256
#define SYM_SHOT     (-1)  // not a key: save the picture on the panel
#define SYM_CARDTEST (-2)  // nor this: the card with the internal RAM full
typedef struct {
    uint32_t wait_ms;
    int      sym;
    bool     down;
    bool     quick;  // a gamepad's tap between two looks of the game
} step_t;

static step_t   steps[MAX_STEPS];
static int      n_steps, next_step;
static unsigned run_seconds;
static bool     active;
static int      quick_taps, quick_lost;

static int sym_of(const char* name)
{
    static const struct {
        const char* name;
        int         sym;
    } names[] = {
        {"enter", SDLK_RETURN}, {"esc", SDLK_ESCAPE}, {"up", SDLK_UP},       {"down", SDLK_DOWN},
        {"left", SDLK_LEFT},    {"right", SDLK_RIGHT}, {"space", SDLK_SPACE}, {"ctrl", SDLK_LCTRL},
        {"alt", SDLK_LALT},     {"tab", SDLK_TAB},     {"backspace", SDLK_BACKSPACE},
        {"padstart", AUTORUN_PAD_BUTTON + 11},
        {"padup", AUTORUN_PAD_HAT + SDL_HAT_UP},       {"paddown", AUTORUN_PAD_HAT + SDL_HAT_DOWN},
        {"padleft", AUTORUN_PAD_HAT + SDL_HAT_LEFT},   {"padright", AUTORUN_PAD_HAT + SDL_HAT_RIGHT},
    };
    unsigned f = 0;
    if (sscanf(name, "f%u", &f) == 1 && f >= 1 && f <= 12 && name[1] != '\0') {
        return SDLK_F1 + (int)f - 1;
    }
    unsigned button = 0;
    if (sscanf(name, "pad%u", &button) == 1 && button >= 1 && button <= 32) {
        return AUTORUN_PAD_BUTTON + (int)button - 1;
    }
    for (size_t i = 0; i < sizeof(names) / sizeof(names[0]); i++) {
        if (strcmp(name, names[i].name) == 0) {
            return names[i].sym;
        }
    }
    if (name[1] == '\0' && ((name[0] >= 'a' && name[0] <= 'z') || (name[0] >= '0' && name[0] <= '9'))) {
        return name[0];  // SDL 1.2 key symbols are the ASCII characters
    }
    return SDLK_UNKNOWN;
}

static void add_step(uint32_t wait_ms, int sym, bool down, bool quick)
{
    if (n_steps < MAX_STEPS) {
        steps[n_steps++] = (step_t){wait_ms, sym, down, quick};
    }
}

// The frame rate of the run, in windows of 5 s: a release build has no log.
#define RESULT      DXX_AUTORUN_DIR "/autorun-result.txt"
#define MAX_WINDOWS 160
static uint16_t window_fps10[MAX_WINDOWS];  // frames a second, times 10
static uint32_t window_psram_kb[MAX_WINDOWS];
static uint32_t window_blinks[MAX_WINDOWS];  // late refreshes since the start
static int      n_windows;

void autorun_frame(void)
{
    static int64_t start_us;
    static int     frames;
    if (!active) {
        return;
    }
    const int64_t now = esp_timer_get_time();
    if (start_us == 0) {
        start_us = now;
    }
    frames++;
    if (now - start_us >= 5000000 && n_windows < MAX_WINDOWS) {
        window_fps10[n_windows]    = (uint16_t)(frames * 10000000LL / (now - start_us));
        window_psram_kb[n_windows] = (uint32_t)(heap_caps_get_free_size(MALLOC_CAP_SPIRAM) / 1024);
        window_blinks[n_windows]   = refresh_watch_blinks();
        n_windows++;
        frames   = 0;
        start_us = now;
    }
}

static void write_result(void)
{
    static bool written;
    if (written) {
        return;
    }
    written = true;
    FILE* f = fopen(RESULT, "w");
    if (f == NULL) {
        return;
    }
    fprintf(f, "after %u s of %u: internal %u free, PSRAM %u free (lowest %u)\n",
            (unsigned)(esp_timer_get_time() / 1000000), run_seconds, (unsigned)heap_caps_get_free_size(MALLOC_CAP_INTERNAL), (unsigned)heap_caps_get_free_size(MALLOC_CAP_SPIRAM),
            (unsigned)heap_caps_get_minimum_free_size(MALLOC_CAP_SPIRAM));
    fprintf(f, "volume %d; %d quick taps sent, %d came before the USB host had started\n", audio_get_volume(), quick_taps,
            quick_lost);
    for (int i = 0; i < n_windows; i++) {
        fprintf(f, "window %d: %u.%u fps, PSRAM %u KB free, %u late refreshes so far\n", i + 1, window_fps10[i] / 10, window_fps10[i] % 10,
                (unsigned)window_psram_kb[i], (unsigned)window_blinks[i]);
    }
    refresh_watch_report(f);
    fclose(f);
}

// Its own task: the app leaves on time from any loop of the engine.
static void timer_task(void* arg)
{
    (void)arg;
    vTaskDelay(pdMS_TO_TICKS(run_seconds * 1000u));
    write_result();
    ESP_LOGI(TAG, "AUTORUN time is up after %u s: internal %u free, PSRAM %u free (lowest %u)", run_seconds,
             (unsigned)heap_caps_get_free_size(MALLOC_CAP_INTERNAL), (unsigned)heap_caps_get_free_size(MALLOC_CAP_SPIRAM),
             (unsigned)heap_caps_get_minimum_free_size(MALLOC_CAP_SPIRAM));
    remove(MARKER);
    ESP_LOGI(TAG, "AUTORUN done");
    dxx_tanmatsu_quit();
    vTaskDelete(NULL);
}

// Reads a script: its name, the seconds, the key steps. False: no such file.
static bool read_script(const char* path, char* name, size_t name_size)
{
    FILE* f = fopen(path, "r");
    if (f == NULL) {
        return false;
    }
    char line[64];
    name[0] = '\0';
    if (fgets(name, (int)name_size, f) != NULL) {
        name[strcspn(name, "\r\n")] = '\0';
    }
    if (fgets(line, sizeof(line), f) == NULL || sscanf(line, "%u", &run_seconds) != 1) {
        run_seconds = 0;
    }
    while (fgets(line, sizeof(line), f) != NULL) {
        unsigned ms = 0;
        char     key[16] = "", how[8] = "tap";
        if (sscanf(line, "%u %15s %7s", &ms, key, how) < 2) {
            continue;
        }
        if (strcmp(key, "shot") == 0) {
            add_step(ms, SYM_SHOT, true, false);
            continue;
        }
        if (strcmp(key, "cardtest") == 0) {
            add_step(ms, SYM_CARDTEST, true, false);
            continue;
        }
        const int sym = sym_of(key);
        if (sym == SDLK_UNKNOWN) {
            ESP_LOGW(TAG, "AUTORUN unknown key '%s'", key);
            continue;
        }
        if (strcmp(how, "quick") == 0 && sym >= AUTORUN_PAD_BUTTON) {
            add_step(ms, sym, true, true);
        } else if (strcmp(how, "tap") == 0) {
            add_step(ms, sym, true, false);
            add_step(80, sym, false, false);
        } else {
            add_step(ms, sym, strcmp(how, "down") == 0, false);
        }
    }
    fclose(f);
    return true;
}

void autorun_clear(void)
{
    remove(MARKER);
}

void autorun_end(void)
{
    // The game left by itself (Quit in the menu) before the time was up: the
    // run did finish.
    if (active) {
        write_result();
        remove(MARKER);
    }
}

void autorun_begin(void)
{
    struct stat st;
    if (stat(MARKER, &st) == 0) {
        // The run before crashed or hung and the app started again: do not
        // sit in the menu with nobody at the badge.
        remove(MARKER);
        ESP_LOGW(TAG, "AUTORUN the run before did not finish: back to the launcher");
        ESP_LOGI(TAG, "AUTORUN done");
        sdlog_stop();
        bsp_device_restart_to_launcher();
        for (;;) {
            vTaskDelay(portMAX_DELAY);
        }
    }
    char name[48];
    if (!read_script(TRIGGER, name, sizeof(name))) {
        return;
    }
    // Before the run: a crash must not start the same run again.
    remove(DONE);
    rename(TRIGGER, DONE);
    if (run_seconds == 0) {
        return;
    }
    FILE* f = fopen(MARKER, "w");
    if (f != NULL) {
        fclose(f);
    }
    active = true;
    ESP_LOGI(TAG, "AUTORUN start: %s, %u s, %d key events", name, run_seconds, n_steps);
    xTaskCreatePinnedToCore(timer_task, "autorun", 4096, NULL, 3, NULL, 1);
}

static void quick_tap(int sym)
{
    const bool sent = sym >= AUTORUN_PAD_HAT ? usb_hid_test_tap(0, (uint8_t)(sym - AUTORUN_PAD_HAT))
                                             : usb_hid_test_tap(1u << (sym - AUTORUN_PAD_BUTTON), 0);
    quick_taps++;
    quick_lost += !sent;
}

bool autorun_next_key(int* sym, bool* down)
{
    // The script's clock runs only while the game polls its input, and at
    // most 100 ms a poll: a long load does not use up the waits.
    static int64_t  last_us;
    static uint32_t waited_ms;
    if (!active || next_step >= n_steps) {
        return false;
    }
    const int64_t now = esp_timer_get_time();
    if (last_us != 0) {
        const int64_t dt = (now - last_us) / 1000;
        waited_ms += (uint32_t)(dt > 100 ? 100 : dt);
    }
    last_us = now;
    if (waited_ms < steps[next_step].wait_ms) {
        return false;
    }
    waited_ms = 0;
    if (steps[next_step].sym == SYM_SHOT) {
        static int shots;
        char       path[48];
        snprintf(path, sizeof(path), DXX_AUTORUN_DIR "/shot%d.raw", ++shots);
        sdl12_video_dump(path);
        last_us = esp_timer_get_time();  // the write is not polling time
        next_step++;
        return false;
    }
    if (steps[next_step].sym == SYM_CARDTEST) {
        cardtest_run(DXX_AUTORUN_DIR);
        last_us = esp_timer_get_time();
        next_step++;
        return false;
    }
    if (steps[next_step].quick) {
        do {
            quick_tap(steps[next_step++].sym);
        } while (next_step < n_steps && steps[next_step].quick && steps[next_step].wait_ms == 0);
        return false;
    }
    *sym      = steps[next_step].sym;
    *down     = steps[next_step].down;
    if (*down) {
        ESP_LOGI(TAG, "AUTORUN key %d (step %d of %d)", *sym, next_step + 1, n_steps);
    }
    next_step++;
    return true;
}

#endif  // DXX_AUTORUN
