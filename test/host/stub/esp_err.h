#pragma once

/* Shared host-test stand-ins for ESP-IDF.
 *
 * These headers are not the IDF API: they carry only what the modules under
 * test include, with simplified semantics (1 tick = 1 ms, timers fire when the
 * test says so). They exist so the module's own code compiles unchanged on the
 * desktop. They are not a contract check; the target build compiles against
 * the real headers, and timing/concurrency is not covered here. */

#include <stddef.h>

typedef int esp_err_t;

#define ESP_OK              0
#define ESP_FAIL            (-1)
#define ESP_ERR_NO_MEM      0x101
#define ESP_ERR_INVALID_ARG 0x102
