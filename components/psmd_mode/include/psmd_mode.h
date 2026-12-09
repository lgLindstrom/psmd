/* PSMD – Operation Mode
 *
 * The device state machine (specification §3–4) and the Operation Mode LED1:
 *
 *   LOCAL  (no Fabric)        Output State only from a Short Press
 *   PAIRING (window open)     a Short Press has no effect; slow blink
 *   OPERATIONAL (in a Fabric) Home Assistant and a Short Press control Output
 *
 * Each mode draws one LED pattern (psmd_led.h): LOCAL off, PAIRING slow blink,
 * OPERATIONAL on; the 5 s startup Fast Blink temporarily overrides it.
 * Every edge is decided here; the Matter side (fabric table, commissioning
 * window, factory reset) is reached only through the callbacks, so the module
 * needs no CHIP headers and the state machine stays in one place.
 */

#pragma once

#include <stdbool.h>

#include <esp_err.h>

#include "psmd_button.h"

#ifdef __cplusplus
extern "C" {
#endif

typedef enum {
    /** No Fabric: only Short Press controls Output State. */
    PSMD_MODE_LOCAL,
    /** Commissioning window open: Short Press has no effect. */
    PSMD_MODE_PAIRING,
    /** In a Fabric: Home Assistant and Short Press both control Output State. */
    PSMD_MODE_OPERATIONAL,
} psmd_mode_t;

/** All three callbacks are optional; a NULL member is skipped. */
typedef struct {
    /** Output State changed locally; publish it to Matter. */
    void (*on_output_changed)(bool on);
    /** PAIRING entered (open) or left (close) the commissioning window. */
    void (*on_commissioning_window)(bool open);
    /** Long Press in PAIRING: factory-reset the device (erase Fabric and Wi-Fi). */
    void (*on_factory_reset)(void);
} psmd_mode_callbacks_t;

/** Start in OPERATIONAL when commissioned, otherwise in LOCAL, and run the 5 s
 *  startup Fast Blink. Call once, before psmd_button_init: it creates the timer
 *  that ends the blink. */
esp_err_t psmd_mode_init(bool commissioned, const psmd_mode_callbacks_t *callbacks);

/** The current Operation Mode. Safe to read from any task (the measurement loop
 *  polls it every 5 s). */
psmd_mode_t psmd_mode_get(void);

/** A commissioning window is open: go to PAIRING, so the LED slow-blinks while
 *  the device can be paired. A window that opens before psmd_mode_init() is
 *  ignored (it belongs to the boot sequence that app_main closes again). */
void psmd_mode_pairing(void);

/** Button events, from the button task. Short Press toggles Output State in
 *  LOCAL and OPERATIONAL and is ignored in PAIRING; Long Press moves
 *  LOCAL/OPERATIONAL to PAIRING, and in PAIRING factory-resets the device
 *  (`TBD-C21`). */
void psmd_mode_button_event(psmd_button_event_t event);

/** Commissioning succeeded: OPERATIONAL. */
void psmd_mode_commissioned(void);

/** The commissioning window closed without commissioning: PAIRING returns to
 *  OPERATIONAL when a Fabric remains, otherwise to LOCAL; other modes are
 *  unchanged. */
void psmd_mode_window_closed(bool commissioned);

/** The last Fabric was removed: LOCAL. The commissioning window that opens next
 *  turns this into PAIRING. */
void psmd_mode_fabric_removed(void);

/** OTA activity for the Operation Mode LED1 (`TBD-43`): `active` while an
 *  update is downloaded or applied, `failed` shows the failure pattern for
 *  10 s and then the mode's pattern. `Operation Mode LED0`, the other half of
 *  the pattern, is not present yet (`GAP-02`). */
void psmd_mode_ota(bool active, bool failed);

#ifdef __cplusplus
}
#endif
