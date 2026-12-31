// SPDX-FileCopyrightText: 2026 Anne Jan Brouwer
// SPDX-License-Identifier: MIT
// Tasks are not run: a test calls what they would call.
#pragma once
#include "freertos/FreeRTOS.h"
typedef void* TaskHandle_t;
typedef void (*TaskFunction_t)(void*);
static inline BaseType_t xTaskCreatePinnedToCore(TaskFunction_t function, const char* name, uint32_t stack, void* arg,
                                                 UBaseType_t priority, TaskHandle_t* task, BaseType_t core) {
    (void)function, (void)name, (void)stack, (void)arg, (void)priority, (void)task, (void)core;
    return pdPASS;
}
static inline void vTaskDelay(TickType_t ticks) { (void)ticks; }
static inline void vTaskDelete(TaskHandle_t task) { (void)task; }
static inline void xTaskNotifyGive(TaskHandle_t task) { (void)task; }
static inline uint32_t ulTaskNotifyTake(BaseType_t clear, TickType_t time) { (void)clear, (void)time; return 0; }
static inline TaskHandle_t xTaskGetCurrentTaskHandle(void) { return (TaskHandle_t)1; }
typedef enum { eSetValueWithOverwrite } eNotifyAction;
static inline void xTaskNotify(TaskHandle_t task, uint32_t value, eNotifyAction action) { (void)task, (void)value, (void)action; }
