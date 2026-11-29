/* Private interface between the psmd_mu shell and its backends. Exactly one
 * backend is compiled (CONFIG_PSMD_MU_SIM or CONFIG_PSMD_MU_I2C); the shell
 * (psmd_mu.c) is the only caller and applies the public argument checks. */

#pragma once

#include "psmd_mu.h"

/** Start the backend. A missing hardware MU is not an init failure. */
esp_err_t mu_backend_init(void);

/** Read the latest sample into `out`; ESP_OK means `out` is valid. */
esp_err_t mu_backend_read(psmd_measurement_t *out);
