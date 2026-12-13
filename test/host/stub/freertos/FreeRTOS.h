#pragma once

#include <stdint.h>

typedef uint32_t TickType_t;
typedef uint32_t BaseType_t;
typedef uint32_t UBaseType_t;
typedef void (*TaskFunction_t)(void *);
typedef void *TaskHandle_t;

#define pdPASS 1
#define pdFAIL 0

/* The host harness runs at 1 tick = 1 ms. */
#define pdMS_TO_TICKS(ms) ((TickType_t)(ms))
