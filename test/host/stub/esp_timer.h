#pragma once

#include <stdbool.h>
#include <stdint.h>

#include <esp_err.h>

typedef struct esp_timer *esp_timer_handle_t;
typedef void (*esp_timer_cb_t)(void *);

typedef struct {
    esp_timer_cb_t callback;
    void *arg;
    const char *name;
} esp_timer_create_args_t;

/* The test defines the calls its module uses; `esp_timer_get_time` is the fake
 * clock, and the create/start/stop trio lets a case fire a callback by name.
 * The real callbacks run in the timer task, not in the caller's context. */
int64_t esp_timer_get_time(void);
esp_err_t esp_timer_create(const esp_timer_create_args_t *args, esp_timer_handle_t *out);
esp_err_t esp_timer_start_once(esp_timer_handle_t timer, uint64_t us);
esp_err_t esp_timer_stop(esp_timer_handle_t timer);
