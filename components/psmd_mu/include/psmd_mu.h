/* PSMD – Measurement Unit (MU)
 *
 * The one interface between the application and the measurement hardware. The
 * MU measures on its own fixed 5 s cycle (`TBD-C11`) and knows nothing about
 * `Operation Mode`; `MC` reads the latest sample and publishes it only in
 * `OPERATIONAL` (see psmd_measure.h). Seven values are instantaneous and one is
 * accumulated energy (see psmd_measurement.h).
 *
 * The backend is chosen at build time:
 *   - CONFIG_PSMD_MU_SIM  simulated MU, default on the dev board (M4);
 *   - CONFIG_PSMD_MU_I2C  the real MU over I2C, open until the interface exists
 *                        (`TBD-28`); selecting it stops the build.
 *
 * A missing MU is not an initialisation failure: psmd_mu_read() then reports
 * the error on every call and the measurement loop logs it once (until it
 * recovers), so the rest of the device keeps running.
 */

#pragma once

#include <esp_err.h>

#include "psmd_measurement.h"

#ifdef __cplusplus
extern "C" {
#endif

/** Start the selected backend, once, early in boot. A missing MU is not an
 *  error (the caller can retry by reading). */
esp_err_t psmd_mu_init(void);

/** Read the latest sample into `out`. The MU does not wait for a new cycle, so
 *  two reads inside one cycle return the same values. Returns ESP_OK only when
 *  `out` holds a valid sample; on error `out` is untouched. Safe from any task,
 *  never blocks on the bus for longer than one backend read. */
esp_err_t psmd_mu_read(psmd_measurement_t *out);

#ifdef __cplusplus
}
#endif
