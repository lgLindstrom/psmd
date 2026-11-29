/* PSMD – Button
 *
 * The one physical button, reduced to two events so callers never see GPIO
 * details. The pin is polled every 10 ms in a task and debounced with a 30 ms
 * stable window; a press becomes a Short Press when released before the 3 s
 * Press Threshold, otherwise a Long Press is sent once while the button is
 * still held. The release after a Long Press reports nothing, so one press is
 * exactly one event (`LC-04`, `LC-07`).
 *
 * The board's pin and active level live in psmd_board.h; the policy (what a
 * press means) lives in psmd_mode.
 */

#pragma once

#include <esp_err.h>

#ifdef __cplusplus
extern "C" {
#endif

typedef enum {
    /** Released before the 3 s Press Threshold. */
    PSMD_BUTTON_EVENT_SHORT_PRESS,
    /** Held past the 3 s Press Threshold; sent once, while still held. */
    PSMD_BUTTON_EVENT_LONG_PRESS,
} psmd_button_event_t;

/** Runs on the button's task, not in an ISR, so it may log and call blocking
 *  APIs; keep it short because the next poll waits behind it. */
typedef void (*psmd_button_callback_t)(psmd_button_event_t event);

/** Configure the button and start its task (priority 5, 2 KB stack). Call once;
 *  there is no deinit. */
esp_err_t psmd_button_init(psmd_button_callback_t callback);

#ifdef __cplusplus
}
#endif
