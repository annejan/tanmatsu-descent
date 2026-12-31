// SPDX-FileCopyrightText: 2026 Anne Jan Brouwer
// SPDX-License-Identifier: MIT
#pragma once
#include <stdio.h>
#define ESP_LOGI(tag, ...) do { if (0) { (void)(tag); printf(__VA_ARGS__); } } while (0)
#define ESP_LOGW ESP_LOGI
#define ESP_LOGE ESP_LOGI
#define ESP_LOGD ESP_LOGI
#define ESP_LOG_BUFFER_HEX(tag, data, size) ((void)(data), (void)(size))
enum { ESP_LOG_ERROR = 1, ESP_LOG_WARN = 2 };
#define esp_log_level_set(tag, level) ((void)(tag), (void)(level))
