/* PSMD – measurement loop
 *
 * Reads the MU every 5 s and reports the sample only in `OPERATIONAL`
 * (specification §8). The Matter side is reached through the callback, so this
 * module holds the cycle only.
 */

#pragma once

#include <esp_err.h>

#include "psmd_measurement.h"

#ifdef __cplusplus
extern "C" {
#endif

/** Called with every sample read in `OPERATIONAL`, once per measurement cycle. */
typedef void (*psmd_measure_report_t)(const psmd_measurement_t *sample);

/** Start the measurement task; `report` is optional (NULL skips it). */
esp_err_t psmd_measure_start(psmd_measure_report_t report);

#ifdef __cplusplus
}
#endif
