/* PSMD – Output State driver
 *
 * Owns `Output State`: the relay that switches the Load, and the Output State
 * LED that sits on the same signal. Until the real Power Unit (`PU`) exists it
 * is a GPIO on the dev board (`TBD-C18`), so "driving Output State" is one pin.
 * The module only writes the pin and remembers the value; the policy (button,
 * Matter) lives in psmd_mode and app_main.
 *
 * `Output State` is always OFF at `Power-up` (`Power-loss Recovery`, `TBD-C7`).
 */

#pragma once

#include <stdbool.h>

#include <esp_err.h>

#ifdef __cplusplus
extern "C" {
#endif

/** Configure the Output GPIO as an output and set Output State to OFF. Call
 *  once, before anything can switch the Output. */
esp_err_t psmd_output_init(void);

/** Set Output State: drives the line, so the relay and the Output State LED
 *  follow. The last successful call wins; the button task and the Matter
 *  attribute callback both call it. If the pin write fails, the error is
 *  returned and the previous value is kept, so `get` never reports a state the
 *  line does not have. Home Assistant is told by the caller. */
esp_err_t psmd_output_set(bool on);

/** The value last set, not a read of the pin. */
bool psmd_output_get(void);

/** Toggle the value last set and drive the line. Used by a local Short Press. */
esp_err_t psmd_output_toggle(void);

#ifdef __cplusplus
}
#endif
