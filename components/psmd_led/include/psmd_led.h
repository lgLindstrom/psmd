/* PSMD – Operation Mode LED1
 *
 * It drives the Operation Mode LED1 only: it has no policy of its own, it just
 * draws the pattern it is given (specification §6). psmd_mode decides which
 * pattern each Operation Mode uses. The Output State LED, on a board that has
 * one, belongs to psmd_output because it sits on the Output State line.
 *
 * A pattern is a function of absolute time, so switching patterns never
 * restarts a blink phase; the task redraws every 10 ms.
 */

#pragma once

#include <esp_err.h>

#ifdef __cplusplus
extern "C" {
#endif

typedef enum {
    /** Off. */
    PSMD_LED_PATTERN_OFF,
    /** Continuously on. */
    PSMD_LED_PATTERN_ON,
    /** Fast Blink: 0.25 s on / 0.25 s off (2 Hz). */
    PSMD_LED_PATTERN_FAST_BLINK,
    /** Slow Blink: 1 s on / 1 s off (0.5 Hz). */
    PSMD_LED_PATTERN_SLOW_BLINK,
} psmd_led_pattern_t;

/** Configure the Operation Mode LED1 and start its task (priority 5, 2 KB
 *  stack). It starts off. Call once; there is no deinit. */
esp_err_t psmd_led_init(void);

/** Set the pattern: any task may call it, and the task draws it within 10 ms.
 *  Returns ESP_OK. */
esp_err_t psmd_led_set_pattern(psmd_led_pattern_t pattern);

#ifdef __cplusplus
}
#endif
