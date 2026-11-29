/* PSMD – measurement loop
 *
 * The 5 s heartbeat that reads the MU (`TBD-C11`) and hands the sample to the
 * Matter side through a callback. It owns no data model: the same sample goes
 * to the log and to the callback, and only in `OPERATIONAL`. In `LOCAL` and
 * `PAIRING` nothing is read out or published, although the MU keeps measuring
 * and counting energy in the background (`REQ-F-004`, `REQ-F-008`).
 *
 * A failed MU read is logged once and retried next cycle; a recovery is logged
 * too. The loop therefore never stops for a missing MU.
 */

#pragma once

#include <esp_err.h>

#include "psmd_measurement.h"

#ifdef __cplusplus
extern "C" {
#endif

/** Called once per measurement cycle, on the measurement task, with a sample
 *  read in `OPERATIONAL`. The sample is owned by the callee only for the call;
 *  copy it if it must outlive the callback. */
typedef void (*psmd_measure_report_t)(const psmd_measurement_t *sample);

/** Start the measurement task (priority 5, 4 KB stack); `report` is optional
 *  (NULL skips it). Call once, after psmd_mu_init(). */
esp_err_t psmd_measure_start(psmd_measure_report_t report);

#ifdef __cplusplus
}
#endif
