#pragma once

#include <freertos/FreeRTOS.h>

BaseType_t xTaskCreate(TaskFunction_t fn, const char *name, uint32_t stack,
                       void *arg, UBaseType_t prio, TaskHandle_t *out);
void vTaskDelay(TickType_t ticks);
