// SPDX-FileCopyrightText: 2026 Anne Jan Brouwer
// SPDX-License-Identifier: GPL-3.0-or-later
//
// Descent for Tanmatsu: brings up the badge, finds the game data on the SD
// card and hands over to the engine (components/dxx).

#include <stdio.h>
#include <sys/stat.h>
#include "bsp/device.h"
#include "autorun.h"
#include "bsp/display.h"
#include "bsp/input.h"
#include "bsp/storage.h"
#include "crashlog.h"
#include "dxx_tanmatsu.h"
#include "esp_log.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "nvs_flash.h"
#include "pax_fonts.h"
#include "pax_gfx.h"
#include "pax_text.h"
#include "sdlog.h"

static char const TAG[] = "main";

// Draws a screen with a title, a message and a footer. Only used before the
// engine owns the display. The engine does not clear the panel, so the
// screen stays up until the game draws its first picture.
static void show_screen(const char* message, const char* footer) {
    size_t                     h_res = 0, v_res = 0;
    bsp_display_color_format_t format = 0;
    bsp_display_endianness_t   endian = 0;
    if (bsp_display_get_parameters(&h_res, &v_res, &format, &endian) == ESP_OK) {
        pax_buf_t fb = {0};
        pax_buf_init(&fb, NULL, h_res, v_res, PAX_BUF_16_565RGB);
        pax_buf_reversed(&fb, endian == BSP_DISPLAY_ENDIAN_BIG);
        switch (bsp_display_get_default_rotation()) {
            case BSP_DISPLAY_ROTATION_90:
                pax_buf_set_orientation(&fb, PAX_O_ROT_CCW);
                break;
            case BSP_DISPLAY_ROTATION_180:
                pax_buf_set_orientation(&fb, PAX_O_ROT_HALF);
                break;
            case BSP_DISPLAY_ROTATION_270:
                pax_buf_set_orientation(&fb, PAX_O_ROT_CW);
                break;
            default:
                break;
        }
        pax_background(&fb, 0xFF000000);
        pax_draw_text(&fb, 0xFFFFA020, pax_font_sky_mono, 24, 48, 40, "Descent");
        pax_draw_text(&fb, 0xFFFFFFFF, pax_font_sky_mono, 16, 48, 80, message);
        pax_draw_text(&fb, 0xFFA0A0A0, pax_font_sky_mono, 16, 48, pax_buf_get_height(&fb) - 56, footer);
        bsp_display_blit(0, 0, h_res, v_res, pax_buf_get_pixels(&fb));
        bsp_display_wait(UINT32_MAX);
        pax_buf_destroy(&fb);
    }
}

// Shows a message on the panel until a key is pressed, then returns to the
// launcher.
static void fatal_message(const char* message) {
    ESP_LOGE(TAG, "%s", message);
    show_screen(message, "Press any key to return to the launcher");

    QueueHandle_t queue = NULL;
    if (bsp_input_get_queue(&queue) == ESP_OK) {
        bsp_input_event_t event;
        // Let go of the key that was held before the message, and forget it:
        // only a new press closes the screen.
        vTaskDelay(pdMS_TO_TICKS(500));
        xQueueReset(queue);
        while (xQueueReceive(queue, &event, portMAX_DELAY) == pdTRUE) {
            if (event.type == INPUT_EVENT_TYPE_KEYBOARD) {
                break;  // a character: sent on press only
            }
            if (event.type == INPUT_EVENT_TYPE_NAVIGATION && event.args_navigation.state &&
                event.args_navigation.key != BSP_INPUT_NAVIGATION_KEY_GAMEPAD_A &&
                event.args_navigation.key != BSP_INPUT_NAVIGATION_KEY_GAMEPAD_B) {
                break;
            }
        }
    }
    bsp_device_restart_to_launcher();
}

// The BSP owns the SD card. A card that was busy in the launcher a moment ago
// can need a second try.
static esp_err_t mount_sd_card(void) {
    esp_err_t err = ESP_FAIL;
    for (int attempt = 0; attempt < 3; attempt++) {
        err = bsp_storage_mount(BSP_STORAGE_TYPE_SDCARD, DXX_SD_MOUNT);
        if (err == ESP_OK) {
            return ESP_OK;
        }
        ESP_LOGW(TAG, "SD mount attempt %d failed: %s", attempt + 1, esp_err_to_name(err));
        vTaskDelay(pdMS_TO_TICKS(300));
    }
    return err;
}

static bool file_exists(const char* path) {
    struct stat st;
    return stat(path, &st) == 0;
}

void app_main(void) {
    const bool crashed = crashlog_pending();
    esp_err_t  res     = nvs_flash_init();
    if (res == ESP_ERR_NVS_NO_FREE_PAGES || res == ESP_ERR_NVS_NEW_VERSION_FOUND) {
        nvs_flash_erase();
        nvs_flash_init();
    }

    const bsp_configuration_t bsp_configuration = {
        .display =
            {
                .requested_color_format = BSP_DISPLAY_COLOR_FORMAT_16_565RGB,
                .num_fbs                = 2,  // the PPA draws into one while the other is on screen
            },
    };
    res = bsp_device_initialize(&bsp_configuration);
    if (res != ESP_OK) {
        ESP_LOGE(TAG, "Failed to initialize BSP: %s", esp_err_to_name(res));
        return;
    }

    if (mount_sd_card() != ESP_OK) {
        fatal_message("No SD card found.\n\nCopy the Descent game data to\n/descent on the SD card.");
        return;
    }

    mkdir(DXX_DATA_DIR, 0777);
#ifndef DXX_RELEASE
    // The P4 has no serial console on the Tanmatsu: keep the log on the card.
    sdlog_start(DXX_DATA_DIR "/log.txt", DXX_DATA_DIR "/log.old.txt");
    // The engine's own messages, on stdout and stderr. With picolibc, stderr
    // is a plain global pointer that shares one static stream with stdout,
    // and freopen() on that does not take: point them at a new stream
    // instead. sdlog keeps the console it saw at the start.
    // A run that only reports a crash keeps the crashed run's stderr.txt.
    FILE* engine_log = crashed ? NULL : fopen(DXX_DATA_DIR "/stderr.txt", "w");
    if (engine_log != NULL) {
        setvbuf(engine_log, NULL, _IONBF, 0);
        stderr = engine_log;
        stdout = engine_log;  // the engine's console (con_printf) writes here
    }
    ESP_LOGI(TAG, "Descent for Tanmatsu starting");
    // A crash early in start-up must not take its own report with it: write
    // the previous one now, and get it onto the card.
    crashlog_report();
    crashlog_report_stall();
    sdlog_flush();
#endif
    if (crashed) {
#ifdef DXX_AUTORUN
        autorun_clear();
#endif
        // This run only reports the crash of the previous one (crashlog.c).
        sdlog_stop();
        bsp_device_restart_to_launcher();
        return;
    }

#ifdef DXX_AUTORUN
    // Before anything that waits for a key: an unattended run leaves on time.
    autorun_begin();
#endif
    if (!file_exists(DXX_DATA_DIR "/descent.hog") || !file_exists(DXX_DATA_DIR "/descent.pig")) {
        fatal_message("Game data not found.\n\n"
                      "Copy descent.hog and descent.pig to\n/descent on the SD card.\n\n"
                      "The full game (GOG, Steam) and the\n"
                      "shareware version both work.");
        return;
    }

    show_screen("Loading...", "Leave the game with Quit in the main menu");
    ESP_LOGI(TAG, "Starting the game");
#ifndef DXX_RELEASE
    sdlog_flush();
#endif
    dxx_tanmatsu_start();
}
